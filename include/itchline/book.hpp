// itchline/book.hpp -- Per-symbol L2 order book builder.
//
// The book is fed parsed ITCH messages and maintains a price-level view
// for the bid and ask side. Each side is sorted by price (descending for
// bids, ascending for asks) so that top-of-book is O(1).
#pragma once

#include "types.hpp"

#include <cstdint>
#include <map>
#include <mutex>
#include <optional>
#include <unordered_map>
#include <vector>

namespace itchline {

struct level_t {
    price_t  price;
    shares_t shares;
    std::uint32_t order_count;
};

struct bbo_t {
    std::optional<level_t> bid;
    std::optional<level_t> ask;
};

class book {
public:
    explicit book(symbol_t sym) : symbol_(sym) {}

    // Apply a single message. Thread-safe; takes an exclusive lock.
    void on_add(const add_order_msg& m);
    void on_exec(const exec_msg& m);
    void on_cancel(const cancel_msg& m);
    void on_delete(const delete_msg& m);
    void on_replace(const replace_msg& m);

    // Snapshot top-of-book. Thread-safe; takes a shared lock.
    bbo_t bbo() const;

    // Return up to `depth` levels per side, best first.
    std::vector<level_t> bids(std::size_t depth) const;
    std::vector<level_t> asks(std::size_t depth) const;

    const symbol_t& symbol() const noexcept { return symbol_; }

private:
    struct order_state {
        side_t   side;
        price_t  price;
        shares_t shares;
    };

    // Helpers (must be called with mutex held).
    void add_unlocked_(order_id_t id, const order_state& s);
    void remove_shares_unlocked_(order_id_t id, shares_t qty);

    symbol_t symbol_;

    mutable std::mutex mu_;

    // order_ref -> live order
    std::unordered_map<order_id_t, order_state> orders_;

    // Price-level aggregates.
    std::map<price_t, level_t, std::greater<price_t>> bids_;
    std::map<price_t, level_t>                         asks_;
};

} // namespace itchline
