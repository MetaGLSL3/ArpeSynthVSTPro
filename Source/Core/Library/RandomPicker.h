#pragma once

#include "Core/Dsp/Random.h"

#include <algorithm>
#include <vector>

namespace ASM
{
class RandomPicker
{
public:
    static constexpr int memory = 20;

    explicit RandomPicker(std::uint64_t seed = 1) noexcept : random(seed) {}

    int pick(const std::vector<int>& candidates)
    {
        if (candidates.empty())
            return -1;

        std::vector<int> fresh;

        for (const int candidate : candidates)
            if (std::find(history.begin(), history.end(), candidate) == history.end())
                fresh.push_back(candidate);

        int choice = 0;

        if (!fresh.empty())
        {
            choice = fresh[static_cast<std::size_t>(random.next() % fresh.size())];
        }
        else
        {
            choice = *std::find_if(history.begin(), history.end(), [&candidates](int old)
            { return std::find(candidates.begin(), candidates.end(), old) != candidates.end(); });
        }

        history.erase(std::remove(history.begin(), history.end(), choice), history.end());
        history.push_back(choice);

        if (history.size() > memory)
            history.erase(history.begin());

        return choice;
    }

private:
    Random random;
    std::vector<int> history;
};
}
