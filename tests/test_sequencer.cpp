#include "itchline/sequencer.hpp"

#include <gtest/gtest.h>

using namespace itchline;

TEST(Sequencer, NoGapWhenContiguous) {
    sequencer s;
    EXPECT_TRUE(s.on_packet(1, 5).empty());
    EXPECT_TRUE(s.on_packet(6, 3).empty());
    EXPECT_EQ(s.expected(), 9u);
}

TEST(Sequencer, GapDetected) {
    sequencer s;
    s.on_packet(1, 3);
    auto gaps = s.on_packet(10, 2);
    ASSERT_EQ(gaps.size(), 1u);
    EXPECT_EQ(gaps[0].first, 4u);
    EXPECT_EQ(gaps[0].last,  9u);
}
