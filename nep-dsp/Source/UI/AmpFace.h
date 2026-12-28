#pragma once
#include <optional>
#include <BinaryData.h>
#include "UiCommon.h"
#include "Controls.h"

// ============================ Power button (μέσα = On, έξω = Off) ============================
class PowerButton : public juce::Button, private juce::Timer
{
public:
    PowerButton() : juce::Button ("power") { setClickingTogglesState (true); }

    void buttonStateChanged() override { startTimerHz (60); }

    void paintButton (juce::Graphics& g, bool hl, bool) override
    {
        auto base = getLocalBounds().toFloat().reduced (2.0f);

        // υποδοχή
        g.setColour (juce::Colour (0xff050506));
        g.fillEllipse (base);
        g.setColour (juce::Colour (0xff3b3e49));
        g.drawEllipse (base, 1.2f);

        // καπάκι: depth 0 = έξω (κινείται προς τα κάτω), 1 = μέσα
        const float lift = 3.0f * (1.0f - depth);
        const auto cap = base.reduced (4.0f + 1.5f * depth).translated (0.0f, lift);

        g.setColour (juce::Colours::black.withAlpha (0.6f * (1.0f - depth)));
        g.fillEllipse (cap.translated (0.0f, 2.0f));   // σκιά

        const juce::Colour top (hl ? 0xff4a4a52 : 0xff3a3a41), bottom (0xff0c0c0e);
        g.setGradientFill (juce::ColourGradient (top.interpolatedWith (bottom, depth), cap.getCentreX(), cap.getY(),
                                                 bottom.interpolatedWith (top, depth), cap.getCentreX(), cap.getBottom(), false));
        g.fillEllipse (cap);
        g.setColour (juce::Colour (0xff000000));
        g.drawEllipse (cap, 1.0f);
    }

private:
    void timerCallback() override
    {
        const float target = getToggleState() ? 1.0f : 0.0f;
        depth += (target - depth) * 0.35f;
        if (std::abs (target - depth) < 0.01f) { depth = target; stopTimer(); }
        repaint();
    }

    float depth = 0.0f;
};

// ============================ Εφέ Off για τον switcher ============================
// Γκριζάρει και σκουραίνει τα χρώματα. Το alpha δεν αλλάζει, άρα το μαύρο φόντο μένει όπως είναι.
struct OffEffect : public juce::ImageEffectFilter
{
    void applyEffect (juce::Image& img, juce::Graphics& g, float, float alpha) override
    {
        img.desaturate();

        {
            juce::Image::BitmapData data (img, juce::Image::BitmapData::readWrite);

            for (int y = 0; y < data.height; ++y)
                for (int x = 0; x < data.width; ++x)
                    data.setPixelColour (x, y, data.getPixelColour (x, y)
                                                   .withMultipliedBrightness (0.45f));   // Changable
        }

        g.setOpacity (alpha);
        g.drawImageAt (img, 0, 0);
    }
};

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
        const auto colour = on ? juce::Colour (0xffffd0a7)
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