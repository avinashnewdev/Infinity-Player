#include "VideoCodecPolicy.h"

namespace VideoCodecPolicy {

Codec detect(std::uint32_t codec, std::uint32_t originalFourcc) noexcept {
    const auto matches = [codec, originalFourcc](std::uint32_t value) {
        return codec == value || originalFourcc == value;
    };
    if (matches(fourcc('h', '2', '6', '4'))
        || matches(fourcc('a', 'v', 'c', '1'))
        || matches(fourcc('a', 'v', 'c', '3'))) {
        return Codec::H264;
    }
    if (matches(fourcc('h', 'e', 'v', 'c'))
        || matches(fourcc('h', 'v', 'c', '1'))
        || matches(fourcc('h', 'e', 'v', '1'))) {
        return Codec::HEVC;
    }
    return Codec::Unknown;
}

bool requiresSoftware(Codec codec, bool h264HardwareEnabled, bool hevcHardwareEnabled) noexcept {
    if (codec == Codec::H264)
        return !h264HardwareEnabled;
    if (codec == Codec::HEVC)
        return !hevcHardwareEnabled;
    // Unknown/non-H.264/non-HEVC media must not inherit another codec's policy.
    return false;
}

} // namespace VideoCodecPolicy
