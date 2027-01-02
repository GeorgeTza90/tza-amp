#pragma once
#include "../UiCommon.h"

// ============================ ToggleCtl ============================
class ToggleCtl : public juce::Component
{
public:
    ToggleCtl (APVTS& a, const juce::String& id, const juce::String& name,
               juce::Colour textColour = juce::Colours::white,
               bool showLed = false)
        : ledEnabled (showLed)
    {
        button.setButtonText (showLed ? juce::String() : name);
        button.setColour (juce::ToggleButton::textColourId, textColour);

        button.onStateChange = [this]
        {
            repaint();
        };

        addAndMakeVisible (button);
        attach = std::make_unique<APVTS::ButtonAttachment> (a, id, button);
    }

    void paint (juce::Graphics& g) override
    {
        if (! ledEnabled)
            return;

        const float ledSize = 10.0f;
        const float ledX = 47.0f;
        const float ledY = (getHeight() - ledSize) * 0.5f;

        const bool on = button.getToggleState();

        const juce::Colour ledColour = on
            ? juce::Colour (0x99ff3030)
            : juce::Colour (0x3355555b);

        if (on)
        {
            g.setColour (ledColour.withAlpha (0.22f));
            g.fillEllipse (ledX - 4.0f, ledY - 4.0f,
                           ledSize + 8.0f, ledSize + 8.0f);
        }

        g.setColour (ledColour);
        g.fillEllipse (ledX, ledY, ledSize, ledSize);
    }

    void resized() override
    {
        button.setBounds (
            0, 0,
            ledEnabled ? 34 : getWidth() - 4,
            getHeight()
        );
    }

private:
    juce::ToggleButton button;
    std::unique_ptr<APVTS::ButtonAttachment> attach;
    bool ledEnabled = false;
};