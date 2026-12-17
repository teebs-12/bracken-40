#include "../source/Amp.h"
#include <cstdio>
#include <chrono>
int main() {
    static ValveAmp a; a.setControls ({ .5, .5, .5, false }); a.prepare (192000);
    using N = ValveAmp; auto p = [&] (const char* n, int k, const char* ref) { printf ("%-26s %8.2f V   %s\n", n, a.node (k), ref); };
    a.process (0);
    p ("Main supply", N::B1, "about 354"); p ("After choke", N::B2, "346-350"); p ("Screen supply", N::SC1, "about 181"); p ("Screen at valve", N::S1, "175-176");
    p ("Output grid", N::GG1, "-28 to -32"); p ("Preamp supply", N::BP, "about 270"); p ("V1 plates", N::P1, ""); p ("V1A cathode", N::K1A, ""); p ("V2A plate", N::P3, ""); p ("V2A cathode", N::K3, ""); p ("Splitter plate", N::P4, ""); p ("Splitter cathode", N::K4, ""); p ("Splitter lower node", N::KB, "");
    printf ("Output valves  Ia %.1f / %.1f mA  Ig2 %.2f mA  dissipation %.1f W each\n", a.portCurrent (10) * 1e3, a.portCurrent (13) * 1e3, a.portCurrent (9) * 1e3, a.portCurrent (10) * a.node (N::A1));
    printf ("Idle speaker voltage %.5f  failures %d\n", a.node (N::SP), a.failures);
}
