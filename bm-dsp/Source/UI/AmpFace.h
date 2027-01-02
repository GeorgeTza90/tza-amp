#pragma once
#include <optional>
#include <BinaryData.h>
#include "UiCommon.h"
#include "Controls.h"
#include "Amp/PowerButton.h"
#include "Amp/OffEffect.h"

// ============================ Amp head ============================
class AmpFace : public juce::Component
{
public:
    explicit AmpFace (APVTS& a) : apvts (a)
    {
        image = juce::ImageCache::getFromMemory (BinaryData::amp_png, BinaryData::amp_pngSize);
        channel = std::make_unique<ChannelSwitch> (a, "ampChannel");
        addAndMakeVisible (*channel);

        offImage = juce::ImageCache::getFromMemory (BinaryData::amp_off_png, BinaryData::amp_off_pngSize);
        power.onStateChange = [this] { updateOffLook(); repaint(); };
        addAndMakeVisible (power);
        powerAttach = std::make_unique<APVTS::ButtonAttachment> (a, "ampOn", power);

        updateOffLook();   // και όταν ανοίγει με το amp Off
    }

    void paint (juce::Graphics& g) override
    {
        const auto& face = power.getToggleState() ? image : offImage;

        if (face.isValid())
        {
            g.drawImage (
                face,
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
        chan.withSizeKeepingCentre (130, 100).translated (140, -14) // Changable
        );

        // POWER: αριστερά από τον διακόπτη καναλιών (Changable: απόσταση και μέγεθος)
        power.setBounds (channel->getX() - 48, channel->getBounds().getCentreY() - 17, 34, 34);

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
    void updateOffLook()
    {
        const bool on = power.getToggleState();

        // το onStateChange καλείται και στο hover, οπότε βγαίνουμε αν δεν άλλαξε κάτι
        if (isOn == on) return;
        isOn = on;

        channel->setComponentEffect (on ? nullptr : &offEffect);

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

        // Off: γκρι με χαμηλό opacity, μόνο σε τιμές και τίτλους (Changable)
        const auto colour = on ? juce::Colour (0xffa4edcd)
                               : juce::Colour (0xff808080).withAlpha (0.45f);

        knobs.clear();

        for (auto& k : ks)
        {
            knobs.push_back (std::make_unique<Knob> (apvts, k.first, k.second, nullptr,
                                                     colour,    // χρώμα τιμής
                                                     colour));  // χρώμα title
            addAndMakeVisible (*knobs.back());
        }

        resized();
    }

    APVTS& apvts;
    std::optional<bool> isOn;
    OffEffect offEffect;   // δηλώνεται πριν από τα controls που το χρησιμοποιούν

    juce::Image image, offImage;
    PowerButton power;
    std::unique_ptr<APVTS::ButtonAttachment> powerAttach;
    std::unique_ptr<ChannelSwitch> channel;
    std::vector<std::unique_ptr<Knob>> knobs;
};