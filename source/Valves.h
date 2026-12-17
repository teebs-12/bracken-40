#pragma once
#include <cmath>
#include <algorithm>
// Valve models. Triode: Dempwolf/Zolzer 2011 (12AX7, RSD-1 parameter set).
// 6DQ6A: own formula, fitted to GE data sheet ET-T1449 (see model/fit_6dq6a.py).
namespace valve {
inline double softplus (double x, double& d) {            // ln(1+e^x), d = derivative
    if (x > 30.0)  { d = 1.0; return x; }
    if (x < -40.0) { d = std::exp (x); return d; }
    const double e = std::exp (x); d = e / (1.0 + e); return std::log1p (e);
}
struct TriodeOut { double ig, ia, dig_g, dia_g, dia_a; };
inline TriodeOut triode12AX7 (double vgk, double vak) {
    constexpr double G = 2.242e-3, mu = 103.2, gam = 1.26, C = 3.40, Gg = 6.177e-4, xi = 1.314, Cg = 9.901;
    double d; const double s = softplus (C * (vak / mu + vgk), d) / C;
    const double ik = G * std::pow (s, gam), dk = s > 0 ? gam * ik / s * d : 0.0;
    double dg; const double q = softplus (Cg * vgk, dg) / Cg;
    const double ig = Gg * std::pow (q, xi), digg = q > 0 ? xi * ig / q * dg : 0.0;
    // smooth cut-off so the plate never conducts backwards
    double w = 1, dw = 0; if (vak < 20.0) { const double z = std::max (vak, 0.0) / 20.0; w = z * (2 - z); dw = vak > 0 ? 2 * (1 - z) / 20.0 : 0; }
    const double ia0 = std::max (ik - ig, 0.0), on = ik > ig ? 1.0 : 0.0;
    return { ig, ia0 * w + 1e-9 * vak, digg + 1e-12, on * (dk - digg) * w, on * dk / mu * w + ia0 * dw + 1e-9 };
}
struct PentodeOut { double i[3]; double J[3][3]; };       // order: g1, g2, plate (to cathode)
struct Pentode6DQ6A {
    double mu = 4.228, mua = 78.48, C = .0900, G = .41519e-3, ga = 1.8655, g = 9.97e-3, n = 9.0, s = 12.88e-3, V1 = 112.0, q = 1.0844, b = .5, off = -3.646;
    inline PentodeOut eval (double vg, double v2, double va) const {
        PentodeOut o;
        double de; const double E = softplus (C * (vg + v2 / mu + va / mua + off), de) / C;
        const double I0 = G * std::pow (E, ga) + 1e-9, dI = ga * I0 / std::max (E, 1e-12) * de;
        const double dI_g = dI, dI_2 = dI / mu, dI_a = dI / mua;
        double dv; const double vp = softplus (va * 2.0, dv) / 2.0;
        // smooth minimum of (g*va) and I0
        const double A = g * vp + 1e-12, u = A / I0, un = std::pow (u, n), r = std::pow (1.0 + un, -1.0 / n);
        const double Ia = A * r, dIa_A = r / (1.0 + un), dIa_0 = Ia / I0 * (un / (1.0 + un));
        const double f = 1.0 / (1.0 + vp / V1), S = s * std::pow (I0 * 10.0, q);
        double ds; const double v2p = softplus (v2 * .5, ds); const double lim = v2p / (v2p + 5.0), dlim = 5.0 / ((v2p + 5.0) * (v2p + 5.0)) * ds * .5; // no screen current without screen volts
        const double I20 = S * f + b * (I0 - Ia), I2 = I20 * lim;
        const double dS0 = q * S / I0;
        const double d20 = (dS0 * f + b * (1 - dIa_0)) * lim, d2A = -b * dIa_A * lim, d2v = -S * f * f / V1 * dv * lim;
        double dg; const double Gg = 2.0e-3, Cg = 4.0; const double gq = softplus (Cg * vg, dg) / Cg; const double Ig = Gg * std::pow (gq, 1.4);
        o.i[0] = Ig; o.i[1] = I2; o.i[2] = Ia;
        o.J[0][0] = (gq > 0 ? 1.4 * Ig / gq * dg : 0) + 1e-12; o.J[0][1] = o.J[0][2] = 0;
        o.J[1][0] = d20 * dI_g; o.J[1][1] = d20 * dI_2 + I20 * dlim; o.J[1][2] = d20 * dI_a + d2A * g * dv + d2v;
        o.J[2][0] = dIa_0 * dI_g; o.J[2][1] = dIa_0 * dI_2; o.J[2][2] = dIa_0 * dI_a + dIa_A * g * dv;
        return o;
    }
};
}
