#include "Processor.h"
#include "Editor.h"
#include "Trim.h"
#include "PluginData.h"
using APVTS = juce::AudioProcessorValueTreeState;
static constexpr float voltsAtFullScale = 2.5f;         // a full-scale DI is taken as 2.5 V at the amp's jack
static constexpr float speakerToFullScale = 1.0f / 113.0f;   // leaves room for a cranked amp through a peaky IR
static APVTS::ParameterLayout layout() {
    using F = juce::AudioParameterFloat; using B = juce::AudioParameterBool; using Ch = juce::AudioParameterChoice; using R = juce::NormalisableRange<float>; APVTS::ParameterLayout l;
    auto dial = juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (v, 1); });
    auto dB = juce::AudioParameterFloatAttributes().withLabel ("dB").withStringFromValueFunction ([] (float v, int) { return (v > .04f ? "+" : "") + juce::String (v, 1); });
    auto id = [] (const char* s) { return juce::ParameterID (s, 1); };
    l.add (std::make_unique<Ch> (id ("input"), "Input", juce::StringArray { "Bass", "Rhythm" }, 0));
    l.add (std::make_unique<F> (id ("volume"), "Volume", R (0, 10, .01f), 4.f, dial), std::make_unique<F> (id ("treble"), "Treble", R (0, 10, .01f), 6.f, dial), std::make_unique<F> (id ("bass"), "Bass", R (0, 10, .01f), 4.f, dial));
    l.add (std::make_unique<F> (id ("in"), "Input level", R (-24, 24, .1f), 0.f, dB), std::make_unique<F> (id ("out"), "Output level", R (-36, 24, .1f), 0.f, dB));
    l.add (std::make_unique<B> (id ("cab"), "Cab", true), std::make_unique<F> (id ("blend"), "IR blend", R (0, 100, 1.f), 50.f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    l.add (std::make_unique<F> (juce::ParameterID ("room", 2), "Room", R (0, 100, .1f), 0.f, juce::AudioParameterFloatAttributes().withLabel ("%").withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v)); })), std::make_unique<B> (juce::ParameterID ("roomOn", 3), "Room on", true));
    l.add (std::make_unique<Ch> (id ("sag"), "Circuit", juce::StringArray { "Vintage", "Cream", "Modern" }, 1)); l.add (std::make_unique<B> (id ("load"), "Amp loads the pickup", true), std::make_unique<B> (id ("hq"), "High quality", true));
#if ! TRUE_CIRCUIT
    l.add (std::make_unique<B> (juce::ParameterID ("trueCircuit", 4), "True circuit", false));      // off in every older project, so they sound the same
#endif
    return l;
}
AmpProcessor::AmpProcessor() : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo()).withOutput ("Output", juce::AudioChannelSet::stereo())), params (*this, nullptr, edition::stateTag, layout()) {
    auto p = [&] (const char* n) { return params.getRawParameterValue (n); };
    pVol = p ("volume"); pTre = p ("treble"); pBass = p ("bass"); pInput = p ("input"); pIn = p ("in"); pOut = p ("out"); pCab = p ("cab"); pBlend = p ("blend"); pLoad = p ("load"); pHQ = p ("hq"); pSag = p ("sag"); pRoom = p ("room"); pRoomOn = p ("roomOn");
#if ! TRUE_CIRCUIT
    pTrue = p ("trueCircuit"); params.addParameterListener ("trueCircuit", this);
#endif
    studio = cab::read (PluginData::studio_room_wav, (size_t) PluginData::studio_room_wavSize);
    params.addParameterListener ("blend", this); params.addParameterListener ("hq", this);
}
AmpProcessor::~AmpProcessor() { params.removeParameterListener ("blend", this); params.removeParameterListener ("hq", this);
#if ! TRUE_CIRCUIT
    params.removeParameterListener ("trueCircuit", this);
#endif
    cancelPendingUpdate(); }
bool AmpProcessor::isBusesLayoutSupported (const BusesLayout& l) const {
    const auto i = l.getMainInputChannelSet(), o = l.getMainOutputChannelSet(), m = juce::AudioChannelSet::mono(), s = juce::AudioChannelSet::stereo(); return (i == m && (o == m || o == s)) || (i == s && o == s);
}
EngineControls AmpProcessor::target() const { return { *pVol / 10.0, *pTre / 10.0, *pBass / 10.0, *pInput > .5f ? 1.0 : 0.0, juce::roundToInt (pSag->load()) }; }
static float roomGain (float v) { const float x = v * .01f; return x * x; }            // half way is 12 dB under the dry sound
float AmpProcessor::roomTarget() const { return *pRoomOn > .5f ? roomGain (*pRoom) : 0.f; }
static float levelFor (const EngineControls& c) { return c.circuit == 2 ? (float) juce::Decibels::decibelsToGain (trim::modern (c.volume * 10, c.bass * 10, c.rhythm > .5)) : 1.f; }
void AmpProcessor::buildChain() {
#if TRUE_CIRCUIT
    int order = *pHQ > .5f ? 2 : 1; if (rate > 70000) order = std::max (0, order - 1); if (rate > 150000) order = 0;      // only for comparing: the true circuit, as v0.3.1 ran it
#else
    int order = *pHQ > .5f && rate < 70000 ? 1 : 0;                          // the real-time engine plays at 48 kHz, or at twice that for High quality
#endif
    factor = 1 << order; over = std::make_unique<juce::dsp::Oversampling<float>> (1, (size_t) order, juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true); over->initProcessing ((size_t) block);
    now = target(); engine.prepare (rate * factor, now);
#if TRUE_CIRCUIT
    setLatencySamples ((int) std::lround (over->getLatencyInSamples()));
#else
    const int o = trueOrder (*pHQ > .5f, rate); factorT = 1 << o; overT = std::make_unique<juce::dsp::Oversampling<float>> (1, (size_t) o, juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true); overT->initProcessing ((size_t) block);
    truth.prepare (rate * factorT, now); trueOn = *pTrue > .5f; fadeLeft = 0; fadeLength = std::max (1, (int) std::lround (rate * .04)); setLatencySamples (latencyFor (trueOn));
#endif
}
#if ! TRUE_CIRCUIT
int AmpProcessor::latencyFor (bool t) const { auto* o = t ? overT.get() : over.get(); return o != nullptr ? (int) std::lround (o->getLatencyInSamples()) : 0; }
#endif
void AmpProcessor::prepareToPlay (double sr, int n) {
    rate = sr; block = std::max (1, n); mono.setSize (2, block);
#if ! TRUE_CIRCUIT
    trueBuf.setSize (1, block);
#endif
    wet.setSize (4, block); buildChain();
    room = makeRoom(); oldRoom.reset(); nextRoom.reset(); usedRoom.reset(); roomIdle = first = true; rebuildCabNow(); conv.prepare ({ sr, (juce::uint32) block, 2 }); conv.reset(); convB.prepare ({ sr, (juce::uint32) block, 2 }); convB.reset(); alt.setSize (2, block); twoWas = twoIRs;   // load first, so the very first sound already goes through the cab
    for (auto* s : { &inGain, &outGain, &cabMix, &loadMix, &roomMix, &level }) s->reset (sr, .03); tunerGain.reset (sr, .02); blendNow.reset (sr, .05); blendNow.setCurrentAndTargetValue (*pBlend / 100.f); tunerGain.setCurrentAndTargetValue (tunerOpen && tunerMute ? 0.f : 1.f); tunerRate = sr;
    inGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pIn->load())); outGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pOut->load())); cabMix.setCurrentAndTargetValue (*pCab > .5f); loadMix.setCurrentAndTargetValue (*pLoad > .5f); roomMix.setCurrentAndTargetValue (roomTarget()); level.setCurrentAndTargetValue (levelFor (target()));
    // What a 100k input does to a pickup (8k, 3 H, 600 pF with its lead) that was recorded into 1M.
    // The guitar's own volume and tone pots sit across the pickup in both cases: 180k is midway between 250k pots (Strat) and 500k pots (Les Paul)
    const double R0 = 8e3, L = 3, C = 600e-12, k = 2 * sr; auto poly = [&] (double Rl, double* d) { const double a = L * C, b = R0 * C + L / Rl, c = 1 + R0 / Rl; d[0] = a * k * k + b * k + c; d[1] = 2 * c - 2 * a * k * k; d[2] = a * k * k - b * k + c; };
    double hi[3], lo[3]; const double pots = 180e3; auto with = [pots] (double r) { return r * pots / (r + pots); }; poly (with (1e6), hi); poly (with (100e3), lo); pickup = {}; pickup.b0 = hi[0] / lo[0]; pickup.b1 = hi[1] / lo[0]; pickup.b2 = hi[2] / lo[0]; pickup.a1 = lo[1] / lo[0]; pickup.a2 = lo[2] / lo[0];
}
void AmpProcessor::reset() { engine.reset();
#if ! TRUE_CIRCUIT
    truth.reset(); if (overT) overT->reset();
#endif
    pickup.x1 = pickup.x2 = pickup.y1 = pickup.y2 = 0; if (over) over->reset(); conv.reset(); convB.reset(); if (room) room->conv.reset(); oldRoom.reset(); }
void AmpProcessor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer&) {
    juce::ScopedNoDenormals nd; const int total = b.getNumSamples(), nin = getMainBusNumInputChannels(), nout = getMainBusNumOutputChannels(); if (total == 0 || over == nullptr) return;
    inGain.setTargetValue (juce::Decibels::decibelsToGain (pIn->load())); outGain.setTargetValue (juce::Decibels::decibelsToGain (pOut->load())); cabMix.setTargetValue (*pCab > .5f); loadMix.setTargetValue (*pLoad > .5f); roomMix.setTargetValue (roomTarget()); level.setTargetValue (levelFor (target()));
    blendNow.setTargetValue (*pBlend / 100.f); const bool two = twoIRs.load(); if (two && ! twoWas) convB.reset(); twoWas = two; const cab::BlendLevel bl { blendP0.load(), blendP1.load(), blendX.load() };
    float pi = 0, po = 0; const bool tune = tunerOpen.load(); tunerGain.setTargetValue (tune && tunerMute.load() ? 0.f : 1.f);
    if (const juce::SpinLock::ScopedTryLockType sl (roomLock); sl.isLocked()) {
        if (oldRoom && oldRoom->left <= 0 && ! usedRoom) usedRoom = std::move (oldRoom);
        if (nextRoom && ! oldRoom) { oldRoom = std::move (room); room = std::move (nextRoom); oldRoom->left = roomIdle ? 0 : (int) (rate * .16); oldRoom->feed.setTargetValue (0.f); oldRoom->out.setTargetValue (0.f); if (! roomIdle) { room->feed.setCurrentAndTargetValue (0.f); room->feed.setTargetValue (1.f); } }
    }
    for (int pos = 0; pos < total;) {
        const int n = std::min (block, total - pos); float* m = mono.getWritePointer (0); const float* l = b.getReadPointer (0, pos); const float* r = nin > 1 ? b.getReadPointer (1, pos) : l;
        if (tune) { int a = tunerAt.load (std::memory_order_relaxed); for (int i = 0; i < n; ++i) { tunerRing[a].store (.5f * (l[i] + r[i]), std::memory_order_relaxed); a = (a + 1) & (tunerSize - 1); } tunerAt.store (a, std::memory_order_release); }
        for (int i = 0; i < n; ++i) { const float x = .5f * (l[i] + r[i]) * inGain.getNextValue(); pi = std::max (pi, std::abs (x)); const float y = (float) pickup.run (x), w = loadMix.getNextValue(); m[i] = (x + w * (y - x)) * voltsAtFullScale; }
        juce::dsp::AudioBlock<float> one (mono.getArrayOfWritePointers(), 1, (size_t) n);
        auto glide = [] (double a, double z) { const double d = z - a; return std::abs (d) < .002 ? z : a + d * .25; };
#if TRUE_CIRCUIT
        auto up = over->processSamplesUp (one); float* u = up.getChannelPointer (0); const int un = (int) up.getNumSamples(), chunk = 64 * factor;
        for (int i = 0; i < un; i += chunk) {
            const auto t = target(); if (! (t == now)) { now = { glide (now.volume, t.volume), glide (now.treble, t.treble), glide (now.bass, t.bass), glide (now.rhythm, t.rhythm), t.circuit }; engine.setControls (now); }
            engine.process (u + i, std::min (chunk, un - i));
        }
        over->processSamplesDown (one);
#else
        // With the lamp off this is exactly the real-time engine as before, and the true circuit isn't run at all. While it's lit, only the
        // true circuit runs. A switch fades one into the other over 40 ms; the one coming in starts from rest
        if (const bool want = pTrue->load() > .5f; want != trueOn) {
            trueOn = want; fadeLeft = fadeLength;
            if (trueOn) { truth.setControls (now); truth.reset(); overT->reset(); } else { engine.setControls (now); engine.reset(); over->reset(); }
        }
        const bool runNet = ! trueOn || fadeLeft > 0, runTrue = trueOn || fadeLeft > 0; float* tb = trueBuf.getWritePointer (0); if (runTrue) std::copy_n (m, n, tb);
        juce::dsp::AudioBlock<float> oneT (trueBuf.getArrayOfWritePointers(), 1, (size_t) n); float* u = nullptr; float* ut = nullptr;
        if (runNet) u = over->processSamplesUp (one).getChannelPointer (0);
        if (runTrue) ut = overT->processSamplesUp (oneT).getChannelPointer (0);
        for (int j = 0; j < n; j += 64) {      // the controls move every 64 samples, whichever engine is playing
            const auto t = target(); if (! (t == now)) { now = { glide (now.volume, t.volume), glide (now.treble, t.treble), glide (now.bass, t.bass), glide (now.rhythm, t.rhythm), t.circuit }; if (runNet) engine.setControls (now); if (runTrue) truth.setControls (now); }
            const int k = std::min (64, n - j); if (runNet) engine.process (u + j * factor, k * factor); if (runTrue) truth.process (ut + j * factorT, k * factorT);
        }
        if (runNet) over->processSamplesDown (one);
        if (runTrue) overT->processSamplesDown (oneT);
        if (fadeLeft > 0) for (int i = 0; i < n; ++i) {
            const float w = fadeLeft > 0 ? (float) fadeLeft-- / (float) fadeLength : 0.f, g = .5f - .5f * std::cos (3.14159265f * w);      // g: how much of the one going out is left
            const float net = m[i], tru = tb[i]; m[i] = trueOn ? tru + g * (net - tru) : net + g * (tru - net);
        }
        else if (trueOn) std::copy_n (tb, n, m);
#endif
        juce::FloatVectorOperations::multiply (m, speakerToFullScale, n); for (int i = 0; i < n; ++i) m[i] *= level.getNextValue();
        // dry amp on one path, cab on the other; the cab always runs so switching it never clicks
        float* outs[2] = { b.getWritePointer (0, pos), nout > 1 ? b.getWritePointer (1, pos) : mono.getWritePointer (1) }; std::copy_n (m, n, outs[0]); std::copy_n (m, n, outs[1]);
        juce::dsp::AudioBlock<float> st (outs, 2, (size_t) n); conv.process (juce::dsp::ProcessContextReplacing<float> (st));
        if (two) { float* as[2] = { alt.getWritePointer (0), alt.getWritePointer (1) }; std::copy_n (m, n, as[0]); std::copy_n (m, n, as[1]); juce::dsp::AudioBlock<float> ab (as, 2, (size_t) n); convB.process (juce::dsp::ProcessContextReplacing<float> (ab));
                   for (int i = 0; i < n; ++i) { const float t = blendNow.getNextValue(), g = (float) bl.gain (t), ga = g * (1 - t), gb = g * t; for (int c = 0; c < 2; ++c) outs[c][i] = ga * outs[c][i] + gb * as[c][i]; } }
        else blendNow.skip (n);
        for (int i = 0; i < n; ++i) { const float w = cabMix.getNextValue(); for (auto* o : outs) o[i] = (m[i] + w * (o[i] - m[i])); }
        // the room hears what comes out of the cab, and is added behind it. At 0 it isn't run at all
        if (roomMix.getTargetValue() > 0 || roomMix.isSmoothing()) {
            if (roomIdle) { room->conv.reset(); if (! first) room->feed.setCurrentAndTargetValue (0.f); room->feed.setTargetValue (1.f); roomIdle = false; } float* ws[2] = { wet.getWritePointer (0), wet.getWritePointer (1) }; runRoom (*room, outs, ws, n);
            if (oldRoom) { float* os[2] = { wet.getWritePointer (2), wet.getWritePointer (3) }; if (oldRoom->left > 0) { runRoom (*oldRoom, outs, os, n); for (int c = 0; c < 2; ++c) juce::FloatVectorOperations::add (ws[c], os[c], n); oldRoom->left -= n; } }
            for (int i = 0; i < n; ++i) { const float a = roomMix.getNextValue(); if (nout > 1) { outs[0][i] += a * ws[0][i]; outs[1][i] += a * ws[1][i]; } else outs[0][i] += a * .7071f * (ws[0][i] + ws[1][i]); }
        } else { roomIdle = true; if (oldRoom) oldRoom->left = 0; }
        first = false;
        for (int i = 0; i < n; ++i) { const float g = outGain.getNextValue() * tunerGain.getNextValue(); for (auto* o : outs) o[i] *= g; po = std::max (po, std::abs (outs[0][i])); }
        pos += n;
    }
    for (int c = nout; c < b.getNumChannels(); ++c) b.clear (c, 0, total);
    inPeak = std::max (inPeak.load(), pi); outPeak = std::max (outPeak.load(), po);
}
void AmpProcessor::parameterChanged (const juce::String& id, float) {      // the blend is mixed as it plays, so it needs nothing rebuilt
    if (id == "trueCircuit") latencyDue = true; else if (id != "blend") chainDue = true; else return; triggerAsyncUpdate(); }
void AmpProcessor::handleAsyncUpdate() {
    if (rate <= 0) return; const bool latencyOnly = latencyDue.exchange (false) && ! chainDue.exchange (false);
    if (! latencyOnly) {
        chainDue = false; const int want = *pHQ > .5f && rate < 70000 ? 1 : 0;
#if TRUE_CIRCUIT
        const bool same = (1 << want) == factor;
#else
        const bool same = (1 << want) == factor && (1 << trueOrder (*pHQ > .5f, rate)) == factorT;
#endif
        if (! same) { suspendProcessing (true); { const juce::ScopedLock sl (getCallbackLock()); buildChain(); } suspendProcessing (false); }
        rebuildCabNow();
    }
#if ! TRUE_CIRCUIT
    setLatencySamples (latencyFor (*pTrue > .5f));      // the host lines the track up again: the true circuit's oversampling takes a little longer
#endif
}
void AmpProcessor::rebuildCabNow() {
    if (rate <= 0) return; const juce::ScopedLock sl (irLock);
    auto load = [this] (juce::dsp::Convolution& c, cab::Buffer m) { const auto st = m.getNumChannels() > 1 ? juce::dsp::Convolution::Stereo::yes : juce::dsp::Convolution::Stereo::no; c.loadImpulseResponse (std::move (m), rate, st, juce::dsp::Convolution::Trim::no, juce::dsp::Convolution::Normalise::no); };
    if (ir[0].ok() && ir[1].ok()) {
        auto [a, b] = cab::pair (ir[0], ir[1], rate); const auto k = cab::BlendLevel::of (a, b, rate); blendP0 = k.p0; blendP1 = k.p1; blendX = k.x;
        load (conv, std::move (a)); load (convB, std::move (b)); twoIRs = true;
    } else { twoIRs = false; load (conv, cab::mix (ir[0], ir[1], 0, rate)); cab::Buffer quiet (1, 64); quiet.clear(); load (convB, std::move (quiet)); }      // B waits silent, so it fades in from nothing
}
std::unique_ptr<AmpProcessor::Room> AmpProcessor::makeRoom() {
    const juce::ScopedLock sl (irLock); auto b = ir[2].ok() ? cab::room (ir[2], rate, false) : cab::room (studio, rate, true); roomSecs = b.getNumSamples() / rate; auto r = std::make_unique<Room>();
    const auto st = b.getNumChannels() > 1 ? juce::dsp::Convolution::Stereo::yes : juce::dsp::Convolution::Stereo::no; r->conv.loadImpulseResponse (std::move (b), rate, st, juce::dsp::Convolution::Trim::no, juce::dsp::Convolution::Normalise::no);
    r->conv.prepare ({ rate, (juce::uint32) block, 2 }); r->conv.reset(); r->feed.reset (rate, .03); r->out.reset (rate, .15); r->feed.setCurrentAndTargetValue (1.f); r->out.setCurrentAndTargetValue (1.f); return r;      // loading before prepare means it's ready straight away
}
void AmpProcessor::rebuildRoomNow() {
    if (rate <= 0) return; auto r = makeRoom(); std::unique_ptr<Room> a, b; { const juce::SpinLock::ScopedLockType sl (roomLock); a = std::move (nextRoom); b = std::move (usedRoom); nextRoom = std::move (r); }      // a and b are thrown away here, not on the audio thread
}
void AmpProcessor::runRoom (Room& r, float* const* in, float* const* out, int n) {
    for (int i = 0; i < n; ++i) { const float f = r.feed.getNextValue(); out[0][i] = f * in[0][i]; out[1][i] = f * in[1][i]; }
    juce::dsp::AudioBlock<float> b (out, 2, (size_t) n); r.conv.process (juce::dsp::ProcessContextReplacing<float> (b)); if (r.out.isSmoothing() || r.out.getTargetValue() < 1.f) for (int i = 0; i < n; ++i) { const float f = r.out.getNextValue(); out[0][i] *= f; out[1][i] *= f; }
}
static const char* key (int s) { return s == 0 ? "irA" : s == 1 ? "irB" : "irRoom"; }
juce::File AmpProcessor::irFile (int s) const { const auto p = params.state.getProperty (key (s)).toString(); return juce::File::isAbsolutePath (p) ? juce::File (p) : juce::File(); }
juce::String AmpProcessor::irMessage (int s) const { const juce::ScopedLock sl (irLock); return irError[s]; }
void AmpProcessor::loadIR (int s, const juce::File& f) {
    auto got = f.existsAsFile() ? cab::read (f) : cab::IR(); juce::String err; if (! f.existsAsFile()) err = "File not found: " + f.getFileName(); else if (! got.ok()) err = "Can't read: " + f.getFileName();
    params.state.setProperty (key (s), f.getFullPathName(), nullptr); { const juce::ScopedLock sl (irLock); ir[s] = std::move (got); irError[s] = err; } if (s == 2) rebuildRoomNow(); else rebuildCabNow();
    if (! restoring && err.isEmpty() && s == 2 && *pRoom <= 0.f) setParam ("room", 35.f);      // choosing a room means you want to hear it
    if (! restoring && err.isEmpty() && s == 2 && *pRoomOn < .5f) setParam ("roomOn", 1.f);
    if (! restoring && err.isEmpty() && s < 2 && *pCab < .5f) setParam ("cab", 1.f);                      // and the same for a cab
    if (! restoring) updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true));
}
void AmpProcessor::clearIR (int s) { params.state.removeProperty (key (s), nullptr); { const juce::ScopedLock sl (irLock); ir[s] = {}; irError[s] = {}; } if (s == 2) rebuildRoomNow(); else rebuildCabNow(); updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true)); }
void AmpProcessor::stepIR (int s, int d) {
    const auto f = irFile (s); if (f == juce::File()) return; auto all = f.getParentDirectory().findChildFiles (juce::File::findFiles, false, "*.wav;*.aif;*.aiff;*.flac"); struct Cmp { static int compareElements (const juce::File& a, const juce::File& b) { return a.getFileName().compareNatural (b.getFileName()); } } cmp; all.sort (cmp);
    if (all.isEmpty()) return; const int i = all.indexOf (f); loadIR (s, all[i < 0 ? 0 : (i + d + all.size()) % all.size()]);
}
void AmpProcessor::setParam (const char* id, float v) { if (auto* c = params.getParameter (id)) { const float n = c->convertTo0to1 (v); if (std::abs (n - c->getValue()) < 1e-6f) return; c->beginChangeGesture(); c->setValueNotifyingHost (n); c->endChangeGesture(); } }
void AmpProcessor::getStateInformation (juce::MemoryBlock& m) { if (auto x = params.copyState().createXml()) { x->setAttribute ("format", 2); copyXmlToBinary (*x, m); } }
void AmpProcessor::setStateInformation (const void* d, int n) {
    auto x = getXmlFromBinary (d, n); if (x == nullptr || ! x->hasTagName (params.state.getType())) return; if (x->getChildByAttribute ("id", "sag") == nullptr) { auto* e = x->createNewChildElement ("PARAM"); e->setAttribute ("id", "sag"); e->setAttribute ("value", 0.0); }   // saved before the switch existed: keep its sound
    // the third choice used to be Tight (now Cream) in v0.1.4. Saves with Modern in them carry a format number
    if (auto* e = x->getChildByAttribute ("id", "sag"); e != nullptr && x->getIntAttribute ("format") < 2 && e->getDoubleAttribute ("value") > 1.5) e->setAttribute ("value", 1.0);
    if (x->getChildByAttribute ("id", "roomOn") == nullptr) { auto* e = x->createNewChildElement ("PARAM"); e->setAttribute ("id", "roomOn"); e->setAttribute ("value", 1.0); }      // before the room had a switch it was always on
#if ! TRUE_CIRCUIT
    if (x->getChildByAttribute ("id", "trueCircuit") == nullptr) { auto* e = x->createNewChildElement ("PARAM"); e->setAttribute ("id", "trueCircuit"); e->setAttribute ("value", 0.0); }      // saved before v0.4.1: the networks
#endif
    params.replaceState (juce::ValueTree::fromXml (*x));
    const juce::ScopedValueSetter<bool> quiet (restoring, true);      // opening a project isn't a change to it
    for (int s = 0; s < 3; ++s) { const auto f = irFile (s); if (f != juce::File()) loadIR (s, f); else { const juce::ScopedLock sl (irLock); ir[s] = {}; irError[s] = {}; } } rebuildRoomNow(); chainDue = true; triggerAsyncUpdate();
}
juce::AudioProcessorEditor* AmpProcessor::createEditor() { return new AmpEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new AmpProcessor(); }
