// itchline/vwap.hpp -- Rolling VWAP over a fixed time window.
//
// Trades are appended via on_trade(); old trades are evicted lazily
// when their timestamp falls outside the [now - window_ns, now] window.
#pragma once

#include "types.hpp"

#include <cstdint>
#include <deque>

namespace itchline {

class rolling_vwap {
public:
    explicit rolling_vwap(ts_ns_t window_ns) : window_(window_ns) {}

    void on_trade(ts_ns_t t, price_t price, shares_t shares);

    // Current VWAP (in fixed-point, 4 decimal places). Returns 0 if no
    // trades are in the window.
    price_t value() const;

    shares_t volume() const { return total_shares_; }

private:
    struct entry { ts_ns_t t; price_t price; shares_t shares; };

    ts_ns_t window_;
    std::deque<entry> q_;
    std::uint64_t notional_ = 0;   // sum(price * shares)
    shares_t      total_shares_ = 0;

    void evict_(ts_ns_t now);
};

} // namespace itchline
