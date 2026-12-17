#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include "Engine.h"
#include "Cab.h"
#include "Edition.h"
class AmpProcessor : public juce::AudioProcessor, private juce::AsyncUpdater, private juce::AudioProcessorValueTreeState::Listener {
public:
    AmpProcessor(); ~AmpProcessor() override;
    void prepareToPlay (double, int) override; void releaseResources() override {} void reset() override;
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; }
    const juce::String getName() const override { return edition::name; } bool acceptsMidi() const override { return false; } bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return .5 + (*pRoom > 0.f && *pRoomOn > .5f ? roomSecs.load() : 0.0); } int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; } void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override; void setStateInformation (const void*, int) override;
    // IR slots: 0 = A, 1 = B, 2 = room
    void loadIR (int slot, const juce::File&); void clearIR (int slot); void stepIR (int slot, int direction);
    juce::File irFile (int slot) const; juce::String irMessage (int slot) const;         // message is empty when all is well
    void rebuildRoomNow(); void rebuildCabNow();                                                                 // used by the tests
    std::atomic<float> inPeak { 0 }, outPeak { 0 };
    int solverFailures() const { return engine.failures(); }
    juce::AudioProcessorValueTreeState params;
private:
    void parameterChanged (const juce::String&, float) override; void handleAsyncUpdate() override; void buildChain(); Engine::Controls target() const;
    Engine engine; Engine::Controls now; std::unique_ptr<juce::dsp::Oversampling<float>> over; int factor = 0;
    juce::dsp::Convolution conv { juce::dsp::Convolution::Latency { 0 } }; juce::AudioBuffer<float> mono;
    // A room ready to play. A new one is finished on the message thread, then the audio thread swaps it in and fades what each one hears, so changing files never ticks
    struct Room { juce::dsp::Convolution conv { juce::dsp::Convolution::NonUniform { 512 } }; juce::SmoothedValue<float> feed, out; int left = 0; };
    std::unique_ptr<Room> makeRoom(); std::unique_ptr<Room> room, oldRoom, nextRoom, usedRoom; juce::SpinLock roomLock; void runRoom (Room&, float* const* in, float* const* out, int n);
    juce::AudioBuffer<float> wet; bool roomIdle = true, first = true; std::atomic<double> roomSecs { 0 }; cab::IR studio;
    struct Biquad { double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, x1 = 0, x2 = 0, y1 = 0, y2 = 0; double run (double x) { const double y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2; x2 = x1; x1 = x; y2 = y1; y1 = y; return y; } } pickup;
    juce::SmoothedValue<float> inGain, outGain, cabMix, loadMix, roomMix, level; double rate = 0; int block = 0;
    mutable juce::CriticalSection irLock; cab::IR ir[3]; juce::String irError[3];
    std::atomic<float>*pVol, *pTre, *pBass, *pInput, *pIn, *pOut, *pCab, *pBlend, *pLoad, *pHQ, *pSag, *pRoom, *pRoomOn; float roomTarget() const; void setParam (const char* id, float v);
    bool restoring = false;
};
