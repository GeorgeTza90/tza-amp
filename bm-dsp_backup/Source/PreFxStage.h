#pragma once
#include "Stage.h"
#include "Dsp.h"
#include "TubeScreamer.h"
#include <algorithm>
#include <cmath>
#include <vector>

// Διαφανής studio compressor: soft knee, sidechain high-pass, stereo link
struct StudioCompressor
{
    void prepare (double rate)
    {
        fs = rate;
        scHp.highpass (fs, 100.0);
        reset();
    }

    void reset() { scHp.reset(); gr = 0.0f; }

    void set (float threshDb, float ratio, float attackMs, float releaseMs)
    {
        thresh = threshDb;
        slope = 1.0f - 1.0f / ratio;
        att = std::exp (-1.0f / (0.001f * attackMs * (float) fs));
        rel = std::exp (-1.0f / (0.001f * releaseMs * (float) fs));
    }

    // Επιστρέφει το γραμμικό gain για το δείγμα ανίχνευσης
    float process (float detector) noexcept
    {
        const float level = 20.0f * std::log10 (std::abs (scHp.process (detector, 0)) + 1.0e-6f);
        const float over = level - thresh;
        constexpr float knee = 6.0f;

        float target = 0.0f;                 // μείωση σε dB
        if (over >= knee * 0.5f)
            target = slope * over;
        else if (over > -knee * 0.5f)
            target = slope * (over + knee * 0.5f) * (over + knee * 0.5f) / (2.0f * knee);

        const float c = target > gr ? att : rel;
        gr = c * gr + (1.0f - c) * target;
        return std::pow (10.0f, -gr / 20.0f);
    }

    Biquad scHp;
    double fs = 48000.0;
    float thresh = -20.0f, slope = 0.75f, att = 0.0f, rel = 0.0f, gr = 0.0f;
};

// Pitch shifter μίας οκτάβας. Διαβάζει από delay line με άλλη ταχύτητα και
// "κολλάει" τα άλματα εκεί όπου η κυματομορφή ταιριάζει καλύτερα.
struct OctaveShifter
{
    void prepare (double fs, double pitchRatio)
    {
        ratio = pitchRatio;
        xfLen = (int) (0.008 * fs);
        minJump = (int) (0.012 * fs);
        maxJump = (int) (0.030 * fs);
        matchLen = (int) (0.010 * fs);
        maxDelay = 0.040 * fs;
        buf.assign ((size_t) (0.1 * fs) + 8, 0.0f);
        reset();
    }

    void reset()
    {
        std::fill (buf.begin(), buf.end(), 0.0f);
        w = 0; fade = 0;
        delay = ratio > 1.0 ? (double) maxJump : 8.0;
        old = delay;
    }

    float process (float x) noexcept
    {
        buf[(size_t) w] = x;

        if (fade == 0)
        {
            if (ratio > 1.0 && delay <= xfLen + 8.0)  jump (+1);
            else if (ratio < 1.0 && delay >= maxDelay) jump (-1);
        }

        float y = read (delay);
        if (fade > 0)
        {
            const float a = (float) fade / (float) xfLen;   // 1 -> 0
            y = y * (1.0f - a) + read (old) * a;
            old += 1.0 - ratio;
            --fade;
        }

        delay += 1.0 - ratio;
        w = (w + 1) % (int) buf.size();
        return y;
    }

private:
    float at (int back) const noexcept
    {
        const int size = (int) buf.size();
        return buf[(size_t) ((w - back + size) % size)];
    }

    float read (double d) const noexcept
    {
        const int i = (int) d;
        const float f = (float) (d - i);
        return at (i) + f * (at (i + 1) - at (i));
    }

    void jump (int dir) noexcept
    {
        const int here = (int) delay;
        int best = minJump;
        float bestScore = -1.0e9f;

        for (int L = minJump; L <= maxJump; L += 2)
        {
            float xy = 0.0f, yy = 1.0e-9f;
            for (int k = 0; k < matchLen; k += 4)
            {
                const float c = at (here + dir * L + k);
                xy += at (here + k) * c;
                yy += c * c;
            }
            const float score = xy / std::sqrt (yy);
            if (score > bestScore) { bestScore = score; best = L; }
        }

        old = delay;
        delay += dir * best;
        fade = xfLen;
    }

    std::vector<float> buf;
    double ratio = 2.0, delay = 0.0, old = 0.0, maxDelay = 0.0;
    int w = 0, fade = 0, xfLen = 1, minJump = 1, maxJump = 2, matchLen = 1;
};

// Layer: Pre-FX = Octaver -> Compressor -> Overdrive -> EQ
class PreFxStage : public Stage
{
public:
    explicit PreFxStage (APVTS& a)
    {
        octOn = a.getRawParameterValue ("octOn"); octDry = a.getRawParameterValue ("octDry");
        octDown = a.getRawParameterValue ("octDown"); octUp = a.getRawParameterValue ("octUp");
        compOn = a.getRawParameterValue ("compOn"); compThresh = a.getRawParameterValue ("compThresh");
        compRatio = a.getRawParameterValue ("compRatio"); compAttack = a.getRawParameterValue ("compAttack");
        compRelease = a.getRawParameterValue ("compRelease"); compMakeup = a.getRawParameterValue ("compMakeup");
        odOn = a.getRawParameterValue ("odOn"); odDrive = a.getRawParameterValue ("odDrive");
        odTone = a.getRawParameterValue ("odTone"); odLevel = a.getRawParameterValue ("odLevel");
        peqOn = a.getRawParameterValue ("peqOn"); peqLow = a.getRawParameterValue ("peqLow");
        peqMid = a.getRawParameterValue ("peqMid"); peqFreq = a.getRawParameterValue ("peqMidFreq");
        peqHigh = a.getRawParameterValue ("peqHigh");
    }

    void prepare (const juce::dsp::ProcessSpec& s) override
    {
        sr = s.sampleRate;
        comp.prepare (sr);
        compWasOn = false;
        makeup.reset (sr, 0.02);  makeup.setCurrentAndTargetValue (dsp_util::dbToLin (compMakeup->load()));

        odOs.initProcessing (s.maximumBlockSize);
        odOs.reset();
        for (auto& t : ts) t.prepare (sr * 4.0);
        latency = (int) std::lround (odOs.getLatencyInSamples());
        for (auto& c : bypass) for (auto& x : c) x = 0.0f;
        bypassPos = 0;
        level.reset (sr * 4.0, 0.02);
        level.setCurrentAndTargetValue (dsp_util::dbToLin (odLevel->load()) * kOut);
        odWasOn = false;

        for (int c = 0; c < 2; ++c) { octUpS[c].prepare (sr, 2.0); octDownS[c].prepare (sr, 0.5); }
        octUpLp.lowpass (sr, 6000.0); octDownLp.lowpass (sr, 2500.0);
        octUpLp.reset(); octDownLp.reset();
        octWasOn = false;
        peqLowF.reset(); peqMidF.reset(); peqHighF.reset();
        eqWasOn = false;
    }

    int getLatencySamples() const override { return latency; }

    void process (juce::AudioBuffer<float>& buf) override
    {
        const int n = buf.getNumSamples();
        const int nch = juce::jmin (2, buf.getNumChannels());
        float* d[2] { buf.getWritePointer (0), nch > 1 ? buf.getWritePointer (1) : nullptr };

        //--------------- OCTAVER ---------------//
        if (octOn->load() > 0.5f)
        {
            if (! octWasOn)
                for (int c = 0; c < 2; ++c) { octUpS[c].reset(); octDownS[c].reset(); }
            octWasOn = true;

            const float dry = octDry->load(), dn = octDown->load(), up = octUp->load();
            for (int c = 0; c < nch; ++c)
                for (int i = 0; i < n; ++i)
                {
                    const float x = d[c][i];
                    const float low  = octDownLp.process (octDownS[c].process (x), c);
                    const float high = octUpLp.process (octUpS[c].process (x), c);
                    d[c][i] = dry * x + dn * low + up * high;
                }
        }
        else
        {
            octWasOn = false;
        }

        //--------------- COMPRESSOR ---------------//
        if (compOn->load() > 0.5f)
        {
            if (! compWasOn) comp.reset();
            compWasOn = true;

            comp.set (compThresh->load(), compRatio->load(), compAttack->load(), compRelease->load());
            makeup.setTargetValue (dsp_util::dbToLin (compMakeup->load()));

            for (int i = 0; i < n; ++i)
            {
                const float x = nch > 1 ? 0.5f * (d[0][i] + d[1][i]) : d[0][i];
                const float g = comp.process (x) * makeup.getNextValue();
                for (int c = 0; c < nch; ++c) d[c][i] *= g;
            }
        }
        else
        {
            compWasOn = false;
        }

        //--------------- OVERDRIVE (Tube Screamer) ---------------//
        if (odOn->load() > 0.5f)
        {
            if (! odWasOn) { odOs.reset(); for (auto& t : ts) t.reset(); }
            odWasOn = true;

            for (auto& t : ts) t.setControls (odDrive->load(), odTone->load());
            level.setTargetValue (dsp_util::dbToLin (odLevel->load()) * kOut);

            juce::dsp::AudioBlock<float> block (buf);
            auto up = odOs.processSamplesUp (block);
            const int un = (int) up.getNumSamples();

            for (int i = 0; i < un; ++i)
            {
                const float lv = level.getNextValue();
                for (int c = 0; c < nch; ++c)
                {
                    float* u = up.getChannelPointer ((size_t) c);
                    u[i] = ts[c].process (u[i] * kVolts) / kVolts * lv;
                }
            }
            odOs.processSamplesDown (block);
        }
        else
        {
            odWasOn = false;
            // Ίδια καθυστέρηση με το pedal ανοιχτό, ώστε το latency να είναι σταθερό
            if (latency > 0 && latency < kMaxDelay)
                for (int i = 0; i < n; ++i)
                {
                    for (int c = 0; c < nch; ++c)
                    {
                        const float in = d[c][i];
                        d[c][i] = bypass[c][(bypassPos + kMaxDelay - latency) % kMaxDelay];
                        bypass[c][bypassPos] = in;
                    }
                    bypassPos = (bypassPos + 1) % kMaxDelay;
                }
        }

        //--------------- EQ ---------------//
        if (peqOn->load() > 0.5f)
        {
            const float target[4] { peqLow->load(), peqMid->load(), peqHigh->load(), peqFreq->load() };
            if (! eqWasOn)
            {
                peqLowF.reset(); peqMidF.reset(); peqHighF.reset();
                for (int k = 0; k < 4; ++k) eqNow[k] = target[k];
                updateEq();
                eqWasOn = true;
            }

            // Ομαλή μετάβαση (~20 ms) σε μικρά κομμάτια, χωρίς "τρίξιμο"
            for (int start = 0; start < n; start += 32)
            {
                const int len = std::min (32, n - start);
                const float a = 1.0f - std::exp (-(float) len / (0.020f * (float) sr));
                bool changed = false;

                for (int k = 0; k < 4; ++k)
                    if (eqNow[k] != target[k])
                    {
                        eqNow[k] += a * (target[k] - eqNow[k]);
                        if (std::abs (target[k] - eqNow[k]) < 0.01f) eqNow[k] = target[k];
                        changed = true;
                    }
                if (changed) updateEq();

                for (int c = 0; c < nch; ++c)
                {
                    peqLowF.processBlock (d[c] + start, len, c);
                    peqMidF.processBlock (d[c] + start, len, c);
                    peqHighF.processBlock (d[c] + start, len, c);
                }
            }
        }
        else
        {
            eqWasOn = false;
        }
    }

private:
    void updateEq()
    {
        peqLowF.lowShelf (sr, 120.0, eqNow[0]);
        peqMidF.peak (sr, eqNow[3], 0.8, eqNow[1]);
        peqHighF.highShelf (sr, 3000.0, eqNow[2]);
    }

    static constexpr float kVolts = 1.0f;   // Volt που αντιστοιχούν στο 0 dBFS (εξαρτάται από την κάρτα ήχου)
    static constexpr float kOut = 0.28f;    // Level 0 dB ≈ ίδια ένταση με bypass
    static constexpr int kMaxDelay = 64;

    double sr = 44100.0;
    StudioCompressor comp;
    bool compWasOn = false;
    Biquad octDownLp, octUpLp, peqLowF, peqMidF, peqHighF;
    juce::SmoothedValue<float> makeup, level;

    juce::dsp::Oversampling<float> odOs { 2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true };
    TubeScreamer ts[2];
    float bypass[2][kMaxDelay] {};
    int bypassPos = 0, latency = 0;
    bool odWasOn = false;

    OctaveShifter octUpS[2], octDownS[2];
    bool octWasOn = false;
    float eqNow[4] {};
    bool eqWasOn = false;
    std::atomic<float> *octOn, *octDry, *octDown, *octUp, *compOn, *compThresh, *compRatio, *compAttack,
                       *compRelease, *compMakeup, *odOn, *odDrive, *odTone, *odLevel,
                       *peqOn, *peqLow, *peqMid, *peqFreq, *peqHigh;
};