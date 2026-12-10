#include "BinaryData.h"
#include "Core/Library/ParameterTable.h"
#include "EngineSupport.h"
#include "Plugin/PresetIo.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <atomic>
#include <map>
#include <set>
#include <thread>
#include <vector>

namespace
{
constexpr int bankSize = 5000;
constexpr int smallestSubcategory = 40;
constexpr int largestBankBytes = 3 * 1024 * 1024;
constexpr int soundBlock = 512;
constexpr int soundBlocks = 600;
constexpr float audible = 1.0e-3f;

juce::var rawBank()
{
    juce::MemoryInputStream compressed(ASMAssets::factory_bank_json_gz,
                                       static_cast<std::size_t>(ASMAssets::factory_bank_json_gzSize), false);
    juce::GZIPDecompressorInputStream decompressed(&compressed, false,
                                                   juce::GZIPDecompressorInputStream::gzipFormat);
    return juce::JSON::parse(decompressed.readEntireStreamAsString());
}

std::vector<ASM::Preset> factoryPresets()
{
    return ASM::readFactoryBank(ASMAssets::factory_bank_json_gz,
                                static_cast<std::size_t>(ASMAssets::factory_bank_json_gzSize));
}

int testNote(const std::string& category)
{
    if (category == "Bass" || category == "Drum")
        return 36;

    return 48;
}

bool makesSound(const ASM::Preset& preset)
{
    auto engine = std::make_unique<ASM::Engine>();
    engine->prepare(48000.0);
    engine->setPatch(preset.toPatch());
    std::vector<float> left(soundBlock);
    std::vector<float> right(soundBlock);
    const ASM::Event start{0, ASM::EventType::noteOn, testNote(preset.info.category), 0.8f};
    const ASM::Transport transport;

    for (int block = 0; block < soundBlocks; ++block)
    {
        engine->process(left.data(), right.data(), soundBlock, &start, block == 0 ? 1 : 0, transport);

        for (int index = 0; index < soundBlock; ++index)
            if (std::abs(left[static_cast<std::size_t>(index)]) > audible
                || std::abs(right[static_cast<std::size_t>(index)]) > audible)
                return true;
    }

    return false;
}
}

TEST_CASE("Factory bank has the planned size, quotas and unique entries", "[bank]")
{
    const auto presets = factoryPresets();
    REQUIRE(presets.size() == bankSize);
    CHECK(ASMAssets::factory_bank_json_gzSize < largestBankBytes);

    const std::map<std::string, int> quotas{{"Bass", 900}, {"Lead", 750}, {"Pad", 700},  {"Pluck", 550},
                                            {"Keys", 500}, {"Arp", 600},  {"FX", 350},   {"Atmosphere", 350},
                                            {"Drum", 300}};
    std::map<std::string, int> categories;
    std::map<std::string, int> subcategories;
    std::set<std::string> identifiers;
    std::set<std::string> names;
    std::set<std::vector<std::pair<int, float>>> parameterSets;

    for (const auto& preset : presets)
    {
        ++categories[preset.info.category];
        ++subcategories[preset.info.category + "/" + preset.info.subcategory];
        identifiers.insert(preset.info.id);
        names.insert(preset.info.name);

        std::vector<std::pair<int, float>> values;

        for (const auto& entry : preset.values)
            if (entry.index != ASM::Index::master + ASM::Field::masterVolume)
                values.emplace_back(entry.index, entry.value);

        std::sort(values.begin(), values.end());
        parameterSets.insert(std::move(values));
    }

    CHECK(categories == quotas);
    CHECK(identifiers.size() == bankSize);
    CHECK(names.size() == bankSize);
    CHECK(parameterSets.size() == bankSize);

    for (const auto& [name, count] : subcategories)
    {
        INFO(name);
        CHECK(count >= smallestSubcategory);
    }
}

TEST_CASE("Every factory parameter is known and in range", "[bank]")
{
    const auto bank = rawBank();
    const auto* entries = bank.getArray();
    REQUIRE(entries != nullptr);
    int invalid = 0;

    for (const auto& entry : *entries)
    {
        const auto parameters = entry.getProperty("params", {});
        const auto* object = parameters.getDynamicObject();
        REQUIRE(object != nullptr);

        for (const auto& property : object->getProperties())
        {
            const int index = ASM::findParameter(property.name.toString().toStdString());
            const auto value = static_cast<float>(static_cast<double>(property.value));

            if (index < 0
                || ASM::constrainValue(ASM::parameterTable()[static_cast<std::size_t>(index)], value) != value)
                ++invalid;
        }
    }

    CHECK(invalid == 0);
}

TEST_CASE("Every factory preset produces sound", "[bank][soak]")
{
    const auto presets = factoryPresets();
    std::vector<char> sounding(presets.size(), 0);
    std::atomic<std::size_t> next{0};
    std::vector<std::thread> workers;

    for (unsigned int worker = 0; worker < std::max(1u, std::thread::hardware_concurrency()); ++worker)
        workers.emplace_back([&presets, &sounding, &next]
        {
            for (auto index = next++; index < presets.size(); index = next++)
                sounding[index] = makesSound(presets[index]) ? 1 : 0;
        });

    for (auto& worker : workers)
        worker.join();

    std::string silent;

    for (std::size_t index = 0; index < presets.size(); ++index)
        if (sounding[index] == 0)
            silent += presets[index].info.id + " ";

    INFO(silent);
    CHECK(silent.empty());
}
