#pragma once

#include <stdbool.h>
#include <stdint.h>

#define HOST_KEY_SIZE 32

typedef struct host_keys_t host_keys_t;

/**
 * Load per-host negotiated secret keys from a file saved by host_keys_set.
 * Returns an empty store if the file does not exist or is unreadable.
 */
host_keys_t *host_keys_load(const char *path);

void host_keys_destroy(host_keys_t *keys);

bool host_keys_get(const host_keys_t *keys, uint64_t client_id, uint8_t key[HOST_KEY_SIZE]);

/**
 * Store the key for a host and persist the store to path. The in-memory key is updated even if
 * writing the file fails, so the current session can still use it.
 */
bool host_keys_set(host_keys_t *keys, const char *path, uint64_t client_id, const uint8_t key[HOST_KEY_SIZE]);
