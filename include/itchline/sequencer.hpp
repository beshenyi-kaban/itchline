// itchline/sequencer.hpp -- Gap-detecting MoldUDP64-style sequencer.
//
// Each multicast UDP datagram carries a 64-bit starting sequence number
// and a count of messages it contains. The sequencer tracks the next
// expected sequence number and flags gaps (lost packets) so the recovery
// client can request retransmission.
#pragma once

#include "types.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace itchline {

struct gap_t {
    seq_t first;   // first missing sequence number (inclusive)
    seq_t last;    // last  missing sequence number (inclusive)
};

class sequencer {
public:
    sequencer() = default;

    // Returns the list of gaps (possibly empty) introduced by receiving
    // a packet starting at `first_seq` and containing `count` messages.
    // Out-of-order packets (first_seq < expected) are silently ignored.
    std::vector<gap_t> on_packet(seq_t first_seq, std::uint16_t count);

    seq_t expected() const noexcept { return expected_; }

    // Mark a previously-missing range as recovered. Should be called by
    // the recovery client once a retransmission has been delivered to
    // the consumer.
    void mark_recovered(seq_t first, seq_t last);

private:
    seq_t expected_ = 1;     // ITCH sequence numbers are 1-based
    std::vector<gap_t> open_gaps_;
};

} // namespace itchline
