// Real-time cost of the amp, buffer by buffer: the worst buffer matters more than the average, because one late buffer is a crackle.
// Usage: bench <guitar.wav (16-bit)> [more.wav...]    Needs only source/Engine.cpp
// Prints, for each setting, the average, 99th-percentile and worst buffer as a share of that buffer's time at 48 kHz.
#include "../source/Engine.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <vector>

static std::vector<float> readWav (const char* path) {        // plain 16-bit PCM, any channel count; returns the first channel
    std::ifstream f (path, std::ios::binary); std::vector<char> d ((std::istreambuf_iterator<char> (f)), {}); std::vector<float> out;
    int ch = 1; for (size_t p = 12; p + 8 <= d.size();) {
        uint32_t len; std::memcpy (&len, &d[p + 4], 4);
        if (! std::memcmp (&d[p], "fmt ", 4)) { int16_t c; std::memcpy (&c, &d[p + 10], 2); ch = c; }
        if (! std::memcmp (&d[p], "data", 4)) { const size_t n = std::min<size_t> (len, d.size() - p - 8) / (2 * ch); for (size_t i = 0; i < n; ++i) { int16_t s; std::memcpy (&s, &d[p + 8 + i * 2 * ch], 2); out.push_back (s / 32768.f); } break; }
        p += 8 + len + (len & 1);
    }
    return out;
}

int main (int argc, char** argv) {
    if (argc < 2) { std::printf ("usage: bench <guitar.wav>...\n"); return 2; }
    const double base = 48000; const char* names[] = { "Vintage", "Cream", "Modern" };
    std::printf ("%-28s %-6s %7s %6s %7s %7s %7s\n", "file, circuit, volume", "over", "buffer", "avg%", "p99%", "worst%", "fails");
    for (int a = 1; a < argc; ++a) {
        const auto dry = readWav (argv[a]); if (dry.empty()) { std::printf ("can't read %s\n", argv[a]); return 1; }
        const char* name = std::strrchr (argv[a], '/'); name = name ? name + 1 : argv[a];
        for (int factor : { 2, 4 }) {
            // upsample by holding and smoothing: good enough for timing, which is all this measures
            std::vector<float> up (dry.size() * factor); for (size_t i = 0; i < up.size(); ++i) { const double t = (double) i / factor; const size_t k = (size_t) t; const double f = t - k; up[i] = 2.5f * (float) ((1 - f) * dry[k] + f * dry[std::min (k + 1, dry.size() - 1)]); }
            for (int circuit = 0; circuit < 3; ++circuit) for (double vol : { .5, .91 }) for (int buffer : { 64, 128, 512 }) {
                TrueEngine e; e.prepare (base * factor, { vol, .5, .5, 0, circuit }); std::vector<float> b = up; std::vector<double> ms;
                const int chunk = 64 * factor, hostN = buffer * factor;
                for (size_t pos = 0; pos + hostN <= b.size(); pos += hostN) {
                    const auto t0 = std::chrono::steady_clock::now();
                    for (int i = 0; i < hostN; i += chunk) e.process (b.data() + pos + i, chunk);
                    ms.push_back (std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t0).count());
                }
                const double deadline = 1000.0 * buffer / base; double sum = 0; for (double m : ms) sum += m;
                auto sorted = ms; std::sort (sorted.begin(), sorted.end()); const double p99 = sorted[(size_t) (sorted.size() * .99)], worst = sorted.back();
                char label[64]; std::snprintf (label, sizeof label, "%.18s %s %.1f", name, names[circuit], vol * 10);
                std::printf ("%-28s %-6dx %7d %6.1f %7.1f %7.1f %7d\n", label, factor, buffer, 100 * sum / ms.size() / deadline, 100 * p99 / deadline, 100 * worst / deadline, e.failures());
            }
        }
    }
}
