#pragma once

struct Voicing
{
    float g1, g2, g3;            // κέρδος σταδίων (dB)
    float hp1, hp2, hp3;         // high-pass πριν από κάθε στάδιο (Hz)
    float lp1, lp2;              // low-pass μετά τα στάδια 1, 2 (Hz)
    float low, mid, high, pres, res;  // βασικό EQ (dB)
    float outDb;
    int stages;
};

// Όνομα	Τι κάνει	Lead
// g1	Gain 1ου σταδίου (dB). Το αλλάζει και το knob Pre Gain.	14.77
// g2	Gain 2ου σταδίου (dB)	40.03
// g3	Gain 3ου σταδίου (dB)	19.17
// hp1	Κόβει χαμηλά πριν το 1ο στάδιο (Hz). Το αλλάζει το knob Tight.	92.1
// hp2	Κόβει χαμηλά πριν το 2ο στάδιο (Hz)	396.1
// hp3	Κόβει χαμηλά πριν το 3ο στάδιο (Hz)	30
// lp1	Κόβει υψηλά πριν το 2ο στάδιο (Hz)	3355
// lp2	Κόβει υψηλά πριν το 3ο στάδιο (Hz)	3013
// low	EQ χαμηλών, από τα 110 Hz και κάτω (dB)	10.40
// mid	EQ μεσαίων γύρω στα 500 Hz (dB)	−11.11
// high	EQ υψηλών, από τα 2.2 kHz και πάνω (dB)	−1.31
// pres	Presence, από τα 4.5 kHz και πάνω (dB)	6.94
// res	Resonance, πολύ χαμηλά, γύρω στα 90 Hz και κάτω (dB)	−3.91
// outDb	Τελική ένταση του καναλιού (dB)	−18.09
// stages	Πόσα στάδια gain χρησιμοποιούνται	3

// ===== Κόψιμο σκληρών συχνοτήτων (ανά κανάλι) =====
inline constexpr double harshFreq = 6500.0;  // Hz: ποια συχνότητα κόβεται
inline constexpr double harshQ    = 1.2;     // μεγαλύτερο = πιο στενό κόψιμο
// dB ανά κανάλι { Clean, Crunch, Lead }: πιο αρνητικό = πιο πολύ κόψιμο, 0 = κλειστό
inline constexpr double harshDb[3] { -4.0, -4.0, -4.0 };

inline constexpr Voicing voicing[3]
{
    // g1     g2      g3      hp1    hp2     hp3     lp1      lp2        low      mid      high   pres    res    outDB    Stages
    { 10.0f,  0.0f,   0.0f,   60.0f, 488.0f,  30.0f,  12000.0f, 12000.0f, 3.0f,   2.0f,   5.0f,  10.0f,   2.0f,  -0.0f,  1 },              // Clean
    { 14.8f,  37.0f,  14.0f,  72.0f, 340.0f, 30.0f,  4500.0f,  4000.0f,  6.0f,   -8.0f,   -1.0f,  5.0f,   0.0f,  -18.5f,  3 },             // Crunch
    { 14.77f, 40.03f, 19.17f, 72.0f, 396.1f, 30.0f,  3355.0f,  3013.0f,  10.40f, -10.0f,  -1.31f, 6.4f,  -3.91f, -18.09f, 3 }             // Lead (fitted)
};