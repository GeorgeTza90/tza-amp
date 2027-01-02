#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

struct Metronome
{
    // γράφονται από το GUI
    std::atomic<float> volDb { 0.0f }, pan { 0.0f };          // pan: -100..100
    std::atomic<int> beats { 4 }, sound { 1 }, div { 1 };    // sound: 1 Click, 2 Drum Kit, 3 Beep
    std::atomic<int> current { 0 };                          // τρέχων χτύπος, το διαβάζει το GUI

    void reset() { counter = 0.0; tick = -1; env = 0.0f; hatEnv = 0.0f; current = 0; }

    void process (juce::AudioBuffer<float>& buffer, double sr, float bpm)
    {
        const int d = div.load(), nb = beats.load(), type = sound.load();
        const double step = sr * 60.0 / ((double) juce::jmax (1.0f, bpm) * d);
        const float gain = 0.2f * juce::Decibels::decibelsToGain (volDb.load(), -60.0f);
        const float p = pan.load() / 100.0f;
        const float gains[] = { juce::jmin (1.0f, 1.0f - p), juce::jmin (1.0f, 1.0f + p) };

        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            if (counter <= 0.0)
            {
                counter += step;
                tick = (tick + 1) % (nb * d);
                current = tick / d;
                accent = tick == 0;
                env = tick % d == 0 ? 1.0f : 0.5f;   // οι υποδιαιρέσεις πιο σιγά
                phase = 0.0;
                if (tick % d == 0)   // ο επόμενος χτύπος κόβει το ανοιχτό hi-hat
                    hatEnv = (type == 2 && accent) ? 1.0f : 0.0f;
                const bool kick = type == 2 && accent;
                const double ms = type == 3 ? 60.0 : (kick ? 90.0 : 20.0);
                decay = (float) std::exp (-1.0 / (ms * 0.001 * sr));
                freq = kick ? 150.0 : type == 3 ? (accent ? 880.0 : 660.0) : (accent ? 1500.0 : 1000.0);
            }
            counter -= 1.0;

            float s = (float) std::sin (phase);
            if (type == 2 && ! accent) s = (random.nextFloat() * 2.0f - 1.0f) * 0.7f;   // hi-hat
            if (type == 2 && accent)   { freq = juce::jmax (50.0, freq * 0.9995); }   // kick
            if (type != 2 && accent) s *= 2.2f;   // πιο δυνατός 1ος χτύπος σε Click και Beep
            s *= env * gain;

            // ανοιχτό hi-hat πάνω από το kick
            const float noise = random.nextFloat() * 2.0f - 1.0f;
            s += (noise - lastNoise) * 0.25f * hatEnv * gain;   // η διαφορά κόβει τα χαμηλά
            lastNoise = noise;
            hatEnv *= (float) std::exp (-1.0 / (0.25 * sr));    // 0.25 = διάρκεια σε sec

            phase += juce::MathConstants<double>::twoPi * freq / sr;
            env *= decay;

            const int chans = buffer.getNumChannels();
            for (int c = 0; c < chans; ++c)
                buffer.getWritePointer (c)[i] += s * (chans > 1 ? gains[c % 2] : 1.0f);
        }
    }

private:
    double counter = 0.0, phase = 0.0, freq = 1000.0;
    float env = 0.0f, decay = 0.99f, hatEnv = 0.0f, lastNoise = 0.0f;
    int tick = -1;
    bool accent = false;
    juce::Random random;
};