#include "itchline/sequencer.hpp"

#include <algorithm>

namespace itchline {

std::vector<gap_t> sequencer::on_packet(seq_t first_seq, std::uint16_t count) {
    std::vector<gap_t> new_gaps;
    if (count == 0) return new_gaps;

    // Drop duplicates and pure out-of-order packets that fall entirely
    // before our current expected mark.
    const seq_t pkt_last = first_seq + count - 1;
    if (pkt_last < expected_) {
        return new_gaps;
    }

    if (first_seq > expected_) {
        // Forward jump: everything in [expected_, first_seq) is missing.
        new_gaps.push_back({expected_, first_seq - 1});
        open_gaps_.push_back(new_gaps.back());
    }

    // Advance the expected pointer past the new packet.
    expected_ = pkt_last + 1;
    return new_gaps;
}

void sequencer::mark_recovered(seq_t first, seq_t last) {
    // Remove any open gap fully contained in [first, last]. Partially
    // overlapping gaps are split.
    std::vector<gap_t> next;
    next.reserve(open_gaps_.size());
    for (const auto& g : open_gaps_) {
        if (g.last < first || g.first > last) {
            next.push_back(g);
            continue;
        }
        if (g.first < first) {
            next.push_back({g.first, first - 1});
        }
        if (g.last > last) {
            next.push_back({last + 1, g.last});
        }
    }
    open_gaps_.swap(next);
}

} // namespace itchline
