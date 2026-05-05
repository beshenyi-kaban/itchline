#include "itchline/feed.hpp"
#include "itchline/parser.hpp"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#include <cstring>
#include <stdexcept>

namespace itchline {

feed_handler::feed_handler(feed_config cfg)
    : cfg_(std::move(cfg)),
      recovery_(cfg_.recovery) {}

feed_handler::~feed_handler() { stop(); }

namespace {

int open_mcast_socket(const feed_config& cfg) {
    int fd = ::socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0) throw std::runtime_error("feed: socket()");

    int yes = 1;
    ::setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));

    int rcv = static_cast<int>(cfg.recv_buf_bytes);
    ::setsockopt(fd, SOL_SOCKET, SO_RCVBUF, &rcv, sizeof(rcv));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(cfg.mcast_port);
    if (::bind(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        ::close(fd);
        throw std::runtime_error("feed: bind()");
    }

    ip_mreq mreq{};
    mreq.imr_multiaddr.s_addr = inet_addr(cfg.mcast_group.c_str());
    mreq.imr_interface.s_addr = cfg.interface_addr.empty()
        ? htonl(INADDR_ANY)
        : inet_addr(cfg.interface_addr.c_str());
    if (::setsockopt(fd, IPPROTO_IP, IP_ADD_MEMBERSHIP,
                     &mreq, sizeof(mreq)) < 0) {
        ::close(fd);
        throw std::runtime_error("feed: IP_ADD_MEMBERSHIP");
    }
    return fd;
}

} // namespace

void feed_handler::start() {
    if (running_.exchange(true)) return;
    fd_ = open_mcast_socket(cfg_);
    recovery_.connect();
    worker_ = std::thread([this] { run_(); });
}

void feed_handler::stop() {
    if (!running_.exchange(false)) return;
    if (fd_ >= 0) { ::close(fd_); fd_ = -1; }
    if (worker_.joinable()) worker_.join();
    recovery_.disconnect();
}

feed_handler::book_ptr feed_handler::book_for(const symbol_t& sym) {
    auto it = books_.find(sym);
    if (it != books_.end()) return it->second;
    auto b = std::make_shared<book>(sym);
    books_.emplace(sym, b);
    return b;
}

void feed_handler::dispatch_(const any_msg& m) {
    std::visit([this](const auto& x) {
        using T = std::decay_t<decltype(x)>;
        if constexpr (std::is_same_v<T, add_order_msg>) {
            book_for(x.symbol)->on_add(x);
        } else if constexpr (std::is_same_v<T, exec_msg>) {
            // Exec/cancel/delete don't carry the symbol on the wire;
            // the order_ref must be looked up against the global order
            // index. The book itself owns that index, so we broadcast.
            for (auto& [sym, b] : books_) (void)sym, b->on_exec(x);
        } else if constexpr (std::is_same_v<T, cancel_msg>) {
            for (auto& [sym, b] : books_) (void)sym, b->on_cancel(x);
        } else if constexpr (std::is_same_v<T, delete_msg>) {
            for (auto& [sym, b] : books_) (void)sym, b->on_delete(x);
        } else if constexpr (std::is_same_v<T, replace_msg>) {
            for (auto& [sym, b] : books_) (void)sym, b->on_replace(x);
        }
    }, m);
}

void feed_handler::run_() {
    // MoldUDP64 packet header: 10-byte session, 8-byte sequence, 2-byte
    // message count, then a sequence of (length(2), payload) tuples.
    constexpr std::size_t HDR = 20;
    std::uint8_t buf[2048];

    while (running_.load()) {
        ssize_t n = ::recv(fd_, buf, sizeof(buf), 0);
        if (n <= 0) {
            if (!running_.load()) return;
            continue;
        }
        if (static_cast<std::size_t>(n) < HDR) continue;

        packets_.fetch_add(1, std::memory_order_relaxed);

        const seq_t       first_seq = read_be64(buf + 10);
        const std::uint16_t count    = read_be16(buf + 18);

        auto new_gaps = seq_.on_packet(first_seq, count);
        if (!new_gaps.empty()) {
            gaps_.fetch_add(new_gaps.size(), std::memory_order_relaxed);
            recovery_.request_many(new_gaps);
        }

        std::size_t off = HDR;
        for (std::uint16_t i = 0; i < count && off < static_cast<std::size_t>(n); ++i) {
            if (off + 2 > static_cast<std::size_t>(n)) break;
            const std::uint16_t mlen = read_be16(buf + off);
            off += 2;
            auto r = decode_message(buf + off, mlen);
            off += mlen;

            if (auto* err = std::get_if<parse_error>(&r)) {
                (void)err;
                continue;
            }
            auto& opt = std::get<std::optional<any_msg>>(r);
            if (!opt) continue;
            messages_.fetch_add(1, std::memory_order_relaxed);
            dispatch_(*opt);
        }
    }
}

} // namespace itchline
