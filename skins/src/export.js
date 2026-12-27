// Export mode: instead of a finished picture, write a skin. The page draws everything that never moves
// into the background, and this file records where each control goes, how it's styled, and draws the
// knob layers and sockets as separate pictures. Loaded after lib.js and before the look itself.
const SKIN = { size: [W, H], scale: S, controls: {}, styles: {}, fonts: {}, files: {} };
const fontFiles = {
  'PT Sans 400': 'PT_Sans-Web-Regular.ttf', 'PT Sans 700': 'PT_Sans-Web-Bold.ttf', 'Arvo 400': 'Arvo-Regular.ttf', 'Arvo 700': 'Arvo-Bold.ttf',
  'Crimson Text 600': 'CrimsonText-SemiBold.ttf', 'Crimson Text 700': 'CrimsonText-Bold.ttf', 'Crimson Text italic': 'CrimsonText-Italic.ttf',
};
function fontOf(css) {           // '700 13px "PT Sans"' -> { font: 'PT Sans 700', size: 13 }
  const m = css.match(/^(italic )?(\d+) ([\d.]+)px "?([^"]+)"?$/); if (!m) throw new Error('font? ' + css);
  const key = m[4] + ' ' + (m[1] ? 'italic' : m[2]); if (!fontFiles[key]) throw new Error('no file for ' + key); SKIN.fonts[key] = fontFiles[key]; return { font: key, size: +m[3] };
}
const colour = c => typeof c === 'string' ? c : '#' + c.map(v => Math.round(Math.max(0, Math.min(255, v))).toString(16).padStart(2, '0')).join('');
function style(kind, props) { const key = kind + ':' + JSON.stringify(props); let name = Object.keys(SKIN.styles).find(n => SKIN.styles[n].__key === key); if (!name) { name = kind + (Object.keys(SKIN.styles).filter(n => n.startsWith(kind)).length + 1); SKIN.styles[name] = { kind, ...props, __key: key }; } return name; }
function place(id, c) { if (!id) throw new Error('a control has no name'); if (SKIN.controls[id]) throw new Error('two controls called ' + id); SKIN.controls[id] = c; }
function picture(name, w, h, draw) {    // w, h in design units, drawn around its centre
  if (SKIN.files[name]) return; const c = document.createElement('canvas'); c.width = Math.ceil(w * S); c.height = Math.ceil(h * S); const q = c.getContext('2d'); q.scale(S, S); q.translate(w / 2, h / 2);
  const was = g; g = q; try { draw(); } finally { g = was; } SKIN.files[name] = c.toDataURL('image/png');
}
knob = function (x, y, r, ang, k, id) {
  knobParts.shadow(x, y, r, ang, k); knobParts.skirt(x, y, r, ang, k);          // these two never move: they go in the background
  const key = 'knob' + Object.keys(SKIN.files).filter(f => f.startsWith('knob')).length, size = 2 * r + 4; let set = null;
  for (const st of Object.values(SKIN.styles)) if (st.kind === 'knob' && st.__key === JSON.stringify([r, k])) set = st;
  if (!set) { set = { kind: 'knob', __key: JSON.stringify([r, k]), size, layers: [] }; const n = 'knob' + (Object.values(SKIN.styles).filter(s => s.kind === 'knob').length + 1); SKIN.styles[n] = set;
    for (const [part, turns] of knobLayers) { const f = `${n}-${part}.png`; picture(f, size, size, () => knobParts[part](0, 0, r, 0, k)); set.layers.push({ file: f, turns }); } }
  place(id, { type: 'knob', centre: [x, y], radius: r, style: Object.keys(SKIN.styles).find(n => SKIN.styles[n] === set), sweep: [-144, 144] });
};
jack = function (x, y, r, plugged, k, id) {
  const size = 2 * r + 24, n = 'jack' + JSON.stringify(k).length + '-' + r;
  picture(n + '-in.png', size, size, () => jackDraw(0, 0, r, true, k)); picture(n + '-out.png', size, size, () => jackDraw(0, 0, r, false, k));
  place(id, { type: 'jack', centre: [x, y], radius: r, size, plugged: n + '-in.png', empty: n + '-out.png' });
};
button = function (x, y, w, h, s, on, k, font, id) {
  place(id, { type: 'button', rect: [x, y, w, h], text: s, style: style('button', { on: colour(k.on), onInk: colour(k.onInk), off: colour(k.off), offInk: colour(k.offInk), line: colour(k.line), corner: 3.5, ...fontOf(font) }) });
};
meter = function (x, y, w, v, k, id) { place(id, { type: 'meter', rect: [x, y, w, 6], style: style('meter', { well: colour(k.well), fill: colour(k.fill) }) }); };
slider = function (id, x, y, w, v, k) { place(id, { type: 'slider', rect: [x, y - 9, w, 18], style: style('slider', { well: colour(k.well), fill: colour(k.fill), thumb: colour(k.thumb), thumbLine: colour(k.thumbLine) }) }); };
dyn = function (id, s, x, y, font, col, align = 'center', opt = {}) {
  if (opt.box) { rr(g, opt.box[0], opt.box[1], opt.box[2], opt.box[3], opt.box[4] ?? 3); g.fillStyle = opt.fill; g.fill(); if (opt.line) { g.strokeStyle = opt.line; g.lineWidth = 1; g.stroke(); } }
  const w = opt.w || 100, left = align === 'left' ? x : align === 'right' ? x - w : x - w / 2;
  place(id, { type: 'text', rect: [left, y - 10, w, 20], align, format: opt.format || null, track: opt.track || 0, sample: s, style: style('text', { ink: colour(col), ...fontOf(font) }) });
};
function blendArea(x, y, w, h, k) { place('blend', { type: 'slider', rect: [x, y, w, h], style: style('slider', { well: colour(k.well), fill: colour(k.fill), thumb: colour(k.thumb), thumbLine: colour(k.thumbLine) }) }); }
window.__finish = function (extra) {
  Object.assign(SKIN, extra || {}); for (const s of Object.values(SKIN.styles)) delete s.__key;
  SKIN.files['background.png'] = cv.toDataURL('image/png'); window.__result = JSON.stringify(SKIN);
};
