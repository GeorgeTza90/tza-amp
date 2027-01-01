#pragma once
#include "UiCommon.h"
#include "Controls.h"

// ============================ Group panel / Page ============================
class GroupPanel : public juce::Component
{
public:
    static constexpr int height = 168;

    explicit GroupPanel (const juce::String& t) : title (t) {}

    void addKnob (APVTS& a, const char* id, const char* name, int w = 94,
                    juce::Colour valueColour = juce::Colours::white,
                    juce::Colour titleColour = juce::Colour (0xffc4c4cc))
    {
        add (std::make_unique<Knob> (
            a, id, name, nullptr, valueColour, titleColour), w);
    }

    void addToggle (APVTS& a, const char* id, const char* name, int w = 94,
                    juce::Colour textColour = juce::Colours::white,
                    bool showLed = false)
    {
        add (std::make_unique<ToggleCtl> (a, id, name, textColour, showLed), w);
    }

    void addChoice (APVTS& a, const char* id, const char* name,
                    juce::Colour textColour = juce::Colours::white,
                    int w = 116)
    {
        add (std::make_unique<ChoiceCtl> (a, id, name, textColour), w);
    }

    void add (std::unique_ptr<juce::Component> c, int w)
    {
        addAndMakeVisible (*c);
        items.push_back ({ c.get(), w });
        owned.push_back (std::move (c));
        width += w + 6;
    }

    int getNaturalWidth() const
    {
        return width + 6;
    }

    // Enables horizontal control layout for POST FX strips.
    void setHorizontalLayout (bool enabled)
    {
        horizontalLayout = enabled;
        resized();
    }

    // Independent height for each POST FX strip.
    void setPostFxHeight (int h)
    {
        postFxHeight = juce::jmax (0, h);
    }

    int getPostFxHeight() const
    {
        return postFxHeight;
    }

    void setPostFxOnOffOffsetY (int offset)
    {
        postFxOnOffOffsetY = offset;
    }

    void setPostFxSwitchOffsetY (int offset)
    {
        postFxSwitchOffsetY = offset;
    }

    // Μετατόπιση όλων των στοιχείων της λωρίδας (αρνητικό = αριστερά)
    void setPostFxOffsetX (int offset)
    {
        postFxOffsetX = offset;
    }

    // Each POST FX strip has its own independent background image slot.
    void setBackgroundImage (const juce::Image& image)
    {
        backgroundImage = image;
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        // Draw the strip background image, if one has been assigned.
        if (backgroundImage.isValid())
        {
            g.drawImage (backgroundImage,
                         getLocalBounds().toFloat(),
                         juce::RectanglePlacement::stretchToFit);
        }

        // Transparent background when no image is assigned.

        // g.setColour (Ui::accent.withAlpha (0.75f));
        // g.drawRoundedRectangle (
        //     getLocalBounds().toFloat().reduced (1.0f),
        //     8.0f,
        //     1.5f
        // );

        g.setColour (Ui::accent);
        g.setFont (Ui::font (12.0f, true));
        // g.drawText (
        //     title,
        //     14, 7,
        //     getWidth() - 20, 18,
        //     juce::Justification::centredLeft
        // );
    }

    void resized() override
    {
        const int top = 30;
        const int bottom = 8;
        const int availableHeight = juce::jmax (1, getHeight() - top - bottom);

        if (horizontalLayout)
        {
            if (items.empty())
                return;

            const int left = 12;
            const int right = 12;
            const int availableWidth = juce::jmax (1, getWidth() - left - right);

            int totalWidth = 0;
            for (const auto& item : items)
                totalWidth += item.w;

            const int gapsWidth = (int) (items.size() - 1) * 6;
            const int requiredWidth = totalWidth + gapsWidth;

            const float scale = requiredWidth > availableWidth
                ? (float) (availableWidth - gapsWidth) / (float) juce::jmax (1, totalWidth)
                : 1.0f;

            const int actualWidth = juce::jmin (requiredWidth, availableWidth);
            int x = juce::jmax (0, (getWidth() - actualWidth) / 2 + postFxOffsetX);

            for (auto& item : items)
            {
                const int itemWidth = juce::jmax (
                    1,
                    (int) std::round (item.w * scale)
                );

                int itemY = top;

                if (auto* knob = dynamic_cast<Knob*> (item.c))
                {
                    knob->setFixedRotarySize (62);
                    itemY = top - 22;
                }
                else if (dynamic_cast<ChoiceCtl*> (item.c))
                {
                    itemY = top - 22;   // ίδιο με τα knobs
                }
                else if (dynamic_cast<ToggleCtl*> (item.c))
                {
                    itemY = top + postFxOnOffOffsetY;
                }
                else if (dynamic_cast<ChannelSwitch*> (item.c))
                {
                    itemY = top + postFxSwitchOffsetY;
                }

                item.c->setBounds (
                    x,
                    itemY,
                    itemWidth,
                    availableHeight
                );

                x += itemWidth + 6;
            }

            return;
        }

        // Original vertical layout — unchanged for other pages.
        const int availableWidth = getWidth() - 26;
        const int itemHeight = juce::jmin (
            100,
            availableHeight / juce::jmax (1, (int) items.size())
        );

        int y = top;

        for (auto& item : items)
        {
            item.c->setBounds (12, y, availableWidth, itemHeight);
            y += itemHeight + 5;
        }
    }

private:
    struct Item
    {
        juce::Component* c;
        int w;
    };

    juce::String title;
    std::vector<Item> items;
    std::vector<std::unique_ptr<juce::Component>> owned;

    juce::Image backgroundImage;

    int width = 12;
    bool horizontalLayout = false;
    int postFxHeight = 0;

    int postFxOnOffOffsetY = 0;
    int postFxSwitchOffsetY = 0;
    int postFxOffsetX = 0;
};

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