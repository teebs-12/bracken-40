#pragma once
#include <memory>
// The two amps, behind the same controls. Thin wrappers, so the maths compiles with its own fast settings.
//   Engine      the real-time engine: three small networks (Realtime.cpp). What Bracken 40 plays.
//   TrueEngine  the true circuit: the full valve-circuit model the networks learned from (Engine.cpp). Far more
//               processor; Bracken 40 runs it only while its true-circuit lamp is lit.
struct EngineControls { double volume = .5, treble = .5, bass = .5, rhythm = 0; int circuit = 0; bool operator== (const EngineControls&) const = default; };
class Engine {
public:
    Engine(); ~Engine();
    using Controls = EngineControls;
    void prepare (double oversampledRate, const Controls&);
    void setControls (const Controls&);                 // cheap enough for the audio thread, every 64 samples or so
    void process (float* samples, int n);               // volts at the jack in, speaker volts out
    void reset();                                       // back to rest, as if it had been silent for a while
    int failures() const;
private:
    struct Impl; std::unique_ptr<Impl> impl;
};
class TrueEngine {
public:
    TrueEngine(); ~TrueEngine();
    using Controls = EngineControls;
    void prepare (double oversampledRate, const Controls&);
    void setControls (const Controls&);
    void process (float* samples, int n);
    void reset();
    int failures() const;
private:
    struct Impl; std::unique_ptr<Impl> impl;
};
