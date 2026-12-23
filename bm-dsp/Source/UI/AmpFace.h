#pragma once
#include <BinaryData.h>
#include "UiCommon.h"
#include "Controls.h"

// ============================ Amp head ============================
class AmpFace : public juce::Component
{
public:
    explicit AmpFace (APVTS& a)
    {
        image = juce::ImageCache::getFromMemory (BinaryData::amp_png, BinaryData::amp_pngSize);
        channel = std::make_unique<ChannelSwitch> (a, "ampChannel");
        addAndMakeVisible (*channel);

        const std::pair<const char*, const char*> ks[] {
            { "ampPreGain", "Pre Gain" },
            { "ampTight", "Tight" },
            { "ampLow", "Low" },
            { "ampMid", "Mid" },
            { "ampHigh", "High" },
            { "ampPostGain", "Post Gain" },
            { "ampResonance", "Resonance" },
            { "ampPresence", "Presence" },
            { "ampMaster", "Master" }
        };

        for (auto& k : ks)
        {
            knobs.push_back (std::make_unique<Knob> (a, k.first, k.second, nullptr,
                                                     juce::Colour (0xffa4edcd),    // χρώμα τιμής
                                                     juce::Colour (0xffa4edcd)));  // χρώμα title
            addAndMakeVisible (*knobs.back());
        }
    }

    void paint (juce::Graphics& g) override
    {
        if (image.isValid())
        {
            g.drawImage (
                image,
                getLocalBounds().toFloat(),
                juce::RectanglePlacement::stretchToFit
            );
        }
    }

    void resized() override
    {
        auto panel = getLocalBounds()
                         .reduced (20)
                         .removeFromBottom (128)
                         .reduced (8, 4);

        // Channel control — unchanged
        auto chan = panel.removeFromLeft (120);
        channel->setBounds (
        chan.withSizeKeepingCentre (130, 78).translated (140, -14) // Changable
        );

        panel.removeFromRight (56);

        // Individual AMP knob cells
        const int cellWidth = 72;
        const int groupWidth = cellWidth * (int) knobs.size();
        panel = panel.withX (panel.getX() + (panel.getWidth() - groupWidth) / 2);

        // Smaller AMP knobs only
        const int knobWidth = 62;
        const int knobHeight = 90;

        for (size_t i = 0; i < knobs.size(); ++i)
        {
            auto cell = juce::Rectangle<int> (
                panel.getX() + (int) i * cellWidth,
                panel.getY(),
                cellWidth,
                panel.getHeight()
            );

            knobs[i]->setBounds (
                cell.withSizeKeepingCentre (
                    knobWidth,
                    knobHeight
                ).translated (48, -14) // Changable
            );
        }
    }

private:
    juce::Image image;
    std::unique_ptr<ChannelSwitch> channel;
    std::vector<std::unique_ptr<Knob>> knobs;
};
