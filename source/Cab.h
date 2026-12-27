#pragma once
#include <juce_dsp/juce_dsp.h>
#include <juce_audio_formats/juce_audio_formats.h>
// Building the impulse response that the cab section plays: your files, or a basic built-in shape
namespace cab {
using Buffer = juce::AudioBuffer<float>;
struct IR { Buffer audio; double rate = 0; bool ok() const { return audio.getNumSamples() > 0; } };

inline IR read (juce::AudioFormatReader* reader) {
    IR ir; if (auto r = std::unique_ptr<juce::AudioFormatReader> (reader)) {
        const int n = (int) std::min<juce::int64> (r->lengthInSamples, (juce::int64) (r->sampleRate * 3.0)); if (n < 8) return ir;
        ir.audio.setSize (juce::jlimit (1, 2, (int) r->numChannels), n); ir.rate = r->sampleRate; r->read (&ir.audio, 0, n, 0, true, true);
        if (ir.audio.getMagnitude (0, n) < 1e-7f) ir.audio.setSize (0, 0);
    }
    return ir;
}
inline IR read (const juce::File& f) { juce::AudioFormatManager m; m.registerBasicFormats(); return read (m.createReaderFor (f)); }
inline IR read (const void* d, size_t n) { juce::AudioFormatManager m; m.registerBasicFormats(); return read (m.createReaderFor (std::make_unique<juce::MemoryInputStream> (d, n, false))); }
// Windowed-sinc sample rate conversion that keeps the sound and the level the same
inline Buffer resample (const IR& in, double rate) {
    if (std::abs (in.rate - rate) < .5) return in.audio;
    const double ratio = in.rate / rate, cut = std::min (1.0, 1.0 / ratio) * .985; const int half = (int) std::ceil (48 / cut), n = in.audio.getNumSamples(), len = (int) std::ceil (n / ratio);
    Buffer out (in.audio.getNumChannels(), len);
    for (int c = 0; c < out.getNumChannels(); ++c) { const float* s = in.audio.getReadPointer (c); for (int i = 0; i < len; ++i) {
        const double t = i * ratio; const int m = (int) std::floor (t); double y = 0;
        for (int k = std::max (0, m - half); k <= std::min (n - 1, m + half); ++k) { const double x = t - k, w = x / (half + 1.0), a = juce::MathConstants<double>::pi * x * cut; if (std::abs (w) < 1) y += s[k] * (std::abs (a) < 1e-9 ? 1.0 : std::sin (a) / a) * (.42 + .5 * std::cos (juce::MathConstants<double>::pi * w) + .08 * std::cos (2 * juce::MathConstants<double>::pi * w)); }
        out.setSample (c, i, (float) (y * cut * ratio)); } }         // ratio keeps the gain of a longer or shorter file equal
    return out;
}
// Loudness over the guitar's range, so every IR plays at about the same level
inline double level (const Buffer& b, double rate, int order = 15) {
    juce::dsp::FFT fft (order); const int N = 1 << order; std::vector<float> d ((size_t) N * 2); double sum = 0, wsum = 0;
    for (int c = 0; c < b.getNumChannels(); ++c) {
        std::fill (d.begin(), d.end(), 0.f); std::copy_n (b.getReadPointer (c), std::min (N, b.getNumSamples()), d.begin()); fft.performFrequencyOnlyForwardTransform (d.data());
        for (int k = 1; k < N / 2; ++k) { const double f = k * rate / N; if (f < 80 || f > 6000) continue; const double w = 1.0 / f; sum += w * d[(size_t) k] * d[(size_t) k]; wsum += w; }
    }
    return std::sqrt (sum / std::max (1e-30, wsum));
}
inline void normalise (Buffer& b, double rate) { const double l = level (b, rate); if (l > 1e-12) b.applyGain ((float) (1.0 / l)); }

// Basic closed 2x12, shaped from a data sheet for a vintage 12 inch speaker: about 40 Hz resonance, useful to about 5.5 kHz
inline Buffer builtInShape (double rate) {
    const int order = 14, N = 1 << order; juce::dsp::FFT fft (order); using C = std::complex<float>; std::vector<C> a ((size_t) N), b ((size_t) N);
    auto bump = [] (double f, double f0, double w, double db) { const double o = std::log2 (f / f0) / w; return db * std::exp (-o * o); };
    for (int k = 0; k <= N / 2; ++k) {
        const double f = std::max (4.0, k * rate / N); double db = -10 * std::log10 (1 + std::pow (62 / f, 4.0));
        db += bump (f, 105, .7, 2.5) + bump (f, 420, .8, -3.0) + bump (f, 1250, .45, 1.2) + bump (f, 2300, .5, 5.5) + bump (f, 3700, .35, 4.0) + bump (f, 3000, .12, -2.0) + bump (f, 4600, .12, -3.0);
        db -= 10 * std::log10 (1 + std::pow (f / 5300, 9.0)); db = std::max (db, -70.0);
        const float l = (float) (db * std::log (10.0) / 20); a[(size_t) k] = l; if (k > 0 && k < N / 2) a[(size_t) (N - k)] = l;
    }
    fft.perform (a.data(), b.data(), true);                                        // minimum phase through the cepstrum
    for (int i = 0; i < N; ++i) b[(size_t) i] *= (i == 0 || i == N / 2) ? 1.f : (i < N / 2 ? 2.f : 0.f);
    fft.perform (b.data(), a.data(), false); for (auto& z : a) z = std::exp (z); fft.perform (a.data(), b.data(), true);
    const int len = std::min (N / 2, (int) (rate * .12)); Buffer out (1, len); for (int i = 0; i < len; ++i) out.setSample (0, i, b[(size_t) i].real() * (i > len * 3 / 4 ? .5f + .5f * std::cos (juce::MathConstants<float>::pi * (i - len * 3 / 4) / (len / 4.f)) : 1.f));
    return out;
}
// Put B where it lines up best with A (up to 3 ms), flipped if it was recorded upside down, so blending never hollows out
inline void lineUp (const Buffer& a, Buffer& b, double rate) {
    const int n = std::min ({ (int) (rate * .03), a.getNumSamples(), b.getNumSamples() }), m = (int) (rate * .003); if (n < 32) return; const float* x = a.getReadPointer (0); const float* y = b.getReadPointer (0); double best = 0; int at = 0;
    for (int d = -m; d <= m; ++d) { double s = 0; for (int i = std::max (0, -d); i < n && i + d < n; ++i) if (i + d >= 0) s += x[i + d] * y[i]; if (std::abs (s) > std::abs (best)) { best = s; at = d; } }
    Buffer o (b.getNumChannels(), std::max (1, b.getNumSamples() + at)); o.clear();
    for (int c = 0; c < b.getNumChannels(); ++c) for (int i = 0; i < b.getNumSamples(); ++i) if (i + at >= 0 && i + at < o.getNumSamples()) o.setSample (c, i + at, b.getSample (c, i) * (best < 0 ? -1.f : 1.f));
    b = std::move (o);
}
// Two IRs made ready to blend: each at the right rate and level, and B lined up with A
inline std::pair<Buffer, Buffer> pair (const IR& A, const IR& B, double rate) {
    auto get = [&] (const IR& i) { auto b = resample (i, rate); normalise (b, rate); return b; }; auto a = get (A), b = get (B); lineUp (a, b, rate); return { std::move (a), std::move (b) };
}
inline Buffer blendOf (const Buffer& a, const Buffer& b, double blend) {
    const int ch = std::max (a.getNumChannels(), b.getNumChannels()), n = std::max (a.getNumSamples(), b.getNumSamples()); Buffer out (ch, n); out.clear();
    for (int c = 0; c < ch; ++c) { out.addFrom (c, 0, a, std::min (c, a.getNumChannels() - 1), 0, a.getNumSamples(), (float) (1 - blend)); out.addFrom (c, 0, b, std::min (c, b.getNumChannels() - 1), 0, b.getNumSamples(), (float) blend); }
    return out;
}
inline Buffer mix (const IR& A, const IR& B, double blend, double rate) {
    auto get = [&] (const IR& i) { auto b = resample (i, rate); normalise (b, rate); return b; }; Buffer out;
    if (A.ok() && B.ok()) { auto [a, b] = pair (A, B, rate); out = blendOf (a, b, blend); }
    else if (A.ok()) out = get (A); else if (B.ok()) out = get (B); else out = builtInShape (rate);
    normalise (out, rate); return out;
}
// The level of a blend squared is a quadratic in the blend (level is a weighted power spectrum), so three measurements give it everywhere.
// Playing a and b through their own convolutions times gain (t) = 1 / level is then exactly mix (A, B, t), and the blend can move freely.
struct BlendLevel { double p0 = 1, p1 = 1, x = 1;
    static BlendLevel of (const Buffer& a, const Buffer& b, double rate) { auto sq = [&] (double t) { const double l = level (blendOf (a, b, t), rate); return l * l; }; BlendLevel k; k.p0 = sq (0); k.p1 = sq (1); k.x = 2 * sq (.5) - .5 * (k.p0 + k.p1); return k; }
    double gain (double t) const { const double l2 = (1 - t) * (1 - t) * p0 + t * t * p1 + 2 * t * (1 - t) * x; return l2 > 1e-24 ? 1 / std::sqrt (l2) : 1; } };

// --- rooms: long files that go behind the cab sound
// The same conversion as above, but with the curve worked out once, because rooms are up to 3 seconds long
inline Buffer resampleLong (const IR& in, double rate) {
    if (std::abs (in.rate - rate) < .5) return in.audio;
    const double ratio = in.rate / rate, cut = std::min (1.0, 1.0 / ratio) * .985, pi = juce::MathConstants<double>::pi; const int half = (int) std::ceil (48 / cut), n = in.audio.getNumSamples(), len = (int) std::ceil (n / ratio), P = 512;
    std::vector<float> k ((size_t) ((half + 1) * P + 2)); for (size_t i = 0; i < k.size(); ++i) { const double x = i / (double) P, w = x / (half + 1.0), a = pi * x * cut; k[i] = w >= 1 ? 0.f : (float) ((a < 1e-9 ? 1.0 : std::sin (a) / a) * (.42 + .5 * std::cos (pi * w) + .08 * std::cos (2 * pi * w)) * cut * ratio); }
    Buffer out (in.audio.getNumChannels(), len);
    for (int c = 0; c < out.getNumChannels(); ++c) { const float* s = in.audio.getReadPointer (c); for (int i = 0; i < len; ++i) { const double t = i * ratio; const int m = (int) std::floor (t); double y = 0; for (int q = std::max (0, m - half + 1); q <= std::min (n - 1, m + half); ++q) { const double x = std::abs (t - q) * P; const size_t j = (size_t) x; const float f = (float) (x - j); y += s[q] * (k[j] + f * (k[j + 1] - k[j])); } out.setSample (c, i, (float) y); } }
    return out;
}
// If the file also holds the sound straight from the speaker (one strong spike at the start), fade past it: the dry amp already plays that part
inline bool removeDirect (Buffer& b, double rate) {
    const int n = b.getNumSamples(), ch = b.getNumChannels(); auto e = [&] (int from, int to) { double s = 0; for (int c = 0; c < ch; ++c) for (int i = std::max (0, from); i < std::min (n, to); ++i) s += (double) b.getSample (c, i) * b.getSample (c, i); return s; };
    const float pk = b.getMagnitude (0, n); int on = 0; while (on < n && ! [&] { for (int c = 0; c < ch; ++c) if (std::abs (b.getSample (c, on)) > .25f * pk) return true; return false; }()) ++on;
    const int before = (int) (rate * .001), after = (int) (rate * .002), fade = (int) (rate * .001); const double all = e (0, n), spike = e (on - before, on + after), rest = e (on + after + fade, n);
    if (spike < .25 * all || rest < .003 * all) return false;                  // already only the room, or a cab IR with no room in it
    for (int c = 0; c < ch; ++c) for (int i = 0; i < std::min (n, on + after + fade); ++i) b.setSample (c, i, i < on + after ? 0.f : b.getSample (c, i) * (.5f - .5f * std::cos (juce::MathConstants<float>::pi * (float) (i - on - after) / (float) fade)));
    return true;
}
inline Buffer room (const IR& in, double rate, bool clean) {
    IR r = in; if (! clean) removeDirect (r.audio, r.rate); const int n = r.audio.getNumSamples(), f = std::min (n / 4, (int) (r.rate * .02)); if (f > 0) r.audio.applyGainRamp (n - f, f, 1.f, 0.f);
    const double l = level (r.audio, r.rate, 17); if (l > 1e-12) r.audio.applyGain ((float) (1.0 / l)); return resampleLong (r, rate);      // every room at the same loudness
}
}
