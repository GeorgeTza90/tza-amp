#pragma once
#include <BinaryData.h>
#include "../Layout.h"

// ============================ GRAPHIC EQ ============================
inline void addGraphicEqStrip (Page& page, APVTS& a)
{
    // Όχι static: οι εικόνες πρέπει να ελευθερώνονται μαζί με το GUI, όχι στο ξεφόρτωμα του DLL.
    const auto image = juce::ImageCache::getFromMemory (BinaryData::grapheq_png,
                                                        BinaryData::grapheq_pngSize);

    auto& e = page.addGroup ("GRAPHIC EQ");
    e.setPostFxHeight (120);
    e.setBackgroundImage (image);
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
}