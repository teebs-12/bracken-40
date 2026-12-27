// Renders a guitar file through the whole plugin, for listening tests.
// render <in.wav> <out.wav> [name=value ...]     e.g. volume=7.5 treble=6.3 bass=5.2 sag=1 input=0 room=0
//   move=name,from,to   turns a control back and forth between two values (once every 1.5 s), as a hand would
//   block=128           the buffer size (512 if not given)
// Built twice: render (the real-time engine) and render_true (the true circuit), so the two can be compared.
#include "Processor.h"
#include <iostream>
int main (int argc, char** argv) {
    if (argc < 3) { std::cout << "render <in.wav> <out.wav> [name=value ...]\n"; return 2; }
    juce::ScopedJuceInitialiser_GUI gui; juce::AudioFormatManager fm; fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (juce::File::getCurrentWorkingDirectory().getChildFile (juce::String::fromUTF8 (argv[1])))); if (! r) { std::cout << "can't read " << argv[1] << "\n"; return 1; }
    const int n = (int) r->lengthInSamples; const double sr = r->sampleRate; juce::AudioBuffer<float> in (2, n); r->read (&in, 0, n, 0, true, true); if (r->numChannels == 1) in.copyFrom (1, 0, in, 0, 0, n);
    AmpProcessor p; struct Move { juce::RangedAudioParameter* q; float a, b; }; std::vector<Move> moves; int block = 512;
    for (int i = 3; i < argc; ++i) { const auto kv = juce::String::fromUTF8 (argv[i]);
        if (kv.startsWith ("block=")) { block = kv.fromFirstOccurrenceOf ("=", false, false).getIntValue(); continue; }
        if (kv.startsWith ("move=")) { auto t = juce::StringArray::fromTokens (kv.fromFirstOccurrenceOf ("=", false, false), ",", ""); auto* q = t.size() == 3 ? p.params.getParameter (t[0]) : nullptr; if (q == nullptr) { std::cout << "can't move " << kv << "\n"; return 1; } moves.push_back ({ q, t[1].getFloatValue(), t[2].getFloatValue() }); continue; }
        auto* q = p.params.getParameter (kv.upToFirstOccurrenceOf ("=", false, false)); if (q == nullptr) { std::cout << "no control called " << kv << "\n"; return 1; } q->setValueNotifyingHost (q->convertTo0to1 (kv.fromFirstOccurrenceOf ("=", false, false).getFloatValue())); }
    p.setPlayConfigDetails (2, 2, sr, block); p.prepareToPlay (sr, block); const int lat = p.getLatencySamples(), tail = (int) (sr * .5);
    juce::AudioBuffer<float> io (2, n + lat + tail); io.clear(); for (int c = 0; c < 2; ++c) io.copyFrom (c, 0, in, c, 0, n); juce::MidiBuffer m;
    for (int pos = 0; pos < io.getNumSamples(); pos += block) { const int k = std::min (block, io.getNumSamples() - pos); for (auto& mv : moves) { const double ph = std::fmod (pos / sr / 1.5, 1.0), x = ph < .5 ? 2 * ph : 2 - 2 * ph; mv.q->setValueNotifyingHost (mv.q->convertTo0to1 ((float) (mv.a + (mv.b - mv.a) * x))); }
        juce::AudioBuffer<float> b (io.getArrayOfWritePointers(), 2, pos, k); p.processBlock (b, m); }
    juce::AudioBuffer<float> out (2, n + tail); for (int c = 0; c < 2; ++c) out.copyFrom (c, 0, io, c, lat, n + tail);
    const auto f = juce::File::getCurrentWorkingDirectory().getChildFile (juce::String::fromUTF8 (argv[2])); f.deleteFile();
    std::unique_ptr<juce::OutputStream> os (f.createOutputStream().release()); if (! os) return 1;
    if (auto w = juce::WavAudioFormat().createWriterFor (os, juce::AudioFormatWriterOptions().withSampleRate (sr).withNumChannels (2).withBitsPerSample (32).withSampleFormat (juce::AudioFormatWriterOptions::SampleFormat::floatingPoint))) w->writeFromAudioSampleBuffer (out, 0, out.getNumSamples()); else return 1;
    std::cout << "wrote " << f.getFileName() << " (" << (p.solverFailures() ? "solver failures!" : "fine") << ", delay " << lat << " samples)\n"; return 0;
}
