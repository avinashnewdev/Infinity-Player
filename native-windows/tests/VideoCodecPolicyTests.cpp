#include "VideoCodecPolicy.h"

#include <cstdio>

static int fail(int code, const char *message) {
    std::fprintf(stderr, "VideoCodecPolicyTests: %s (exit %d)\n", message, code);
    return code;
}

int main() {
    using VideoCodecPolicy::Codec;
    using VideoCodecPolicy::detect;
    using VideoCodecPolicy::fourcc;
    using VideoCodecPolicy::requiresSoftware;

    if (detect(fourcc('h','2','6','4')) != Codec::H264)
        return fail(1, "H.264 codec fourcc was not recognized");
    if (detect(0, fourcc('a','v','c','1')) != Codec::H264
        || detect(fourcc('a','v','c','3')) != Codec::H264)
        return fail(2, "MP4 AVC codec variants were not recognized");
    if (detect(fourcc('h','e','v','c')) != Codec::HEVC
        return fail(3, "HEVC codec fourcc was not recognized");
    if (detect(0, fourcc('h','v','c','1')) != Codec::HEVC
        || detect(fourcc('h','e','v','1')) != Codec::HEVC)
        return fail(4, "MP4 HEVC codec variants were not recognized");
    if (detect(fourcc('a','v','0','1')) != Codec::Unknown)
        return fail(5, "Unsupported codecs must remain unknown");
    if (!requiresSoftware(Codec::H264, false, true)
        || requiresSoftware(Codec::H264, true, false))
        return fail(6, "H.264 preference was not evaluated independently");
    if (!requiresSoftware(Codec::HEVC, true, false)
        || requiresSoftware(Codec::HEVC, false, true))
        return fail(7, "HEVC preference was not evaluated independently");
    if (requiresSoftware(Codec::Unknown, true, false)
        || requiresSoftware(Codec::Unknown, false, true))
        return fail(8, "Unknown codec should use automatic hardware fallback");
    std::puts("VideoCodecPolicy tests passed");
    return 0;
}
