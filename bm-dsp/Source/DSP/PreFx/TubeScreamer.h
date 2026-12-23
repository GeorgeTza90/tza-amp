#pragma once
#include "../../Dsp.h"
#include <algorithm>
#include <cmath>

// Tube Screamer (TS808 / TS9): στάδιο clipping + κύκλωμα Tone. Mono.
// Η process() δέχεται και δίνει "Volt", στο oversampled sample rate.
struct TubeScreamer
{
    void prepare (double rate)
    {
        fs = rate;
        // Rg = 4.7k + Cg = 47nF (720 Hz)
        const double w = std::tan (3.14159265358979 / (4700.0 * 0.047e-6 * 2.0 * 3.14159265358979 * fs));
        hpG = w / (1.0 + w);
        k = 1.0 / (fs * 51.0e-12);          // T / C για τον πυκνωτή 51pF
        reset();
        setControls (5.0f, 5.0f);
    }

    void reset() { hpS = 0.0; v = 0.0; tone.reset(); }

    // drive, toneKnob: 0..10
    void setControls (float drive, float toneKnob)
    {
        const double d = drive / 10.0;
        rf = 51000.0 + 500000.0 * d * d;    // προσέγγιση της καμπύλης του pot

        // Ακριβής συνάρτηση μεταφοράς του κυκλώματος Tone (ιδανικός op-amp)
        const double a = std::clamp (toneKnob / 10.0, 0.01, 0.99);
        const double R1 = 1000.0, C1 = 0.22e-6, Cs = 0.22e-6, Rs = 220.0, Rfb = 1000.0, pot = 20000.0;
        const double g0 = 1.0 / R1 + 1.0 / 10000.0;
        const double T  = Cs * (Rs + a * (1.0 - a) * pot);
        const double b0 = 1.0 / R1, b1 = (T + a * Rfb * Cs) / R1;
        const double a0 = g0, a1 = g0 * T + C1 + (1.0 - a) * Cs, a2 = C1 * T;

        const double c = 2.0 * fs, n = a0 + a1 * c + a2 * c * c;   // bilinear
        tone.b0 = (float) ((b0 + b1 * c) / n);
        tone.b1 = (float) (2.0 * b0 / n);
        tone.b2 = (float) ((b0 - b1 * c) / n);
        tone.a1 = (float) ((2.0 * a0 - 2.0 * a2 * c * c) / n);
        tone.a2 = (float) ((a0 - a1 * c + a2 * c * c) / n);
    }

    float process (float vin) noexcept
    {
        // Ρεύμα μέσα από Rg + Cg
        const double t = (vin - hpS) * hpG;
        const double lp = t + hpS;
        hpS = lp + t;
        const double i = (vin - lp) / 4700.0;

        // Feedback: C dv/dt = i - v/Rf - 2 Is sinh(v / nVt)   (δίοδοι 1N914)
        const double Is = 2.52e-9, nVt = 1.752 * 0.02585;
        const double lin = 1.0 + k / rf, dio = 2.0 * k * Is, rhs = v + k * i;
        const double mag = std::abs (rhs);
        double y = std::copysign (std::min (mag / lin, nVt * std::asinh (mag / dio)), rhs);
        for (int it = 0; it < 4; ++it)      // Newton
        {
            const double e = std::exp (y / nVt), ei = 1.0 / e;
            const double f  = lin * y + dio * 0.5 * (e - ei) - rhs;
            const double df = lin + dio * 0.5 * (e + ei) / nVt;
            y -= f / df;
        }
        v = y;

        return tone.process (vin + (float) v, 0);
    }

    Biquad tone;
    double fs = 192000.0, hpG = 0, hpS = 0, k = 0, rf = 131000.0, v = 0;
};