#include "itchline/parser.hpp"

#include <cstring>

namespace itchline {

std::uint16_t read_be16(const std::uint8_t* p) noexcept {
    return static_cast<std::uint16_t>((p[0] << 8) | p[1]);
}

std::uint32_t read_be32(const std::uint8_t* p) noexcept {
    return (static_cast<std::uint32_t>(p[0]) << 24)
         | (static_cast<std::uint32_t>(p[1]) << 16)
         | (static_cast<std::uint32_t>(p[2]) << 8)
         |  static_cast<std::uint32_t>(p[3]);
}

// ITCH timestamps are 6 bytes (48-bit), nanoseconds since midnight.
std::uint64_t read_be48(const std::uint8_t* p) noexcept {
    std::uint64_t v = 0;
    v |= static_cast<std::uint64_t>(p[0]) << 40;
    v |= static_cast<std::uint64_t>(p[1]) << 32;
    v |= static_cast<std::uint64_t>(p[2]) << 24;
    v |= static_cast<std::uint64_t>(p[3]) << 16;
    v |= static_cast<std::uint64_t>(p[4]) << 8;
    v |= static_cast<std::uint64_t>(p[5]);
    return v;
}

std::uint64_t read_be64(const std::uint8_t* p) noexcept {
    return (static_cast<std::uint64_t>(read_be32(p)) << 32)
         |  static_cast<std::uint64_t>(read_be32(p + 4));
}

namespace {

inline symbol_t read_symbol(const std::uint8_t* p) noexcept {
    symbol_t s{};
    std::memcpy(s.raw.data(), p, 8);
    return s;
}

// ITCH 5.0 declared message lengths (excluding the 2-byte length prefix).
// Reference: NASDAQ TotalView-ITCH 5.0 spec, table in §4.
constexpr std::size_t LEN_ADD_ORDER        = 36;
constexpr std::size_t LEN_ADD_ORDER_ATTRIB = 40;
constexpr std::size_t LEN_ORDER_EXECUTED   = 31;
constexpr std::size_t LEN_ORDER_EXEC_PRICE = 36;
constexpr std::size_t LEN_ORDER_CANCEL     = 23;
constexpr std::size_t LEN_ORDER_DELETE     = 19;
constexpr std::size_t LEN_ORDER_REPLACE    = 35;

} // namespace

std::variant<std::optional<any_msg>, parse_error>
decode_message(const std::uint8_t* buf, std::size_t len) noexcept {
    if (len < 1) {
        return parse_error{parse_error::code::truncated, 0};
    }

    const auto type = static_cast<msg_type>(buf[0]);

    // Layout for type 'A' (Add Order, no MPID):
    //   off  0  : type ('A')
    //   off  1-2: stock locate
    //   off  3-4: tracking number
    //   off  5-10: timestamp (48-bit)
    //   off 11-18: order reference number (8 bytes)
    //   off 19  : side ('B' or 'S')
    //   off 20-23: shares (4 bytes)
    //   off 24-31: stock (8 bytes)
    //   off 32-35: price (4 bytes)
    switch (type) {
    case msg_type::add_order:
    case msg_type::add_order_attrib: {
        if (len < LEN_ADD_ORDER) {
            return parse_error{parse_error::code::truncated, 0};
        }
        add_order_msg m;
        m.timestamp = read_be48(buf + 5);
        m.order_ref = read_be64(buf + 11);
        m.side      = static_cast<side_t>(buf[19]);
        m.shares    = read_be32(buf + 20);
        m.symbol    = read_symbol(buf + 24);
        m.price     = read_be32(buf + 32);
        return std::optional<any_msg>{m};
    }

    case msg_type::order_executed: {
        if (len < LEN_ORDER_EXECUTED) {
            return parse_error{parse_error::code::truncated, 0};
        }
        exec_msg m;
        m.timestamp    = read_be48(buf + 5);
        m.order_ref    = read_be64(buf + 11);
        m.exec_shares  = read_be32(buf + 19);
        m.match_number = read_be64(buf + 23);
        return std::optional<any_msg>{m};
    }

    case msg_type::order_cancel: {
        if (len < LEN_ORDER_CANCEL) {
            return parse_error{parse_error::code::truncated, 0};
        }
        cancel_msg m;
        m.timestamp     = read_be48(buf + 5);
        m.order_ref     = read_be64(buf + 11);
        m.cancel_shares = read_be32(buf + 19);
        return std::optional<any_msg>{m};
    }

    case msg_type::order_delete: {
        if (len < LEN_ORDER_DELETE) {
            return parse_error{parse_error::code::truncated, 0};
        }
        delete_msg m;
        m.timestamp = read_be48(buf + 5);
        m.order_ref = read_be64(buf + 11);
        return std::optional<any_msg>{m};
    }

    case msg_type::order_replace: {
        if (len < LEN_ORDER_REPLACE) {
            return parse_error{parse_error::code::truncated, 0};
        }
        replace_msg m;
        m.timestamp  = read_be48(buf + 5);
        m.old_ref    = read_be64(buf + 11);
        m.new_ref    = read_be64(buf + 19);
        m.new_shares = read_be32(buf + 27);
        m.new_price  = read_be32(buf + 31);
        return std::optional<any_msg>{m};
    }

    case msg_type::system_event:
    case msg_type::stock_directory:
    case msg_type::trade_non_cross:
    case msg_type::cross_trade:
    case msg_type::broken_trade:
    case msg_type::order_exec_price:
        // Not modelled by the L2 builder; caller advances past us.
        return std::optional<any_msg>{};

    default:
        return parse_error{parse_error::code::unknown_type, 0};
    }
}

} // namespace itchline
