#pragma once

#include <array>
#include <atomic>
#include <cstdint>

namespace ASM
{
template <typename Value>
class TripleBuffer
{
public:
    void write(const Value& value) noexcept
    {
        buffers[back] = value;
        back = middle.exchange(static_cast<std::uint8_t>(back | fresh), std::memory_order_acq_rel) & indexMask;
    }

    bool read(Value& destination) noexcept
    {
        if ((middle.load(std::memory_order_acquire) & fresh) == 0)
            return false;

        front = middle.exchange(front, std::memory_order_acq_rel) & indexMask;
        destination = buffers[front];
        return true;
    }

private:
    static constexpr std::uint8_t indexMask = 3;
    static constexpr std::uint8_t fresh = 4;

    std::array<Value, 3> buffers{};
    std::atomic<std::uint8_t> middle{1};
    std::uint8_t back = 0;
    std::uint8_t front = 2;
};
}
