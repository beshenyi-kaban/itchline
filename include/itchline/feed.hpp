// itchline/feed.hpp -- Top-level UDP multicast feed handler.
#pragma once

#include "book.hpp"
#include "parser.hpp"
#include "recovery.hpp"
#include "sequencer.hpp"

#include <atomic>
#include <functional>
#include <memory>
#include <string>
#include <thread>
#include <unordered_map>

namespace itchline {

struct feed_config {
    std::string mcast_group;     // e.g. "233.54.12.111"
    std::uint16_t mcast_port;
    std::string interface_addr;  // local NIC bound for IGMP join
    recovery_config recovery;
    std::size_t recv_buf_bytes = 8 << 20;
};

class feed_handler {
public:
    explicit feed_handler(feed_config cfg);
    ~feed_handler();

    using book_ptr = std::shared_ptr<book>;

    // Start listening on the multicast group. Spawns a worker thread.
    void start();

    // Stop and join the worker. Idempotent.
    void stop();

    // Lookup or create the per-symbol order book.
    book_ptr book_for(const symbol_t& sym);

    // Stats hook -- atomic counters, safe to read from any thread.
    std::uint64_t packets_received() const { return packets_; }
    std::uint64_t messages_decoded() const { return messages_; }
    std::uint64_t gaps_observed()    const { return gaps_; }

private:
    void run_();
    void dispatch_(const any_msg& m);

    feed_config cfg_;
    int fd_ = -1;
    std::thread worker_;
    std::atomic<bool> running_{false};

    sequencer seq_;
    recovery_client recovery_;

    std::unordered_map<symbol_t, book_ptr,
                       /* hash */ struct symbol_hash,
                       /* eq   */ std::equal_to<symbol_t>> books_;

    std::atomic<std::uint64_t> packets_{0};
    std::atomic<std::uint64_t> messages_{0};
    std::atomic<std::uint64_t> gaps_{0};
};

struct symbol_hash {
    std::size_t operator()(const symbol_t& s) const noexcept {
        // FNV-1a over the 8 raw bytes.
        std::uint64_t h = 1469598103934665603ull;
        for (char c : s.raw) {
            h ^= static_cast<std::uint8_t>(c);
            h *= 1099511628211ull;
        }
        return static_cast<std::size_t>(h);
    }
};

} // namespace itchline
