#pragma once

#include "Plugin/BrowserModel.h"
#include "Plugin/Preview.h"
#include "Ui/Pages.h"

namespace ASM
{
class BrowserPage final : public Page
{
public:
    static constexpr int ratingWidth = 90;
    static constexpr int favoriteWidth = 34;

    BrowserPage(Processor& owner, BrowserModel& browser);

    void paint(juce::Graphics& graphics) override;
    void visibilityChanged() override;
    void update();
    void selectCurrent();

    std::function<void()> onPresetChange;
    std::function<void()> onSave;

    juce::ListBox categories;
    juce::ComboBox subcategory;
    juce::OwnedArray<juce::ToggleButton> tags;
    juce::TextEditor search;
    juce::ToggleButton favoritesOnly{"Favorites only"};
    juce::ComboBox minimumRating;
    juce::ListBox results;
    juce::ComboBox rating;
    juce::TextButton preview{"Preview"};
    juce::TextButton smartRandom{"Smart Random"};
    juce::TextButton save{"Save"};
    PreviewPlayer player;

private:
    class CategoryModel final : public juce::ListBoxModel
    {
    public:
        explicit CategoryModel(BrowserPage& owner) : page(owner) {}

        int getNumRows() override;
        void paintListBoxItem(int row, juce::Graphics& graphics, int width, int height, bool selected) override;
        void selectedRowsChanged(int lastRowSelected) override;
        juce::String getNameForRow(int row) override;

    private:
        BrowserPage& page;
    };

    class ResultModel final : public juce::ListBoxModel
    {
    public:
        explicit ResultModel(BrowserPage& owner) : page(owner) {}

        int getNumRows() override;
        void paintListBoxItem(int row, juce::Graphics& graphics, int width, int height, bool selected) override;
        void listBoxItemClicked(int row, const juce::MouseEvent& event) override;
        void selectedRowsChanged(int lastRowSelected) override;
        juce::String getNameForRow(int row) override;

    private:
        BrowserPage& page;
    };

    int positionAt(int row) const noexcept;
    void chooseCategory(int row);
    void chooseRow(int row);
    void toggleFavorite(int row);
    void applyFilter();
    void fillSubcategories();
    void showRating();

    BrowserModel& model;
    CategoryModel categoryModel{*this};
    ResultModel resultModel{*this};
    juce::Label count;
    bool updating = false;
};
}
