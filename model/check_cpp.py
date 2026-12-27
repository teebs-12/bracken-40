# Checks the C++ engine against PyTorch (same numbers?) and against the true circuit (same sound?), at 48 kHz and at 2x.
# check_cpp.py <train folder> <circuit> <model tag> <studentcheck binary>
import sys, os, json, subprocess, numpy as np, soundfile as sf, torch, tempfile
from scipy.signal import resample_poly
W, circuit, tag, exe = sys.argv[1], int(sys.argv[2]), sys.argv[3], sys.argv[4]
sys.argv = [sys.argv[0], W, str(circuit), "48", "0"]
m = json.load(open(f"{W}/models/{tag}.json")); H = m["hidden"]
class Net(torch.nn.Module):
    def __init__(s, H, NC=5):
        super().__init__(); s.rnn = torch.nn.GRU(1 + NC, H, batch_first=True); s.lin = torch.nn.Linear(H, 1)
        s.gain = torch.nn.Sequential(torch.nn.Linear(NC, 16), torch.nn.Tanh(), torch.nn.Linear(16, 1))
    def forward(s, x, c):
        inp = torch.cat([x.unsqueeze(-1), c.unsqueeze(1).expand(-1, x.shape[1], -1)], -1); o, _ = s.rnn(inp); return s.lin(o).squeeze(-1) * torch.exp(s.gain(c))
net = Net(H); net.load_state_dict(torch.load(f"{W}/models/{tag}.pt")); net.eval()
rows = []
for f in os.listdir(f"{W}/data"):
    if f.startswith("settings") and f.endswith(".tsv"):
        for l in open(f"{W}/data/{f}"):
            p, c, v, t, b, r, name = l.rstrip("\n").split("\t")
            if int(c) == circuit and name.startswith("test") and os.path.exists(f"{W}/data/out/{name}"): rows.append((p, float(v), float(t), float(b), int(r), name))
rows.sort(key=lambda r: r[5]); tmp = tempfile.mkdtemp()
def run(x, knobs, rate):
    fi, fo = f"{tmp}/in.f32", f"{tmp}/out.f32"; x.astype(np.float32).tofile(fi)
    subprocess.run([exe, fi, fo] + [str(k) for k in knobs] + [str(rate)], check=True); return np.fromfile(fo, np.float32)
def esr(p, y): return float(np.sum((p - y) ** 2) / np.sum(y ** 2))
print(f"circuit {circuit} ({tag})")
for p, v, t, b, r, name in rows[:6]:
    x, _ = sf.read(p, dtype='float32'); y, _ = sf.read(f"{W}/data/out/{name}", dtype='float32'); x = x[:48000 * 4] * 2.5; y = y[:48000 * 4]
    knobs = [v / 10, t / 10, b / 10, r]
    feats = np.array([[v / 10, t / 10, b / 10, r, np.log10(v / 10 + 0.01) / 2 + 1]], np.float32)
    with torch.no_grad(): pt = net(torch.from_numpy(x[None] * m["in_scale_volts"]), torch.from_numpy(feats)).numpy()[0] * m["out_scale"]
    c48 = run(x, knobs, 48000)
    up = resample_poly(x, 2, 1).astype(np.float32); c96 = resample_poly(run(up, knobs, 96000), 1, 2)[:len(x)]
    s = slice(4800, None)
    print(f"  vol {v:4.1f} tre {t:4.1f} bass {b:4.1f} {'rhythm' if r else 'bass  '}  C++ vs PyTorch: {np.max(np.abs(c48 - pt)) / np.max(np.abs(pt)):.1e} of peak | vs true circuit: 48k {esr(c48[s], y[s]):.3f}, 2x {esr(c96[s], y[s]):.3f}  level 48k {10*np.log10(np.sum(c48[s]**2)/np.sum(y[s]**2)):+.2f} dB, 2x {10*np.log10(np.sum(c96[s]**2)/np.sum(y[s]**2)):+.2f} dB")
