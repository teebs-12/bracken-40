#pragma once
// The real-time engine: a small recurrent network (GRU) that learned the true circuit's sound.
// The same equations as PyTorch's torch.nn.GRU with one layer, followed by one linear output.
// Inputs per sample: the guitar in volts, and the knobs. A knob change glides in over the next block, sample by sample:
// a step, even a tiny one, repeated every block while a knob turns, would buzz in silence.
// Cost is the same for every sample, loud or quiet, so there are no spikes.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <vector>

namespace student {
template <int H, int NC>        // H hidden units, NC knob inputs
struct GRU {
    // weights, row-major as PyTorch stores them: rows 0..H-1 reset gate, H..2H-1 update gate, 2H..3H-1 new gate
    alignas (32) float wx[3 * H] {};            // weight from the guitar input (column 0 of weight_ih)
    alignas (32) float wc[3 * H][NC] {};        // weights from the knob inputs
    alignas (32) float bi[3 * H] {}, bh[3 * H] {};
    alignas (32) float whT[H][3 * H] {};        // weight_hh, transposed so each hidden value multiplies a contiguous row
    alignas (32) float wo[H] {}; float bo = 0;
    alignas (32) float knob[3 * H] {}, knobTo[3 * H] {};    // the knobs' share of each gate: now, and where it's gliding to
    // The state, kept for the last few samples. At 48 kHz the network looks back one sample, as it was trained.
    // At a higher rate it looks back further, by the same time (Carson, Valimaki and Wright 2024), so it sounds the same at 96 kHz or oversampled
    static constexpr int keep = 8; alignas (32) float hist[keep][H] {}; int at = 0; float back = 1; int whole = 1; float part = 0;

    void setKnobs (const float* c) { for (int r = 0; r < 3 * H; ++r) { float s = bi[r]; for (int k = 0; k < NC; ++k) s += wc[r][k] * c[k]; knobTo[r] = s; } }
    void knobsNow() { std::memcpy (knob, knobTo, sizeof knob); }
    void setRate (double rate) { back = (float) std::clamp (rate / 48000.0, 1.0, keep - 2.0); whole = (int) back; part = back - (float) whole; }
    void reset() { std::memset (hist, 0, sizeof hist); }
    static inline float sigm (float x) { return 1.f / (1.f + std::exp (-x)); }
    inline float step (float x) {
        const float* hp = hist[(at - whole + 1 + keep) % keep]; alignas (32) float mix[H];          // the state 'back' samples ago (whole samples, then a share of one more)
        if (part > 1e-4f) { const float* h2 = hist[(at - whole + keep) % keep]; for (int j = 0; j < H; ++j) mix[j] = hp[j] + part * (h2[j] - hp[j]); hp = mix; }
        alignas (32) float g[3 * H];                                     // hidden-to-hidden part of all three gates
        for (int r = 0; r < 3 * H; ++r) g[r] = bh[r];
        for (int j = 0; j < H; ++j) { const float hj = hp[j]; const float* w = whT[j]; for (int r = 0; r < 3 * H; ++r) g[r] += w[r] * hj; }
        at = (at + 1) % keep; float* h = hist[at]; float y = bo;
        for (int i = 0; i < H; ++i) {
            const float r = sigm (knob[i] + wx[i] * x + g[i]);
            const float z = sigm (knob[H + i] + wx[H + i] * x + g[H + i]);
            const float n = std::tanh (knob[2 * H + i] + wx[2 * H + i] * x + r * g[2 * H + i]);
            h[i] = (1.f - z) * n + z * hp[i]; y += wo[i] * h[i];
        }
        return y;
    }
};

// One trained model: the GRU, plus a tiny side network that turns the knobs into an overall output gain.
// M is a struct of numbers made by model/export_cpp.py.
struct Base { virtual ~Base() = default; virtual void setKnobs (double volume, double treble, double bass, double rhythm) = 0; virtual void setRate (double) = 0; virtual void reset() = 0; virtual void settle() = 0; virtual float restOut() const = 0; virtual void process (float* s, int n) = 0; };
template <class M> struct Model final : Base {
    GRU<M::H, M::NC> g; float outGain = 1;
    Model() {
        for (int r = 0; r < 3 * M::H; ++r) { g.wx[r] = M::wx[r]; g.bi[r] = M::bi[r]; g.bh[r] = M::bh[r]; for (int k = 0; k < M::NC; ++k) g.wc[r][k] = M::wc[r * M::NC + k]; }
        for (int j = 0; j < M::H; ++j) { g.wo[j] = M::wo[j]; for (int r = 0; r < 3 * M::H; ++r) g.whT[j][r] = M::whT[j * 3 * M::H + r]; }
        g.bo = M::bo;
    }
    // volume, treble, bass 0..1; rhythm 0 or 1. The same features the model was trained with
    void setKnobs (double volume, double treble, double bass, double rhythm) override {
        const float c[5] = { (float) volume, (float) treble, (float) bass, (float) rhythm, (float) (std::log10 (volume + .01) / 2 + 1) };
        g.setKnobs (c); float s = M::g1b; for (int i = 0; i < M::G1; ++i) { float a = M::g0b[i]; for (int k = 0; k < M::NC; ++k) a += M::g0w[i * M::NC + k] * c[k]; s += M::g1w[i] * std::tanh (a); }
        gainTo = std::exp (s) * M::outScale; if (first) { g.knobsNow(); outGain = gainTo; first = false; } else gliding = true;
        if (c[0] != last[0] || c[1] != last[1] || c[2] != last[2] || c[3] != last[3]) { knobsMoved = true; still = false; std::copy_n (c, 4, last); }
    }
    float last[4] { -1, -1, -1, -1 }, gainTo = 1; bool first = true, gliding = false;
    // Resting: with silence in, the network settles to a still state. Once it's there, silence costs nothing,
    // and a reset puts it back there (not at zero), so it starts a note exactly as a fresh copy would
    static constexpr float stillBelow = 3e-6f;      // state change per step that counts as still: the output then moves by under -110 dB
    bool still = false, haveRest = false, knobsMoved = true; float restY = 0; alignas (32) float rest[M::H] {};
    // how much the state still moves: against the state one step back in the same chain (at 96 kHz the network looks back two samples)
    float settledness() const { const float* a = g.hist[g.at]; const float* b = g.hist[(g.at + g.keep - g.whole) % g.keep]; float d = 0; for (int j = 0; j < M::H; ++j) d = std::max (d, std::abs (a[j] - b[j])); return d; }
    void reset() override { if (haveRest) { for (auto& h : g.hist) std::memcpy (h, rest, sizeof rest); still = ! knobsMoved; } else { g.reset(); still = false; } }
    void settle() override { float z[256]; for (int k = 0; k < 400 * g.whole && ! still; ++k) { std::fill (z, z + 256, 0.f); process (z, 256); } }   // at most 2 seconds of silence (it settles in well under that)
    void setRate (double r) override { g.setRate (r); haveRest = false; }
    float restOut() const override { return still ? restY : 0.f; }
    float process (float volts) { return g.step (volts * M::inScaleVolts) * outGain; }     // volts at the jack in, speaker volts out
    void process (float* s, int n) override {
        bool silent = true; for (int i = 0; i < n; ++i) silent &= std::abs (s[i]) < 1e-9f;
        if (silent && still) { std::fill (s, s + n, restY); return; }
        if (gliding && n > 0) {         // the knobs glide to their new values across this block
            alignas (32) float dk[3 * M::H]; const float inv = 1.f / (float) n, dg = (gainTo - outGain) * inv;
            for (int r = 0; r < 3 * M::H; ++r) dk[r] = (g.knobTo[r] - g.knob[r]) * inv;
            for (int i = 0; i < n; ++i) { for (int r = 0; r < 3 * M::H; ++r) g.knob[r] += dk[r]; outGain += dg; s[i] = process (s[i]); }
            g.knobsNow(); outGain = gainTo; gliding = false;
        } else for (int i = 0; i < n; ++i) s[i] = process (s[i]);
        if (! silent) { still = false; return; }
        if (settledness() < stillBelow) { still = true; restY = s[n - 1]; std::memcpy (rest, g.hist[g.at], sizeof rest); haveRest = true; knobsMoved = false; }
    }
};
}
