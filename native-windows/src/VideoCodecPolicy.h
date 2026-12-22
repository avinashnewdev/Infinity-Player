#pragma once

#include <cstdint>

namespace VideoCodecPolicy {

enum class Codec { Unknown, H264, HEVC };

constexpr std::uint32_t fourcc(char a, char b, char c, char d) noexcept {
    return static_cast<std::uint32_t>(static_cast<unsigned char>(a))
        | (static_cast<std::uint32_t>(static_cast<unsigned char>(b)) << 8)
        | (static_cast<std::uint32_t>(static_cast<unsigned char>(c)) << 16)
        | (static_cast<std::uint32_t>(static_cast<unsigned char>(d)) << 24);
}

Codec detect(std::uint32_t codec, std::uint32_t originalFourcc = 0) noexcept;
bool requiresSoftware(Codec codec, bool h264HardwareEnabled, bool hevcHardwareEnabled) noexcept;

} // namespace VideoCodecPolicy
