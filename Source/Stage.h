#pragma once
#include <juce_dsp/juce_dsp.h>

// Κάθε layer της αλυσίδας υλοποιεί αυτό το interface.
struct Stage
{
    virtual ~Stage() = default;
    virtual void prepare (const juce::dsp::ProcessSpec&) {}
    virtual void process (juce::AudioBuffer<float>&) = 0;
};

// Placeholder μέχρι να αποφασίσουμε τι έχει το κάθε layer.
struct PassThroughStage : Stage
{
    void process (juce::AudioBuffer<float>&) override {}
};
