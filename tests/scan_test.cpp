#include <gtest/gtest.h>
#include <print>

#include "scan.hpp"

TEST(ScanTest, SimpleTest) {
    auto result = stdx::scan<std::string>("number", "{}");
    ASSERT_FALSE(result);
}

TEST(ScanBasic, UnsignedAndString) {
    auto res = stdx::scan<uint32_t, std::string>("Count: 12345, name: John", "Count: {%u}, name: {%s}");
    ASSERT_TRUE(res.has_value());
    auto tup = res.value().vals;
    EXPECT_EQ(std::get<0>(tup), static_cast<uint32_t>(12345));
    EXPECT_EQ(std::get<1>(tup), std::string("John"));
}

TEST(ScanBasic, CvQualifiedTypes) {
    auto res = stdx::scan<const int16_t, volatile double>("v -123 and 1.5", "v {%d} and {%f}");
    ASSERT_TRUE(res.has_value());
    auto tup = res.value().vals;
    EXPECT_EQ(std::get<0>(tup), static_cast<int16_t>(-123));
    EXPECT_DOUBLE_EQ(std::get<1>(tup), 1.5);
}

TEST(ScanErrors, MismatchCount) {
    auto res = stdx::scan<int32_t>("No placeholders here", "No placeholders here but types mismatch");
    EXPECT_FALSE(res.has_value());
}

TEST(ScanErrors, BadInt) {
    auto res = stdx::scan<int32_t>("value abc", "value {%d}");
    EXPECT_FALSE(res.has_value());
    EXPECT_TRUE(!res.error().message.empty());
}

TEST(ScanErrors, BadConvSpec) {
    auto res = stdx::scan<int32_t>("value 123", "value {%s}");
    EXPECT_FALSE(res.has_value());
    EXPECT_TRUE(!res.error().message.empty());
}

TEST(ScanStrings, EmptyToken) {
    auto res = stdx::scan<std::string>("a  b", "a {} b"); // token empty between two spaces
    EXPECT_FALSE(res.has_value());
    EXPECT_TRUE(!res.error().message.empty());
}

TEST(ScanFloat, FloatParsing) {
    auto res = stdx::scan<float>("x -2.5", "x {%f}");
    ASSERT_TRUE(res.has_value());
    auto tup = res.value().vals;
    EXPECT_EQ(std::get<0>(tup), static_cast<float>(-2.5f));
}

TEST(ScanUnsigned, UintParsing) {
    auto res = stdx::scan<uint8_t>("v 1000", "v {%u}");
    EXPECT_TRUE(res.has_value());
    auto tup = res.value().vals;
    EXPECT_EQ(std::get<0>(tup), static_cast<uint8_t>(1000));
}

TEST(ScanComplex, MixedTypes) {
    auto res = stdx::scan<int32_t, std::string, double>("Hello 7 name Alice val 0.125!", "Hello {%d} name {%s} val {%f}!");
    ASSERT_TRUE(res.has_value());
    auto tup = res.value().vals;
    EXPECT_EQ(std::get<0>(tup), 7);
    EXPECT_EQ(std::get<1>(tup), std::string("Alice"));
    EXPECT_DOUBLE_EQ(std::get<2>(tup), 0.125);
}

TEST(ScanNoPlaceholders, ExactMatch) {
    auto res = stdx::scan<>("Hello Jhon", "Hello {%s}");
    ASSERT_FALSE(res.has_value());
    EXPECT_FALSE(res.error().message.empty());
}
