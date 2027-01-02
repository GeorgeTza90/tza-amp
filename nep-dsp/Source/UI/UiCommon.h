#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

using APVTS = juce::AudioProcessorValueTreeState;

namespace Ui
{
    const juce::Colour bg     { 0xff0a100c };
    const juce::Colour panel  { 0xff18221a};
    const juce::Colour accent { 0x80ffffff };
    const juce::Colour dim    { 0xff8b9a8d };
    inline juce::Font font (float h, bool bold = false)
    {
        return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain));
    }
}
