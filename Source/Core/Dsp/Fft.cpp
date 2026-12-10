#include "Core/Dsp/Fft.h"

#include "Core/Dsp/Math.h"

#include <utility>

namespace ASM
{
Fft::Fft(int size) : length(size), twiddles(static_cast<std::size_t>(size / 2))
{
    for (int index = 0; index < size / 2; ++index)
        twiddles[static_cast<std::size_t>(index)] = std::polar(1.0, -twoPi * index / size);
}

void Fft::forward(std::vector<std::complex<double>>& data) const noexcept
{
    transform(data);
}

void Fft::inverse(std::vector<std::complex<double>>& data) const noexcept
{
    for (auto& value : data)
        value = std::conj(value);

    transform(data);

    for (auto& value : data)
        value = std::conj(value) / static_cast<double>(length);
}

void Fft::transform(std::vector<std::complex<double>>& data) const noexcept
{
    const auto count = static_cast<std::size_t>(length);

    for (std::size_t index = 1, reversed = 0; index < count; ++index)
    {
        std::size_t bit = count >> 1;

        for (; (reversed & bit) != 0; bit >>= 1)
            reversed ^= bit;

        reversed ^= bit;

        if (index < reversed)
            std::swap(data[index], data[reversed]);
    }

    for (std::size_t span = 2; span <= count; span <<= 1)
    {
        const std::size_t half = span / 2;
        const std::size_t stride = count / span;

        for (std::size_t start = 0; start < count; start += span)
        {
            for (std::size_t offset = 0; offset < half; ++offset)
            {
                const auto even = data[start + offset];
                const auto odd = data[start + offset + half] * twiddles[offset * stride];
                data[start + offset] = even + odd;
                data[start + offset + half] = even - odd;
            }
        }
    }
}
}
