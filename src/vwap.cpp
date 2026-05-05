#include "itchline/vwap.hpp"

namespace itchline {

void rolling_vwap::evict_(ts_ns_t now) {
    while (!q_.empty() && q_.front().t + window_ < now) {
        const auto& e = q_.front();
        notional_     -= static_cast<std::uint64_t>(e.price) * e.shares;
        total_shares_ -= e.shares;
        q_.pop_front();
    }
}

void rolling_vwap::on_trade(ts_ns_t t, price_t price, shares_t shares) {
    evict_(t);
    q_.push_back({t, price, shares});
    notional_     += static_cast<std::uint64_t>(price) * shares;
    total_shares_ += shares;
}

price_t rolling_vwap::value() const {
    if (total_shares_ == 0) return 0;
    return static_cast<price_t>(notional_ / total_shares_);
}

} // namespace itchline
