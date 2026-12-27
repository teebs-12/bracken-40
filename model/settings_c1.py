# Picks the settings and the slice of the teaching set that each one plays, and writes the teacher's job lists.
import sys, numpy as np, soundfile as sf, os
W = sys.argv[1]; jobs = int(sys.argv[2]); rng = np.random.default_rng(12); fs = 48000
x, _ = sf.read(f"{W}/data/corpus.wav", dtype='float32'); os.makedirs(f"{W}/data/in", exist_ok=True)
rows = []
for circuit in (1,):
    for split, count in (("train", 120), ("test", 16)):
        for k in range(count):
            v = rng.uniform(0, 10); t = rng.uniform(0, 10); b = rng.uniform(0, 10); r = int(rng.integers(0, 2))
            if split == "train" and k < 16:     # make sure the corners are there
                v, t, b = (10 if k & 1 else 0), (10 if k & 2 else 0), (10 if k & 4 else 0); r = (k >> 3) & 1
            L = 16 * fs; s = int(rng.integers(0, len(x) - L)); name = f"{split}_c{circuit}_{k:03d}"
            sf.write(f"{W}/data/in/{name}.wav", x[s:s + L], fs, subtype='FLOAT')
            rows.append((f"{W}/data/in/{name}.wav", circuit, v, t, b, r, f"{name}.wav"))
with open(f"{W}/data/settings_c1.tsv", "w") as f:
    for row in rows: f.write("\t".join(str(round(c, 3)) if isinstance(c, float) else str(c) for c in row) + "\n")
for j in range(jobs):
    with open(f"{W}/data/jobs_c1_{j}.txt", "w") as f:
        for row in rows[j::jobs]: f.write("\t".join(str(c) for c in row) + "\n")
print(len(rows), "renders in", jobs, "lists")
