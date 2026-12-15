#include <stdlib.h>
#include <string.h>
#include "client_info.h"

static const uint8_t secretKey[32] = {
        11, 45, 14, 19, 19, 8, 1, 0,
        11, 45, 14, 19, 19, 8, 1, 0,
        11, 45, 14, 19, 19, 8, 1, 0,
        11, 45, 14, 19, 19, 8, 1, 0,
};

bool client_info_load_default(client_info_t *info) {
    memset(info, 0, sizeof(*info));
    memcpy(info->default_secret_key, secretKey, sizeof(secretKey));
    info->config.deviceName = "IHSplay";
    // TODO: generate random number and store them
    info->config.deviceId = 11451419190810;
    client_info_reset_secret_key(info);
    return true;
}

void client_info_set_secret_key(client_info_t *info, const uint8_t secret_key[32]) {
    memcpy(info->secret_key, secret_key, sizeof(info->secret_key));
    info->config.secretKey = info->secret_key;
}

void client_info_reset_secret_key(client_info_t *info) {
    client_info_set_secret_key(info, info->default_secret_key);
}

void client_info_clear(client_info_t *info) {
    if (info->name != NULL) {
        free(info->name);
    }
    memset(info, 0, sizeof(*info));
}
