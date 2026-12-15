#include <stdlib.h>
#include "stream_media.h"
#ifdef IHSPLAY_WEBOS_UHD
#include "ihslib/measure.h"
#endif

#include "ss4s.h"
#include "stream_manager.h"
#include "app.h"
#include "logging.h"
#include "util/video/sps/include/sps_util.h"

#include <opus_multistream.h>
#include <SDL2/SDL.h>

struct stream_media_session_t {
    stream_manager_t *manager;
    SDL_mutex *lock;
    SS4S_Player *player;
    SS4S_VideoCapabilities video_cap;

    SS4S_VideoInfo video_info;
    sps_dimension_t encoded;
    Uint32 sample_start, accepted_frames, rejected_frames, longest_feed_ms;
#ifdef IHSPLAY_WEBOS_UHD
    IHS_Measure feed;
    uint64_t video_bytes;
#endif
    OpusMSDecoder *opus_decoder;
    size_t pcm_unit_size;
    int16_t *pcm_buffer;

    int pcm_buffer_size;
    int viewport_width, viewport_height;
    int overlay_height;
};

static int audio_start(IHS_Session *session, const IHS_StreamAudioConfig *config, void *context);

static void audio_stop(IHS_Session *session, void *context);

static int audio_submit(IHS_Session *session, IHS_Buffer *data, void *context);

static int video_start(IHS_Session *session, const IHS_StreamVideoConfig *config, void *context);

static void video_stop(IHS_Session *session, void *context);

static IHS_StreamVideoSubmitResult video_submit(IHS_Session *session, IHS_Buffer *data,
                                                IHS_StreamVideoFrameFlag flags, void *context);

static int video_set_capture_size(IHS_Session *session, int width, int height, void *context);

static const IHS_StreamAudioCallbacks audio_callbacks = {
        .start = audio_start,
        .stop = audio_stop,
        .submit = audio_submit,
};

static const IHS_StreamVideoCallbacks video_callbacks = {
        .start = video_start,
        .stop = video_stop,
        .submit = video_submit,
        .setCaptureSize = video_set_capture_size,
};

stream_media_session_t *stream_media_create(stream_manager_t *manager) {
    stream_media_session_t *media_session = calloc(1, sizeof(stream_media_session_t));
    media_session->manager = manager;
    media_session->lock = SDL_CreateMutex();
    media_session->player = SS4S_PlayerOpen();
    SS4S_PlayerSetWaitAudioVideoReady(media_session->player, true);

    SS4S_GetVideoCapabilities(&media_session->video_cap);
    return media_session;
}

void stream_media_destroy(stream_media_session_t *media_session) {
    SS4S_PlayerClose(media_session->player);
    SDL_DestroyMutex(media_session->lock);
    free(media_session);
}

void stream_media_set_viewport_size(stream_media_session_t *media_session, int width, int height) {
    SDL_LockMutex(media_session->lock);
    media_session->viewport_width = width;
    media_session->viewport_height = height;
    SDL_UnlockMutex(media_session->lock);
}

void stream_media_set_overlay_height(stream_media_session_t *media_session, int height) {
    SDL_LockMutex(media_session->lock);
    media_session->overlay_height = height;
    SDL_UnlockMutex(media_session->lock);
}

void stream_media_set_overlay_shown(stream_media_session_t *media_session, bool overlay) {
    if (media_session->video_cap.transform & SS4S_VIDEO_CAP_TRANSFORM_UI_COMPOSITING) {
        return;
    }
    if (overlay) {
        SDL_LockMutex(media_session->lock);
        int ui_width = media_session->viewport_width, ui_height = media_session->viewport_height,
                overlay_height = media_session->overlay_height;
        if (ui_width <= 0 || ui_height <= 0 || overlay_height <= 0) {
            SDL_UnlockMutex(media_session->lock);
            return;
        }
        SS4S_VideoRect src = {
                .x = 0, .y = 0,
                .width = media_session->video_info.width,
                .height = media_session->video_info.height * (ui_height - overlay_height) / ui_height
        };
        SDL_UnlockMutex(media_session->lock);

        SS4S_VideoRect dest = {0, 0, ui_width, ui_height - overlay_height};
        SS4S_PlayerVideoSetDisplayArea(media_session->player, &src, &dest);
    } else {
        SS4S_PlayerVideoSetDisplayArea(media_session->player, NULL, NULL);
    }
}

bool stream_media_supports_hevc(stream_media_session_t *media_session) {
    return media_session->video_cap.codecs & SS4S_VIDEO_H265;
}

const IHS_StreamAudioCallbacks *stream_media_audio_callbacks() {
    return &audio_callbacks;
}

const IHS_StreamVideoCallbacks *stream_media_video_callbacks() {
    return &video_callbacks;
}

static int audio_start(IHS_Session *session, const IHS_StreamAudioConfig *config, void *context) {
    (void) session;
    commons_log_info("Media", "Audio start. codec=%u, channels=%u, sampleRate=%u", config->codec,
                     config->channels, config->frequency);
    if (config->codec != IHS_StreamAudioCodecOpus || config->channels != 2) {
        return -1;
    }
    stream_media_session_t *media_session = (stream_media_session_t *) context;
    SDL_LockMutex(media_session->lock);
    int rc;
    unsigned char mapping[2] = {0, 1};
    const int samples_per_frame = 240;
    media_session->pcm_buffer_size = samples_per_frame * 64;
    media_session->pcm_unit_size = config->channels * sizeof(int16_t);

    media_session->opus_decoder = opus_multistream_decoder_create(config->frequency, config->channels,
                                                                  1, 1, mapping, &rc);
    media_session->pcm_buffer = calloc(media_session->pcm_unit_size, media_session->pcm_buffer_size);
    if (!media_session->opus_decoder || !media_session->pcm_buffer) {
        opus_multistream_decoder_destroy(media_session->opus_decoder);
        free(media_session->pcm_buffer);
        media_session->opus_decoder = NULL;
        media_session->pcm_buffer = NULL;
        SDL_UnlockMutex(media_session->lock);
        return -1;
    }
    SS4S_AudioInfo info = {
            .codec = SS4S_AUDIO_PCM_S16LE,
            .numOfChannels = (int) config->channels,
            .sampleRate = (int) config->frequency,
            .samplesPerFrame = samples_per_frame,
            .appName = "IHSplay",
            .streamName = "Streaming",
    };
    SDL_UnlockMutex(media_session->lock);
    return SS4S_PlayerAudioOpen(media_session->player, &info);
}

static void audio_stop(IHS_Session *session, void *context) {
    (void) session;
    stream_media_session_t *media_session = (stream_media_session_t *) context;
    SS4S_PlayerAudioClose(media_session->player);
    opus_multistream_decoder_destroy(media_session->opus_decoder);
    free(media_session->pcm_buffer);
}

static int audio_submit(IHS_Session *session, IHS_Buffer *data, void *context) {
    (void) session;
    stream_media_session_t *media_session = (stream_media_session_t *) context;
    int decode_len = opus_multistream_decode(media_session->opus_decoder, data->data + data->offset, data->size,
                                             media_session->pcm_buffer, media_session->pcm_buffer_size, 0);
    if (decode_len < 0) {
        return -1;
    }
    return SS4S_PlayerAudioFeed(media_session->player, (const unsigned char *) media_session->pcm_buffer,
                                media_session->pcm_unit_size * decode_len);
}

static int video_start(IHS_Session *session, const IHS_StreamVideoConfig *config, void *context) {
    (void) session;
    SS4S_VideoCodec codec;
    switch (config->codec) {
        case IHS_StreamVideoCodecH264:
            codec = SS4S_VIDEO_H264;
            break;
        case IHS_StreamVideoCodecHEVC:
            codec = SS4S_VIDEO_H265;
            break;
        default:
            commons_log_warn("Media", "Cannot open unsupported stream codec=%u", config->codec);
            return -1;
    }
    stream_media_session_t *media_session = (stream_media_session_t *) context;
    SDL_LockMutex(media_session->lock);
    commons_log_info("Media", "Video start. codec=%u, width=%u, height=%u", config->codec, config->width,
                     config->height);
    SS4S_VideoInfo info = {
            .codec = codec,
            .width = (int) config->width,
            .height = (int) config->height,
    };
    media_session->video_info = info;
    media_session->encoded = (sps_dimension_t) {0};
    media_session->sample_start = SDL_GetTicks();
    media_session->accepted_frames = media_session->rejected_frames = media_session->longest_feed_ms = 0;
#ifdef IHSPLAY_WEBOS_UHD
    media_session->feed = (IHS_Measure){0};
    media_session->video_bytes = 0;
#endif
    SDL_UnlockMutex(media_session->lock);
    SS4S_VideoOpenResult result = SS4S_PlayerVideoOpen(media_session->player, &info);
    commons_log_info("Media", "SS4S open %s result=%d; HDR metadata not negotiated",
                     SS4S_VideoCodecName(codec), result);
    return result;
}

static void video_stop(IHS_Session *session, void *context) {
    (void) session;
    stream_media_session_t *media_session = (stream_media_session_t *) context;
    SS4S_PlayerVideoClose(media_session->player);
}

static IHS_StreamVideoSubmitResult video_submit(IHS_Session *session, IHS_Buffer *data,
                                                IHS_StreamVideoFrameFlag flags, void *context) {
    (void) session;
    stream_media_session_t *media_session = (stream_media_session_t *) context;
    SS4S_VideoFeedFlags sflgs = 0;
    if (flags & IHS_StreamVideoFrameKeyFrame) {
        SDL_LockMutex(media_session->lock);
        sflgs = SS4S_VIDEO_FEED_DATA_KEYFRAME;
        sps_dimension_t dimension = {0};
        bool dimension_parsed = false;
        switch (media_session->video_info.codec) {
            case SS4S_VIDEO_H264: {
                dimension_parsed = sps_util_parse_dimension_h264(IHS_BufferPointer(data), data->size, &dimension);
                break;
            }
            case SS4S_VIDEO_H265: {
                dimension_parsed = sps_util_parse_dimension_hevc(IHS_BufferPointer(data), data->size, &dimension);
                break;
            }
            default: {
                commons_log_fatal("Media", "Unexpected video codec %s!!",
                                  SS4S_VideoCodecName(media_session->video_info.codec));
                abort();
            }
        }
        if (!dimension_parsed) {
            commons_log_warn("Media", "Can't parse NAL Unit.");
        } else if (dimension.width != media_session->encoded.width || dimension.height != media_session->encoded.height ||
                   dimension.luma_bits != media_session->encoded.luma_bits ||
                   dimension.chroma_bits != media_session->encoded.chroma_bits) {
            media_session->encoded = dimension;
            commons_log_info("Media", "Encoded SPS %ux%u luma=%u chroma=%u bits codec=%s", dimension.width,
                             dimension.height, dimension.luma_bits, dimension.chroma_bits,
                             SS4S_VideoCodecName(media_session->video_info.codec));
        }
        if (dimension_parsed && (dimension.width != media_session->video_info.width ||
                                 dimension.height != media_session->video_info.height)) {
            commons_log_info("Media", "Size change detected by NAL header. (%d*%d)=>(%d*%d)",
                             media_session->video_info.width, media_session->video_info.height, dimension.width,
                             dimension.height);
            media_session->video_info.width = dimension.width;
            media_session->video_info.height = dimension.height;
            if (!SS4S_PlayerVideoSizeChanged(media_session->player, dimension.width, dimension.height)) {
                commons_log_warn("Media", "SS4S did not confirm size change");
            }
        }
        SDL_UnlockMutex(media_session->lock);
    }
    Uint32 start = SDL_GetTicks();
#ifdef IHSPLAY_WEBOS_UHD
    uint64_t feed_start = IHS_NowUs();
#endif
    SS4S_VideoFeedResult result = SS4S_PlayerVideoFeed(media_session->player, IHS_BufferPointer(data), data->size, sflgs);
#ifdef IHSPLAY_WEBOS_UHD
    IHS_Sample(&media_session->feed, IHS_NowUs() - feed_start);
    media_session->video_bytes += data->size;
#endif
    Uint32 now = SDL_GetTicks();
    Uint32 elapsed = now - media_session->sample_start;
    if (result == SS4S_VIDEO_FEED_OK) {
        media_session->accepted_frames++;
    } else {
        media_session->rejected_frames++;
    }
    media_session->longest_feed_ms = SDL_max(media_session->longest_feed_ms, now - start);
    if (elapsed >= 5000) {
        int latency_us = -1;
#ifdef IHSPLAY_WEBOS_UHD
        commons_log_info("Perf", "Video submitted=%u kbps feed us=" IHS_DIST,
                         (unsigned) (media_session->video_bytes * 8 / elapsed), IHS_VALUES(media_session->feed));
        media_session->video_bytes = 0;
        media_session->feed = (IHS_Measure){0};
#endif
        SS4S_PlayerGetVideoLatency(media_session->player, 5000000, &latency_us);
        commons_log_info("Media", "Video %dx%d: accepted=%u in %u ms, rejected=%u, max feed=%u ms, SS4S estimate=%d us",
                         media_session->video_info.width, media_session->video_info.height,
                         media_session->accepted_frames, elapsed, media_session->rejected_frames,
                         media_session->longest_feed_ms, latency_us);
        media_session->sample_start = now;
        media_session->accepted_frames = media_session->rejected_frames = media_session->longest_feed_ms = 0;
    }
    switch (result) {
        case SS4S_VIDEO_FEED_OK:
            return IHS_StreamVideoSubmitOK;
        case SS4S_VIDEO_FEED_NOT_READY:
        case SS4S_VIDEO_FEED_REQUEST_KEYFRAME:
            return IHS_StreamVideoSubmitReportLost;
        default:
            return IHS_StreamVideoSubmitError;
    }
}

static int video_set_capture_size(IHS_Session *session, int width, int height, void *context) {
    (void) session;
    stream_media_session_t *media_session = (stream_media_session_t *) context;
    stream_manager_set_capture_size(media_session->manager, width, height);
    return 0;
}
