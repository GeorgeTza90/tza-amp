#pragma once
#include "UiCommon.h"
#include "Controls.h"

// ============================ Tuner ============================
class TunerDisplay : public juce::Component
{
public:
    void setReading (const juce::String& n, int c, bool valid) { note = n; cents = c; hasPitch = valid; repaint(); }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (6);
        g.setColour (juce::Colour (0xff12111a));
        g.fillRoundedRectangle (r, 10.0f);
        g.setColour (hasPitch ? juce::Colours::white : Ui::dim);
        g.setFont (Ui::font (96.0f, true));
        g.drawText (hasPitch ? note : juce::String ("--"), r.withTrimmedBottom (90).toNearestInt(), juce::Justification::centred);

        auto bar = r.removeFromBottom (80).reduced (30, 20);
        g.setColour (juce::Colour (0xff3b3e49));
        g.fillRoundedRectangle (bar.withSizeKeepingCentre (bar.getWidth(), 4.0f), 2.0f);
        for (int k = -5; k <= 5; ++k)
        {
            const float x = bar.getCentreX() + (float) k / 5.0f * bar.getWidth() / 2.0f;
            g.fillRect (x - 1.0f, bar.getCentreY() - (k == 0 ? 14.0f : 7.0f), 2.0f, k == 0 ? 28.0f : 14.0f);
        }
        if (hasPitch)
        {
            const float x = bar.getCentreX() + (juce::jlimit (-50, 50, cents) / 50.0f) * (bar.getWidth() / 2.0f);
            g.setColour (std::abs (cents) <= 5 ? juce::Colours::limegreen : Ui::accent);
            g.fillEllipse (x - 10.0f, bar.getCentreY() - 10.0f, 20.0f, 20.0f);
            g.setFont (Ui::font (14.0f));
            g.setColour (Ui::dim);
            g.drawText ((cents >= 0 ? "+" : "") + juce::String (cents) + " cents",
                        bar.translated (0, 30).toNearestInt(), juce::Justification::centred);
        }
    }
private:
    juce::String note;
    int cents = 0;
    bool hasPitch = false;
};

class TunerOverlay : public juce::Component
{
public:
    explicit TunerOverlay (APVTS& a) : refKnob (a, "tunerRef", "Reference")
    {
        addAndMakeVisible (display);
        addAndMakeVisible (refKnob);
        mute.setButtonText ("Mute output");
        mute.setToggleState (true, juce::dontSendNotification);
        addAndMakeVisible (mute);
    }
    void paint (juce::Graphics& g) override
    {
        g.setColour (juce::Colour (0xf00b0a10));
        g.fillRoundedRectangle (getLocalBounds().toFloat(), 12.0f);
    }
    void resized() override
    {
        auto r = getLocalBounds().reduced (30);
        display.setBounds (r.withSizeKeepingCentre (620, 300).translated (0, -40));
        refKnob.setBounds (getWidth() / 2 - 150, getHeight() - 170, 100, 110);
        mute.setBounds (getWidth() / 2 + 10, getHeight() - 135, 200, 32);
    }
    TunerDisplay display;
    juce::ToggleButton mute;
private:
    Knob refKnob;
};
