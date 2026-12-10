#pragma once

#include <complex>
#include <vector>

namespace ASM
{
class Fft
{
public:
    explicit Fft(int size);

    int size() const noexcept { return length; }
    void forward(std::vector<std::complex<double>>& data) const noexcept;
    void inverse(std::vector<std::complex<double>>& data) const noexcept;

private:
    void transform(std::vector<std::complex<double>>& data) const noexcept;

    int length;
    std::vector<std::complex<double>> twiddles;
};
}
