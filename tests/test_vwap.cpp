#include "itchline/vwap.hpp"

#include <gtest/gtest.h>

using namespace itchline;

TEST(Vwap, BasicAverage) {
    rolling_vwap v(1'000'000'000); // 1s window
    v.on_trade(100, 1000000, 10);
    v.on_trade(200, 2000000, 30);
    // (1000000*10 + 2000000*30) / 40 = 1750000
    EXPECT_EQ(v.value(), 1750000u);
}

TEST(Vwap, EvictsOld) {
    rolling_vwap v(100);
    v.on_trade(0,   1000000, 10);
    v.on_trade(500, 2000000, 10);
    EXPECT_EQ(v.value(), 2000000u);
}
