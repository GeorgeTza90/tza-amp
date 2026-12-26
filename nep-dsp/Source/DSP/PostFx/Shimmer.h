#pragma once
#include "../../Dsp.h"
#include "DelayBuf.h"
#include "FdnReverb.h"
#include <cmath>

// Shimmer: το σήμα ανεβαίνει μία οκτάβα και μπαίνει σε δικό του μεγάλο reverb
struct Shimmer
{
    static constexpr float kToneHz   = 4500.0f;  // πόσο φωτεινό είναι (πιο χαμηλά = πιο απαλό)
    static constexpr float kFeedback = 0.25f;    // πόσο "ανεβαίνει" η ουρά. Μην περάσεις το 0.4
    static constexpr float kGrainMs  = 60.0f;

    void prepare (double rate)
    {
        fs = rate;
        buf.prepare (0.1 * fs);
        verb.prepare (fs);
        tone.lowpass (fs, kToneHz);
        verb.set (2, 0.7f, 0.4f);   // Hall, size, damping
        reset();
    }

    void reset() { buf.reset(); verb.reset(); tone.reset(); phase = 0.0f; last = 0.0f; }

    void process (float in, float& outL, float& outR) noexcept
    {
        buf.push (tone.process (in + kFeedback * std::tanh (last), 0));

        // δύο κεφαλές ανάγνωσης με crossfade -> διπλάσια συχνότητα
        const float grain = kGrainMs * 0.001f * (float) fs;
        phase += 1.0f / grain;
        if (phase >= 1.0f) phase -= 1.0f;
        float up = 0.0f;
        for (int h = 0; h < 2; ++h)
        {
            float p = phase + 0.5f * (float) h;
            if (p >= 1.0f) p -= 1.0f;
            const float w = std::sin (3.14159265f * p);
            up += w * w * buf.read (1.0f + (1.0f - p) * grain);
        }

        verb.process (up, outL, outR);
        last = 0.5f * (outL + outR);
    }

    DelayBuf buf;
    FdnReverb verb;
    Biquad tone;
    double fs = 48000.0;
    float phase = 0.0f, last = 0.0f;
};