#include "app.h"
#include "is_uhd.h"
#include "logging.h"

#ifdef IHSPLAY_WEBOS_UHD
// Optional SDL extensions: either query can succeed independently.
SDL_bool SDL_webOSGetPanelResolution(int *width, int *height) __attribute__((weak));
SDL_bool SDL_webOSGetRefreshRate(int *rate) __attribute__((weak));

void app_detect_video(app_t *app) {
    int width = 0, height = 0, hz = 0;
    if (!SDL_webOSGetPanelResolution || !SDL_webOSGetPanelResolution(&width, &height) ||
        width <= 0 || height <= 0) {
        width = height = 0;
    }
    if (!SDL_webOSGetRefreshRate || !SDL_webOSGetRefreshRate(&hz) || hz <= 0) hz = 0;
    commons_log_info("Display", "Panel %dx%d refresh=%d Hz (0 unknown)", width, height, hz);
    bool uhd = false;
    bool known = commons_webos_is_uhd(&uhd) == 0;
    SDL_DisplayMode ui = {0};
    SDL_GetCurrentDisplayMode(0, &ui);
    SS4S_VideoCapabilities caps = {0};
    bool reported = SS4S_GetVideoCapabilities(&caps);
    commons_log_info("Display", "TV UHD=%s; SDL UI=%dx%d@%d; panel depth and video scanout unknown",
                     known ? (uhd ? "yes" : "no") : "unknown", ui.w, ui.h, ui.refresh_rate);
    commons_log_info("Display", "SS4S reported=%d codecs=0x%x limits=%ux%u@%u (0 unknown) HDR=%d "
                     "colorSpace=0x%x fullRange=%d transform=0x%x maxKbps=%u",
                     reported, caps.codecs, caps.maxWidth, caps.maxHeight, caps.maxFps, caps.hdr,
                     caps.colorSpace, caps.fullColorRange, caps.transform, caps.maxBitrate);

    // SDL describes the UI plane. A UHD request is a trial when decoder limits are unknown.
    IHS_SessionConfig *request = &app->video_request;
    bool panel_uhd = width ? width >= 3840 && height >= 2160 : known && uhd;
    bool trial = panel_uhd && reported && (caps.codecs & (SS4S_VIDEO_H264 | SS4S_VIDEO_H265));
    unsigned units = (trial ? 3840u : 1920u) / 16;
    if (width) units = SDL_min(units, (unsigned) width / 16);
    if (height) units = SDL_min(units, (unsigned) height / 9);
    if (caps.maxWidth) units = SDL_min(units, caps.maxWidth / 16);
    if (caps.maxHeight) units = SDL_min(units, caps.maxHeight / 9);
    units &= ~1u;
    request->videoWidth = units * 16;
    request->videoHeight = units * 9;
    request->videoFps = caps.maxFps ? SDL_min(60u, caps.maxFps) : 60;
    if (hz) request->videoFps = SDL_min(request->videoFps, (unsigned) hz);
    request->videoKbps = caps.maxBitrate ? SDL_min(35000u, caps.maxBitrate) : 25000;
    request->enableH264 = !reported || (caps.codecs & SS4S_VIDEO_H264);
    request->enableHevc = reported && (caps.codecs & SS4S_VIDEO_H265);
}
#endif

void app_preinit(int argc, char *argv[]) {
    (void) argc;
    (void) argv;

    SDL_SetHint(SDL_HINT_WEBOS_ACCESS_POLICY_KEYS_EXIT, "true");
    SDL_SetHint(SDL_HINT_WEBOS_CURSOR_SLEEP_TIME, "5000");
}

void app_ui_set_handle_nav_back(app_ui_t *ui, bool handle) {
    (void) ui;
    SDL_SetHint(SDL_HINT_WEBOS_ACCESS_POLICY_KEYS_BACK, handle ? "true" : "false");
}
