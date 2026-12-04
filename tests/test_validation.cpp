#include <gtest/gtest.h>

#include "app/validation.hpp"

TEST(TrimTest, RemovesSurroundingWhitespace) { EXPECT_EQ(app::trim("  hello \n"), "hello"); }

TEST(TrimTest, AllWhitespaceBecomesEmpty) { EXPECT_EQ(app::trim(" \t\r\n "), ""); }

TEST(TrimTest, KeepsInnerSpaces) { EXPECT_EQ(app::trim("  a b  "), "a b"); }

TEST(ValidateUserTest, AcceptsValidInput) {
    EXPECT_FALSE(app::validate_user({"bao", "bao@example.com"}).has_value());
}

TEST(ValidateUserTest, RejectsEmptyName) {
    const auto err = app::validate_user({"", "bao@example.com"});
    ASSERT_TRUE(err.has_value());
    EXPECT_NE(err->find("name"), std::string::npos);
}

TEST(ValidateUserTest, RejectsEmptyEmail) {
    const auto err = app::validate_user({"bao", ""});
    ASSERT_TRUE(err.has_value());
    EXPECT_NE(err->find("email"), std::string::npos);
}

TEST(ValidateUserTest, RejectsEmailWithoutAt) {
    EXPECT_TRUE(app::validate_user({"bao", "bao.example.com"}).has_value());
}

TEST(ValidateUserTest, RejectsEmailWithDoubleAt) {
    EXPECT_TRUE(app::validate_user({"bao", "a@@b.com"}).has_value());
}

TEST(ValidateUserTest, RejectsEmailWithoutDotInDomain) {
    EXPECT_TRUE(app::validate_user({"bao", "bao@example"}).has_value());
}

TEST(ValidateUserTest, RejectsTooLongName) {
    EXPECT_TRUE(app::validate_user({std::string(65, 'a'), "bao@example.com"}).has_value());
}