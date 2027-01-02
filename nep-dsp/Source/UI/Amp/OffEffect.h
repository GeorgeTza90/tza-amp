#pragma once
#include "../UiCommon.h"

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