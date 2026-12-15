#include "host_keys.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "logging.h"

#define HOST_KEYS_MAX_ENTRIES 64
#define HOST_KEYS_FILE_MAGIC "IHSHK1\n"
#define HOST_KEYS_FILE_HEADER_SIZE 8
#define HOST_KEYS_ENTRY_SIZE (8 + HOST_KEY_SIZE)

typedef struct host_key_entry_t {
    uint64_t client_id;
    uint8_t key[HOST_KEY_SIZE];
} host_key_entry_t;

struct host_keys_t {
    host_key_entry_t entries[HOST_KEYS_MAX_ENTRIES];
    int count;
};

static void host_key_write_u64le(uint8_t *out, uint64_t value) {
    for (int i = 0; i < 8; i++) {
        out[i] = (uint8_t) (value >> (i * 8));
    }
}

static uint64_t host_key_read_u64le(const uint8_t *in) {
    uint64_t value = 0;
    for (int i = 0; i < 8; i++) {
        value |= ((uint64_t) in[i]) << (i * 8);
    }
    return value;
}

static host_key_entry_t *host_keys_find(host_keys_t *keys, uint64_t client_id) {
    for (int i = 0; i < keys->count; i++) {
        if (keys->entries[i].client_id == client_id) {
            return &keys->entries[i];
        }
    }
    return NULL;
}

host_keys_t *host_keys_load(const char *path) {
    host_keys_t *keys = calloc(1, sizeof(host_keys_t));
    if (keys == NULL || path == NULL || path[0] == '\0') {
        return keys;
    }
    FILE *fp = fopen(path, "rb");
    if (fp == NULL) {
        return keys;
    }
    uint8_t header[HOST_KEYS_FILE_HEADER_SIZE];
    if (fread(header, 1, sizeof(header), fp) != sizeof(header) ||
        memcmp(header, HOST_KEYS_FILE_MAGIC, HOST_KEYS_FILE_HEADER_SIZE) != 0) {
        commons_log_warn("HostKeys", "Ignoring unreadable host key store: %s", path);
        fclose(fp);
        return keys;
    }
    uint8_t entry[HOST_KEYS_ENTRY_SIZE];
    while (keys->count < HOST_KEYS_MAX_ENTRIES &&
           fread(entry, 1, sizeof(entry), fp) == sizeof(entry)) {
        host_key_entry_t *item = &keys->entries[keys->count++];
        item->client_id = host_key_read_u64le(entry);
        memcpy(item->key, &entry[8], HOST_KEY_SIZE);
    }
    fclose(fp);
    commons_log_info("HostKeys", "Loaded %d paired host key(s) from %s", keys->count, path);
    return keys;
}

void host_keys_destroy(host_keys_t *keys) {
    if (keys == NULL) {
        return;
    }
    volatile uint8_t *p = (volatile uint8_t *) keys;
    for (size_t i = 0; i < sizeof(*keys); i++) {
        p[i] = 0;
    }
    free(keys);
}

bool host_keys_get(const host_keys_t *keys, uint64_t client_id, uint8_t key[HOST_KEY_SIZE]) {
    if (keys == NULL) {
        return false;
    }
    const host_key_entry_t *item = host_keys_find((host_keys_t *) keys, client_id);
    if (item == NULL) {
        return false;
    }
    memcpy(key, item->key, HOST_KEY_SIZE);
    return true;
}

static bool host_keys_save(const host_keys_t *keys, const char *path) {
    if (path == NULL || path[0] == '\0') {
        return false;
    }
    FILE *fp = fopen(path, "wb");
    if (fp == NULL) {
        commons_log_warn("HostKeys", "Failed to open %s for writing", path);
        return false;
    }
    bool ok = fwrite(HOST_KEYS_FILE_MAGIC, 1, HOST_KEYS_FILE_HEADER_SIZE, fp) == HOST_KEYS_FILE_HEADER_SIZE;
    uint8_t entry[HOST_KEYS_ENTRY_SIZE];
    for (int i = 0; ok && i < keys->count; i++) {
        host_key_write_u64le(entry, keys->entries[i].client_id);
        memcpy(&entry[8], keys->entries[i].key, HOST_KEY_SIZE);
        ok = fwrite(entry, 1, sizeof(entry), fp) == sizeof(entry);
    }
    if (fclose(fp) != 0) {
        ok = false;
    }
    if (!ok) {
        commons_log_warn("HostKeys", "Failed to write host key store: %s", path);
    }
    return ok;
}

bool host_keys_set(host_keys_t *keys, const char *path, uint64_t client_id, const uint8_t key[HOST_KEY_SIZE]) {
    if (keys == NULL) {
        return false;
    }
    host_key_entry_t *item = host_keys_find(keys, client_id);
    if (item == NULL) {
        if (keys->count >= HOST_KEYS_MAX_ENTRIES) {
            commons_log_warn("HostKeys", "Host key store is full, dropping key for %llu",
                             (unsigned long long) client_id);
            return false;
        }
        item = &keys->entries[keys->count++];
        item->client_id = client_id;
    }
    memcpy(item->key, key, HOST_KEY_SIZE);
    return host_keys_save(keys, path);
}
