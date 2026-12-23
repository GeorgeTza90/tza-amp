#pragma once
#include <juce_dsp/juce_dsp.h>

// Stereo doubler: το αριστερό μένει καθαρό, το δεξί γίνεται "δεύτερη κιθάρα"
// (μικρή καθυστέρηση με αργή διακύμανση).
class Doubler
{
public:
    void prepare (double sr, int maxBlockSize)
    {
        sampleRate = sr;
        line.setMaximumDelayInSamples ((int) (0.05 * sr) + 1);
        line.prepare ({ sr, (juce::uint32) maxBlockSize, 1 });
        line.reset();
        amount.reset (sr, 0.05);   // 50 ms για να μην κάνει κλικ στο On/Off
        phase1 = phase2 = 0.0;
    }

    void process (juce::AudioBuffer<float>& buffer, bool on, float spread)
    {
        if (buffer.getNumChannels() < 2) return;   // χρειάζεται stereo έξοδο

        amount.setTargetValue (on ? spread : 0.0f);
        float* right = buffer.getWritePointer (1);
        const double twoPi = juce::MathConstants<double>::twoPi;

        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            const double ms = 18.0 + 1.5 * std::sin (phase1) + 0.6 * std::sin (phase2);

            line.pushSample (0, right[i]);
            const float wet = line.popSample (0, (float) (ms * 0.001 * sampleRate));
            const float a = amount.getNextValue();
            right[i] += a * (wet - right[i]);

            phase1 += twoPi * 0.23 / sampleRate;
            phase2 += twoPi * 0.71 / sampleRate;
            if (phase1 > twoPi) phase1 -= twoPi;
            if (phase2 > twoPi) phase2 -= twoPi;
        }
    }

private:
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> line;
    juce::SmoothedValue<float> amount;
    double sampleRate = 44100.0, phase1 = 0.0, phase2 = 0.0;
};