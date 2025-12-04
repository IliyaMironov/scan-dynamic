#include <gtest/gtest.h>
#include <print>

#include "scan.hpp"

TEST(ScanTest, SimpleTest) {
    auto result = stdx::scan<std::string>("number", "{}");
    ASSERT_FALSE(result);
}

TEST(ScanBasic, UnsignedAndString) {
    auto res = stdx::scan<uint32_t, std::string>("Count: {%u}, name: {%s}", "Count: 12345, name: John");
    ASSERT_TRUE(res.has_value());
    auto tup = res.value().get();
    EXPECT_EQ(std::get<0>(tup), static_cast<uint32_t>(12345));
    EXPECT_EQ(std::get<1>(tup), std::string("John"));
}

TEST(ScanBasic, CvQualifiedTypes) {
    auto res = stdx::scan<const int16_t, volatile double>("v {%d} and {%f}", "v -123 and 1.5");
    ASSERT_TRUE(res.has_value());
    auto tup = res.value().get();
    EXPECT_EQ(std::get<0>(tup), static_cast<int16_t>(-123));
    EXPECT_DOUBLE_EQ(std::get<1>(tup), 1.5);
}

TEST(ScanErrors, MismatchCount) {
    auto res = stdx::scan<int32_t>("No placeholders here", "No placeholders here but types mismatch");
    EXPECT_FALSE(res.has_value());
}

TEST(ScanErrors, BadInt) {
    auto res = stdx::scan<int32_t>("value {%d}", "value abc");
    EXPECT_FALSE(res.has_value());
    EXPECT_FALSE(res.error().message.empty());
}

TEST(ScanErrors, stdx::BadConvSpec) {
    auto res = scan<int32_t>("value {%s}", "value 123");
    EXPECT_FALSE(res.has_value());
}

TEST(ScanStrings, EmptyToken) {
    auto res = stdx::scan<std::string>("a {} b", "a  b"); // token empty between two spaces
    EXPECT_OK_AND_GET(res, val);
    EXPECT_EQ(std::get<0>(val.get()), std::string(""));
}

TEST(ScanFloat, FloatParsing) {
    auto res = stdx::scan<float>("x {%f}", "x -2.5");
    ASSERT_TRUE(res.has_value());
    EXPECT_FLOAT_EQ(std::get<0>(res.value().get()), -2.5f);
}

TEST(ScanUnsigned, RangeError) {
    // too large for uint8_t
    auto res = stdx::scan<uint8_t>("v {%u}", "v 1000");
    EXPECT_FALSE(res.has_value());
}

TEST(ScanComplex, MixedTypes) {
    auto res = stdx::scan<int32_t, std::string, double>("Hello {} name {%s} val {%f}!", "Hello 7 name Alice val 0.125!");
    ASSERT_TRUE(res.has_value());
    auto t = res.value().get();
    EXPECT_EQ(std::get<0>(t), 7);
    EXPECT_EQ(std::get<1>(t), std::string("Alice"));
    EXPECT_DOUBLE_EQ(std::get<2>(t), 0.125);
}

TEST(ScanNoPlaceholders, ExactMatch) {
    auto res = stdx::scan<>("Hello", "Hello");
    ASSERT_TRUE(res.has_value());
}
