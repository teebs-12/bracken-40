# More teaching examples at normal guitar levels (peaks -36 to -3 dBFS, the same as the main set), new random settings.
import sys, numpy as np, soundfile as sf, os
W = sys.argv[1]; jobs = int(sys.argv[2]); rng = np.random.default_rng(31); fs = 48000
x, _ = sf.read(f"{W}/data/corpus.wav", dtype='float32'); rows = []
for circuit in (0, 1, 2):
    for split, count in (("train", 84), ("test", 0)):
        for k in range(count):
            v = rng.uniform(0, 10); t = rng.uniform(0, 10); b = rng.uniform(0, 10); r = int(rng.integers(0, 2))
            L = 16 * fs; s = int(rng.integers(0, len(x) - L)); piece = x[s:s + L]
            piece = piece * (10 ** (rng.uniform(-36, -3) / 20) / (np.max(np.abs(piece)) + 1e-9))
            name = f"{split}_more_c{circuit}_{k:03d}"; sf.write(f"{W}/data/in/{name}.wav", piece.astype(np.float32), fs, subtype='FLOAT')
            rows.append((f"{W}/data/in/{name}.wav", circuit, v, t, b, r, f"{name}.wav"))
with open(f"{W}/data/settings_more.tsv", "w") as f:
    for row in rows: f.write("\t".join(str(round(c, 3)) if isinstance(c, float) else str(c) for c in row) + "\n")
for j in range(jobs):
    with open(f"{W}/data/jobs_more{j}.txt", "w") as f:
        for row in rows[j::jobs]: f.write("\t".join(str(c) for c in row) + "\n")
print(len(rows), "renders in", jobs, "lists")
