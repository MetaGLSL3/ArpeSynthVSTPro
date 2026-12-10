#pragma once

#include <array>
#include <atomic>
#include <cstddef>

namespace ASM
{
template <typename Value, std::size_t capacity>
class SpscQueue
{
public:
    bool push(const Value& value) noexcept
    {
        const auto write = head.load(std::memory_order_relaxed);
        const auto next = (write + 1) % slots;

        if (next == tail.load(std::memory_order_acquire))
            return false;

        values[write] = value;
        head.store(next, std::memory_order_release);
        return true;
    }

    bool pop(Value& destination) noexcept
    {
        const auto read = tail.load(std::memory_order_relaxed);

        if (read == head.load(std::memory_order_acquire))
            return false;

        destination = values[read];
        tail.store((read + 1) % slots, std::memory_order_release);
        return true;
    }

private:
    static constexpr std::size_t slots = capacity + 1;

    std::array<Value, slots> values{};
    std::atomic<std::size_t> head{0};
    std::atomic<std::size_t> tail{0};
};
}
