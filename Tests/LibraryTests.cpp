#include "Core/Library/PresetIndex.h"
#include "Core/Library/RandomPicker.h"
#include "Plugin/PresetIo.h"
#include "Plugin/PresetLoader.h"
#include "Plugin/Processor.h"

#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <set>

namespace
{
juce::File temporaryRoot()
{
    return juce::File::getSpecialLocation(juce::File::tempDirectory)
        .getChildFile("asm-tests-" + juce::Uuid().toString());
}

juce::MemoryBlock compress(const juce::String& text)
{
    juce::MemoryBlock result;

    {
        juce::MemoryOutputStream stream(result, false);
        juce::GZIPCompressorOutputStream gzip(stream, 9, juce::GZIPCompressorOutputStream::windowBitsGZIP);
        gzip.write(text.toRawUTF8(), text.getNumBytesAsUTF8());
    }

    return result;
}

const juce::String sample =
    R"({"format":1,"id":"bass-acid-0001","name":"Corrosive Line","category":"Bass","subcategory":"Acid",)"
    R"("tags":["mono","resonant"],"params":{"flt1.cutoff":420.0,"flt1.reso":7.0,"nonsense":3,"arp.gate":"x"}})";
}

TEST_CASE("Presets ignore unknown values and clamp the rest", "[preset]")
{
    const auto preset = ASM::parsePresetText(sample);
    REQUIRE(preset.has_value());
    CHECK(preset->info.name == "Corrosive Line");
    CHECK(preset->info.tags.size() == 2);
    CHECK(preset->values.size() == 2);

    const auto patch = preset->toPatch();
    CHECK(patch.get(ASM::findParameter("flt1.cutoff")) == 420.0f);
    CHECK(patch.get(ASM::findParameter("flt1.reso")) == 1.0f);
    CHECK(patch.get(ASM::findParameter("arp.gate")) == 0.5f);

    const auto again = ASM::parsePresetText(ASM::writePreset(*preset));
    REQUIRE(again.has_value());
    CHECK(again->toPatch().values == patch.values);
    CHECK(ASM::differences(patch).size() == 2);

    CHECK_FALSE(ASM::parsePresetText("not json").has_value());
    CHECK_FALSE(ASM::parsePresetText(R"({"format":2,"id":"a","name":"b"})").has_value());
}

TEST_CASE("Factory bank and user presets load on first use only", "[preset]")
{
    const auto root = temporaryRoot();
    const auto bank = compress("[" + sample + "]");

    {
        ASM::PresetLoader loader(root, bank.getData(), bank.getSize());
        CHECK_FALSE(loader.isStarted());
        CHECK_FALSE(root.exists());
        REQUIRE(loader.waitUntilReady(10000));
        CHECK(loader.index().size() == 1);
        CHECK(loader.preset(0).info.factory);
        CHECK_FALSE(root.exists());

        auto user = *ASM::parsePresetText(sample);
        user.info.id = "user-1";
        user.info.name = "My Line";
        CHECK(loader.save(user) == 1);
        CHECK(loader.user().setAnnotation("user-1", {true, 4}));
    }

    {
        ASM::PresetLoader loader(root, bank.getData(), bank.getSize());
        REQUIRE(loader.waitUntilReady(10000));
        CHECK(loader.index().size() == 2);
        ASM::PresetFilter favorites;
        favorites.favoritesOnly = true;
        favorites.minimumRating = 4;
        const auto found = loader.index().query(favorites, loader.user().annotations());
        REQUIRE(found.size() == 1);
        CHECK(loader.preset(found.front()).info.name == "My Line");
    }

    root.deleteRecursively();
}

TEST_CASE("A corrupt annotation file is set aside", "[preset]")
{
    const auto root = temporaryRoot();
    ASM::UserLibrary library(root);
    root.createDirectory();
    library.annotationFile().replaceWithText("{ broken");
    library.loadAnnotations();

    CHECK(library.annotations().empty());
    CHECK(root.getChildFile("library.json.corrupt").existsAsFile());
    CHECK(library.annotationFile().existsAsFile());
    root.deleteRecursively();
}

TEST_CASE("Search and filters are fast on five thousand presets", "[preset]")
{
    ASM::PresetIndex index;

    for (int position = 0; position < 5000; ++position)
    {
        ASM::PresetInfo info;
        info.id = "id-" + std::to_string(position);
        info.name = (position % 2 == 0 ? "Warm Glass " : "Dark Metal ") + std::to_string(position);
        info.category = std::string(ASM::presetCategories[static_cast<std::size_t>(position % 9)]);
        info.subcategory = position % 3 == 0 ? "Sub" : "Wide";
        info.tags = {position % 5 == 0 ? "Mono" : "Poly"};
        index.add(info);
    }

    ASM::PresetFilter filter;
    filter.text = "WARM mono";
    filter.category = "Bass";
    ASM::Annotations annotations{{"id-0", {true, 5}}};

    const auto start = std::chrono::steady_clock::now();
    const auto found = index.query(filter, annotations);
    filter = {};
    filter.favoritesOnly = true;
    const auto favorites = index.query(filter, annotations);
    const auto elapsed = std::chrono::steady_clock::now() - start;

    CHECK(found.size() == 56);
    CHECK(favorites.size() == 1);
    CHECK(index.find("id-4321") == 4321);
    CHECK(index.subcategories("Bass").size() == 1);

#if defined(NDEBUG)
    CHECK(elapsed < std::chrono::milliseconds(10));
#else
    CHECK(elapsed < std::chrono::milliseconds(500));
#endif
}

TEST_CASE("Random picker does not repeat the last twenty choices", "[preset]")
{
    ASM::RandomPicker picker(3);
    std::vector<int> candidates;

    for (int value = 0; value < 30; ++value)
        candidates.push_back(value);

    std::vector<int> history;

    for (int turn = 0; turn < 500; ++turn)
    {
        const int choice = picker.pick(candidates);
        const auto recent = history.size() > 20 ? history.end() - 20 : history.begin();
        CHECK(std::find(recent, history.end(), choice) == history.end());
        history.push_back(choice);
    }

    ASM::RandomPicker small(4);
    CHECK(small.pick({}) == -1);
    const int first = small.pick({7, 8});
    CHECK(small.pick({7, 8}) != first);
    CHECK(small.pick({7, 8}) == first);
}
