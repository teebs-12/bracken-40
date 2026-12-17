#include "../source/Amp.h"
#include <cstdio>
#include <chrono>
#include <complex>
using N = ValveAmp; constexpr double FS = 192000;
struct R { double rms, thd, b1, peak; };
static R tone (ValveAmp& a, double f, double amp, double secs = .5) {
    const int cyc = int (secs * f), len = int (FS * cyc / f), skip = int (FS * .6); std::vector<double> y (len);
    for (int i = 0; i < skip; ++i) a.process (amp * std::sin (2 * M_PI * f * i / FS));
    double pk = 0; for (int i = 0; i < len; ++i) { y[i] = a.process (amp * std::sin (2 * M_PI * f * (i + skip) / FS)); pk = std::max (pk, std::abs (y[i])); }
    double h[11] = {}; for (int k = 1; k <= 10; ++k) { std::complex<double> s = 0; for (int i = 0; i < len; ++i) s += y[i] * std::polar (1.0, -2 * M_PI * k * f * i / FS); h[k] = std::abs (s) / len * 2; }
    double d = 0; for (int k = 2; k <= 10; ++k) d += h[k] * h[k]; double r = 0; for (double v : y) r += v * v;
    return { std::sqrt (r / len), 100 * std::sqrt (d) / h[1], a.node (N::B2), pk };
}
int main() {
    static ValveAmp a; a.setControls ({ .6, .5, .5, false }); a.prepare (FS); a.process (0);
    printf ("idle: B1 %.1f  B2 %.1f  BP %.1f  S1 %.1f  Ia %.1f mA  %.1f W each (%.0f%% of 15 W)\n", a.node (N::B1), a.node (N::B2), a.node (N::BP), a.node (N::S1), a.portCurrent (10) * 1e3, a.portCurrent (10) * a.node (N::A1), a.portCurrent (10) * a.node (N::A1) / .15);
    printf ("\nPower, 400 Hz, volume 6, all else 5 (speaker load %.1f ohm DC)\n in mV   out Vrms  distortion  supply V  power into 7.5 ohm\n", a.spkRe);
    for (double mv : { 5., 10., 20., 40., 60., 80., 100., 150., 200., 400., 800. }) { auto r = tone (a, 400, mv * 1.414e-3); printf ("%6.0f  %8.2f  %8.1f%%  %8.1f  %8.1f W\n", mv, r.rms, r.thd, r.b1, r.rms * r.rms / 7.5); }
    printf ("\nsolver: average %.2f rounds, worst %d, failures %d\n", double (a.newtonTotal) / a.steps, a.newtonWorst, a.failures);
    auto t0 = std::chrono::steady_clock::now(); double s = 0; for (int i = 0; i < 192000; ++i) s += a.process (.1 * std::sin (i * .0131) + .1 * std::sin (i * .0047));
    printf ("one second of sound at 4x takes %.0f ms  (%g)\n", std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t0).count(), s * 0);
}
