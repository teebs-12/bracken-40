# Compare saved models on the current test settings, by name.  compare.py <train folder> <circuit> <tag>...
import sys, glob, os, numpy as np, soundfile as sf, torch
W, circuit, tags = sys.argv[1], int(sys.argv[2]), sys.argv[3:]
torch.set_num_threads(4)
def feats(v, t, b, r): return [v / 10, t / 10, b / 10, r, np.log10(v / 10 + 0.01) / 2 + 1]
rows = {}
for f in glob.glob(f"{W}/data/settings*.tsv"):
    for l in open(f):
        p, c, v, t, b, r, name = l.rstrip("\n").split("\t"); rows[name] = (p, int(c), float(v), float(t), float(b), int(r))
class Net(torch.nn.Module):
    def __init__(s, H, NC=5):
        super().__init__(); s.rnn = torch.nn.GRU(1 + NC, H, batch_first=True); s.lin = torch.nn.Linear(H, 1)
        s.gain = torch.nn.Sequential(torch.nn.Linear(NC, 16), torch.nn.Tanh(), torch.nn.Linear(16, 1))
    def forward(s, x, c):
        inp = torch.cat([x.unsqueeze(-1), c.unsqueeze(1).expand(-1, x.shape[1], -1)], -1); o, _ = s.rnn(inp)
        return s.lin(o).squeeze(-1) * torch.exp(s.gain(c))
nets = []
for t in tags:
    n = Net(48); n.load_state_dict(torch.load(f"{W}/models/{t}_c{circuit}_h48.pt")); n.eval(); nets.append(n)
print("setting".ljust(34), "  ".join(t.rjust(14) for t in tags))
for name, (p, c, v, t, b, r) in sorted(rows.items()):
    if c != circuit or not name.startswith("test"): continue
    x, _ = sf.read(p, dtype='float32'); y, _ = sf.read(f"{W}/data/out/{name}", dtype='float32'); x = x * 20; y = y / 30
    out = []
    with torch.no_grad():
        for n in nets:
            q = n(torch.from_numpy(x[None]), torch.tensor([feats(v, t, b, r)], dtype=torch.float32)).numpy()[0, 2000:]; yy = y[2000:]
            out.append(f"{np.sum((q-yy)**2)/np.sum(yy**2):.3f} {10*np.log10(np.sum(q**2)/np.sum(yy**2)):+5.1f}dB")
    print(f"{os.path.basename(p)[:12]} v{v:.1f} t{t:.1f} b{b:.1f} r{r}".ljust(34), "  ".join(o.rjust(14) for o in out))
