#include "itchline/recovery.hpp"

#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#include <cstring>
#include <stdexcept>
#include <string>

namespace itchline {

recovery_client::recovery_client(recovery_config cfg) : cfg_(std::move(cfg)) {}

recovery_client::~recovery_client() {
    if (fd_ >= 0) ::close(fd_);
}

void recovery_client::connect() {
    addrinfo hints{};
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    addrinfo* res = nullptr;
    if (getaddrinfo(cfg_.host.c_str(),
                    std::to_string(cfg_.port).c_str(),
                    &hints, &res) != 0) {
        throw std::runtime_error("recovery: getaddrinfo failed");
    }

    fd_ = ::socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (fd_ < 0) {
        freeaddrinfo(res);
        throw std::runtime_error("recovery: socket failed");
    }
    if (::connect(fd_, res->ai_addr, res->ai_addrlen) < 0) {
        freeaddrinfo(res);
        throw std::runtime_error("recovery: connect failed");
    }
    freeaddrinfo(res);

    send_login_();
    logged_in_ = true;
}

void recovery_client::send_login_() {
    // SoupBinTCP-style login: 'L' | username (6) | password (10) |
    // session (10) | sequence (20 ASCII).
    char pkt[1 + 6 + 10 + 10 + 20];
    pkt[0] = 'L';
    std::memset(pkt + 1, ' ', sizeof(pkt) - 1);
    std::memcpy(pkt + 1, cfg_.username.data(),
                std::min<std::size_t>(6, cfg_.username.size()));
    std::memcpy(pkt + 7, cfg_.password.data(),
                std::min<std::size_t>(10, cfg_.password.size()));
    std::memcpy(pkt + 17, cfg_.session.data(),
                std::min<std::size_t>(10, cfg_.session.size()));
    // Sequence "0" = "start where the server is".
    std::memcpy(pkt + 27, "                   0", 20);

    if (::send(fd_, pkt, sizeof(pkt), 0) != static_cast<ssize_t>(sizeof(pkt))) {
        throw std::runtime_error("recovery: login send failed");
    }
}

bool recovery_client::request(seq_t first, seq_t last) {
    if (!logged_in_) return false;
    if (last < first) return false;
    const std::uint64_t span = last - first + 1;
    if (span > RECOVERY_WINDOW) return false;
    send_request_(first, static_cast<std::uint16_t>(span));
    return true;
}

void recovery_client::send_request_(seq_t first, std::uint16_t count) {
    // Wire format: 'R' | first (8 BE) | count (2 BE)
    std::uint8_t pkt[1 + 8 + 2];
    pkt[0] = 'R';
    for (int i = 0; i < 8; ++i) {
        pkt[1 + i] = static_cast<std::uint8_t>(first >> (8 * i));
    }
    pkt[9]  = static_cast<std::uint8_t>(count >> 8);
    pkt[10] = static_cast<std::uint8_t>(count);
    ::send(fd_, pkt, sizeof(pkt), 0);
}

void recovery_client::request_many(const std::vector<gap_t>& gaps) {
    if (gaps.empty()) return;

    // Coalesce adjacent or overlapping gaps to reduce round-trips.
    std::vector<gap_t> merged;
    merged.reserve(gaps.size());
    gap_t cur = gaps.front();
    for (std::size_t i = 1; i < gaps.size(); ++i) {
        const auto& g = gaps[i];
        if (g.first <= cur.last + 1) {
            cur.last = std::max(cur.last, g.last);
        } else {
            merged.push_back(cur);
            cur = g;
        }
    }
    merged.push_back(cur);

    for (const auto& g : merged) {
        seq_t s = g.first;
        while (s <= g.last) {
            const std::uint64_t remaining = g.last - s + 1;
            const std::uint16_t chunk =
                static_cast<std::uint16_t>(std::min<std::uint64_t>(remaining,
                                                                   RECOVERY_WINDOW));
            send_request_(s, chunk);
            s += chunk;
        }
    }
}

void recovery_client::disconnect() {
    if (fd_ >= 0) {
        ::close(fd_);
        fd_ = -1;
    }
    logged_in_ = false;
}

} // namespace itchline
