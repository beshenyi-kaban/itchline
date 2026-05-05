// itchline/recovery.hpp -- Unicast retransmission client.
//
// The exchange exposes a TCP gap-fill server that accepts a session id
// plus a (first, count) range and replays the requested messages in
// order. The client batches multiple gaps into a single request and
// caps the in-flight outstanding range to RECOVERY_WINDOW.
#pragma once

#include "sequencer.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace itchline {

constexpr std::uint32_t RECOVERY_WINDOW = 65535;

struct recovery_config {
    std::string host;
    std::uint16_t port;
    std::string session;       // 10-byte session id, right-padded
    std::string username;
    std::string password;
};

class recovery_client {
public:
    explicit recovery_client(recovery_config cfg);
    ~recovery_client();

    // Connect & log in. Throws std::runtime_error on failure.
    void connect();

    // Request a contiguous gap. The reply is delivered through the
    // callback set via on_message(). Returns false if the requested
    // range exceeds RECOVERY_WINDOW.
    bool request(seq_t first, seq_t last);

    // Bulk variant: coalesces adjacent gaps before issuing requests.
    void request_many(const std::vector<gap_t>& gaps);

    void disconnect();

private:
    recovery_config cfg_;
    int  fd_ = -1;
    bool logged_in_ = false;

    void send_login_();
    void send_request_(seq_t first, std::uint16_t count);
};

} // namespace itchline
