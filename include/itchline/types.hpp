// itchline/types.hpp -- ITCH 5.0 wire types and core aliases.
//
// All multi-byte integers on the ITCH wire are big-endian. Prices are
// fixed-point with 4 implicit decimal places (i.e. price_t value 12345
// represents $1.2345). Stock symbols are 8-byte right-padded ASCII.
#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <string_view>

namespace itchline {

using order_id_t   = std::uint64_t;
using seq_t        = std::uint64_t;
using ts_ns_t      = std::uint64_t;   // nanoseconds since midnight
using shares_t     = std::uint32_t;
using price_t      = std::uint32_t;   // fixed-point, 4dp
using mpid_t       = std::array<char, 4>;

// Right-padded 8-byte stock symbol. Trailing spaces are significant on
// the wire but stripped by symbol_to_string().
struct symbol_t {
    std::array<char, 8> raw;

    bool operator==(const symbol_t& o) const noexcept { return raw == o.raw; }
    bool operator<(const symbol_t& o) const noexcept  { return raw < o.raw; }
};

inline std::string symbol_to_string(const symbol_t& s) {
    std::string out(s.raw.data(), 8);
    // Trim trailing spaces (ITCH right-pads with 0x20).
    while (!out.empty() && out.back() == ' ') out.pop_back();
    return out;
}

enum class side_t : char {
    buy  = 'B',
    sell = 'S',
};

// ITCH message type tags (subset). See ITCH 5.0 spec §4.
enum class msg_type : char {
    system_event       = 'S',
    stock_directory    = 'R',
    add_order          = 'A',
    add_order_attrib   = 'F',
    order_executed     = 'E',
    order_exec_price   = 'C',
    order_cancel       = 'X',
    order_delete       = 'D',
    order_replace      = 'U',
    trade_non_cross    = 'P',
    cross_trade        = 'Q',
    broken_trade       = 'B',
};

struct add_order_msg {
    ts_ns_t   timestamp;
    order_id_t order_ref;
    side_t    side;
    shares_t  shares;
    symbol_t  symbol;
    price_t   price;
};

struct exec_msg {
    ts_ns_t    timestamp;
    order_id_t order_ref;
    shares_t   exec_shares;
    std::uint64_t match_number;
};

struct cancel_msg {
    ts_ns_t    timestamp;
    order_id_t order_ref;
    shares_t   cancel_shares;
};

struct delete_msg {
    ts_ns_t    timestamp;
    order_id_t order_ref;
};

struct replace_msg {
    ts_ns_t    timestamp;
    order_id_t old_ref;
    order_id_t new_ref;
    shares_t   new_shares;
    price_t    new_price;
};

} // namespace itchline
