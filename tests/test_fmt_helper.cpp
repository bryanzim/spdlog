
#include "includes.h"

#include <cstddef>
#include <cstdint>

using spdlog::memory_buf_t;

void test_pad2(const int n, const char* const expected)
{
    memory_buf_t buf{};
    spdlog::details::fmt_helper::pad2(n, buf);

    REQUIRE(to_string_view(buf) == expected);
}

void test_pad3(const std::uint32_t n, const char* const expected)
{
    memory_buf_t buf{};
    spdlog::details::fmt_helper::pad3(n, buf);

    REQUIRE(to_string_view(buf) == expected);
}

void test_pad6(const std::size_t n, const char* const expected)
{
    memory_buf_t buf{};
    spdlog::details::fmt_helper::pad6(n, buf);

    REQUIRE(to_string_view(buf) == expected);
}

void test_pad9(const std::size_t n, const char* const expected)
{
    memory_buf_t buf{};
    spdlog::details::fmt_helper::pad9(n, buf);

    REQUIRE(to_string_view(buf) == expected);
}

TEST_CASE("pad2", "[fmt_helper]")
{
    test_pad2(0, "00");
    test_pad2(3, "03");
    test_pad2(10, "10");
    test_pad2(23, "23");
    test_pad2(99, "99");
    test_pad2(100, "100");
    test_pad2(123, "123");
    test_pad2(1234, "1234");
    test_pad2(-5, "-5");
}

TEST_CASE("pad3", "[fmt_helper]")
{
    test_pad3(0U, "000");
    test_pad3(3U, "003");
    test_pad3(10U, "010");
    test_pad3(23U, "023");
    test_pad3(99U, "099");
    test_pad3(100U, "100");
    test_pad3(123U, "123");
    test_pad3(999U, "999");
    test_pad3(1000U, "1000");
    test_pad3(1234U, "1234");
}

TEST_CASE("pad6", "[fmt_helper]")
{
    test_pad6(0U, "000000");
    test_pad6(3U, "000003");
    test_pad6(23U, "000023");
    test_pad6(123U, "000123");
    test_pad6(1234U, "001234");
    test_pad6(12345U, "012345");
    test_pad6(123456U, "123456");
}

TEST_CASE("pad9", "[fmt_helper]")
{
    test_pad9(0U, "000000000");
    test_pad9(3U, "000000003");
    test_pad9(23U, "000000023");
    test_pad9(123U, "000000123");
    test_pad9(1234U, "000001234");
    test_pad9(12345U, "000012345");
    test_pad9(123456U, "000123456");
    test_pad9(1234567U, "001234567");
    test_pad9(12345678U, "012345678");
    test_pad9(123456789U, "123456789");
    test_pad9(1234567891U, "1234567891");
}
