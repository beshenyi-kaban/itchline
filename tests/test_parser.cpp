#include "itchline/parser.hpp"

#include <gtest/gtest.h>
#include <cstring>

using namespace itchline;

TEST(Parser, AddOrderRoundTrip) {
    std::uint8_t buf[36] = {};
    buf[0]  = 'A';
    // stock locate / tracking number left zero
    // timestamp = 0x000000ABCDEF (48-bit)
    buf[5]  = 0x00; buf[6] = 0x00; buf[7] = 0xAB;
    buf[8]  = 0xCD; buf[9] = 0xEF; buf[10] = 0x12;
    // order_ref = 0x0102030405060708
    for (int i = 0; i < 8; ++i) buf[11 + i] = static_cast<std::uint8_t>(i + 1);
    buf[19] = 'B';
    // shares = 100
    buf[20] = 0; buf[21] = 0; buf[22] = 0; buf[23] = 100;
    std::memcpy(buf + 24, "AAPL    ", 8);
    // price = 1500000 (==> $150.0000)
    buf[32] = 0x00; buf[33] = 0x16; buf[34] = 0xE3; buf[35] = 0x60;

    auto r = decode_message(buf, sizeof(buf));
    ASSERT_TRUE(std::holds_alternative<std::optional<any_msg>>(r));
    auto& opt = std::get<std::optional<any_msg>>(r);
    ASSERT_TRUE(opt.has_value());
    auto& add = std::get<add_order_msg>(*opt);
    EXPECT_EQ(add.shares, 100u);
    EXPECT_EQ(add.side, side_t::buy);
    EXPECT_EQ(symbol_to_string(add.symbol), "AAPL");
    EXPECT_EQ(add.price, 1500000u);
}

TEST(Parser, TruncatedReturnsError) {
    std::uint8_t buf[10] = {'A'};
    auto r = decode_message(buf, sizeof(buf));
    EXPECT_TRUE(std::holds_alternative<parse_error>(r));
}
