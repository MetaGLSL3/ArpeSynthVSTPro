#pragma once

#include "Core/Library/Preset.h"

#include <map>
#include <string>
#include <vector>

namespace ASM
{
inline constexpr int highestRating = 5;

struct Annotation
{
    bool favorite = false;
    int rating = 0;
};

using Annotations = std::map<std::string, Annotation>;

struct PresetFilter
{
    std::string category;
    std::string subcategory;
    std::vector<std::string> tags;
    std::string text;
    bool favoritesOnly = false;
    int minimumRating = 0;
};

std::string lowered(std::string_view text);

class PresetIndex
{
public:
    void clear() noexcept;
    int add(const PresetInfo& info);
    int find(std::string_view id) const;
    std::vector<int> query(const PresetFilter& filter, const Annotations& annotations) const;
    std::vector<std::string> subcategories(std::string_view category) const;

    int size() const noexcept { return static_cast<int>(entries.size()); }
    const PresetInfo& info(int index) const noexcept { return entries[static_cast<std::size_t>(index)].info; }

private:
    struct Entry
    {
        PresetInfo info;
        std::string searchText;
        std::vector<std::string> tags;
    };

    std::vector<Entry> entries;
    std::map<std::string, int, std::less<>> identifiers;
};
}
