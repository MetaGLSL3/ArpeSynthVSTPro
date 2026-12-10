#pragma once

#include "Ui/Pages.h"
#include "Visual/GlCanvas.h"

namespace ASM
{
class ViewPage final : public Page
{
public:
    explicit ViewPage(Processor& owner);

    void paint(juce::Graphics& graphics) override;
    void refresh(const UiSnapshot& snapshot) override;

    GlCanvas canvas;
};
}
