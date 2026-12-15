#include <assert.h>
#include <string.h>
#include "session/channels/video_caps.h"

static void check(bool hevc, bool h264, EStreamVideoCodec *offers, size_t count,
                  EStreamVideoCodec expected, const char *wire, size_t size) {
    CNegotiationInitMsg offer = CNEGOTIATION_INIT_MSG__INIT;
    offer.supported_video_codecs = offers;
    offer.n_supported_video_codecs = count;
    CStreamingClientCaps caps = CSTREAMING_CLIENT_CAPS__INIT;
    VideoCapsStorage storage;
    assert(AdvertiseVideo(&caps, &storage, hevc, h264, &offer) == expected);

    CNegotiationSetConfigMsg reply = CNEGOTIATION_SET_CONFIG_MSG__INIT;
    CNegotiatedConfig config = CNEGOTIATED_CONFIG__INIT;
    reply.config = &config;
    reply.streaming_client_caps = &caps;
    uint8_t bytes[16];
    assert(cnegotiation_set_config_msg__get_packed_size(&reply) == size + 2);
    assert(cnegotiation_set_config_msg__pack(&reply, bytes) == size + 2);
    assert(bytes[0] == 0x0a && bytes[1] == 0 && memcmp(bytes + 2, wire, size) == 0);
    CNegotiationSetConfigMsg *decoded = cnegotiation_set_config_msg__unpack(NULL, size + 2, bytes);
    assert(decoded && decoded->streaming_client_caps);
    assert(decoded->streaming_client_caps->supports_video_hevc == hevc);
    assert(decoded->streaming_client_caps->base.n_unknown_fields == hevc + h264);
    cnegotiation_set_config_msg__free_unpacked(decoded, NULL);
}

int main(void) {
    EStreamVideoCodec host[] = {4, 5, 4, 3};
    // SetConfig field 3, nested legacy field 5 and repeated codec field 15.
    const char both[] = "\x1a\x06\x28\x01\x78\x05\x78\x04";
    check(true, true, host, 2, 5, both, 8);
    check(true, true, host + 1, 2, 5, both, 8);
    check(true, true, host, 1, 4, both, 8);
    check(true, true, host + 3, 1, 0, both, 8);
    check(true, true, NULL, 0, 0, both, 8);
    check(false, true, host, 3, 4, "\x1a\x02\x78\x04", 4);
    check(true, false, host, 1, 0, "\x1a\x04\x28\x01\x78\x05", 6);
    check(false, false, host, 3, 0, "\x1a\x00", 2);
    return 0;
}
