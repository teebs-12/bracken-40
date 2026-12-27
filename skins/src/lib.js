// Drawing kit for the Bracken 40 skin pictures. Design units are 1x; everything is drawn at S times that.
const W = 900, H = 560, S = window.__S || 2, TAU = Math.PI * 2, EXPORT = !!window.__export;
const cv = document.getElementById('c'); cv.width = W * S; cv.height = H * S;
let g = cv.getContext('2d'); g.scale(S, S);
let seed = 7; const rnd = () => { seed = (seed * 1664525 + 1013904223) >>> 0; return seed / 4294967296; };
const hash = (x, y) => { let h = Math.imul(x | 0, 374761393) + Math.imul(y | 0, 668265263); h = Math.imul(h ^ (h >>> 13), 1274126177); return ((h ^ (h >>> 16)) >>> 0) / 4294967296; };
const ease = t => t * t * (3 - 2 * t), lerp = (a, b, t) => a + (b - a) * t, clamp = (x, a = 0, b = 1) => x < a ? a : x > b ? b : x;
const noise = (x, y) => { const i = Math.floor(x), j = Math.floor(y), u = ease(x - i), v = ease(y - j); return lerp(lerp(hash(i, j), hash(i + 1, j), u), lerp(hash(i, j + 1), hash(i + 1, j + 1), u), v); };
const fbm = (x, y, n = 4) => { let a = .5, s = 0, t = 0; for (let k = 0; k < n; k++) { s += a * noise(x, y); t += a; x = x * 2.03 + 11; y = y * 2.03 + 5; a *= .5; } return s / t; };
const hex = h => [1, 3, 5].map(i => parseInt(h.slice(i, i + 2), 16));
const mix = (a, b, t) => [lerp(a[0], b[0], t), lerp(a[1], b[1], t), lerp(a[2], b[2], t)], mul = (a, k) => [a[0] * k, a[1] * k, a[2] * k];
const css = (c, a = 1) => `rgba(${c[0] | 0},${c[1] | 0},${c[2] | 0},${a})`;

// a picture filled pixel by pixel from fn(x, y) in design units
function tex(x, y, w, h, fn) {
  const c = document.createElement('canvas'); c.width = Math.ceil(w * S); c.height = Math.ceil(h * S); const q = c.getContext('2d'), im = q.createImageData(c.width, c.height), d = im.data;
  for (let j = 0, o = 0; j < c.height; j++) for (let i = 0; i < c.width; i++, o += 4) { const p = fn(x + (i + .5) / S, y + (j + .5) / S); d[o] = p[0]; d[o + 1] = p[1]; d[o + 2] = p[2]; d[o + 3] = 255; }
  q.putImageData(im, 0, 0); return c;
}
function rr(q, x, y, w, h, r) { q.beginPath(); q.roundRect(x, y, w, h, r); }
function put(im, x, y, w, h, r = 0) { g.save(); rr(g, x, y, w, h, r); g.clip(); g.drawImage(im, x, y, w, h); g.restore(); }
function shadowed(blur, dy, a, fn) { g.save(); g.shadowColor = `rgba(0,0,0,${a})`; g.shadowBlur = blur * S; g.shadowOffsetY = dy * S; g.shadowOffsetX = dy * .4 * S; fn(); g.restore(); }
function innerShade(x, y, w, h, r, size, a) { g.save(); rr(g, x, y, w, h, r); g.clip(); g.shadowColor = `rgba(10,5,0,${a})`; g.shadowBlur = size * S; g.shadowOffsetY = size * .3 * S; g.lineWidth = 8; g.strokeStyle = '#000'; rr(g, x - 4, y - 4, w + 8, h + 8, r + 4); g.stroke(); g.restore(); }

// ---- matted cloth: knobbly twisted cords with a rough basket weave between them
function cloth(pal) {
  const P = 15, cordW = 6.4;
  return (x, y) => {
    const wob = 1.1 * (noise(x * .02, y * .035) - .5) * 2; const X = x + wob, n = Math.floor(X / P), u = X - n * P - P / 2, t = fbm(x * .011 + 3, y * .013, 4), spot = fbm(x * .035 + 40, y * .03 + 9, 3);
    let c, l;
    if (Math.abs(u) < cordW / 2) {                                  // the cord: beads leaning either side of its middle
      const side = u < 0 ? -1 : 1, yy = y + side * u * 1.1 + noise(n * 5.1, y * .12) * 2.2, k = Math.floor(yy / 3.3), f = yy / 3.3 - k - .5, uu = (Math.abs(u) - cordW / 4) / (cordW / 4);
      const round = Math.max(0, 1 - uu * uu * .95) * Math.max(0, 1 - f * f * 3.4), h = hash(n * 31 + (side > 0 ? 7 : 0), k);
      c = mix(pal.cord0, pal.cord1, h); l = .44 + .56 * Math.sqrt(round) * (.80 + .40 * noise(x * 2.4, y * 1.3)) - .06 * side + .10 * (hash(x * 2, y * 2) - .5);
    } else {                                                         // the mat: over and under
      const cw = 4.3, ch = 3.1, i = Math.floor(X / cw), yy = y + .7 * noise(x * .2, y * .1), j = Math.floor(yy / ch), a = X / cw - i - .5, b = yy / ch - j - .5, over = (i + j) & 1;
      const r = over ? Math.max(0, 1 - 3.3 * a * a) * (1 - 1.5 * b * b) : Math.max(0, 1 - 3.3 * b * b) * (1 - 1.5 * a * a), h = over ? hash(i, 5) * .6 + hash(i, j >> 2) * .4 : hash(9, j) * .6 + hash(i >> 2, j) * .4;
      c = mix(over ? pal.warp0 : pal.weft0, over ? pal.warp1 : pal.weft1, h); l = .36 + .60 * r * (.8 + .4 * noise(x * (over ? 3 : .9), y * (over ? .9 : 3)));
      l *= .62 + .38 * clamp((Math.abs(u) - cordW / 2) / 2.2);        // the cords throw a little shade
    }
    c = mix(c, pal.stain, clamp((t - .42) * 2.3) * .62); c = mix(c, mul(pal.stain, .72), clamp((spot - .62) * 5) * .30);      // age
    return mul(c, l * (.90 + .22 * noise(x * .6, y * .6)));
  };
}
// ---- pebbled vinyl covering
function vinyl(a, b, opt = {}) {
  const cell = opt.cell || 2.3; const height = (x, y) => { x += 1.2 * noise(x * .3, y * .3); const i = Math.floor(x / cell), j = Math.floor(y / cell); let d1 = 9, d2 = 9; for (let p = -1; p <= 1; p++) for (let q = -1; q <= 1; q++) { const cx = (i + p + .15 + .7 * hash(i + p, j + q)) * cell, cy = (j + q + .15 + .7 * hash(j + q + 91, i + p)) * cell, d = Math.hypot(x - cx, y - cy); if (d < d1) { d2 = d1; d1 = d; } else if (d < d2) d2 = d; } return clamp((d2 - d1) / cell * 1.9); };
  return (x, y) => { const h = height(x, y), hx = height(x + .5, y), hy = height(x, y + .5), lit = clamp(.62 + .55 * h + .55 * (h - hx) * -1 + .6 * (hy - h) * -1 * -1, .25, 1.5); return mul(mix(a, b, clamp(fbm(x * .02, y * .02) * 1.5 - .25)), lit * (.93 + .12 * noise(x, y))); };
}
// ---- painted or printed surface that has yellowed
function aged(base, dark, box, amt = 1, grain = 1, spots = 1) {
  const [bx, by, bw, bh] = box;
  return (x, y) => {
    const ex = Math.min(x - bx, bx + bw - x), ey = Math.min(y - by, by + bh - y), e = Math.exp(-Math.max(0, Math.min(ex, ey) + 14 * (fbm(x * .03, y * .03) - .5)) / 26), big = fbm(x * .007 + 2, y * .009 + 8, 5), ring = fbm(x * .02 + 70, y * .02, 4);
    let c = mix(base, dark, clamp((.60 * e + .75 * clamp((big - .40) * 2) + .25 * clamp((ring - .55) * 3)) * amt)); const ci = Math.floor(x / 30), cj = Math.floor(y / 30); if (spots && hash(ci + 5, cj + 77) < .42) { const r = .7 + 2.3 * Math.pow(hash(ci, cj + 9), 3), d = Math.hypot(x - (ci + .15 + .7 * hash(ci + 3, cj)) * 30, y - (cj + .15 + .7 * hash(ci, cj + 31)) * 30) + .9 * (noise(x * .8, y * .8) - .5); c = mix(c, mul(dark, .70), clamp((r - d) / 1.2) * .42 * spots); }
    return mul(c, 1 + grain * (.05 * (noise(x * 1.7, y * 1.7) - .5) + .05 * (hash(x * 2, y * 2) - .5) + .035 * (noise(x * .25, y * 2.8) - .5)));
  };
}

// ---- bracken: a broad triangle of a frond, divided three times, with its longest branches at the bottom
function axis(x, y, ang, len, bend) { const n = 40, p = [[x, y, ang]]; for (let i = 1; i <= n; i++) { const a = ang + bend * Math.pow(i / n, 1.3); x += Math.cos(a) * len / n; y += Math.sin(a) * len / n; p.push([x, y, a]); } return t => { const f = clamp(t) * n, i = Math.min(n - 1, f | 0), k = f - i; return [lerp(p[i][0], p[i + 1][0], k), lerp(p[i][1], p[i + 1][1], k), p[i][2]]; }; }
function blade(q, x, y, a, l, w) { const c = Math.cos(a), s = Math.sin(a); q.beginPath(); q.moveTo(x, y); q.bezierCurveTo(x + c * l * .25 - s * w, y + s * l * .25 + c * w, x + c * l * .75 - s * w * .8, y + s * l * .75 + c * w * .8, x + c * l, y + s * l); q.bezierCurveTo(x + c * l * .75 + s * w * .8, y + s * l * .75 - c * w * .8, x + c * l * .25 + s * w, y + s * l * .25 - c * w, x, y); q.fill(); }
function limb(q, B, L, n, size, o) {   // one branch: slim leaflets in pairs along the line B, with gaps of air between them
  const { cols, tone, flat, R } = o;
  for (let k = n - 1; k >= 0; k--) for (const sd of [-1, 1]) {
    const s = (k + .30 + (sd > 0 ? .28 : 0)) / n, e = B(s), l = size * Math.pow(1 - s, .62) * (s < .05 ? .75 : 1) * (1 + .10 * R()) + .9; if (s > 1) continue;
    const a = e[2] + sd * (1.16 - .42 * s + .10 * R()), c = flat ? cols[0] : mul(mix(cols[0], cols[1], clamp(tone + .30 * R() + .22 * (s - .5))), sd < 0 ? 1.08 : .90); q.fillStyle = css(c);
    if (l > 6.5) { const C = axis(e[0], e[1], a, l, -sd * .22), m = Math.round(l / 1.9); for (let v = 0; v < m; v++) for (const z of [-1, 1]) { const f = (v + .4) / m, w = C(f), ll = l * .17 * Math.pow(1 - f, .5) + .5; if (!flat) q.fillStyle = css(mul(c, .92 + .16 * rnd() + (z < 0 ? .06 : -.06))); blade(q, w[0], w[1], w[2] + z * 1.0, ll, ll * .36); } if (!flat) q.fillStyle = css(mul(c, .97)); blade(q, e[0], e[1], a - sd * .10, l * 1.02, l * .050 + .2); }
    else blade(q, e[0], e[1], a, l, Math.max(.42, l * .16));
  }
}
function frond(q, o) {
  const { x, y, ang, len, bend = .3, cols, stem, bare = .24, pairs = 11, width = .50, jitter = 1, flat = false } = o; const A = axis(x, y, ang, len, bend), R = () => (rnd() - .5) * jitter, at = t => bare + (1 - bare) * (1 - Math.pow(1 - t, 1.45));
  const line = (f, w0, w1, col) => { q.strokeStyle = col; q.lineCap = 'round'; let p = f(0); for (let i = 1; i <= 34; i++) { const t = i / 34, n = f(t); q.lineWidth = lerp(w0, w1, t); q.beginPath(); q.moveTo(p[0], p[1]); q.lineTo(n[0], n[1]); q.stroke(); p = n; } };
  for (let i = pairs - 1; i >= 0; i--) for (const side of [-1, 1]) {
    const t = (i + .02) / pairs, gap = (at(Math.min(1, t + 1 / pairs)) - at(t)) * len, b = A(Math.min(.99, at(t) + (side > 0 ? .10 * gap / len : 0))), L = len * width * Math.pow(1 - t, .95) * (1 + .14 * R()) + len * .02;
    const a = b[2] + side * (1.12 - .34 * t + .10 * R()), B = axis(b[0], b[1], a, L, -side * (.30 + .22 * R())), tone = clamp(.5 + .55 * R() + (side < 0 ? .12 : -.12)), size = Math.min(L * .24, gap * .60);
    limb(q, B, L, Math.max(5, Math.round(L / Math.max(2.1, size * .40))), size, { cols, tone, flat, R }); line(B, len * .0040 + .35, .3, css(stem, .95));
  }
  line(A, len * .011 + .8, .5, css(stem));
}
// a young shoot, still curled
function shoot(q, x, y, h, dir, col, hi) {
  q.lineCap = 'round'; const r = h * .17, cx = x + dir * h * .10, cy = y - h + r, pts = []; for (let i = 0; i <= 30; i++) { const t = i / 30; pts.push([x + dir * h * -.07 * Math.sin(t * 2.6), lerp(y, cy, t), lerp(h * .055, h * .045, t)]); }
  const x0 = pts[30][0]; for (let i = 1; i <= 70; i++) { const t = i / 70, a = Math.PI + t * 4.1 * Math.PI, rr0 = (cx - x0) * dir * 0 + r * Math.pow(1 - t, .9); pts.push([x0 + dir * (r + Math.cos(a) * rr0), cy + Math.sin(a) * rr0, lerp(h * .045, h * .018, t)]); }
  for (const [c, o, k] of [[col, 0, 1], [hi, -.22, .35]]) for (let i = 1; i < pts.length; i++) { q.strokeStyle = c; q.lineWidth = pts[i][2] * 2 * k; q.beginPath(); q.moveTo(pts[i - 1][0] + o * pts[i][2] * 2, pts[i - 1][1] + o * pts[i][2]); q.lineTo(pts[i][0] + o * pts[i][2] * 2, pts[i][1] + o * pts[i][2]); q.stroke(); }
}
function layer(fn) { const c = document.createElement('canvas'); c.width = W * S; c.height = H * S; const q = c.getContext('2d'); q.scale(S, S); fn(q); return c; }
function lay(im, o = {}) { g.save(); g.globalAlpha = o.alpha ?? 1; g.globalCompositeOperation = o.mode || 'source-over'; if (o.blur) { g.shadowColor = `rgba(10,6,0,${o.a ?? .6})`; g.shadowBlur = o.blur * S; g.shadowOffsetX = (o.dx ?? 3) * S; g.shadowOffsetY = (o.dy ?? 5) * S; } g.drawImage(im, 0, 0, W, H); g.restore(); }
// the logo: the same plant, cut down to a clean mark
function mark(q, x, y, h, col, o = {}) {   // the logo: one arching frond. x, y is the foot of the stalk
  const { lean = 1, pairs = 8, fat = 1, teeth = 7, spread = .50 } = o; q.save(); q.fillStyle = q.strokeStyle = col; q.lineCap = 'round';
  const A = axis(x - lean * h * .16, y, -Math.PI / 2 - lean * .16, h * 1.10, lean * .95), at = t => .24 + .76 * (1 - Math.pow(1 - t, 1.25));
  const stroke = (f, w0, w1) => { let p = f(0); for (let k = 1; k <= 40; k++) { const n = f(k / 40); q.lineWidth = lerp(w0, w1, k / 40) * fat; q.beginPath(); q.moveTo(p[0], p[1]); q.lineTo(n[0], n[1]); q.stroke(); p = n; } };
  for (let i = 0; i < pairs; i++) for (const z of [-1, 1]) {
    const t = i / pairs, gap = (at((i + 1) / pairs) - at(t)) * h * 1.1, b = A(at(t)), L = h * spread * Math.pow(1 - t, .80) + h * .015, B = axis(b[0], b[1], b[2] + z * (1.34 - .40 * t), L, -z * .42), m = Math.max(3, Math.round(teeth * Math.pow(1 - t, .6))), sz = Math.min(L * .42, gap * .66);
    for (let k = 0; k < m; k++) for (const d of [-1, 1]) { const f = (k + .5) / (m + .2), e = B(f), l = sz * Math.pow(1 - f * .92, .60); blade(q, e[0], e[1], e[2] + d * 1.02, l, l * .23 * fat); }
    { const k = Math.sqrt(L / (h * spread)); stroke(B, h * .016 * k, h * .007 * k); } blade(q, ...B(.86), L * .20, L * .028 * fat);
  }
  stroke(A, h * .036, h * .010); blade(q, ...A(.95), h * .08, h * .014); q.restore();
}

// ---- controls
const deg = d => d * Math.PI / 180, valAng = v => deg(-144 + 28.8 * v);
function text(s, x, y, font, col, align = 'center', track = 0) { g.font = font; g.textAlign = align; g.textBaseline = 'middle'; g.letterSpacing = track + 'px'; g.fillStyle = col; g.fillText(s, x + (align === 'center' ? track / 2 : 0), y); g.letterSpacing = '0px'; }
function dyn(id, s, x, y, font, col, align = 'center', opt = {}) { if (opt.box) { rr(g, opt.box[0], opt.box[1], opt.box[2], opt.box[3], opt.box[4] ?? 3); g.fillStyle = opt.fill; g.fill(); if (opt.line) { g.strokeStyle = opt.line; g.lineWidth = 1; g.stroke(); } } text(s, x, y, font, col, align, opt.track || 0); }
function slider(id, x, y, w, v, k) { const ry = y; g.fillStyle = css(k.well); rr(g, x, ry - 2.5, w, 5, 2.5); g.fill(); g.fillStyle = css(k.fill); rr(g, x, ry - 2.5, w * v, 5, 2.5); g.fill(); shadowed(3, 1, .6, () => { g.fillStyle = css(k.thumb); rr(g, x + w * v - 5, ry - 9, 10, 18, 3); g.fill(); }); g.fillStyle = css(k.thumbLine); g.fillRect(x + w * v - .8, ry - 6, 1.6, 12); }
function scale(x, y, r, font, ink, small) { for (let i = 0; i <= 10; i++) { const a = valAng(i), s = Math.sin(a), c = -Math.cos(a); g.strokeStyle = ink; g.lineWidth = small ? 1 : 1.3; g.beginPath(); g.moveTo(x + s * r, y + c * r); g.lineTo(x + s * (r + (small ? 3 : 4.5)), y + c * (r + (small ? 3 : 4.5))); g.stroke(); if (!small) text(String(i), x + s * (r + 13), y + c * (r + 13), font, ink); } }
const knobParts = {
  shadow: (x, y, r, ang, k) => shadowed(r * .34, r * .20, .55, () => { g.fillStyle = css(k.dark); g.beginPath(); g.arc(x, y, r, 0, TAU); g.fill(); }),
  skirt: (x, y, r, ang, k) => { const skirt = g.createLinearGradient(x - r, y - r, x + r, y + r); skirt.addColorStop(0, css(mul(k.body, 1.25))); skirt.addColorStop(.5, css(k.body)); skirt.addColorStop(1, css(k.dark)); g.fillStyle = skirt; g.beginPath(); g.arc(x, y, r, 0, TAU); g.fill(); },
  flutes: (x, y, r, ang, k) => { const n = k.flutes || 36, rf = r * .86; for (let i = 0; i < n; i++) { const a = ang + i * TAU / n, lit = clamp(.5 + .5 * Math.cos(i * TAU / n - deg(225) + Math.PI / 2)); g.strokeStyle = css(mix(k.dark, mul(k.body, 1.35), lit * .75)); g.lineWidth = TAU * rf / n * .5; g.beginPath(); g.moveTo(x + Math.cos(a) * r * .70, y + Math.sin(a) * r * .70); g.lineTo(x + Math.cos(a) * rf, y + Math.sin(a) * rf); g.stroke(); } },
  cap: (x, y, r, ang, k) => { const rc = r * .70, cap = g.createRadialGradient(x - rc * .42, y - rc * .5, rc * .08, x, y, rc * 1.05); cap.addColorStop(0, css(k.hi || mul(k.cap, 1.42))); cap.addColorStop(.45, css(k.cap)); cap.addColorStop(1, css(k.lo || mul(k.cap, .62))); g.fillStyle = cap; g.beginPath(); g.arc(x, y, rc, 0, TAU); g.fill(); g.strokeStyle = css(mul(k.cap, .45), .8); g.lineWidth = .8; g.stroke(); },
  pointer: (x, y, r, ang, k) => { g.save(); g.translate(x, y); g.rotate(ang); g.strokeStyle = css(k.line); g.lineWidth = Math.max(1.8, r * .075); g.lineCap = 'round'; g.beginPath(); g.moveTo(0, -r * .38); g.lineTo(0, -r * .93); g.stroke(); g.restore(); },
  shine: (x, y, r, ang, k) => { const rc = r * .70; g.save(); g.beginPath(); g.arc(x, y, rc, 0, TAU); g.clip(); g.fillStyle = 'rgba(255,255,255,.07)'; g.beginPath(); g.ellipse(x - rc * .2, y - rc * .62, rc * .8, rc * .42, -.35, 0, TAU); g.fill(); g.restore(); },
};
const knobLayers = [['flutes', true], ['cap', false], ['pointer', true], ['shine', false]];     // drawn over the shadow and skirt; true = turns with the knob
function knob(x, y, r, ang, k, id) {          // fluted skirt, domed cap, one pointer line
  knobParts.shadow(x, y, r, ang, k); knobParts.skirt(x, y, r, ang, k); for (const [n] of knobLayers) knobParts[n](x, y, r, ang, k);
}
function jack(x, y, r, plugged, k, id) { jackDraw(x, y, r, plugged, k); }
function jackDraw(x, y, r, plugged, k) {
  shadowed(5, 2, .5, () => { g.fillStyle = css(k.nut); g.beginPath(); for (let i = 0; i < 6; i++) { const a = deg(12 + 60 * i); g.lineTo(x + Math.cos(a) * r, y + Math.sin(a) * r); } g.fill(); });
  const q = g.createLinearGradient(x - r, y - r, x + r, y + r); q.addColorStop(0, css(mul(k.nut, 1.35))); q.addColorStop(1, css(mul(k.nut, .6))); g.fillStyle = q; g.beginPath(); for (let i = 0; i < 6; i++) { const a = deg(12 + 60 * i); g.lineTo(x + Math.cos(a) * r * .96, y + Math.sin(a) * r * .96); } g.fill();
  g.fillStyle = '#0d0a07'; g.beginPath(); g.arc(x, y, r * .5, 0, TAU); g.fill(); g.strokeStyle = css(mul(k.nut, 1.3), .7); g.lineWidth = 1.2; g.stroke();
  if (plugged) { shadowed(8, 4, .6, () => { const p = g.createRadialGradient(x - r * .3, y - r * .35, 1, x, y, r * .85); p.addColorStop(0, css(mul(k.plug, 1.6))); p.addColorStop(1, css(mul(k.plug, .7))); g.fillStyle = p; g.beginPath(); g.arc(x, y, r * .80, 0, TAU); g.fill(); }); g.strokeStyle = css(k.ring); g.lineWidth = 1.8; g.beginPath(); g.arc(x, y, r * .52, 0, TAU); g.stroke(); }
}
function lamp(x, y, r, on, col) { g.fillStyle = css(mul(col, .22)); g.beginPath(); g.arc(x, y, r + 1.6, 0, TAU); g.fill(); if (on) { const h = g.createRadialGradient(x, y, 0, x, y, r * 4); h.addColorStop(0, css(col, .55)); h.addColorStop(1, css(col, 0)); g.fillStyle = h; g.beginPath(); g.arc(x, y, r * 4, 0, TAU); g.fill(); } const q = g.createRadialGradient(x - r * .3, y - r * .4, .3, x, y, r); q.addColorStop(0, on ? '#fff6d8' : css(mul(col, .62))); q.addColorStop(1, css(on ? col : mul(col, .34))); g.fillStyle = q; g.beginPath(); g.arc(x, y, r, 0, TAU); g.fill(); }
function button(x, y, w, h, s, on, k, font, id) {
  const c = on ? k.on : k.off; g.save(); if (on) { g.shadowColor = 'rgba(0,0,0,.4)'; g.shadowBlur = 4 * S; g.shadowOffsetY = 1.5 * S; } const q = g.createLinearGradient(0, y, 0, y + h); q.addColorStop(0, css(mul(c, on ? 1.12 : .9))); q.addColorStop(1, css(mul(c, on ? .86 : 1.05))); g.fillStyle = q; rr(g, x, y, w, h, 3.5); g.fill(); g.restore();
  g.strokeStyle = css(on ? mul(c, .6) : k.line, on ? .9 : 1); g.lineWidth = 1; rr(g, x + .5, y + .5, w - 1, h - 1, 3.5); g.stroke(); if (on) { g.strokeStyle = 'rgba(255,255,255,.28)'; g.beginPath(); g.moveTo(x + 4, y + 1.6); g.lineTo(x + w - 4, y + 1.6); g.stroke(); } g.font = font; const tw = g.measureText(s).width, fit = Math.min(1, (w - 14) / tw); text(s, x + w / 2, y + h / 2 + .5, font.replace(/([\d.]+)px/, (_, p) => (p * fit).toFixed(2) + 'px'), css(on ? k.onInk : k.offInk));
}
function meter(x, y, w, v, k, id) { g.fillStyle = css(k.well); rr(g, x, y, w, 6, 2); g.fill(); g.fillStyle = css(k.fill); rr(g, x + 1, y + 1, (w - 2) * v, 4, 1.5); g.fill(); }
function cabRows(x, y, w, k, f, side = 148) {
  const gap = 16, sx = x + side + gap, sw = w - side - gap, rows = [['irA', 'Load IR A...'], ['irB', 'Load IR B (optional, to blend with A)...']];
  const slot = (yy, id, s) => { const n = sw - 134; button(sx, yy, n, 30, s, false, k, f.ui, id); button(sx + n + 6, yy, 30, 30, '<', false, k, f.ui, id + 'Prev'); button(sx + n + 40, yy, 30, 30, '>', false, k, f.ui, id + 'Next'); button(sx + n + 76, yy, 58, 30, 'Clear', false, k, f.ui, id + 'Clear'); };
  [['cab', 'Cab: built-in'], ['load', 'Amp loads pickup'], ['hq', 'High quality']].forEach(([id, s], i) => button(x, y + i * 37, side, 30, s, true, k, f.ui, id)); rows.forEach(([id, s], i) => slot(y + i * 37, id, s));
  dyn('note', 'No IR loaded, so the built-in cab is playing.', sx, y + 89, f.note, css(k.note), 'left', { w: sw - 70 }); dyn('version', 'v0.4.0', x + w, y + 89, f.note, css(k.note), 'right', { w: 66 });
  if (EXPORT) blendArea(sx, y + 78, sw - 76, 22, k);
  g.fillStyle = css(k.line); g.fillRect(x, y + 116, w, 1); button(x, y + 127, side, 22, 'Room: 35%', true, k, f.small, 'roomOn'); slider('room', x + 4, y + 161, side - 8, .35, k); slot(y + 133, 'irRoom', 'Built-in studio room. Click to load your own...');
}
function circuit3(x, y, w, k, font, on = 1) { ['Vintage', 'Cream', 'Modern'].forEach((s, i) => button(x, y + i * 25, w, 21, s, i === on, k, font, 'circuit' + i)); }
function screw(x, y, c, a) { shadowed(2, 1, .5, () => { g.fillStyle = css(c); g.beginPath(); g.arc(x, y, 4, 0, TAU); g.fill(); }); const q = g.createLinearGradient(x - 4, y - 4, x + 4, y + 4); q.addColorStop(0, css(mul(c, 1.4))); q.addColorStop(1, css(mul(c, .6))); g.fillStyle = q; g.beginPath(); g.arc(x, y, 4, 0, TAU); g.fill(); g.strokeStyle = 'rgba(0,0,0,.7)'; g.lineWidth = 1.2; g.beginPath(); g.moveTo(x - Math.cos(a) * 3, y - Math.sin(a) * 3); g.lineTo(x + Math.cos(a) * 3, y + Math.sin(a) * 3); g.stroke(); }
