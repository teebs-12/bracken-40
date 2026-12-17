// Checks the valve formulas' slopes against small nudges. Wrong slopes make the solver struggle.
#include "../source/Valves.h"
#include <cstdio>
int main() {
    double worstT = 0, worstP = 0; valve::Pentode6DQ6A p; const double h = 1e-5;
    for (double g = -5; g <= 3; g += .25) for (double a : { .5, 5., 15., 30., 90., 190., 260. }) {
        auto o = valve::triode12AX7 (g, a), g1 = valve::triode12AX7 (g + h, a), g0 = valve::triode12AX7 (g - h, a), a1 = valve::triode12AX7 (g, a + h), a0 = valve::triode12AX7 (g, a - h);
        for (auto [n, m] : { std::pair { (g1.ia - g0.ia) / 2 / h, o.dia_g }, { (a1.ia - a0.ia) / 2 / h, o.dia_a }, { (g1.ig - g0.ig) / 2 / h, o.dig_g } }) { const double e = std::abs (n - m) / (std::abs (n) + 1e-7); if (e > worstT) { worstT = e; printf ("triode  Vg %.2f Va %.1f: by nudge %.4e, formula %.4e\n", g, a, n, m); } } }
    for (double g = -90; g <= 2; g += 4) for (double s : { 2., 60., 168., 182. }) for (double a : { 2., 15., 33., 45., 160., 350., 600. }) { const double x[3] = { g, s, a }; auto o = p.eval (g, s, a);
        for (int c = 0; c < 3; ++c) { double y[3] = { x[0], x[1], x[2] }, z[3] = { x[0], x[1], x[2] }; y[c] += h; z[c] -= h; auto u = p.eval (y[0], y[1], y[2]), d = p.eval (z[0], z[1], z[2]); for (int r = 0; r < 3; ++r) { const double n = (u.i[r] - d.i[r]) / 2 / h, e = std::abs (n - o.J[r][c]) / (std::abs (n) + 1e-6); if (e > worstP) { worstP = e; printf ("pentode current %d, voltage %d at %.0f/%.0f/%.0f: by nudge %.4e, formula %.4e\n", r, c, g, s, a, n, o.J[r][c]); } } } }
    printf ("worst triode %.2e, worst pentode %.2e\n", worstT, worstP);
}
