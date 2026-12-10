#include "Ui/BrowserPage.h"

namespace ASM
{
namespace
{
constexpr int categoryWidth = 200;
constexpr int filterWidth = 260;
constexpr int resultLeft = categoryWidth + filterWidth;
constexpr int resultWidth = pageWidth - resultLeft;
constexpr int margin = 12;
constexpr int top = 30;
constexpr int categoryHeight = 40;
constexpr int resultHeight = 26;
constexpr int tagWidth = 112;
constexpr int tagStep = 32;
constexpr int buttonWidth = 150;
constexpr int footer = pageHeight - margin - rowHeight;
constexpr float listFont = 15.0f;
const juce::String allCategories{"All"};
const juce::String allSubcategories{"All subcategories"};
const std::array<const char*, 12> tagNames{"mono",      "poly",   "dark",       "bright", "wide",  "distorted",
                                           "unison",    "moving", "percussive", "echo",   "space", "arp"};

juce::String view(std::string_view text)
{
    return juce::String::fromUTF8(text.data(), static_cast<int>(text.size()));
}

void paintRow(juce::Graphics& graphics, bool selected)
{
    if (selected)
        graphics.fillAll(Palette::amber);

    graphics.setColour(selected ? Palette::ink : Palette::steelLight);
    graphics.setFont(juce::FontOptions(listFont));
}

void describe(juce::Component& component, const juce::String& text)
{
    component.setTitle(text);

    if (auto* tooltip = dynamic_cast<juce::SettableTooltipClient*>(&component))
        tooltip->setTooltip(text);

    component.setWantsKeyboardFocus(true);
}
}

int BrowserPage::CategoryModel::getNumRows()
{
    return categoryCount + 1;
}

juce::String BrowserPage::CategoryModel::getNameForRow(int row)
{
    if (row < 0 || row >= getNumRows())
        return {};

    return row == 0 ? allCategories : view(presetCategories[static_cast<std::size_t>(row - 1)]);
}

void BrowserPage::CategoryModel::paintListBoxItem(int row, juce::Graphics& graphics, int width, int height,
                                                  bool selected)
{
    if (row < 0 || row >= getNumRows())
        return;

    paintRow(graphics, selected);

    if (!selected && row > 0)
    {
        graphics.setColour(Palette::series[static_cast<std::size_t>(row - 1) % Palette::series.size()]);
        graphics.fillRect(0, 4, 5, height - 8);
        graphics.setColour(Palette::steelLight);
    }

    graphics.drawText(getNameForRow(row), margin, 0, width - margin, height, juce::Justification::centredLeft);
}

void BrowserPage::CategoryModel::selectedRowsChanged(int lastRowSelected)
{
    page.chooseCategory(lastRowSelected);
}

int BrowserPage::ResultModel::getNumRows()
{
    return static_cast<int>(page.model.results().size());
}

juce::String BrowserPage::ResultModel::getNameForRow(int row)
{
    const int position = page.positionAt(row);
    return position < 0 ? juce::String() : view(page.model.preset(position).info.name);
}

void BrowserPage::ResultModel::paintListBoxItem(int row, juce::Graphics& graphics, int width, int height,
                                                bool selected)
{
    const int position = page.positionAt(row);

    if (position < 0)
        return;

    const auto& info = page.model.preset(position).info;
    const auto annotation = page.model.annotation(position);
    paintRow(graphics, selected);

    const auto star = juce::String::charToString(annotation.favorite ? 0x2605 : 0x2606);
    graphics.drawText(star, 0, 0, favoriteWidth, height, juce::Justification::centred);
    graphics.drawText(view(info.name), favoriteWidth, 0, width / 2 - favoriteWidth, height,
                      juce::Justification::centredLeft);
    graphics.drawText(view(info.category) + "  /  " + view(info.subcategory), width / 2, 0,
                      width / 2 - ratingWidth, height, juce::Justification::centredLeft);

    juce::String stars;

    for (int index = 0; index < annotation.rating; ++index)
        stars += juce::String::charToString(0x2605);

    graphics.drawText(stars, width - ratingWidth, 0, ratingWidth - 4, height, juce::Justification::centredRight);
}

void BrowserPage::ResultModel::listBoxItemClicked(int row, const juce::MouseEvent& event)
{
    if (event.x < favoriteWidth)
        page.toggleFavorite(row);
}

void BrowserPage::ResultModel::selectedRowsChanged(int lastRowSelected)
{
    page.chooseRow(lastRowSelected);
}

BrowserPage::BrowserPage(Processor& owner, BrowserModel& browser) : Page(owner), player(owner), model(browser)
{
    categories.setModel(&categoryModel);
    categories.setRowHeight(categoryHeight);
    results.setModel(&resultModel);
    results.setRowHeight(resultHeight);
    describe(categories, "Categories");
    describe(results, "Presets");
    describe(subcategory, "Subcategory");
    describe(search, "Search by name or tag");
    describe(favoritesOnly, "Favorites only");
    describe(minimumRating, "Minimum rating");
    describe(rating, "Rating of the selected preset");
    describe(preview, "Preview the selected preset");
    describe(smartRandom, "Random preset inside the current filter");
    describe(save, "Save preset");
    search.setTextToShowWhenEmpty("Search", Palette::steelMid);

    for (int value = 0; value <= highestRating; ++value)
    {
        minimumRating.addItem(value == 0 ? juce::String("Any rating") : juce::String(value) + " stars or more",
                              value + 1);
        rating.addItem(value == 0 ? juce::String("No rating") : juce::String(value) + " stars", value + 1);
    }

    minimumRating.setSelectedId(1, juce::dontSendNotification);

    subcategory.setBounds(categoryWidth + margin, top + 34, filterWidth - 2 * margin, rowHeight);
    search.setBounds(categoryWidth + margin, top, filterWidth - 2 * margin, rowHeight);
    favoritesOnly.setBounds(categoryWidth + margin, top + 68, filterWidth - 2 * margin, rowHeight);
    minimumRating.setBounds(categoryWidth + margin, top + 102, filterWidth - 2 * margin, rowHeight);

    int index = 0;

    for (const auto* name : tagNames)
    {
        auto* button = tags.add(new juce::ToggleButton(name));
        describe(*button, "Filter by tag " + juce::String(name));
        button->setBounds(categoryWidth + margin + (index % 2) * (tagWidth + margin), top + 150 + (index / 2) * tagStep,
                          tagWidth, rowHeight);
        button->onClick = [this] { applyFilter(); };
        addAndMakeVisible(button);
        ++index;
    }

    categories.setBounds(margin / 2, top, categoryWidth - margin, pageHeight - top - margin / 2);
    results.setBounds(resultLeft + margin, top, resultWidth - 2 * margin, footer - top - margin);
    rating.setBounds(resultLeft + margin, footer, buttonWidth, rowHeight);
    preview.setBounds(resultLeft + margin + buttonWidth + margin, footer, buttonWidth, rowHeight);
    smartRandom.setBounds(resultLeft + margin + 2 * (buttonWidth + margin), footer, buttonWidth, rowHeight);
    save.setBounds(resultLeft + margin + 3 * (buttonWidth + margin), footer, buttonWidth, rowHeight);
    count.setBounds(pageWidth - margin - buttonWidth, footer, buttonWidth, rowHeight);
    count.setJustificationType(juce::Justification::centredRight);

    for (juce::Component* child : std::initializer_list<juce::Component*>{
             &categories, &subcategory, &search, &favoritesOnly, &minimumRating, &results, &rating, &preview,
             &smartRandom, &save, &count})
        addAndMakeVisible(child);

    categories.selectRow(0);
    search.onTextChange = [this] { applyFilter(); };
    subcategory.onChange = [this] { applyFilter(); };
    favoritesOnly.onClick = [this] { applyFilter(); };
    minimumRating.onChange = [this] { applyFilter(); };
    save.onClick = [this] { juce::NullCheckedInvocation::invoke(onSave); };

    smartRandom.onClick = [this]
    {
        if (!model.random())
            return;

        selectCurrent();
        juce::NullCheckedInvocation::invoke(onPresetChange);
    };

    preview.onClick = [this]
    {
        const int position = positionAt(results.getSelectedRow());

        if (position >= 0)
            player.play(model.preset(position).info.category, model.preset(position).info.subcategory);
    };

    rating.onChange = [this]
    {
        const int position = positionAt(results.getSelectedRow());

        if (position >= 0)
            model.setRating(position, rating.getSelectedId() - 1);

        results.repaint();
    };

    fillSubcategories();
}

int BrowserPage::positionAt(int row) const noexcept
{
    const auto& matches = model.results();
    return row >= 0 && row < static_cast<int>(matches.size()) ? matches[static_cast<std::size_t>(row)] : -1;
}

void BrowserPage::fillSubcategories()
{
    subcategory.clear(juce::dontSendNotification);
    subcategory.addItem(allSubcategories, 1);
    int item = 2;

    for (const auto& entry : model.subcategories(juce::String(model.filter.category)))
        subcategory.addItem(view(entry), item++);

    subcategory.setSelectedId(1, juce::dontSendNotification);
}

void BrowserPage::chooseCategory(int row)
{
    model.filter.category =
        row <= 0 ? std::string() : std::string(presetCategories[static_cast<std::size_t>(row - 1)]);
    fillSubcategories();
    applyFilter();
}

void BrowserPage::applyFilter()
{
    model.filter.subcategory =
        subcategory.getSelectedId() > 1 ? subcategory.getText().toStdString() : std::string();
    model.filter.text = search.getText().toStdString();
    model.filter.favoritesOnly = favoritesOnly.getToggleState();
    model.filter.minimumRating = minimumRating.getSelectedId() - 1;
    model.filter.tags.clear();

    for (const auto* button : tags)
        if (button->getToggleState())
            model.filter.tags.push_back(button->getButtonText().toStdString());

    model.refresh();
    update();
}

void BrowserPage::update()
{
    results.updateContent();
    selectCurrent();
    results.repaint();
    count.setText(model.isReady() ? juce::String(model.results().size()) + " presets" : juce::String("Loading..."),
                  juce::dontSendNotification);
}

void BrowserPage::selectCurrent()
{
    const juce::ScopedValueSetter<bool> guard(updating, true);
    const int current = model.current();
    const auto& matches = model.results();
    const auto found = std::find(matches.begin(), matches.end(), current);

    if (found == matches.end())
        results.deselectAllRows();
    else
        results.selectRow(static_cast<int>(found - matches.begin()));

    showRating();
}

void BrowserPage::showRating()
{
    const int position = positionAt(results.getSelectedRow());
    rating.setSelectedId(model.annotation(position).rating + 1, juce::dontSendNotification);
    rating.setEnabled(position >= 0);
    preview.setEnabled(position >= 0);
}

void BrowserPage::chooseRow(int row)
{
    if (updating)
        return;

    const int position = positionAt(row);

    if (position >= 0 && model.load(position))
        juce::NullCheckedInvocation::invoke(onPresetChange);

    showRating();
}

void BrowserPage::toggleFavorite(int row)
{
    const int position = positionAt(row);

    if (position < 0)
        return;

    model.setFavorite(position, !model.annotation(position).favorite);

    if (model.filter.favoritesOnly)
        applyFilter();

    results.repaint();
    juce::NullCheckedInvocation::invoke(onPresetChange);
}

void BrowserPage::visibilityChanged()
{
    if (isVisible())
        applyFilter();
    else
        player.stop();
}

void BrowserPage::paint(juce::Graphics& graphics)
{
    drawPanel(graphics, {0, 0, categoryWidth, pageHeight}, "Categories");
    drawPanel(graphics, {categoryWidth, 0, filterWidth, pageHeight}, "Filters");
    drawPanel(graphics, {resultLeft, 0, resultWidth, pageHeight}, "Presets");
}
}
