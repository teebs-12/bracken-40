#pragma once
#include <memory>
// Thin wrapper, so the maths compiles with its own fast settings
class Engine {
public:
    Engine(); ~Engine();
    struct Controls { double volume = .5, treble = .5, bass = .5, rhythm = 0; int circuit = 0; bool operator== (const Controls&) const = default; };
    void prepare (double oversampledRate, const Controls&);
    void setControls (const Controls&);                 // cheap enough for the audio thread, every 64 samples or so
    void process (float* samples, int n);               // volts at the jack in, speaker volts out
    void reset();                                       // back to rest, as if it had been silent for a while
    int failures() const;
private:
    struct Impl; std::unique_ptr<Impl> impl;
};
