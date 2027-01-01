// Copyright(c) 2015-present, Gabi Melman & spdlog contributors.
// Distributed under the MIT License (http://opensource.org/licenses/MIT)

#pragma once

#include "spdlog/namespace.h"

#include <atomic>
#include <utility>

// null, no cost dummy "mutex" and dummy "atomic" log level
SPDLOG_NAMESPACE_BEGIN
namespace details
{
struct null_mutex
{
    constexpr void lock() const noexcept
    {
    }
    constexpr void unlock() const noexcept
    {
    }
};

template <typename T>
struct null_atomic
{
    T value{};

    explicit null_atomic() = default;

    explicit constexpr null_atomic(const T new_value)
        : value(new_value)
    {
    }

    [[nodiscard]] constexpr T load(const std::memory_order = std::memory_order_seq_cst) const noexcept
    {
        return value;
    }

    void store(const T new_value, const std::memory_order = std::memory_order_seq_cst) noexcept
    {
        value = new_value;
    }

    [[nodiscard]] T exchange(T new_value, const std::memory_order = std::memory_order_seq_cst) noexcept
    {
        std::swap(new_value, value);
        return new_value;  // return value before the call
    }
};

}  // namespace details
SPDLOG_NAMESPACE_END
