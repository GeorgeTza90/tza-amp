#pragma once
#include "../UiComponents.h"
#include <BinaryData.h>

// Η σελίδα Post FX: graphic EQ, modulation, delay, reverb
inline void buildPostFxPage (Page& page, APVTS& a)
{
    // Όχι static: οι εικόνες πρέπει να ελευθερώνονται μαζί με το GUI, όχι στο ξεφόρτωμα του DLL.
    const auto graphicEqImage =
        juce::ImageCache::getFromMemory (
            BinaryData::grapheq_png,
            BinaryData::grapheq_pngSize
        );

    const auto modulationImage =
        juce::ImageCache::getFromMemory (
            BinaryData::modulation_png,
            BinaryData::modulation_pngSize
        );

    const auto delayImage =
        juce::ImageCache::getFromMemory (
            BinaryData::delay_png,
            BinaryData::delay_pngSize
        );

    const auto reverbImage =
        juce::ImageCache::getFromMemory (
            BinaryData::reverb_png,
            BinaryData::reverb_pngSize
        );

        // Four full-width horizontal strips.
        page.setPostFxLayout (true);

        // GRAPHIC EQ
        auto& e = page.addGroup ("GRAPHIC EQ");
        e.setPostFxHeight (120);
        e.setBackgroundImage (graphicEqImage);
        e.setPostFxOnOffOffsetY (-12);
        e.setPostFxSwitchOffsetY (-18);

        e.addToggle (a, "geqOn", "On", 64, juce::Colours::white, true);

        const std::pair<const char*, const char*> bands[] {
            { "geqHp", "HP" }, { "geq1", "63" }, { "geq2", "125" }, { "geq3", "250" },
            { "geq4", "500" }, { "geq5", "1k" }, { "geq6", "2k" }, { "geq7", "4k" },
            { "geq10", "6k" }, { "geq8", "8k" }, { "geq11", "12k" }, { "geqLp", "LP" }
        };

        for (auto& band : bands)
            e.addKnob (a, band.first, band.second, 56);

        // MODULATION
        auto& m = page.addGroup ("MODULATION");
        m.setPostFxHeight (115);
        m.setBackgroundImage (modulationImage);
        m.setPostFxOnOffOffsetY (-18);
        m.setPostFxSwitchOffsetY (-30);

        m.addToggle (a, "modOn", "On", 64, juce::Colours::black, true);
        m.addChoice (a, "modType", "Type", juce::Colours::white);
        m.addKnob (a, "modRate", "Rate", 94, juce::Colours::white, juce::Colours::black);
        m.addKnob (a, "modDepth", "Depth", 94, juce::Colours::white, juce::Colours::black);
        m.addKnob (a, "modTone", "Tone", 94, juce::Colours::white, juce::Colours::black);
        m.addKnob (a, "modMix", "Mix", 94, juce::Colours::white, juce::Colours::black);

        // DELAY
        auto& d = page.addGroup ("DELAY");
        d.setPostFxHeight (110);
        d.setBackgroundImage (delayImage);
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

        // REVERB
        auto& r = page.addGroup ("REVERB");
        r.setPostFxHeight (150);
        r.setBackgroundImage (reverbImage);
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