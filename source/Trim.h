#pragma once
#include <juce_core/juce_core.h>
// Plays Modern at the same loudness as Cream. Measured with a real guitar take through both, so it follows Volume, Bass and the input in use.
// It's only a volume change: nothing here reacts to the playing.
namespace trim {
static constexpr double bassAt[] = { 0, 2.5, 5, 10 };
static constexpr double dB[2][4][10] = {      // [Bass or Rhythm input][Bass knob][Volume 1 to 10]
    { { -1.77, -1.73, -1.15, -0.71, -0.44, -0.06, 0.33, 0.63, 0.89, 0.95 },
      { -0.18, -0.13, -0.11, -0.16, -0.09, 0.22, 0.56, 0.82, 1.04, 1.06 },
      { 0.97, 0.97, 0.45, 0.13, 0.11, 0.38, 0.68, 0.91, 1.11, 1.10 },
      { 1.71, 1.63, 0.74, 0.29, 0.22, 0.47, 0.75, 0.96, 1.15, 1.12 } },
    { { -1.59, -1.61, -1.64, -1.63, -1.33, -0.90, -0.66, -0.49, -0.17, 0.54 },
      { -0.02, -0.03, -0.04, -0.02, 0.05, -0.02, -0.12, -0.10, 0.16, 0.81 },
      { 1.13, 1.10, 1.10, 1.11, 0.87, 0.41, 0.18, 0.12, 0.34, 0.96 },
      { 1.81, 1.81, 1.83, 1.80, 1.31, 0.68, 0.35, 0.25, 0.45, 1.04 } } };
inline double modern (double volume, double bass, bool rhythm) {
    const double v = juce::jlimit (0.0, 9.0, volume - 1); const int i = std::min (8, (int) v); const double f = v - i; int b = 0; while (b < 2 && bass > bassAt[b + 1]) ++b; const double g = juce::jlimit (0.0, 1.0, (bass - bassAt[b]) / (bassAt[b + 1] - bassAt[b]));
    const auto& t = dB[rhythm ? 1 : 0]; auto row = [&] (int q) { return t[q][i] + f * (t[q][i + 1] - t[q][i]); }; return row (b) + g * (row (b + 1) - row (b));
}
}
