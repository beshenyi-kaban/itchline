#include "itchline/book.hpp"

#include <algorithm>

namespace itchline {

namespace {

// Pick the matching side container by reference. We template on the map
// type so the same logic works for both bids (std::greater) and asks.
template <class Map>
void apply_add(Map& m, price_t price, shares_t shares) {
    auto it = m.find(price);
    if (it == m.end()) {
        m.emplace(price, level_t{price, shares, 1});
    } else {
        it->second.shares      += shares;
        it->second.order_count += 1;
    }
}

template <class Map>
void apply_remove(Map& m, price_t price, shares_t shares) {
    auto it = m.find(price);
    if (it == m.end()) return;
    if (shares >= it->second.shares) {
        m.erase(it);
    } else {
        it->second.shares      -= shares;
        it->second.order_count -= 1;
    }
}

} // namespace

void book::add_unlocked_(order_id_t id, const order_state& s) {
    orders_[id] = s;
    if (s.side == side_t::buy) {
        apply_add(bids_, s.price, s.shares);
    } else {
        apply_add(asks_, s.price, s.shares);
    }
}

void book::remove_shares_unlocked_(order_id_t id, shares_t qty) {
    auto it = orders_.find(id);
    if (it == orders_.end()) return;

    auto& o = it->second;
    // Decrement aggregate first, then mutate the order. If the order is
    // fully consumed we drop it from the index.
    if (o.side == side_t::buy) {
        apply_remove(bids_, o.price, qty);
    } else {
        apply_remove(asks_, o.price, qty);
    }

    if (qty >= o.shares) {
        orders_.erase(it);
    } else {
        o.shares -= qty;
    }
}

void book::on_add(const add_order_msg& m) {
    std::lock_guard<std::mutex> g(mu_);
    add_unlocked_(m.order_ref, {m.side, m.price, m.shares});
}

void book::on_exec(const exec_msg& m) {
    std::lock_guard<std::mutex> g(mu_);
    remove_shares_unlocked_(m.order_ref, m.exec_shares);
}

void book::on_cancel(const cancel_msg& m) {
    std::lock_guard<std::mutex> g(mu_);
    remove_shares_unlocked_(m.order_ref, m.cancel_shares);
}

void book::on_delete(const delete_msg& m) {
    std::lock_guard<std::mutex> g(mu_);
    auto it = orders_.find(m.order_ref);
    if (it == orders_.end()) return;
    remove_shares_unlocked_(m.order_ref, it->second.shares);
}

void book::on_replace(const replace_msg& m) {
    std::lock_guard<std::mutex> g(mu_);
    // Delete the old reference, add the new one. Side is inherited from
    // the original order per ITCH spec.
    auto it = orders_.find(m.old_ref);
    if (it == orders_.end()) return;
    const side_t side = it->second.side;
    remove_shares_unlocked_(m.old_ref, it->second.shares);
    add_unlocked_(m.new_ref, {side, m.new_price, m.new_shares});
}

bbo_t book::bbo() const {
    std::lock_guard<std::mutex> g(mu_);
    bbo_t out;
    if (!bids_.empty()) out.bid = bids_.begin()->second;
    if (!asks_.empty()) out.ask = asks_.begin()->second;
    return out;
}

std::vector<level_t> book::bids(std::size_t depth) const {
    std::lock_guard<std::mutex> g(mu_);
    std::vector<level_t> out;
    out.reserve(depth);
    for (auto& [p, lv] : bids_) {
        if (out.size() >= depth) break;
        out.push_back(lv);
    }
    return out;
}

std::vector<level_t> book::asks(std::size_t depth) const {
    std::lock_guard<std::mutex> g(mu_);
    std::vector<level_t> out;
    out.reserve(depth);
    for (auto& [p, lv] : asks_) {
        if (out.size() >= depth) break;
        out.push_back(lv);
    }
    return out;
}

} // namespace itchline
