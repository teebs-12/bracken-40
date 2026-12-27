// Look 2, Pressed specimen: one sheet of browned yellow paper, framed in matting, with dried bracken lying in two corners
const matB = { cord0: hex('#9b7a40'), cord1: hex('#bd9c5c'), warp0: hex('#6b4e2a'), warp1: hex('#8d6c3a'), weft0: hex('#4d361b'), weft1: hex('#75572e'), stain: hex('#4a3016') };
g.drawImage(tex(0, 0, W, H, cloth(matB)), 0, 0, W, H); innerShade(0, 0, W, H, 0, 12, .7);
const P = [30, 30, W - 60, H - 60]; shadowed(12, 4, .85, () => { g.fillStyle = '#5c4322'; rr(g, ...P, 3); g.fill(); }); put(tex(...P, aged(hex('#dfcf9f'), hex('#987344'), P, .88, 1.2, 1.2)), ...P, 3);
const ink = hex('#3a2412'), I = css(ink);

// the dried fronds, with the paper strips that hold them down
seed = 23; const rust = [hex('#6f3f1c'), hex('#b0733a')], olive = [hex('#66481f'), hex('#a27c3e')], st = hex('#4a2c12');
const f1 = layer(q => { frond(q, { x: 884, y: 40, ang: deg(176), len: 380, bend: .07, cols: rust, stem: st, pairs: 14, width: .315, bare: .12 }); });
const f2 = layer(q => { frond(q, { x: 74, y: 526, ang: deg(-93), len: 196, bend: .14, cols: olive, stem: st, pairs: 11, width: .42, bare: .18 }); });
const tape = (x, y, w, a) => { g.save(); g.translate(x, y); g.rotate(deg(a)); shadowed(2, 1, .35, () => { g.fillStyle = 'rgba(233,221,184,.94)'; g.fillRect(-w / 2, -4.5, w, 9); }); g.fillStyle = 'rgba(120,85,40,.16)'; g.fillRect(-w / 2, 2.5, w, 2); g.restore(); };
lay(f1, { blur: 3, a: .5, dx: 1.2, dy: 2 }); lay(f2, { blur: 3, a: .5, dx: 1.2, dy: 2 });
tape(850, 43, 32, 86); tape(73, 512, 32, 3);

// title, like the label on a herbarium sheet
mark(g, 82, 96, 52, I); text('Bracken 40', 118, 66, '700 36px "Crimson Text"', I, 'left'); text('Pteridium esculentum', 120, 92, 'italic 600 15px "Crimson Text"', css(ink, .85), 'left');

const lab = '600 15px "Crimson Text"', num = '600 13px "Crimson Text"', K = { body: hex('#4a2a18'), dark: hex('#1c0d06'), cap: hex('#5d3620'), line: hex('#f0e2bc'), flutes: 44 };
const kb = { on: hex('#4d5b2c'), onInk: hex('#f3e8c6'), off: hex('#d8c592'), offInk: hex('#4a3016'), line: hex('#8f7044'), note: hex('#4a3016'), well: hex('#5c4322'), fill: hex('#6f8040'), thumb: hex('#4a2a18'), thumbLine: hex('#f0e2bc') };
button(54, 146, 92, 28, 'Bass', true, kb, lab, 'bassIn'); button(54, 178, 92, 28, 'Rhythm', false, kb, lab, 'rhythmIn'); text('Input', 54, 132, lab, I, 'left');
text('Circuit', 54, 226, lab, I, 'left'); circuit3(54, 238, 92, kb, '600 14px "Crimson Text"');
[['Volume', 5.2, 238, 'volume'], ['Treble', 3.5, 384, 'treble'], ['Bass', 4.1, 530, 'bass']].forEach(([s, v, x, id]) => { scale(x, 208, 48, num, I); knob(x, 208, 42, valAng(v), K, id); text(s, x, 130, '600 18px "Crimson Text"', I); dyn(id + 'Value', v.toFixed(1), x, 284, '600 16px "Crimson Text"', I, 'center', { format: '%.1f', w: 60 }); });
[['Input level', '-0.4', 672, 0, 'in'], ['Output level', '0.0', 788, 28, 'out']].forEach(([s, v, x, a, id], i) => { scale(x, 222, 29, num, I, true); knob(x, 222, 26, deg(a), { ...K, flutes: 28 }, id); text(s, x, 178, lab, I); dyn(id + 'Value', v, x, 269.5, '600 14px "Crimson Text"', I, 'center', { box: [x - 24, 259, 48, 20, 2], fill: 'rgba(240,228,190,.6)', line: css(kb.line, .8), format: '%.1f', w: 48 }); meter(x - 34, 288, 68, i ? .62 : .5, kb, id + 'Meter'); });
g.strokeStyle = css(ink, .5); g.lineWidth = 1; g.beginPath(); g.moveTo(152, 325.5); g.lineTo(848, 325.5); g.stroke();
cabRows(152, 342, 696, kb, { ui: '600 15px "Crimson Text"', note: 'italic 600 14.5px "Crimson Text"', small: '600 13.5px "Crimson Text"' }, 150);
