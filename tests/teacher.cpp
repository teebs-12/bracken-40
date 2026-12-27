// The teacher: plays guitar through the true circuit, exactly as the plugin does with High quality on
// (same 4x oversampling filters, same engine, controls held still), and saves what reaches the speaker.
// The new real-time engine learns from these files.
//
// Usage: teacher <list.txt> <out folder>
//   each line of list.txt:  <input.wav> <circuit 0-2> <volume 0-10> <treble 0-10> <bass 0-10> <rhythm 0|1> <output name>
// Input is a DI at 48 kHz, where full scale is 2.5 V at the jack, as in the plugin. Output is speaker volts, 32-bit float, 48 kHz.
#include "Engine.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_dsp/juce_dsp.h>
#include <iostream>

static constexpr float voltsAtFullScale = 2.5f;

static bool render (const juce::File& in, const TrueEngine::Controls& c, const juce::File& out) {
    juce::AudioFormatManager fm; fm.registerBasicFormats(); std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (in));
    if (! r || std::abs (r->sampleRate - 48000) > 1) { std::cerr << "needs a 48 kHz file: " << in.getFullPathName() << "\n"; return false; }
    const int n = (int) r->lengthInSamples, block = 512; juce::AudioBuffer<float> b (1, n); r->read (&b, 0, n, 0, true, false);
    b.applyGain (voltsAtFullScale);
    juce::dsp::Oversampling<float> over (1, 2, juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true); over.initProcessing ((size_t) block);
    TrueEngine e; e.prepare (48000.0 * 4, c);
    const int lat = (int) std::lround (over.getLatencyInSamples());
    juce::AudioBuffer<float> o (1, n + lat); o.clear(); juce::AudioBuffer<float> chunk (1, block);
    for (int pos = 0; pos < n + lat; pos += block) {
        const int k = std::min (block, n + lat - pos); chunk.clear(); if (pos < n) chunk.copyFrom (0, 0, b, 0, pos, std::min (k, n - pos));
        juce::dsp::AudioBlock<float> one (chunk.getArrayOfWritePointers(), 1, (size_t) k); auto up = over.processSamplesUp (one);
        float* u = up.getChannelPointer (0); const int un = (int) up.getNumSamples(); for (int i = 0; i < un; i += 256) e.process (u + i, std::min (256, un - i));
        over.processSamplesDown (one); o.copyFrom (0, pos, chunk, 0, 0, k);
    }
    if (e.failures() > 0) std::cerr << "  " << e.failures() << " solver rescues in " << out.getFileName() << "\n";
    juce::AudioBuffer<float> aligned (1, n); aligned.copyFrom (0, 0, o, 0, lat, n);        // line the output up with the input
    out.deleteFile(); juce::WavAudioFormat w; std::unique_ptr<juce::OutputStream> os (out.createOutputStream().release());
    auto wr = w.createWriterFor (os, juce::AudioFormatWriterOptions().withSampleRate (48000).withNumChannels (1).withBitsPerSample (32).withSampleFormat (juce::AudioFormatWriterOptions::SampleFormat::floatingPoint));
    return wr && wr->writeFromAudioSampleBuffer (aligned, 0, n);
}

int main (int argc, char** argv) {
    if (argc < 3) { std::cout << "usage: teacher <list.txt> <out folder>\n"; return 2; }
    const juce::File out (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2])); out.createDirectory();
    juce::StringArray lines; juce::File (juce::File::getCurrentWorkingDirectory().getChildFile (argv[1])).readLines (lines); int bad = 0, done = 0;
    for (auto& l : lines) {
        auto t = juce::StringArray::fromTokens (l.trim(), "\t", "\""); if (t.size() < 7) continue;
        const TrueEngine::Controls c { t[2].getDoubleValue() / 10, t[3].getDoubleValue() / 10, t[4].getDoubleValue() / 10, t[5].getDoubleValue(), t[1].getIntValue() };
        const auto dest = out.getChildFile (t[6]); if (dest.existsAsFile()) { ++done; continue; }
        if (render (juce::File (t[0]), c, dest)) ++done; else ++bad;
    }
    std::cout << done << " rendered, " << bad << " failed\n"; return bad ? 1 : 0;
}
