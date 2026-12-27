# Builds the teaching set: dry guitar, played at many levels, cut into pieces, plus test tones. All 48 kHz mono.
import sys, glob, os, numpy as np, soundfile as sf
rng = np.random.default_rng(7); out = sys.argv[1]; srcs = sys.argv[2:]
fs = 48000; pieces = []
def active(x, thr):    # drop long silences
    e = np.sqrt(np.convolve(x * x, np.ones(2400) / 2400, 'same')); keep = e > thr
    return x[keep]
for f in srcs:
    x, r = sf.read(f, dtype='float32', always_2d=True); x = x[:, 0]; assert r == fs, f
    pk = np.max(np.abs(x)) + 1e-9; x = active(x, pk * 0.003)
    print(f"{os.path.basename(f)[:40]:40s} peak {20*np.log10(pk):6.1f} dBFS, {len(x)/fs:5.1f} s kept")
    for i in range(0, len(x) - fs * 2, fs * 3): pieces.append(x[i:i + fs * 3])
rng.shuffle(pieces)
# levels: each piece gets a level so its peak lands between -36 and -3 dBFS (0.04 V to 1.8 V at the jack)
seg = []
for p in pieces:
    target = 10 ** (rng.uniform(-36, -3) / 20); g = target / (np.max(np.abs(p)) + 1e-9)
    fade = np.minimum(1, np.minimum(np.arange(len(p)), np.arange(len(p))[::-1]) / 480.0); seg.append((p * g * fade).astype(np.float32))
# test tones: decaying plucked chords and a slow sweep, at several levels
t = np.arange(int(fs * 2.5)) / fs
for lvl in (-30, -18, -9, -3):
    for root in (82.4, 110, 146.8, 196):
        y = sum(np.sin(2 * np.pi * root * m * (1 + 0.0004 * m * m) * t) / m ** 1.2 * np.exp(-t * (1.5 + m * .6)) for m in range(1, 16))
        seg.append((y / np.max(np.abs(y)) * 10 ** (lvl / 20)).astype(np.float32))
sw = np.sin(2 * np.pi * 40 * (np.exp(t * 2.4 / 2.5 * np.log(150)) - 1) / (np.log(150) * 2.4 / 2.5))
for lvl in (-30, -12, -3): seg.append((sw * 10 ** (lvl / 20) * np.minimum(1, t * 20)).astype(np.float32))
x = np.concatenate([np.concatenate([s, np.zeros(fs // 10, np.float32)]) for s in seg])
sf.write(out, x, fs, subtype='FLOAT'); print(f"teaching set: {len(x)/fs/60:.1f} minutes, {len(seg)} pieces -> {out}")
