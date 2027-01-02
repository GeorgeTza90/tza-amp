#pragma once
#include <BinaryData.h>
#include "../Layout.h"

// ============================ REVERB ============================
inline void addReverbStrip (Page& page, APVTS& a)
{
    const auto image = juce::ImageCache::getFromMemory (BinaryData::reverb_png,
                                                        BinaryData::reverb_pngSize);

    auto& r = page.addGroup ("REVERB");
    r.setPostFxHeight (150);
    r.setBackgroundImage (image);
    r.setPostFxOnOffOffsetY (-8);
    r.setPostFxSwitchOffsetY (-18);

    r.addToggle (a, "reverbOn", "On", 64, juce::Colours::black, true);
    r.addChoice (a, "reverbType", "Type", juce::Colours::white);
    r.addKnob (a, "reverbSize", "Size", 94, juce::Colours::white, juce::Colours::black);
    r.addKnob (a, "reverbDamp", "Damping", 94, juce::Colours::white, juce::Colours::black);
    r.addKnob (a, "reverbTone", "Tone", 94, juce::Colours::white, juce::Colours::black);
    r.addKnob (a, "reverbMix", "Mix", 94, juce::Colours::white, juce::Colours::black);
    r.addToggle (a, "shimmerOn", "On", 64, juce::Colours::black, true);
    r.addKnob (a, "shimmerMix", "Shimmer", 94, juce::Colours::white, juce::Colours::black);
}