// How much of one processor core the amp itself needs at 192 kHz, for comparing compilers and settings. Build with source/Engine.cpp (the true circuit) or source/Realtime.cpp
#include "../source/Engine.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <vector>
int main() {
    const double fs = 192000; double check = 0, worst = 0, sum = 0; int n = 0;
    for (int circuit = 0; circuit < 3; ++circuit) for (double vol : { .4, .7, 1.0 }) {
        TrueEngine e; e.prepare (fs, { vol, .5, .5, 0, circuit }); std::vector<float> b ((size_t) fs);
        for (size_t i = 0; i < b.size(); ++i) { const double t = (double) i / fs; b[i] = (float) ((std::sin (t * 517.7) + std::sin (t * 776.) + std::sin (t * 1035.5)) * .35 * std::exp (-t * 2)); }
        const auto t0 = std::chrono::steady_clock::now(); for (size_t i = 0; i < b.size(); i += 256) e.process (b.data() + i, 256);
        const double p = 100 * std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count(); worst = std::max (worst, p); sum += p; ++n; for (float v : b) check += v * v;
    }
    std::printf ("average %5.1f%%  worst %5.1f%%   (check %.6f)\n", sum / n, worst, check);
}
