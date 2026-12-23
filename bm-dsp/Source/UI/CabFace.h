#pragma once
#include <BinaryData.h>
#include "UiCommon.h"

// ============================ Cabinet graphic ============================
class CabFace : public juce::Component
{
public:
    CabFace()
    {
        image = juce::ImageCache::getFromMemory (
            BinaryData::cab_png,
            BinaryData::cab_pngSize
        );
    }

    void paint (juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds().toFloat()
            .withSizeKeepingCentre (560.0f, getHeight() - 8.0f);

        if (image.isValid())
        {
            g.drawImage (image, bounds,
                         juce::RectanglePlacement::stretchToFit);
        }
    }

private:
    juce::Image image;
};
