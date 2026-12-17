#include "Engine.h"
#include "Amp.h"
struct Engine::Impl { ValveAmp amp; };
Engine::Engine() : impl (std::make_unique<Impl>()) {}
Engine::~Engine() = default;
void Engine::prepare (double fs, const Controls& c) { impl->amp.setControls ({ c.volume, c.treble, c.bass, c.rhythm, c.circuit }); impl->amp.prepare (fs); }
void Engine::setControls (const Controls& c) { impl->amp.setControls ({ c.volume, c.treble, c.bass, c.rhythm, c.circuit }); }
void Engine::process (float* s, int n) { for (int i = 0; i < n; ++i) s[i] = float (impl->amp.process (std::clamp (double (s[i]), -12.0, 12.0))); }
int Engine::failures() const { return impl->amp.failures + impl->amp.resets; }
