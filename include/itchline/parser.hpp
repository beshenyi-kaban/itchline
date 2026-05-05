// itchline/parser.hpp -- Zero-copy ITCH 5.0 wire decoder.
#pragma once

#include "types.hpp"
#include <cstddef>
#include <cstdint>
#include <optional>
#include <variant>

namespace itchline {

using any_msg = std::variant<
    add_order_msg,
    exec_msg,
    cancel_msg,
    delete_msg,
    replace_msg>;

struct parse_error {
    enum class code {
        truncated,
        unknown_type,
        bad_length,
    } kind;
    std::size_t offset;
};

// Decode a single ITCH message from `buf`. `len` is the declared length
// from the MoldUDP64 header (does not include the 2-byte length prefix
// itself). Returns std::nullopt for messages we don't model (system
// events, stock directory, etc.) -- callers should advance past them.
std::variant<std::optional<any_msg>, parse_error>
decode_message(const std::uint8_t* buf, std::size_t len) noexcept;

// Read big-endian unsigned integers from a byte buffer.
std::uint16_t read_be16(const std::uint8_t* p) noexcept;
std::uint32_t read_be32(const std::uint8_t* p) noexcept;
std::uint64_t read_be48(const std::uint8_t* p) noexcept; // ITCH timestamp
std::uint64_t read_be64(const std::uint8_t* p) noexcept;

} // namespace itchline
