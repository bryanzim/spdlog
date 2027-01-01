// Copyright(c) 2015-present, Gabi Melman & spdlog contributors.
// Distributed under the MIT License (http://opensource.org/licenses/MIT)

#pragma once

#include "../common.h"

#include <chrono>
#include <cstdint>
#include <iterator>
#include <type_traits>

// Some fmt helpers to efficiently format and pad ints and strings
SPDLOG_NAMESPACE_BEGIN
namespace details
{
namespace fmt_helper
{

inline void append_string_view(const string_view_t view, memory_buf_t& dest)
{
    const auto* buf_ptr{ view.data() };
    dest.append(buf_ptr, buf_ptr + view.size());
}

template <typename T>
void append_int(const T n, memory_buf_t& dest)
{
    const fmt::format_int i{ n };
    dest.append(i.data(), i.data() + i.size());
}

template <typename T>
[[nodiscard]] constexpr unsigned int count_digits_fallback(T n)
{
    // taken from fmt: https://github.com/fmtlib/fmt/blob/8.0.1/include/fmt/format.h#L899-L912
    unsigned int count{ 1U };
    for (;;)
    {
        // Integer division is slow so do it for a group of four digits instead
        // of for every digit. The idea comes from the talk by Alexandrescu
        // "Three Optimization Tips for C++". See speed-test for a comparison.
        if (n < 10U)
        {
            return count;
        }
        if (n < 100U)
        {
            return count + 1U;
        }
        if (n < 1000U)
        {
            return count + 2U;
        }
        if (n < 10000U)
        {
            return count + 3U;
        }
        n /= 10000U;
        count += 4U;
    }
}

template <typename T>
[[nodiscard]] inline unsigned int count_digits(const T n)
{
    using count_type = std::conditional_t<(sizeof(T) > sizeof(std::uint32_t)), std::uint64_t, std::uint32_t>;

    return static_cast<unsigned int>(fmt::
// fmt 7.0.0 renamed the internal namespace to detail.
// See: https://github.com/fmtlib/fmt/issues/1538
#if FMT_VERSION < 70000
                                         internal
#else
                                         detail
#endif
                                     ::count_digits(static_cast<count_type>(n)));
}

inline void pad2(const int n, memory_buf_t& dest)
{
    if ((n >= 0) && (n < 100))  // 0-99
    {
        dest.push_back(static_cast<char>('0' + (n / 10)));
        dest.push_back(static_cast<char>('0' + (n % 10)));
    }
    else  // unlikely, but just in case, let fmt deal with it
    {
        fmt_lib::format_to(std::back_inserter(dest), SPDLOG_FMT_STRING("{:02}"), n);
    }
}

template <typename T>
inline void pad_uint(const T n, const unsigned int width, memory_buf_t& dest)
{
    static_assert(std::is_unsigned_v<T>, "pad_uint must get unsigned T");
    for (auto digits{ count_digits(n) }; digits < width; ++digits)
    {
        dest.push_back('0');
    }
    append_int(n, dest);
}

template <typename T>
void pad3(T n, memory_buf_t& dest)
{
    static_assert(std::is_unsigned_v<T>, "pad3 must get unsigned T");
    if (n < 1000U)
    {
        dest.push_back(static_cast<char>((n / 100) + '0'));
        n = n % 100;
        dest.push_back(static_cast<char>((n / 10) + '0'));
        dest.push_back(static_cast<char>((n % 10) + '0'));
    }
    else
    {
        append_int(n, dest);
    }
}

template <typename T>
void pad6(T n, memory_buf_t& dest)
{
    pad_uint(n, 6U, dest);
}

template <typename T>
void pad9(T n, memory_buf_t& dest)
{
    pad_uint(n, 9U, dest);
}

// return fraction of a second of the given time_point.
// e.g.
// fraction<std::milliseconds>(tp) -> will return the millis part of the second
template <typename ToDuration>
[[nodiscard]] ToDuration time_fraction(const log_clock::time_point tp)
{
    using std::chrono::duration_cast;
    using std::chrono::seconds;
    const auto duration{ tp.time_since_epoch() };
    const auto secs{ duration_cast<seconds>(duration) };
    return duration_cast<ToDuration>(duration) - duration_cast<ToDuration>(secs);
}

}  // namespace fmt_helper
}  // namespace details
SPDLOG_NAMESPACE_END
