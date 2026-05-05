// itchline/checksum.hpp -- CRC32 over MoldUDP64 frames.
//
// MoldUDP64 itself does not carry a frame CRC; we compute one when
// archiving raw packets to disk for replay. The polynomial is the
// standard IEEE 802.3 reflected one (0xEDB88320).
#pragma once

#include <cstddef>
#include <cstdint>

namespace itchline {

std::uint32_t crc32(const void* data, std::size_t len) noexcept;

// Streaming variant. The initial seed should be 0; the returned value
// can be passed back as `seed` for the next chunk.
std::uint32_t crc32_update(std::uint32_t seed,
                           const void* data,
                           std::size_t len) noexcept;

} // namespace itchline
