#include "Engine.h"
#include "Amp.h"
struct TrueEngine::Impl { ValveAmp amp; };
TrueEngine::TrueEngine() : impl (std::make_unique<Impl>()) {}
TrueEngine::~TrueEngine() = default;
void TrueEngine::prepare (double fs, const Controls& c) { impl->amp.setControls ({ c.volume, c.treble, c.bass, c.rhythm, c.circuit }); impl->amp.prepare (fs); }
void TrueEngine::setControls (const Controls& c) { impl->amp.setControls ({ c.volume, c.treble, c.bass, c.rhythm, c.circuit }); }
void TrueEngine::process (float* s, int n) {
    // Silence into an amp at rest: hold its output. Matters because REAPER runs every stopped plugin inside the first audio callback after its device opens
    float loudest = 0; for (int i = 0; i < n; ++i) loudest = std::max (loudest, std::abs (s[i])); const bool quiet = loudest < 1e-9f; auto& amp = impl->amp;
    if (quiet && amp.atRest()) { std::fill (s, s + n, float (amp.restingOut())); return; }
    for (int i = 0; i < n; ++i) s[i] = float (amp.process (std::clamp (double (s[i]), -12.0, 12.0))); amp.watch (quiet, n);
}
void TrueEngine::reset() { impl->amp.rest(); }
int TrueEngine::failures() const { return impl->amp.failures + impl->amp.resets; }
