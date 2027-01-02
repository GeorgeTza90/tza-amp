#pragma once
#include <BinaryData.h>
#include "../Layout.h"

// ============================ DELAY ============================
inline void addDelayStrip (Page& page, APVTS& a)
{
    const auto image = juce::ImageCache::getFromMemory (BinaryData::delay_png,
                                                        BinaryData::delay_pngSize);

    auto& d = page.addGroup ("DELAY");
    d.setPostFxHeight (110);
    d.setBackgroundImage (image);
    d.setPostFxOnOffOffsetY (-8);
    d.setPostFxSwitchOffsetY (-18);
    d.setPostFxOffsetX (-60);   // Changable: πιο αρνητικό = πιο αριστερά

    d.addToggle (a, "delayOn", "On", 64, juce::Colours::black, true);

    // Changable: πλάτος κελιών του delay (μικρότερο = πιο κοντά)
    constexpr int syncW = 88, knobW = 80;

    d.addChoice (a, "delayDiv", "Sync L", juce::Colours::white, syncW);
    d.addChoice (a, "delayDivR", "Sync R", juce::Colours::white, syncW);
    d.addKnob (a, "delayTime", "Time", knobW, juce::Colours::white, juce::Colours::black);
    d.addKnob (a, "delayFeedback", "Feedback", knobW, juce::Colours::white, juce::Colours::black);
    d.addKnob (a, "delayTone", "Tone", knobW, juce::Colours::white, juce::Colours::black);
    d.addKnob (a, "delayMix", "Mix", knobW, juce::Colours::white, juce::Colours::black);
    d.addToggle (a, "delayPingPong", "Ping Pong", 64, juce::Colours::black, true);
}