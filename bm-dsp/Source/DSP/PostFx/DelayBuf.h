#pragma once
#include <algorithm>
#include <vector>

// Απλή γραμμή καθυστέρησης με κλασματική ανάγνωση
struct DelayBuf
{
    std::vector<float> b;
    int w = 0;
    void prepare (double samples) { b.assign ((size_t) samples + 4, 0.0f); w = 0; }
    void reset() { std::fill (b.begin(), b.end(), 0.0f); }
    void push (float x) noexcept { b[(size_t) w] = x; if (++w == (int) b.size()) w = 0; }
    float read (float d) const noexcept   // d >= 1
    {
        const int size = (int) b.size();
        const int i = (int) d;
        const float f = d - (float) i;
        int a = w - i; if (a < 0) a += size;
        int c = a - 1; if (c < 0) c += size;
        return b[(size_t) a] + f * (b[(size_t) c] - b[(size_t) a]);
    }
};