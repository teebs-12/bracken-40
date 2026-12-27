# Teaches a small recurrent network to sound like the true circuit, for one circuit position.
# Usage: train.py <train folder> <circuit 0|1|2> <hidden size> <minutes> [tag] [threads]
# Recipe after Wright et al. (DAFx 2019): GRU + linear output, knobs as extra inputs,
# error-to-signal loss after pre-emphasis, plus a DC term; truncated backprop through time.
# Added here: the input is scaled up, a tiny side network turns the knobs into an overall output gain
# (the amp's gain spans 60 dB across Volume), and each setting's error is measured against its own loudness.
import sys, glob, time, json, os, numpy as np, soundfile as sf, torch
W, circuit, H, minutes = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), float(sys.argv[4])
tag = sys.argv[5] if len(sys.argv) > 5 else f"c{circuit}_h{H}"; torch.set_num_threads(int(sys.argv[6]) if len(sys.argv) > 6 else 3)
torch.manual_seed(0); np.random.seed(0)
IN_SCALE, OUT_SCALE = 2.5 * 8, 1 / 30.0      # file units -> network input (8 x volts); speaker volts -> target
def feats(v, t, b, r): return [v / 10, t / 10, b / 10, r, np.log10(v / 10 + 0.01) / 2 + 1]
rows = {}
for f in glob.glob(f"{W}/data/settings*.tsv"):
    for l in open(f):
        p, c, v, t, b, r, name = l.rstrip("\n").split("\t"); rows[name] = (p, int(c), float(v), float(t), float(b), int(r))
def load(split):
    xs, ys, cs = [], [], []
    for name, (p, c, v, t, b, r) in sorted(rows.items()):
        if c != circuit or not name.startswith(split) or not os.path.exists(f"{W}/data/out/{name}"): continue
        x, _ = sf.read(p, dtype='float32'); y, _ = sf.read(f"{W}/data/out/{name}", dtype='float32')
        xs.append(x * IN_SCALE); ys.append(y * OUT_SCALE); cs.append(feats(v, t, b, r))
    Y = np.stack(ys); E = np.mean(Y ** 2, 1); return np.stack(xs), Y, np.array(cs, np.float32), np.maximum(E, 1e-3 * E.mean()).astype(np.float32)
X, Y, C, E = load("train"); Xt, Yt, Ct, Et = load("test")
print(f"circuit {circuit}: {len(X)} training and {len(Xt)} test settings, hidden {H}", flush=True)

class Net(torch.nn.Module):
    def __init__(s, H, NC=5):
        super().__init__(); s.rnn = torch.nn.GRU(1 + NC, H, batch_first=True); s.lin = torch.nn.Linear(H, 1)
        s.gain = torch.nn.Sequential(torch.nn.Linear(NC, 16), torch.nn.Tanh(), torch.nn.Linear(16, 1))     # knobs -> log output gain
    def forward(s, x, c, h=None):       # x: (B,T)  c: (B,NC)
        inp = torch.cat([x.unsqueeze(-1), c.unsqueeze(1).expand(-1, x.shape[1], -1)], -1); o, h = s.rnn(inp, h)
        return s.lin(o).squeeze(-1) * torch.exp(s.gain(c)), h
def pre(y): return y[:, 1:] - 0.85 * y[:, :-1]
def loss_fn(p, y, en):
    e = ((pre(p) - pre(y)) ** 2).mean(1) / (0.15 * en); d = (p.mean(1) - y.mean(1)) ** 2 / en; return (e + d).mean()

net = Net(H)
if os.environ.get('INIT'): net.load_state_dict(torch.load(os.environ['INIT'])); print('continuing from', os.environ['INIT'], flush=True)
opt = torch.optim.Adam(net.parameters(), float(os.environ.get('LR', '4e-3'))); sched = torch.optim.lr_scheduler.ReduceLROnPlateau(opt, factor=.5, patience=3)
B, SEQ, WARM, STEP = 128, 9216, 1024, 1024
def evaluate():
    net.eval(); res = []
    with torch.no_grad():
        for i in range(len(Xt)):
            p, _ = net(torch.from_numpy(Xt[i:i + 1]), torch.from_numpy(Ct[i:i + 1])); p = p.numpy()[0, 2000:]; y = Yt[i, 2000:]
            e = np.sum((p - y) ** 2) / np.sum(y ** 2); lv = 10 * np.log10(np.sum(p ** 2) / np.sum(y ** 2)); res.append((e, lv))
    net.train(); return np.array(res)
t0 = time.time(); epoch = 0; best = 9e9; os.makedirs(f"{W}/models", exist_ok=True)
while time.time() - t0 < minutes * 60:
    epoch += 1; losses = []
    for _ in range(20):
        idx = np.random.randint(0, len(X), B); st = np.random.randint(0, X.shape[1] - SEQ, B)
        x = torch.from_numpy(np.stack([X[i, s:s + SEQ] for i, s in zip(idx, st)])); y = torch.from_numpy(np.stack([Y[i, s:s + SEQ] for i, s in zip(idx, st)]))
        c = torch.from_numpy(C[idx]); en = torch.from_numpy(E[idx])
        with torch.no_grad(): _, h = net(x[:, :WARM], c)
        for a in range(WARM, SEQ - STEP + 1, STEP):
            p, h = net(x[:, a:a + STEP], c, h); loss = loss_fn(p, y[:, a:a + STEP], en); opt.zero_grad(); loss.backward(); torch.nn.utils.clip_grad_norm_(net.parameters(), 1.0); opt.step(); h = h.detach(); losses.append(loss.item())
    r = evaluate(); m = np.median(r[:, 0]) if os.environ.get('PICK') != 'mean' else r[:, 0].mean(); sched.step(m)     # PICK=mean: keep the model with the best average, so one weak setting counts
    if m < best: best = m; torch.save(net.state_dict(), f"{W}/models/{tag}.pt")
    print(f"epoch {epoch:3d}  {(time.time() - t0) / 60:5.1f} min  train {np.mean(losses):.4f}  test error median {m:.4f} mean {r[:, 0].mean():.4f} worst {r[:, 0].max():.4f}  level {np.median(r[:, 1]):+.2f} dB (worst {np.abs(r[:, 1]).max():.2f})  lr {opt.param_groups[0]['lr']:.1e}", flush=True)
net.load_state_dict(torch.load(f"{W}/models/{tag}.pt")); sd = {k: v.numpy().tolist() for k, v in net.state_dict().items()}
json.dump({"hidden": H, "circuit": circuit, "in_scale_volts": IN_SCALE / 2.5, "out_scale": 1 / OUT_SCALE, "features": "volume/10, treble/10, bass/10, rhythm, log10(volume/10+0.01)/2+1", "state_dict": sd}, open(f"{W}/models/{tag}.json", "w"))
r = evaluate(); print("FINAL test error per setting:", " ".join(f"{e:.3f}" for e in r[:, 0]), "| level dB:", " ".join(f"{l:+.1f}" for l in r[:, 1]), flush=True)
