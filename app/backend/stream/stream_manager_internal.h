#pragma once

#include "stream_manager.h"
#include "stream_media.h"

#include "array_list.h"
#ifdef IHSPLAY_WEBOS_UHD
#include "ihslib/measure.h"
#endif

typedef enum stream_manager_state_t {
    STREAM_MANAGER_STATE_IDLE,
    STREAM_MANAGER_STATE_CONNECTING,
    STREAM_MANAGER_STATE_STREAMING,
    STREAM_MANAGER_STATE_DISCONNECTING,
} stream_manager_state_t;

struct stream_manager_t {
#ifdef IHSPLAY_WEBOS_UHD
    IHS_Measure event_age, hid_dispatch;
    Uint32 input_report;
#endif
    app_t *app;
    array_list_t *listeners;

    stream_manager_state_t state;

    stream_media_session_t *media;
    IHS_Session *session;
    SDL_TimerID back_timer;
    int back_counter;
    bool overlay_opened;
    bool requested_disconnect;

    int viewport_width, viewport_height;
    int capture_width, capture_height;
    int overlay_height;
};
