# Turns a trained model (the JSON that train.py writes) into a C++ header the plugin compiles in.
# Usage: python3 export_cpp.py <model.json> <Name> <out.h>
import json, sys
m = json.load(open(sys.argv[1])); name, out = sys.argv[2], sys.argv[3]; sd = m["state_dict"]; H = m["hidden"]
def num(x): t = f"{x:.9g}"; return t + ("f" if any(ch in t for ch in ".e") else ".0f")
def arr(v): return "{ " + ", ".join(num(x) for x in v) + " }"
def flat(v): return [x for row in v for x in row] if isinstance(v[0], list) else v
wih, whh = sd["rnn.weight_ih_l0"], sd["rnn.weight_hh_l0"]     # (3H, 1+NC), (3H, H)
NC = len(wih[0]) - 1; G1 = len(sd["gain.0.bias"])
lines = [f"// Made by model/export_cpp.py from a model trained on the true circuit ({name}). Don't edit by hand.", "#pragma once",
         f"struct model_{name} {{", f"static constexpr int H = {H}, NC = {NC}, G1 = {G1};",
         f"static constexpr float inScaleVolts = {num(m['in_scale_volts'])}, outScale = {num(m['out_scale'])};",
         f"static constexpr float wx[3 * H] = {arr([r[0] for r in wih])};",
         f"static constexpr float wc[3 * H * NC] = {arr([x for r in wih for x in r[1:]])};",
         f"static constexpr float whT[H * 3 * H] = {arr([whh[r][j] for j in range(H) for r in range(3 * H)])};",
         f"static constexpr float bi[3 * H] = {arr(sd['rnn.bias_ih_l0'])};", f"static constexpr float bh[3 * H] = {arr(sd['rnn.bias_hh_l0'])};",
         f"static constexpr float wo[H] = {arr(flat(sd['lin.weight']))};", f"static constexpr float bo = {num(sd['lin.bias'][0])};",
         f"static constexpr float g0w[G1 * NC] = {arr(flat(sd['gain.0.weight']))};", f"static constexpr float g0b[G1] = {arr(sd['gain.0.bias'])};",
         f"static constexpr float g1w[G1] = {arr(flat(sd['gain.2.weight']))};", f"static constexpr float g1b = {num(sd['gain.2.bias'][0])};", "};"]
open(out, "w").write("\n".join(lines) + "\n"); print(f"wrote {out}: hidden {H}, {NC} knob inputs")
