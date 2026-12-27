// The real-time engine, behind the same controls as the true circuit (Engine.h).
// Three small networks, one per circuit, each trained to sound like the true circuit (see model/).
// Every sample costs the same, loud or quiet, so there are no spikes.
#include "Engine.h"
#include "Student.h"
#include "models/Vintage.h"
#include "models/Cream.h"
#include "models/Modern.h"
#include <algorithm>
#include <cmath>
#include <memory>

// Each circuit runs twice: once with the guitar, and once with silence in (its 'quiet' copy), and the quiet one is taken away.
// A network's resting output depends on the knobs, so turning a knob in silence made it hum on its way to the new
// resting point (the real amp's coupling capacitors don't let that through). The quiet copy hums exactly the same, so
// it cancels. With the knobs still, the quiet copy rests and costs almost nothing, and all it takes away is a steady level.
struct Engine::Impl {
    static std::unique_ptr<student::Base> make (int k) { if (k == 0) return std::make_unique<student::Model<model_Vintage>>(); if (k == 1) return std::make_unique<student::Model<model_Cream>>(); return std::make_unique<student::Model<model_Modern>>(); }
    std::unique_ptr<student::Base> nets[3] { make (0), make (1), make (2) }, quiet[3] { make (0), make (1), make (2) };
    Controls now; int on = 1, fading = -1, left = 0, fadeLength = 1920; double rate = 48000; float spare[4096], zero[4096];
    void run (int k, float* a, int n) {       // circuit k: the guitar's path minus the quiet copy
        for (int done = 0; done < n;) { const int c = std::min (n - done, (int) std::size (zero)); std::fill_n (zero, c, 0.f); quiet[k]->process (zero, c); nets[k]->process (a + done, c); for (int i = 0; i < c; ++i) a[done + i] -= zero[i]; done += c; }
    }
    struct DC { float x1 = 0, y1 = 0, a = .9995f; float run (float x) { const float y = x - x1 + a * y1; x1 = x; y1 = y; return y; } } dc;     // the output transformer passes no DC: neither does this
    void knobs (int k, const Controls& c) { for (auto* n : { nets[k].get(), quiet[k].get() }) n->setKnobs (c.volume, c.treble, c.bass, c.rhythm); }
    void startDC() { dc = {}; dc.a = (float) std::exp (-2 * 3.14159265 * 5 / rate); dc.x1 = nets[on]->restOut() - quiet[on]->restOut(); }      // starts from the resting level, so a reset is silent at once
};
Engine::Engine() : impl (std::make_unique<Impl>()) {}
Engine::~Engine() = default;
void Engine::prepare (double fs, const Controls& c) {
    auto& m = *impl; m.rate = fs; m.now = c; m.on = std::clamp (c.circuit, 0, 2); m.fading = -1; m.fadeLength = (int) (fs * .04);
    for (int k = 0; k < 3; ++k) { m.knobs (k, c); for (auto* n : { m.nets[k].get(), m.quiet[k].get() }) { n->setRate (fs); n->reset(); n->settle(); } }         // each starts at rest, as if it had been silent for a while
    m.startDC();
}
void Engine::setControls (const Controls& c) {
    auto& m = *impl; const int want = std::clamp (c.circuit, 0, 2);
    if (want != m.on) { m.fading = m.on; m.left = m.fadeLength; m.on = want; m.nets[want]->reset(); m.quiet[want]->reset(); }        // the old circuit fades out while the new one comes in
    m.knobs (m.on, c); if (m.fading >= 0) m.knobs (m.fading, c); m.now = c;
}
void Engine::process (float* s, int n) {
    auto& m = *impl;
    for (int i = 0; i < n; ++i) s[i] = std::clamp (s[i], -12.f, 12.f);
    if (m.fading < 0) m.run (m.on, s, n);
    else for (int done = 0; done < n;) {
        const int k = std::min (n - done, (int) std::size (m.spare)); float* a = s + done; std::copy_n (a, k, m.spare); m.run (m.on, a, k); m.run (m.fading, m.spare, k);
        for (int i = 0; i < k; ++i) { const float w = m.left > 0 ? (float) m.left-- / (float) m.fadeLength : 0.f; const float g = .5f - .5f * std::cos (3.14159265f * w); a[i] += g * (m.spare[i] - a[i]); }
        done += k; if (m.left <= 0) { m.fading = -1; if (done < n) m.run (m.on, s + done, n - done); break; }
    }
    for (int i = 0; i < n; ++i) s[i] = m.dc.run (s[i]);
}
void Engine::reset() { auto& m = *impl; for (int k = 0; k < 3; ++k) { m.nets[k]->reset(); m.quiet[k]->reset(); } m.fading = -1; m.startDC(); }
int Engine::failures() const { return 0; }
