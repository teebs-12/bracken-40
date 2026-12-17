#pragma once
#include "Valves.h"
#include <memory>
#include <array>
#include <vector>
#include <cstring>
#include <cmath>
#include <cstdlib>
#include <cstdint>
/*  A 40 watt valve amp, with the whole circuit solved together, sample by sample.
    Part values come from circuit drawings. Values marked EST are estimates, because nobody has published them.  */
class ValveAmp {
public:
    struct Controls { double volume = .5, treble = .5, bass = .5; double rhythm = 0;   // rhythm: 0 = Bass input, 1 = Rhythm input
        int circuit = 0; };                                            // 0 Vintage = as drawn. 1 Cream = plates fed before the choke, and a resistor on the driver's grid. 2 Modern = Cream plus a gentler start to the breakup
    double gridStop = 220e3;                // not in the original: Cream and Modern
    // not in the original: Modern only. Less feedback and a cooler driver, so distortion builds up instead of arriving at once.
    // The small cathode capacitor matters: with the original 25 uF a soft note after a loud one is choked. The plate capacitor stops less feedback making it brighter
    double modFeedback = 22e3, modDriverK = 12e3, modDriverC = 2.2e-6, modPlateC = 470e-12;
    // --- estimates, in one place
    double hvEmf = 380, hvRs = 200;         // EST mains transformer + rectifier, set to give 354 V idle
    double scrEmf = 183, scrRs = 120;       // EST screen tap
    double biasV = -32.0;                   // the drawings say -30 to -32; this one gives 130-140% of the valves' rated heat, as measured on a real amp
    double raa = 3300, rspk = 7.5;          // published load for this kind of transformer, 7.5 ohm winding on the drawing
    double lPrimary = 22, lLeak = 9e-3, rPrimHalf = 60, rSec = .35, cPrim = 600e-12, rCore = 60e3;   // EST
    double chokeL = 1.5, chokeR = 28;       // L is EST, R measured on a real amp (27-28 ohm)
    double spkRe = 6.4, spkFs = 55, spkQ = 4.0, spkRp = 32, spkLe = .45e-3, spkRle = 28;              // EST a pair of 16 ohm speakers

    void prepare (double sampleRate) {
        fs = sampleRate; resting = false; build(); settle();
        for (int c = 0; c < 3; ++c) { auto t = std::make_unique<ValveAmp> (*this); if (c != ctl.circuit) { t->ctl.circuit = c; t->build(); t->settle(); } for (int k = 0; k < nS; ++k) idle[c][k] = t->st[k].ind ? t->hist[k] : t->hist[k] / t->st[k].g; idleV[c] = t->vPort; idleI[c] = t->iPort; idleP[c] = t->pOld; }
        rest();
    }
    void rest() {                                                   // straight to the circuit's resting state, with nothing ringing on
        const int c = ctl.circuit; for (int k = 0; k < nS; ++k) { lastLook[k] = idle[c][k]; hist[k] = st[k].ind ? idle[c][k] : idle[c][k] * st[k].g; if (k == iB1) bpV = idle[c][k]; if (k == iSC1) scV = idle[c][k]; }
        vPort = vPrev = idleV[c]; iPort = idleI[c]; pOld = idleP[c]; out = 0; resting = true; still = 0;
    }
    void setControls (const Controls& c) {
        const int from = ctl.circuit, to = c.circuit; double was[maxS]; if (from != to) for (int k = 0; k < nS; ++k) was[k] = st[k].g;
        ctl = c; resting = false; build(); if (from == to) return;
        // changing circuit: every capacitor keeps its signal but moves to the new circuit's resting voltage, so the switch doesn't thump
        for (int k = 0; k < nS; ++k) { const double shift = idle[to][k] - idle[from][k]; if (st[k].ind) hist[k] += shift; else if (was[k] > 0) hist[k] = (hist[k] / was[k] + shift) * st[k].g; }
    }
    const Controls& controls() const { return ctl; }

    double process (double vin) {
        u[0] = vin * (1 - ctl.rhythm); u[1] = vin * ctl.rhythm;
        step();
        if (! finite (out) || std::abs (out) > 500.0) { ++resets; settle(); return 0.0; }   // never let bad numbers through
        return out;
    }
    // With nothing coming in, the circuit settles and its answer stops changing, so there's no need to keep solving it
    bool atRest() const { return resting; }
    double restingOut() const { return out; }
    void watch (bool quiet, int n) {                                // after every few samples: has anything moved since the last look?
        resting = false; if (! quiet) { still = 0; return; } if ((still += n) < 256) return;
        double moved = 0; for (int k = 0; k < nS; ++k) { const double x = st[k].ind ? hist[k] : hist[k] / st[k].g; moved = std::max (moved, std::abs (x - lastLook[k])); lastLook[k] = x; }
        still = 0; resting = moved < 5e-7 && std::abs (out) < 5e-6;      // volts (amps for coils), in over a millisecond
    }
    // readouts for tests
    double node (int n) const { double s = 0; for (int k = 0; k < nS; ++k) s += XS[n][k] * hist[k]; for (int k = 0; k < nU; ++k) s += XU[n][k] * u[k]; for (int k = 0; k < nP; ++k) s -= XP[n][k] * iPort[k]; return s; }
    enum Node { G1A, K1A, G1B, K1B, P1, T1, TCUT, TBR, W, K3, FB, P3, G4, K4, KB, P4, GL1, GG1, GL2, GG2, BIAS, A1, A2, S1, S2, B1, B2, BP, SC1, SC2, CT1, CT2, SEC, SP, SPM, SPR, IN1, IN2, GD, NFB, nNodes };
    double portCurrent (int k) const { return iPort[k]; }
    int resets = 0;
    int newtonTotal = 0, newtonWorst = 0, failures = 0, rescues = 0; long steps = 0;

private:
    static constexpr int nV = nNodes + 8, nP = 14, nU = 6, maxS = 34, rP = 14, rS = 34;   // rS: states plus the output row, even for SIMD
    double fs = 192000; Controls ctl; bool be = false;
    int nS = 0; double idle[3][maxS] {};   // resting voltages (currents for coils) in each circuit
    struct State { int a, b; double g; bool ind; } st[maxS];
    std::array<double, maxS> hist {}; std::array<double, nU> u {}; std::array<double, nP> iPort {}, vPort {}, vPrev {}, pOld {};
    double A[nV][nV], XS[nV][maxS], XU[nV][nU], XP[nV][nP];
    alignas (16) double PS[nP][maxS], PU[nP][nU], K[nP][nP], SS[maxS][maxS], SU[maxS][nU], SP_[maxS][nP];
    double bpV = 354, scV = 180; // rectifier nodes, previous sample
    valve::Pentode6DQ6A pen;
    alignas (16) double cPS[maxS][rP], cPU[nU][rP], cK[nP][rP], cSS[maxS][rS], cSU[nU][rS], cSP[nP][rS];   // column by column, so the compiler can use SIMD
    int pa[nP], pb[nP];

    void R (int a, int b, double r) { G (a, b, 1.0 / r); }
    void G (int a, int b, double g) { if (a >= 0) A[a][a] += g; if (b >= 0) A[b][b] += g; if (a >= 0 && b >= 0) { A[a][b] -= g; A[b][a] -= g; } }
    void C (int a, int b, double c) { const double g = (be ? 1.0 : 2.0) * c * fs; G (a, b, g); st[nS++] = { a, b, g, false }; }
    void L (int a, int b, double l) { const double g = (be ? 1.0 : .5) / (l * fs); G (a, b, g); st[nS++] = { a, b, g, true }; }
    static bool finite (double x) { std::uint64_t b; std::memcpy (&b, &x, sizeof b); return (b & 0x7ff0000000000000ull) != 0x7ff0000000000000ull; }      // works even when the compiler is told to assume there are no bad numbers
    static double taper (double x) { return (std::pow (81.0, std::clamp (x, 0.0, 1.0)) - 1.0) / 80.0; }   // "C" log pot

    void build() {
        constexpr int gnd = -1; std::memset (A, 0, sizeof A); nS = 0;
        for (int i = 0; i < nNodes; ++i) A[i][i] += 1e-12;
        const bool cream = ctl.circuit > 0, modern = ctl.circuit == 2;
        const double vol = taper (ctl.volume), tre = taper (ctl.treble), bas = taper (ctl.bass);
        // inputs. 10k stands in for whatever drives the jack
        G (IN1, gnd, 1e3); G (IN2, gnd, 1e3);            // u is a current of 1000*v into 1 mS... see rhs
        R (IN1, G1A, 10e3); R (IN2, G1B, 10e3); R (G1A, gnd, 100e3); R (G1B, gnd, 100e3);
        R (K1A, gnd, 1800); C (K1A, gnd, 25e-6); R (K1B, gnd, 1800); C (K1B, gnd, .047e-6);
        R (BP, P1, 100e3); C (P1, T1, .02e-6); C (G1A, P1, 1.7e-12); C (G1B, P1, 1.7e-12);
        // treble and volume
        const double m = 1e6, e = 150;
        R (T1, TCUT, tre * m + e); C (TCUT, gnd, 1000e-12); R (T1, TBR, (1 - tre) * m + e); C (TBR, W, 560e-12);
        R (T1, W, (1 - vol) * m + e); R (W, gnd, vol * m + e);
        // driver, with the feedback point under its cathode
        R (K3, FB, modern ? modDriverK : 1800); C (K3, FB, modern ? modDriverC : 25e-6); R (FB, gnd, 47); R (BP, P3, 220e3); { const int g = cream ? GD : W; if (g == GD) R (W, GD, gridStop); C (g, P3, 1.7e-12); C (g, gnd, 8e-12); }
        C (P3, G4, .02e-6); R (G4, KB, 470e3); R (K4, KB, 3300); R (KB, gnd, 100e3); R (BP, P4, 100e3); C (G4, P4, 1.7e-12); C (P3, gnd, modern ? 12e-12 + modPlateC : 12e-12);
        // output grids
        C (P4, GL1, .1e-6); C (KB, GL2, .1e-6); R (GL1, BIAS, 470e3); R (GL2, BIAS, 470e3); R (GL1, GG1, 10e3); R (GL2, GG2, 10e3);
        C (GG1, gnd, 16e-12); C (GG2, gnd, 16e-12); C (GG1, A1, .55e-12); C (GG2, A2, .55e-12);
        R (BIAS, gnd, 7.67e3); C (BIAS, gnd, 47e-6);      // 10k and 33k seen together
        // supplies
        C (B1, gnd, 110e-6); C (B2, gnd, 80e-6); { const int mid = NFB + 1; R (B1, mid, chokeR); L (mid, B2, chokeL); }
        R (B2, BP, 33e3); C (BP, gnd, 8e-6); C (SC1, gnd, 50e-6); R (SC1, SC2, 180); C (SC2, gnd, 50e-6); R (SC2, S1, 47); R (SC2, S2, 47);
        // output transformer: ideal, with winding resistance, core loss, magnetising and leakage inductance
        const double n = std::sqrt (raa / rspk), h = -n / 2;     // minus: winding sense that makes the speaker feedback negative
        R (A1, CT1, rPrimHalf); R (A2, CT2, rPrimHalf); C (A1, A2, cPrim); R (A1, A2, rCore);
        const int i1 = NFB + 2, i2 = NFB + 3, is = NFB + 4, ps = NFB + 5;   // ps: ideal secondary node
        // v(CT1)-v(B2) = h*v(ps),  v(B2)-v(CT2) = h*v(ps);  h*i1 - h*i2 + ... = i into secondary
        const int ht = cream ? B1 : B2;                    // where the plates get their supply
        A[CT1][i1] += 1; A[ht][i1] -= 1; A[i1][CT1] += 1; A[i1][ht] -= 1; A[i1][ps] -= h;
        A[ht][i2] += 1; A[CT2][i2] -= 1; A[i2][ht] += 1; A[i2][CT2] -= 1; A[i2][ps] -= h;
        A[ps][i1] -= h; A[ps][i2] -= h; A[is][is] += 1;                      // (spare row)
        L (ps, gnd, lPrimary / (n * n)); { L (ps, SEC, lLeak / (n * n)); } R (SEC, SP, rSec);
        // speakers: voice coils, their inductance, and the cone resonance
        R (SP, SPM, spkRe); L (SPM, SPR, spkLe); R (SPM, SPR, spkRle);
        const double w = 2 * 3.14159265358979323846 * spkFs, cs = spkQ / (w * spkRp); R (SPR, gnd, spkRp); C (SPR, gnd, cs); L (SPR, gnd, 1.0 / (w * w * cs));
        // feedback and the Bass control
        R (SP, NFB, bas * 100e3 + 5); C (SP, NFB, .047e-6); R (NFB, FB, modern ? modFeedback : 3300);
        // ports (current flows a -> b inside the valve)
        const int a[nP] = { G1A, P1, G1B, P1, cream ? GD : W, P3, G4, P4, GG1, S1, A1, GG2, S2, A2 }, b[nP] = { K1A, K1A, K1B, K1B, K3, K3, K4, K4, -1, -1, -1, -1, -1, -1 };
        std::copy (a, a + nP, pa); std::copy (b, b + nP, pb);
        solveMatrices();
    }
    void solveMatrices() {
        if (nS > maxS) std::abort();
        constexpr int nR = maxS + nU + nP; static thread_local double M[nV][nV + nR]; std::memset (M, 0, sizeof M);
        for (int i = 0; i < nV; ++i) std::memcpy (M[i], A[i], sizeof A[i]);
        auto put = [&] (int col, int a, int b, double s) { if (a >= 0) M[a][nV + col] += s; if (b >= 0) M[b][nV + col] -= s; };
        for (int k = 0; k < nS; ++k) put (k, st[k].a, st[k].b, st[k].ind ? -1.0 : 1.0);
        put (maxS + 0, IN1, -1, 1e3); put (maxS + 1, IN2, -1, 1e3); put (maxS + 2, B1, -1, 1); put (maxS + 3, SC1, -1, 1); put (maxS + 4, BIAS, -1, 1.0 / 7.67e3);
        for (int k = 0; k < nP; ++k) put (maxS + nU + k, pa[k], pb[k], 1.0);
        for (int c = 0; c < nV; ++c) {                                          // Gauss-Jordan with row pivoting
            int p = c; for (int r = c + 1; r < nV; ++r) if (std::abs (M[r][c]) > std::abs (M[p][c])) p = r;
            if (p != c) for (int j = c; j < nV + nR; ++j) std::swap (M[p][j], M[c][j]);
            const double d = 1.0 / M[c][c]; for (int j = c; j < nV + nR; ++j) M[c][j] *= d;
            for (int r = 0; r < nV; ++r) if (r != c && M[r][c] != 0) { const double f = M[r][c]; for (int j = c; j < nV + nR; ++j) M[r][j] -= f * M[c][j]; }
        }
        for (int i = 0; i < nV; ++i) { for (int k = 0; k < maxS; ++k) XS[i][k] = k < nS ? M[i][nV + k] : 0; for (int k = 0; k < nU; ++k) XU[i][k] = M[i][nV + maxS + k]; for (int k = 0; k < nP; ++k) XP[i][k] = M[i][nV + maxS + nU + k]; }
        auto diff = [] (const double* p, const double* q, double* o, int n) { for (int i = 0; i < n; ++i) o[i] = (p ? p[i] : 0) - (q ? q[i] : 0); };
        for (int k = 0; k < nP; ++k) { const int a = pa[k], b = pb[k]; diff (a < 0 ? nullptr : XS[a], b < 0 ? nullptr : XS[b], PS[k], maxS); diff (a < 0 ? nullptr : XU[a], b < 0 ? nullptr : XU[b], PU[k], nU); diff (a < 0 ? nullptr : XP[a], b < 0 ? nullptr : XP[b], K[k], nP); }
        for (int k = 0; k < nS; ++k) { const int a = st[k].a, b = st[k].b; diff (a < 0 ? nullptr : XS[a], b < 0 ? nullptr : XS[b], SS[k], maxS); diff (a < 0 ? nullptr : XU[a], b < 0 ? nullptr : XU[b], SU[k], nU); diff (a < 0 ? nullptr : XP[a], b < 0 ? nullptr : XP[b], SP_[k], nP); }
        for (int r = 0; r < nP; ++r) { for (int k = 0; k < maxS; ++k) cPS[k][r] = PS[r][k]; for (int k = 0; k < nU; ++k) cPU[k][r] = PU[r][k]; for (int k = 0; k < nP; ++k) cK[k][r] = K[r][k]; }
        std::memset (cSS, 0, sizeof cSS); std::memset (cSU, 0, sizeof cSU); std::memset (cSP, 0, sizeof cSP);
        for (int r = 0; r <= nS; ++r) { const double* a = r < nS ? SS[r] : XS[SP]; const double* b = r < nS ? SU[r] : XU[SP]; const double* c = r < nS ? SP_[r] : XP[SP]; const int q = r < nS ? r : rS - 1;
            for (int k = 0; k < nS; ++k) cSS[k][q] = a[k]; for (int k = 0; k < nU; ++k) cSU[k][q] = b[k]; for (int k = 0; k < nP; ++k) cSP[k][q] = c[k]; }
    }
    void evalPorts (const double* v, double* i, double J[nP][nP]) const {
        for (int t = 0; t < 4; ++t) { const int g = 2 * t; const auto o = valve::triode12AX7 (v[g], v[g + 1]); i[g] = o.ig; i[g + 1] = o.ia; J[g][g] = o.dig_g; J[g][g + 1] = 0; J[g + 1][g] = o.dia_g; J[g + 1][g + 1] = o.dia_a; }
        for (int t = 0; t < 2; ++t) { const int g = 8 + 3 * t; const auto o = pen.eval (v[g], v[g + 1], v[g + 2]); for (int r = 0; r < 3; ++r) { i[g + r] = o.i[r]; for (int c = 0; c < 3; ++c) J[g + r][g + c] = o.J[r][c]; } }
    }
    void solvePivoted (const double J[nP][nP], const double* F, double* dv) const {       // slow, careful version, for rare awkward moments
        double M[nP][nP + 1];
        for (int r = 0; r < nP; ++r) { for (int c = 0; c < nP; ++c) { double q = r == c; for (int k = 0; k < nP; ++k) q += K[r][k] * J[k][c]; M[r][c] = q; } M[r][nP] = F[r]; }
        for (int c = 0; c < nP; ++c) {
            int q = c; for (int r = c + 1; r < nP; ++r) if (std::abs (M[r][c]) > std::abs (M[q][c])) q = r;
            if (q != c) for (int j = c; j <= nP; ++j) std::swap (M[q][j], M[c][j]);
            const double d = 1.0 / M[c][c]; for (int r = c + 1; r < nP; ++r) { const double f = M[r][c] * d; for (int j = c + 1; j <= nP; ++j) M[r][j] -= f * M[c][j]; }
        }
        for (int r = nP - 1; r >= 0; --r) { double q = M[r][nP]; for (int j = r + 1; j < nP; ++j) q -= M[r][j] * dv[j]; dv[r] = q / M[r][r]; }
    }
    // Newton's method on the valve equations. Returns true once v and i satisfy them.
    bool solveValves (const double* p, double* v, double* i, int& total) const {
        double J[nP][nP]; std::memset (J, 0, sizeof J);
        int it = 0; bool ok = false;
        auto residual = [&] (const double* vv, const double* ii, double* F) { double e = 0; for (int r = 0; r < rP; ++r) F[r] = vv[r] - p[r]; for (int c = 0; c < nP; ++c) { const double h = ii[c]; for (int r = 0; r < rP; ++r) F[r] += cK[c][r] * h; } for (int r = 0; r < nP; ++r) e = std::max (e, std::abs (F[r])); return e; };
        alignas (16) double F[nP]; evalPorts (v, i, J); double err = residual (v, i, F);
        for (; it < 14; ++it) {
            // (I + K J) dv = F, stored by columns; J is block diagonal
            alignas (16) double M[nP + 1][rP]; double dv[nP], big = 0;
            auto col = [&] (int c, int g0, int g1) { for (int r = 0; r < rP; ++r) M[c][r] = 0; for (int q = g0; q < g1; ++q) { const double h = J[q][c]; for (int r = 0; r < rP; ++r) M[c][r] += cK[q][r] * h; } M[c][c] += 1.0; };
            for (int g = 0; g < 8; g += 2) { col (g, g, g + 2); col (g + 1, g + 1, g + 2); }
            for (int g = 8; g < 14; g += 3) { col (g, g, g + 3); col (g + 1, g + 1, g + 3); col (g + 2, g + 1, g + 3); }
            for (int r = 0; r < rP; ++r) M[nP][r] = F[r];
            bool weak = false;
            for (int c = 0; c < nP; ++c) {
                const double piv = M[c][c]; if (std::abs (piv) < 1e-3) { weak = true; break; }
                alignas (16) double l[rP]; const double d = 1.0 / piv; for (int r = 0; r < rP; ++r) l[r] = r > c ? M[c][r] * d : 0.0;
                for (int j = c + 1; j <= nP; ++j) { const double h = M[j][c]; for (int r = 0; r < rP; ++r) M[j][r] -= l[r] * h; }
            }
            if (weak) solvePivoted (J, F, dv);
            else for (int c = nP - 1; c >= 0; --c) { const double q = M[nP][c] / M[c][c]; dv[c] = q; for (int r = 0; r < rP; ++r) M[nP][r] -= M[c][r] * q; }
            for (int r = 0; r < nP; ++r) big = std::max (big, std::abs (dv[r]));
            if (big < 2e-3) {                                                    // so close that a straight-line finish is exact enough
                for (int r = 0; r < nP; ++r) { double q = 0; const int g0 = r < 8 ? r & ~1 : 8 + (r - 8) / 3 * 3, g1 = r < 8 ? g0 + 2 : g0 + 3; for (int c = g0; c < g1; ++c) q += J[r][c] * dv[c]; v[r] -= dv[r]; i[r] -= q; }
                ok = true; ++it; break;
            }
            alignas (16) double vn[nP], in[nP], Fn[nP]; double step = 1.0, en = 0;                   // shorten the step until it really helps
            for (int h = 0; ; ++h) { for (int r = 0; r < nP; ++r) vn[r] = v[r] - step * dv[r]; evalPorts (vn, in, J); en = residual (vn, in, Fn); if (en < err * (1 - .25 * step) || h == 7) break; step *= .5; }
            std::copy (vn, vn + nP, v); std::copy (in, in + nP, i); std::copy (Fn, Fn + nP, F); err = en;
        }
        total += it; return ok;
    }
    // Slower, sturdier solver for the rare samples the quick one gives up on. A step is judged by the correction
    // still needed afterwards (same slopes), not by the raw error, which can rise on a perfectly good step.
    bool solveSturdy (const double* p, double* v, double* i, int& total) const {
        double J[nP][nP]; std::memset (J, 0, sizeof J); double F[nP], Fn[nP], A[nP][nP], dv[nP], dn[nP], vn[nP], in[nP]; int perm[nP]; double damp = 1.0;
        auto residual = [&] (const double* vv, const double* ii, double* out_) { for (int r = 0; r < nP; ++r) { double q = vv[r] - p[r]; for (int c = 0; c < nP; ++c) q += cK[c][r] * ii[c]; out_[r] = q; } };
        auto solve = [&] (const double* b, double* x) {
            for (int r = 0; r < nP; ++r) { double q = b[perm[r]]; for (int c = 0; c < r; ++c) q -= A[r][c] * x[c]; x[r] = q; }
            for (int r = nP - 1; r >= 0; --r) { double q = x[r]; for (int c = r + 1; c < nP; ++c) q -= A[r][c] * x[c]; x[r] = q / A[r][r]; } };
        auto size = [] (const double* x) { double e = 0; for (int r = 0; r < nP; ++r) e += x[r] * x[r]; return std::sqrt (e); };
        evalPorts (v, i, J); residual (v, i, F);
        for (int it = 0; it < 60; ++it, ++total) {
            for (int r = 0; r < nP; ++r) { perm[r] = r; for (int c = 0; c < nP; ++c) { double q = r == c; for (int k = 0; k < nP; ++k) q += cK[k][r] * J[k][c]; A[r][c] = q; } }
            for (int c = 0; c < nP; ++c) {
                int b = c; for (int r = c + 1; r < nP; ++r) if (std::abs (A[r][c]) > std::abs (A[b][c])) b = r;
                if (b != c) { std::swap (perm[b], perm[c]); for (int k = 0; k < nP; ++k) std::swap (A[b][k], A[c][k]); }
                if (std::abs (A[c][c]) < 1e-12) return false;
                for (int r = c + 1; r < nP; ++r) { const double l = A[r][c] /= A[c][c]; for (int k = c + 1; k < nP; ++k) A[r][k] -= l * A[c][k]; }
            }
            solve (F, dv); const double want = size (dv);
            if (want < 1e-3) { for (int r = 0; r < nP; ++r) v[r] -= dv[r]; evalPorts (v, i, J); return true; }
            double step = std::min (1.0, damp * 2.0);
            for (int h = 0; h < 14; ++h, step *= .5) {
                for (int r = 0; r < nP; ++r) vn[r] = v[r] - step * dv[r];
                evalPorts (vn, in, J); residual (vn, in, Fn); solve (Fn, dn);
                if (size (dn) <= want * (1 - .25 * step)) break;
            }
            damp = step; std::copy (vn, vn + nP, v); std::copy (in, in + nP, i); std::copy (Fn, Fn + nP, F);
        }
        return false;
    }
    void step() {
        u[2] = std::max (0.0, (hvEmf - bpV) / hvRs); u[3] = std::max (0.0, (scrEmf - scV) / scrRs); u[4] = biasV; u[5] = 0;
        alignas (16) double p[nP] = {};
        for (int k = 0; k < nS; ++k) { const double h = hist[k]; for (int r = 0; r < rP; ++r) p[r] += cPS[k][r] * h; }
        for (int k = 0; k < nU; ++k) { const double h = u[k]; for (int r = 0; r < rP; ++r) p[r] += cPU[k][r] * h; }
        alignas (16) double v[nP], i[nP]; int it = 0;
        for (int r = 0; r < nP; ++r) v[r] = 2 * vPort[r] - vPrev[r];            // start from where things were heading
        bool ok = solveValves (p, v, i, it);
        if (! ok) {                                                              // start again from the last good point, then walk there if need be
            for (int r = 0; r < nP; ++r) v[r] = vPort[r]; ok = solveSturdy (p, v, i, it); ++rescues;
            for (int parts = 8; ! ok && parts <= 128; parts *= 4) {
                for (int r = 0; r < nP; ++r) v[r] = vPort[r]; double q[nP];
                for (int k = 1; k <= parts; ++k) { for (int r = 0; r < nP; ++r) q[r] = pOld[r] + (p[r] - pOld[r]) * k / parts; ok = solveSturdy (q, v, i, it); }
            }
        }
        std::copy (p, p + nP, pOld.begin());
        if (! ok) ++failures; newtonTotal += it; newtonWorst = std::max (newtonWorst, it); ++steps;
        for (int r = 0; r < nP; ++r) { vPrev[r] = vPort[r]; vPort[r] = v[r]; iPort[r] = i[r]; }
        alignas (16) double vs[rS] = {};
        for (int k = 0; k < nS; ++k) { const double h = hist[k]; for (int r = 0; r < rS; ++r) vs[r] += cSS[k][r] * h; }
        for (int k = 0; k < nU; ++k) { const double h = u[k]; for (int r = 0; r < rS; ++r) vs[r] += cSU[k][r] * h; }
        for (int k = 0; k < nP; ++k) { const double h = i[k]; for (int r = 0; r < rS; ++r) vs[r] -= cSP[k][r] * h; }
        out = vs[rS - 1]; bpV = vs[iB1]; scV = vs[iSC1];
        for (int k = 0; k < nS; ++k) { const double g = st[k].g; hist[k] = be ? (st[k].ind ? hist[k] + g * vs[k] : g * vs[k]) : (st[k].ind ? hist[k] + 2 * g * vs[k] : 2 * g * vs[k] - hist[k]); }
    }
    double out = 0;
    bool resting = false; int still = 0; std::array<double, maxS> lastLook {}; std::array<double, nP> idleV[3] {}, idleI[3] {}, idleP[3] {};
    int iB1 = -1, iSC1 = -1;
    void settle() {
        // find the idle state with big, heavily damped steps, then hand it to the real-time solver
        const double keep = fs; be = true; fs = 500; build(); findSupplies(); u = {}; bpV = 350; scV = 178;
        auto setCap = [&] (int a, int b, double v) { for (int k = 0; k < nS; ++k) if (! st[k].ind && st[k].a == a && st[k].b == b) hist[k] = st[k].g * v; };
        hist = {}; setCap (B1, -1, 354); setCap (B2, -1, 350); setCap (BP, -1, 270); setCap (SC1, -1, 180); setCap (SC2, -1, 178); setCap (BIAS, -1, biasV);
        for (auto [a, v] : { std::pair { 1, 170. }, { 3, 170. }, { 5, 150. }, { 7, 170. }, { 9, 178. }, { 10, 350. }, { 12, 178. }, { 13, 350. } }) vPort[a] = v;
        for (int g : { 0, 2, 4, 6 }) vPort[g] = -1.5; vPort[8] = vPort[11] = biasV; vPrev = vPort;
        for (int n = 0; n < 6000; ++n) step();
        std::array<double, maxS> phys {}; for (int k = 0; k < nS; ++k) phys[k] = st[k].ind ? hist[k] : hist[k] / st[k].g;
        be = false; fs = keep; build(); for (int k = 0; k < nS; ++k) hist[k] = st[k].ind ? phys[k] : phys[k] * st[k].g;
        vPrev = vPort; for (int n = 0; n < 2000; ++n) step(); newtonTotal = newtonWorst = failures = rescues = 0; steps = 0;
    }
    void findSupplies() { for (int k = 0; k < nS; ++k) { if (! st[k].ind && st[k].a == B1 && st[k].b == -1) iB1 = k; if (! st[k].ind && st[k].a == SC1 && st[k].b == -1) iSC1 = k; } }
};
