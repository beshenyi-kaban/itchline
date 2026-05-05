#include "itchline/checksum.hpp"

#include <array>

namespace itchline {

namespace {

constexpr std::uint32_t POLY = 0xEDB88320u;

// Build CRC32 lookup table at startup. Constexpr-able but kept runtime
// for clarity.
struct crc_table {
    std::array<std::uint32_t, 256> t;
    crc_table() {
        for (std::uint32_t i = 0; i < 256; ++i) {
            std::uint32_t c = i;
            for (int k = 0; k < 8; ++k) {
                c = (c & 1) ? (POLY ^ (c >> 1)) : (c >> 1);
            }
            t[i] = c;
        }
    }
};

const crc_table& table() {
    static const crc_table inst;
    return inst;
}

} // namespace

std::uint32_t crc32_update(std::uint32_t seed,
                           const void* data,
                           std::size_t len) noexcept {
    const auto& t = table().t;
    auto* p = static_cast<const std::uint8_t*>(data);
    std::uint32_t c = seed;
    for (std::size_t i = 0; i < len; ++i) {
        c = t[(c ^ p[i]) & 0xff] ^ (c >> 8);
    }
    return c;
}

std::uint32_t crc32(const void* data, std::size_t len) noexcept {
    return crc32_update(0, data, len);
}

} // namespace itchline
