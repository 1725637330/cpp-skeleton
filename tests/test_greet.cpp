#include <gtest/gtest.h>

#include "app/greet.hpp"

TEST(GreetTest, DefaultNameWhenEmpty) { EXPECT_EQ(app::greet(""), "Hello, world!"); }

TEST(GreetTest, UsesGivenName) { EXPECT_EQ(app::greet("baozai"), "Hello, baozai!"); }

TEST(SumTest, AddsPositive) { EXPECT_EQ(app::sum(1, 2), 3); }

TEST(SumTest, HandlesNegative) { EXPECT_EQ(app::sum(-5, 3), -2); }