// Checks the C++ engine gives the same numbers as the trained model in PyTorch.
// Build: clang++ -O2 -std=c++20 -I source -include <model header> -DMODEL=<model struct> tests/studentcheck.cpp -o studentcheck
// Run:   studentcheck <in.f32> <out.f32> volume treble bass rhythm [rate]     (raw 32-bit floats: volts in, speaker volts out; knobs 0..1)
#include "Student.h"
#include <cstdio>
#include <cstdlib>
int main (int argc, char** argv) {
    if (argc < 7) return 2;
    FILE* in = std::fopen (argv[1], "rb"); if (! in) return 3; std::vector<float> x; float v; while (std::fread (&v, 4, 1, in) == 1) x.push_back (v); std::fclose (in);
    static student::Model<MODEL> m; m.setKnobs (std::atof (argv[3]), std::atof (argv[4]), std::atof (argv[5]), std::atof (argv[6])); m.setRate (argc > 7 ? std::atof (argv[7]) : 48000.0); m.reset();
    for (auto& s : x) s = m.process (s);
    FILE* out = std::fopen (argv[2], "wb"); if (! out) return 4; std::fwrite (x.data(), 4, x.size(), out); std::fclose (out); return 0;
}
