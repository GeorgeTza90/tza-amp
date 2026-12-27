#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

class ScaledEditor : public juce::AudioProcessorEditor
{
public:
    ScaledEditor (juce::AudioProcessor& p, juce::AudioProcessorValueTreeState& s,
                  juce::AudioProcessorEditor* editor)
        : juce::AudioProcessorEditor (p), state (s), inner (editor),
          baseW (editor->getWidth()), baseH (editor->getHeight())
    {
        addAndMakeVisible (*inner);
        inner->addMouseListener (this, true);
        setUiSize (state.state.getProperty ("uiSize", 2));
    }

    // 1 = Small, 2 = Medium, 3 = Large
    void setUiSize (int id)
    {
        uiSize = juce::jlimit (1, 3, id);
        const float scales[] { 0.75f, 1.0f, 1.25f };
        const float s = scales[uiSize - 1];

        state.state.setProperty ("uiSize", uiSize, nullptr);
        inner->setTransform (juce::AffineTransform::scale (s));
        setSize (juce::roundToInt (baseW * s), juce::roundToInt (baseH * s));
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (! e.mods.isPopupMenu())
            return;

        juce::PopupMenu menu;
        menu.addSectionHeader ("Window Size");
        menu.addItem (1, "Small",  true, uiSize == 1);
        menu.addItem (2, "Medium", true, uiSize == 2);
        menu.addItem (3, "Large",  true, uiSize == 3);

        menu.showMenuAsync (juce::PopupMenu::Options(),
            [safe = juce::Component::SafePointer<ScaledEditor> (this)] (int result)
            {
                if (safe != nullptr && result > 0)
                    safe->setUiSize (result);
            });
    }

private:
    juce::AudioProcessorValueTreeState& state;
    std::unique_ptr<juce::AudioProcessorEditor> inner;
    const int baseW, baseH;
    int uiSize = 2;
};