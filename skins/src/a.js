// Look 1, Fern green: yellow-brown matting, dark fern-green case, yellowed panel, living bracken growing up from the bottom corners
const matA = { cord0: hex('#a58441'), cord1: hex('#c9a962'), warp0: hex('#79592c'), warp1: hex('#9d7c40'), weft0: hex('#5f4422'), weft1: hex('#866634'), stain: hex('#5c3f1b') };
const ink = hex('#22301f'), cream = hex('#e9dcb4');
g.drawImage(tex(0, 0, W, H, vinyl(hex('#2a4130'), hex('#1e3226'))), 0, 0, W, H); innerShade(0, 0, W, H, 0, 10, .5);
shadowed(8, 0, .8, () => { g.fillStyle = '#cfc096'; rr(g, 19, 19, W - 38, H - 38, 4); g.fill(); });
put(tex(22, 22, W - 44, H - 44, cloth(matA)), 22, 22, W - 44, H - 44, 2); innerShade(22, 22, W - 44, H - 44, 2, 22, .85);

// control panel
const P = [38, 36, 824, 194]; shadowed(14, 5, .7, () => { g.fillStyle = '#6b5230'; rr(g, ...P, 6); g.fill(); }); put(tex(...P, aged(hex('#dccd9c'), hex('#a3834c'), P, .95, 1)), ...P, 6);
g.strokeStyle = css(ink, .75); g.lineWidth = 1.4; rr(g, P[0] + 7, P[1] + 7, P[2] - 14, P[3] - 14, 3); g.stroke(); g.strokeStyle = 'rgba(255,246,215,.35)'; g.lineWidth = 1; rr(g, P[0] + .5, P[1] + .5, P[2] - 1, P[3] - 1, 6); g.stroke();
const lab = '700 12px "PT Sans"', num = '700 12px "PT Sans"', K = { body: hex('#2b4434'), dark: hex('#0f1b14'), cap: hex('#33523e'), line: hex('#f1e6c0') }, J = { nut: hex('#a39c88'), plug: hex('#2a231a'), ring: hex('#dccd9c') };
const I = css(ink);
jack(92, 80, 17, true, J, 'bassIn'); text('BASS', 92, 109, lab, I, 'center', 1); jack(92, 151, 17, false, J, 'rhythmIn'); text('RHYTHM', 92, 180, lab, I, 'center', 1); text('INPUTS', 92, 206, lab, I, 'center', 1.2);
[['VOLUME', 5.2, 218, 'volume'], ['TREBLE', 3.5, 358, 'treble'], ['BASS', 4.1, 498, 'bass']].forEach(([s, v, x, id]) => { scale(x, 120, 45, num, I); knob(x, 120, 39, valAng(v), K, id); dyn(id + 'Value', s + '  ' + v.toFixed(1), x, 206, lab, I, 'center', { track: 1.2, format: s + '  %.1f', w: 130 }); });
const kb = { on: hex('#2f4c39'), onInk: hex('#f1e6c0'), off: hex('#cfbd88'), offInk: hex('#45371f'), line: hex('#84693c'), well: hex('#3a2c18'), fill: hex('#4f7a52') };
circuit3(586, 82, 88, kb, '700 13px "PT Sans"'); text('CIRCUIT', 630, 206, lab, I, 'center', 1.2);
[['INPUT', '-0.4', 728, 0, 'in'], ['OUTPUT', '0.0', 808, 28, 'out']].forEach(([s, v, x, a, id], i) => { scale(x, 98, 26, num, I, true); knob(x, 98, 23, deg(a), { ...K, flutes: 26 }, id); dyn(id + 'Value', v, x, 147, '700 13px "PT Sans"', I, 'center', { box: [x - 22, 137, 44, 19, 3], fill: css(hex('#e9dcb4'), .55), line: css(kb.line, .8), format: '%.1f', w: 44 }); meter(x - 30, 170, 60, i ? .62 : .5, kb, id + 'Meter'); text(s, x, 206, lab, I, 'center', 1.2); });

// cab plate
const C = [132, 318, 636, 208]; shadowed(16, 6, .75, () => { g.fillStyle = '#16241b'; rr(g, ...C, 6); g.fill(); }); put(tex(...C, aged(hex('#2a4132'), hex('#1a2a20'), C, .8, .7, 0)), ...C, 6); g.strokeStyle = css(hex('#cfc096'), .55); g.lineWidth = 1.1; rr(g, C[0] + 5, C[1] + 5, C[2] - 10, C[3] - 10, 3); g.stroke();

// bracken: older brown fronds behind, young green ones in front, and a shoot or two still curled
seed = 11; const leaf = [hex('#3f5f2c'), hex('#8ea250')], young = [hex('#557a32'), hex('#a5b660')], old = [hex('#7d4a22'), hex('#b4783a')], st = hex('#5f5a2a'), sto = hex('#5a4120');
const back = layer(q => { frond(q, { x: 50, y: 575, ang: deg(-98), len: 345, bend: .22, cols: old, stem: sto, pairs: 12, width: .34 }); frond(q, { x: 852, y: 575, ang: deg(-83), len: 335, bend: -.20, cols: old, stem: sto, pairs: 12, width: .34 }); });
const mid = layer(q => { frond(q, { x: 30, y: 585, ang: deg(-86), len: 285, bend: -.18, cols: leaf, stem: st, pairs: 11, width: .46 }); frond(q, { x: 872, y: 585, ang: deg(-91), len: 290, bend: .16, cols: leaf, stem: st, pairs: 11, width: .44 }); });
const front = layer(q => { frond(q, { x: 18, y: 590, ang: deg(-64), len: 170, bend: .26, cols: young, stem: st, pairs: 10, width: .50, bare: .22 }); frond(q, { x: 888, y: 592, ang: deg(-112), len: 160, bend: -.26, cols: young, stem: st, pairs: 10, width: .50, bare: .22 }); });
lay(back, { blur: 6, a: .7 }); lay(mid, { blur: 8, a: .8 }); lay(front, { blur: 9, a: .85, dy: 6 });

// cab controls go on last, so no leaf ever covers one
const kc = { on: hex('#d3c69c'), onInk: hex('#22301f'), off: hex('#18261d'), offInk: hex('#d6cba6'), line: hex('#54694f'), note: hex('#bdb694'), well: hex('#0e1711'), fill: hex('#a9b878'), thumb: hex('#e9dcb4'), thumbLine: hex('#3a2c14') };
cabRows(C[0] + 18, C[1] + 17, C[2] - 36, kc, { ui: '400 14px "PT Sans"', note: '400 12.5px "PT Sans"', small: '400 12.5px "PT Sans"' }, 140);

// name badge
const B = [312, 242, 276, 64]; shadowed(9, 4, .75, () => { g.fillStyle = '#d9cba0'; rr(g, ...B, 32); g.fill(); }); put(tex(...B, aged(hex('#e2d5aa'), hex('#b1955f'), B, .7, 1, 0)), ...B, 32); g.fillStyle = '#22362a'; rr(g, B[0] + 4, B[1] + 4, B[2] - 8, B[3] - 8, 28); g.fill(); innerShade(B[0] + 4, B[1] + 4, B[2] - 8, B[3] - 8, 28, 5, .6);
mark(g, 358, 297, 43, css(hex('#e2d5aa'))); text('Bracken', 388, 275, '700 27px Arvo', css(cream), 'left'); g.font = '700 27px Arvo'; text('40', 388 + g.measureText('Bracken').width + 9, 275, '400 25px Arvo', '#c4b98f', 'left');
