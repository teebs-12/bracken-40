#pragma once
// The tuner: the guitar's pitch, read straight from the input jack (before the amp), shown full-window over the skin.
// Pitch is found with YIN (de Cheveigné and Kawahara, 2002) on about 85 ms of signal, around 20 times a second.
// The reference pitch (A4) can be anything from 400 to 480 Hz: 440 is the usual standard, and 432 and 444 have a button each.
#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>
#include <vector>

namespace tuner {
constexpr float lowestA4 = 400, highestA4 = 480;
struct Reading { float hz = 0, clarity = 0; };

// x: n samples at rate sr. Finds the period with YIN; returns hz 0 when there's no clear note
inline Reading detect (const float* x, int n, double sr) {
    double e = 0; for (int i = 0; i < n; ++i) e += (double) x[i] * x[i]; if (n < 64 || std::sqrt (e / n) < 2e-4) return {};      // quieter than about -74 dBFS: nothing to read
    const int tmin = std::max (2, (int) (sr / 1400)), tmax = std::min (n / 2, (int) (sr / 38)), w = n - tmax; if (tmax <= tmin + 2) return {};
    std::vector<float> d ((size_t) tmax + 2, 1.f); double run = 0;
    for (int t = 1; t <= tmax + 1 && t < n - w; ++t) { double s = 0; for (int j = 0; j < w; ++j) { const double v = x[j] - x[j + t]; s += v * v; } run += s; d[(size_t) t] = run > 0 ? (float) (s * t / run) : 1.f; }
    int best = -1;
    for (int t = tmin; t <= tmax; ++t) if (d[(size_t) t] < .12f) { while (t + 1 <= tmax && d[(size_t) t + 1] < d[(size_t) t]) ++t; best = t; break; }
    if (best < 0) { float m = 2; for (int t = tmin; t <= tmax; ++t) if (d[(size_t) t] < m) { m = d[(size_t) t]; best = t; } if (m > .3f) return {}; }
    float tau = (float) best; if (best > 1 && best < tmax) { const float a = d[(size_t) best - 1], b = d[(size_t) best], c = d[(size_t) best + 1], den = a - 2 * b + c; if (std::abs (den) > 1e-9f) tau += .5f * (a - c) / den; }
    return { (float) (sr / tau), 1.f - d[(size_t) best] };
}

struct Note { juce::String name; int octave = 0; float cents = 0; };
inline Note noteFor (float hz, float a4) {
    static const char* names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    const double m = 69 + 12 * std::log2 (hz / a4); const int k = (int) std::lround (m); return { names[((k % 12) + 12) % 12], k / 12 - 1, (float) ((m - k) * 100) };
}
}
