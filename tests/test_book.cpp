#include "itchline/book.hpp"

#include <gtest/gtest.h>
#include <cstring>

using namespace itchline;

static symbol_t sym(const char* s) {
    symbol_t out{};
    std::memset(out.raw.data(), ' ', 8);
    std::memcpy(out.raw.data(), s, std::min<size_t>(8, std::strlen(s)));
    return out;
}

TEST(Book, AddCancelTopOfBook) {
    book b(sym("AAPL"));
    b.on_add({0, 1, side_t::buy,  100, sym("AAPL"), 1500000});
    b.on_add({0, 2, side_t::buy,   50, sym("AAPL"), 1499900});
    b.on_add({0, 3, side_t::sell, 200, sym("AAPL"), 1500100});

    auto top = b.bbo();
    ASSERT_TRUE(top.bid.has_value());
    ASSERT_TRUE(top.ask.has_value());
    EXPECT_EQ(top.bid->price, 1500000u);
    EXPECT_EQ(top.ask->price, 1500100u);
}

TEST(Book, DeleteRemovesLevel) {
    book b(sym("AAPL"));
    b.on_add({0, 1, side_t::buy, 100, sym("AAPL"), 1500000});
    b.on_delete({0, 1});
    EXPECT_FALSE(b.bbo().bid.has_value());
}
