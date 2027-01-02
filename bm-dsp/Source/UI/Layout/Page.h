#pragma once
#include "GroupPanel.h"

// ============================ Page ============================
class Page : public juce::Component
{
public:
    void setHeader (std::unique_ptr<juce::Component> c, int h)
    {
        header = std::move (c);
        headerHeight = h;
        addAndMakeVisible (*header);
    }

    GroupPanel& addGroup (const juce::String& title)
    {
        groups.push_back (std::make_unique<GroupPanel> (title));
        addAndMakeVisible (*groups.back());
        return *groups.back();
    }

    void setCabLayout (bool enabled)
    {
        cabLayout = enabled;
    }

    // Special four-strip layout, used only by POST FX.
    void setPostFxLayout (bool enabled)
    {
        postFxLayout = enabled;

        if (postFxLayout)
        {
            for (auto& group : groups)
                group->setHorizontalLayout (true);
        }

        resized();
    }

    void resized() override
    {
        if (cabLayout && header && groups.size() >= 2)
        {
            const int sideW = 235;
            const int gap = 12;
            const int h = getHeight();

            groups[0]->setBounds (0, 0, sideW, getHeight());
            groups[1]->setBounds (
                getWidth() - sideW, 0,
                sideW, getHeight()
            );

            const int centerX = sideW + gap;
            const int centerW = getWidth() - 2 * (sideW + gap);

            header->setBounds (centerX, 0, centerW, h);
            return;
        }

        int y = 0;

        if (header)
        {
            header->setBounds (0, 0, getWidth(), headerHeight);
            y = headerHeight + 8;
        }

        // POST FX: independent height for every strip.
        if (postFxLayout)
        {
            constexpr int stripGap = 8;

            const int count = (int) groups.size();

            if (count == 0)
                return;

            const int availableHeight =
                juce::jmax (1, getHeight() - stripGap * (count - 1));

            int fixedHeight = 0;
            int flexibleCount = 0;

            for (const auto& group : groups)
            {
                const int h = group->getPostFxHeight();

                if (h > 0)
                    fixedHeight += h;
                else
                    ++flexibleCount;
            }

            const int flexibleHeight = flexibleCount > 0
                ? juce::jmax (1, (availableHeight - fixedHeight) / flexibleCount)
                : 0;

            for (auto& group : groups)
            {
                group->setHorizontalLayout (true);

                const int h = group->getPostFxHeight() > 0
                    ? group->getPostFxHeight()
                    : flexibleHeight;

                group->setBounds (
                    0,
                    y,
                    getWidth(),
                    h
                );

                y += h + stripGap;
            }

            return;
        }

        // Original layout — unchanged for PRE FX, AMP and CAB.
        int x = 0;

        for (auto& group : groups)
        {
            const int groupWidth = group->getNaturalWidth();

            if (x > 0 && x + groupWidth > getWidth())
            {
                x = 0;
                y += GroupPanel::height + 10;
            }

            group->setBounds (
                x, y,
                groupWidth,
                GroupPanel::height
            );

            x += groupWidth + 10;
        }
    }

private:
    std::unique_ptr<juce::Component> header;
    int headerHeight = 0;

    bool cabLayout = false;
    bool postFxLayout = false;

    std::vector<std::unique_ptr<GroupPanel>> groups;
};