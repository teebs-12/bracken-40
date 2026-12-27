// Speed of the real-time engine, buffer by buffer, with made-up weights (speed doesn't depend on the values).
#include "../source/Student.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <random>
#include <vector>
template <int H> static void run() {
    static student::GRU<H, 5> g; std::mt19937 rng (1); std::normal_distribution<float> d (0, .2f);
    for (auto& v : g.wx) v = d (rng); for (auto& r : g.wc) for (auto& v : r) v = d (rng); for (auto& r : g.whT) for (auto& v : r) v = d (rng); for (auto& v : g.wo) v = d (rng);
    const float knobs[5] = { .5f, .5f, .5f, 0, .8f }; g.setKnobs (knobs);
    const int fs = 48000, secs = 20; std::vector<float> x ((size_t) fs * secs); for (size_t i = 0; i < x.size(); ++i) x[i] = .5f * std::sin (i * .05f) * std::exp (-(float) (i % fs) / fs * 3);
    for (int buffer : { 64, 128, 512 }) {
        std::vector<double> ms; double sink = 0;
        for (size_t pos = 0; pos + buffer <= x.size(); pos += buffer) { const auto t0 = std::chrono::steady_clock::now(); for (int i = 0; i < buffer; ++i) sink += g.step (x[pos + i]); ms.push_back (std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t0).count()); }
        std::sort (ms.begin(), ms.end()); double sum = 0; for (double m : ms) sum += m; const double dl = 1000.0 * buffer / fs;
        std::printf ("GRU %3d at 48 kHz, buffer %4d:  avg %5.2f%%  p99 %5.2f%%  worst %6.2f%%   (%g)\n", H, buffer, 100 * sum / ms.size() / dl, 100 * ms[(size_t) (ms.size() * .99)] / dl, 100 * ms.back() / dl, sink > 1e30 ? 1.0 : 0.0);
    }
}
int main() { run<32>(); run<48>(); run<64>(); run<96>(); }
