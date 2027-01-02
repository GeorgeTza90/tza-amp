#pragma once

// Voicings fitted πάνω σε δείγματα ενισχυτή του George (σκέτο amp, χωρίς καμπίνα, knobs στη μέση).

struct MatchBand { float freq, db, q; };

struct Voicing
{
    float g1, g2, g3;                  // κέρδος σταδίων (dB)
    float hp1, hp2, hp3;               // high-pass πριν από κάθε στάδιο (Hz)
    float lp1, lp2;                    // low-pass μετά τα στάδια 1, 2 (Hz)
    float low, mid, high, pres, res;   // βασικό EQ (dB)
    float outDb;                       // τελική ένταση (dB)
    int stages;                        // στάδια gain
    float outHp, outLp;                // όρια συχνοτήτων εξόδου (Hz)
    MatchBand match[6];                // διορθωτικό EQ: Hz, dB, Q
};

// Όνομα	Τι κάνει	Lead
// g1	Gain 1ου σταδίου (dB). Το αλλάζει και το knob Pre Gain.	17.09
// g2	Gain 2ου σταδίου (dB)	20.03
// g3	Gain 3ου σταδίου (dB)	29.74
// hp1	Κόβει χαμηλά πριν το 1ο στάδιο (Hz). Το αλλάζει το knob Tight.	33.08
// hp2	Κόβει χαμηλά πριν το 2ο στάδιο (Hz)	386.64
// hp3	Κόβει χαμηλά πριν το 3ο στάδιο (Hz)	30
// lp1	Κόβει υψηλά πριν το 2ο στάδιο (Hz)	4424.23
// lp2	Κόβει υψηλά πριν το 3ο στάδιο (Hz)	3139.76
// low	EQ χαμηλών, από τα 110 Hz και κάτω (dB)	3.92
// mid	EQ μεσαίων γύρω στα 500 Hz (dB)	−0.45
// high	EQ υψηλών, από τα 2.2 kHz και πάνω (dB)	16.00
// pres	Presence, από τα 4.5 kHz και πάνω (dB)	15.00
// res	Resonance, πολύ χαμηλά, γύρω στα 90 Hz και κάτω (dB)	13.97
// outDb	Τελική ένταση του καναλιού (dB)	−18.63
// stages	Πόσα στάδια gain χρησιμοποιούνται	3
// outHp	Κόβει χαμηλά στην έξοδο (Hz)	21.90
// outLp	Κόβει υψηλά στην έξοδο (Hz)	20000.00
// match	6 διορθωτικά EQ { Hz, dB, Q } για να πλησιάζει τα δείγματα	βλ. πίνακα κάτω

// ===== Κόψιμο σκληρών συχνοτήτων (ανά κανάλι) =====
inline constexpr double harshFreq = 6500.0;  // Hz: ποια συχνότητα κόβεται
inline constexpr double harshQ    = 1.2;     // μεγαλύτερο = πιο στενό κόψιμο
// dB ανά κανάλι: πιο αρνητικό = πιο πολύ κόψιμο, 0 = κλειστό
inline constexpr double harshDb[3] { -4.0, -4.0, -4.0 };  // Clean, Crunch, Lead

inline constexpr Voicing voicing[3]
{
    // Clean
    //g1         g2         g3         hp1        hp2        hp3        lp1        lp2        low        mid        high       pres       res        outDb      stages
    { 5.73f,     0.00f,     0.00f,     53.79f,    487.75f,   30.00f,    11993.79f, 11993.79f, 4.02f,     -2.77f,    4.36f,     4.26f,     2.88f,     0.00f,     1,
      //outHp    outLp
      48.43f, 13479.92f,
      //match: { Hz, dB, Q } x 6
      { { 133.06f, -0.19f, 1.08f }, { 275.84f, -1.20f, 0.77f }, { 811.60f, -2.75f, 0.98f }, { 1392.95f, -3.13f, 0.95f }, { 2758.93f, -3.24f, 1.00f }, { 4762.58f, 0.54f, 0.96f } } },

    // Crunch
    //g1         g2         g3         hp1        hp2        hp3        lp1        lp2        low        mid        high       pres       res        outDb      stages
    { 12.91f,    26.68f,    24.02f,    56.61f,    445.97f,   30.00f,    6694.52f,  7085.28f,  7.22f,     -1.07f,    12.50f,    9.21f,     8.77f,     -24.82f,   3,
      //outHp    outLp
      24.89f, 19998.42f,
      //match: { Hz, dB, Q } x 6
      { { 121.57f, 7.49f, 0.86f }, { 282.23f, -0.76f, 1.74f }, { 449.34f, -2.75f, 1.24f }, { 1286.32f, 4.09f, 0.78f }, { 3434.81f, -1.69f, 1.86f }, { 7181.31f, -7.47f, 0.55f } } },

    // Lead
    //g1         g2         g3         hp1        hp2        hp3        lp1        lp2        low        mid        high       pres       res        outDb      stages
    { 17.09f,    20.03f,    29.74f,    33.08f,    386.64f,   30.00f,    4424.23f,  3139.76f,  3.92f,     -0.45f,    16.00f,    15.00f,    13.97f,    -26.63f,   3,
      //outHp    outLp
      21.90f, 20000.00f,
      //match: { Hz, dB, Q } x 6+-
      { { 102.35f, 5.36f, 1.91f }, { 167.93f, 9.02f, 0.81f }, { 619.79f, 0.62f, 3.33f }, { 1208.63f, 5.70f, 0.84f }, { 3935.21f, -3.25f, 1.52f }, { 8100.00f, -9.28f, 0.72f } } }
};