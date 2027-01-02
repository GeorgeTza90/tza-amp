#pragma once
#include <BinaryData.h>
#include "../UiCommon.h"
#include "../Controls.h"
#include "FootSwitch.h"

// ============================ Κοινή βάση για όλα τα pedals ============================
class StompBox : public juce::Component
{
public:
    StompBox (APVTS& a, const char* onId, juce::Image pedalImage)
        : apvts (a), image (std::move (pedalImage))
    {
        addAndMakeVisible (foot);
        footAttach = std::make_unique<APVTS::ButtonAttachment> (a, onId, foot);
        foot.onStateChange = [this] { repaint(); };
    }

    void paint (juce::Graphics& g) override
    {
        if (image.isValid())
            g.drawImage (image, getLocalBounds().toFloat(), juce::RectanglePlacement::stretchToFit);

        drawLed (g, foot);
    }

protected:
    static constexpr int footSize = 72;

    Knob& addKnob (const char* id, const char* name, juce::Colour titleColour)
    {
        knobs.push_back (std::make_unique<Knob> (apvts, id, name, nullptr,
                                                 juce::Colours::white, titleColour));
        addAndMakeVisible (*knobs.back());
        return *knobs.back();
    }

    int footY() const { return getHeight() - 36 - footSize - 14; }

    void placeFoot()
    {
        foot.setBounds (getWidth() / 2 - footSize / 2, footY(), footSize, footSize);
    }

    static void drawLed (juce::Graphics& g, const juce::Button& b)
    {
        const auto fb = b.getBounds().toFloat();
        g.setColour (b.getToggleState() ? juce::Colour (0xccff3b3b)
                                        : juce::Colour (0x663a1515));
        g.fillEllipse (fb.getCentreX() - 8.0f, fb.getY() + 23.0f, 16.0f, 16.0f);
    }

    APVTS& apvts;
    std::vector<std::unique_ptr<Knob>> knobs;
    FootSwitch foot;

private:
    std::unique_ptr<APVTS::ButtonAttachment> footAttach;
    juce::Image image;
};