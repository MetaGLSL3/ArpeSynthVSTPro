#include "Core/Library/PresetIndex.h"

#include <algorithm>

namespace ASM
{
namespace
{
std::vector<std::string> words(const std::string& text)
{
    std::vector<std::string> result;
    std::size_t start = text.find_first_not_of(' ');

    while (start != std::string::npos)
    {
        const std::size_t end = text.find(' ', start);
        result.push_back(text.substr(start, end - start));
        start = text.find_first_not_of(' ', end);
    }

    return result;
}
}

std::string lowered(std::string_view text)
{
    std::string result(text);

    for (char& character : result)
        if (character >= 'A' && character <= 'Z')
            character = static_cast<char>(character - 'A' + 'a');

    return result;
}

void PresetIndex::clear() noexcept
{
    entries.clear();
    identifiers.clear();
}

int PresetIndex::add(const PresetInfo& info)
{
    Entry entry{info, lowered(info.name), {}};

    for (const auto& tag : info.tags)
    {
        entry.tags.push_back(lowered(tag));
        entry.searchText += ' ';
        entry.searchText += entry.tags.back();
    }

    if (const auto found = identifiers.find(info.id); found != identifiers.end())
    {
        entries[static_cast<std::size_t>(found->second)] = std::move(entry);
        return found->second;
    }

    const int index = size();
    identifiers.emplace(info.id, index);
    entries.push_back(std::move(entry));
    return index;
}

int PresetIndex::find(std::string_view id) const
{
    const auto found = identifiers.find(id);
    return found == identifiers.end() ? -1 : found->second;
}

std::vector<int> PresetIndex::query(const PresetFilter& filter, const Annotations& annotations) const
{
    const auto searched = words(lowered(filter.text));
    std::vector<std::string> required;

    for (const auto& tag : filter.tags)
        required.push_back(lowered(tag));

    const bool annotated = filter.favoritesOnly || filter.minimumRating > 0;
    std::vector<int> result;
    result.reserve(entries.size());

    for (int index = 0; index < size(); ++index)
    {
        const Entry& entry = entries[static_cast<std::size_t>(index)];

        if (!filter.category.empty() && entry.info.category != filter.category)
            continue;

        if (!filter.subcategory.empty() && entry.info.subcategory != filter.subcategory)
            continue;

        const bool tagged = std::all_of(required.begin(), required.end(), [&entry](const std::string& tag)
        { return std::find(entry.tags.begin(), entry.tags.end(), tag) != entry.tags.end(); });

        const bool named = std::all_of(searched.begin(), searched.end(), [&entry](const std::string& word)
        { return entry.searchText.find(word) != std::string::npos; });

        if (!tagged || !named)
            continue;

        if (annotated)
        {
            const auto found = annotations.find(entry.info.id);
            const Annotation annotation = found == annotations.end() ? Annotation{} : found->second;

            if ((filter.favoritesOnly && !annotation.favorite) || annotation.rating < filter.minimumRating)
                continue;
        }

        result.push_back(index);
    }

    return result;
}

std::vector<std::string> PresetIndex::subcategories(std::string_view category) const
{
    std::vector<std::string> result;

    for (const auto& entry : entries)
        if (entry.info.category == category
            && std::find(result.begin(), result.end(), entry.info.subcategory) == result.end())
            result.push_back(entry.info.subcategory);

    return result;
}
}
