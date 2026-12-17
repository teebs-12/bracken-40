#include "../source/Amp.h"
#include <cstdio>
#include <complex>
using N = ValveAmp;
int main() {
    const double f0[] = { 30, 41, 60, 82, 120, 200, 330, 500, 800, 1200, 2000, 3000, 5000, 8000, 12000 };
    const struct { double v, t, b; bool r; } sets[] = { { .5, .5, .5, false }, { .5, 0, .5, false }, { .5, 1, .5, false }, { .5, .5, 0, false }, { .5, .5, 1, false }, { .5, .5, .5, true }, { .2, .5, .5, false }, { 1, .5, .5, false } };
    static ValveAmp a; const double FS = 192000;
    for (auto& s : sets) {
        a.setControls ({ s.v, s.t, s.b, s.r }); a.prepare (FS);
        auto& v = a; printf ("set %g %g %g %d\n", s.v, s.t, s.b, s.r);
        a.process (0);
        for (double f : f0) {
            const double amp = 2e-4; const int skip = int (FS * .4), cyc = std::max (8, int (f * .1)), len = int (std::lround (FS * cyc / f)); std::complex<double> z = 0;
            for (int i = 0; i < skip + len; ++i) { const double y = v.process (amp * std::sin (2 * M_PI * f * i / FS)); if (i >= skip) z += y * std::polar (1.0, -2 * M_PI * f * i / FS); }
            printf ("%g %.3f\n", f, 20 * std::log10 (std::abs (z) / len * 2 / amp));
        }
    }
}
