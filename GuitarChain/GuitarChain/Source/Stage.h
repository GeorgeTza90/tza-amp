#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

using APVTS = juce::AudioProcessorValueTreeState;

// Κάθε layer της αλυσίδας υλοποιεί αυτό το interface.
struct Stage
{
    virtual ~Stage() = default;
    virtual void prepare (const juce::dsp::ProcessSpec&) {}
    virtual void process (juce::AudioBuffer<float>&) = 0;
    virtual int getLatencySamples() const { return 0; }
};
