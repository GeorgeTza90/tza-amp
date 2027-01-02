#pragma once
#include <BinaryData.h>
#include "../Layout.h"

// ============================ MODULATION ============================
inline void addModulationStrip (Page& page, APVTS& a)
{
    const auto image = juce::ImageCache::getFromMemory (BinaryData::modulation_png,
                                                        BinaryData::modulation_pngSize);

    auto& m = page.addGroup ("MODULATION");
    m.setPostFxHeight (115);
    m.setBackgroundImage (image);
    m.setPostFxOnOffOffsetY (-18);
    m.setPostFxSwitchOffsetY (-30);

    m.addToggle (a, "modOn", "On", 64, juce::Colours::black, true);
    m.addChoice (a, "modType", "Type", juce::Colours::white);
    m.addKnob (a, "modRate", "Rate", 94, juce::Colours::white, juce::Colours::black);
    m.addKnob (a, "modDepth", "Depth", 94, juce::Colours::white, juce::Colours::black);
    m.addKnob (a, "modTone", "Tone", 94, juce::Colours::white, juce::Colours::black);
    m.addKnob (a, "modMix", "Mix", 94, juce::Colours::white, juce::Colours::black);
}