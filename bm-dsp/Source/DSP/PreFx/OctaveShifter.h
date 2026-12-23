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