// Look 3, Dark combo: a big bracken emblem on yellow-brown cloth at the left, the controls on dark brown at the right
const matC = { cord0: hex('#a88743'), cord1: hex('#ceae68'), warp0: hex('#7c5c2e'), warp1: hex('#a07f43'), weft0: hex('#614623'), weft1: hex('#896936'), stain: hex('#60421d') };
g.drawImage(tex(0, 0, W, H, vinyl(hex('#3f2a1b'), hex('#2a1a10'))), 0, 0, W, H); innerShade(0, 0, W, H, 0, 12, .6);
const cream = hex('#e8dab2'), I = css(cream), dim = css(hex('#b9a884'));

// speaker side: cloth behind a straw-coloured bead
const L = [26, 26, 258, 508]; shadowed(7, 0, .85, () => { g.fillStyle = '#c9b88a'; rr(g, L[0] - 4, L[1] - 4, L[2] + 8, L[3] + 8, 9); g.fill(); }); put(tex(...L, cloth(matC)), ...L, 6); innerShade(...L, 6, 26, .9);
// the emblem: one frond cut from ivory, standing off the cloth
const em = layer(q => mark(q, 196, 418, 322, '#e6d8ae', { pairs: 11, teeth: 12, fat: .95, lean: .7, spread: .365 })), edge = layer(q => mark(q, 196, 418, 322, '#8a7548', { pairs: 11, teeth: 12, fat: .95, lean: .7, spread: .365 }));
g.save(); g.translate(.8, 1.4); lay(edge, { blur: 9, a: .95, dx: 3, dy: 7 }); g.restore(); lay(em); 
// name plate on the cloth
const N = [48, 446, 214, 60]; shadowed(8, 4, .8, () => { g.fillStyle = '#c9b88a'; rr(g, ...N, 8); g.fill(); }); g.fillStyle = '#2c1b11'; rr(g, N[0] + 2.5, N[1] + 2.5, N[2] - 5, N[3] - 5, 6); g.fill(); innerShade(N[0] + 2.5, N[1] + 2.5, N[2] - 5, N[3] - 5, 6, 5, .6);
text('Bracken', 64, 477, '700 28px Arvo', I, 'left'); g.font = '700 28px Arvo'; text('40', 64 + g.measureText('Bracken').width + 9, 477, '400 25px Arvo', '#a9b36e', 'left');

// control side
const P = [306, 26, 568, 508]; shadowed(9, 3, .7, () => { g.fillStyle = '#1b100a'; rr(g, ...P, 7); g.fill(); }); put(tex(...P, aged(hex('#38251a'), hex('#24160e'), P, .8, .9, 0)), ...P, 7); g.strokeStyle = css(hex('#c9b88a'), .5); g.lineWidth = 1.1; rr(g, P[0] + 6, P[1] + 6, P[2] - 12, P[3] - 12, 4); g.stroke();
const lab = '700 12px "PT Sans"', num = '700 11.5px "PT Sans"', K = { body: hex('#d3c49a'), dark: hex('#7d6a45'), cap: hex('#d9caa0'), hi: hex('#f0e6c8'), lo: hex('#b9a678'), line: hex('#3a2414'), flutes: 36 }, J = { nut: hex('#9c937f'), plug: hex('#2a1b12'), ring: hex('#cfc096') };
const kb = { on: hex('#5d6e36'), onInk: hex('#f3eac8'), off: hex('#281911'), offInk: hex('#d6c79f'), line: hex('#6b5439'), note: hex('#b9a884'), well: hex('#170d07'), fill: hex('#8d9f52'), thumb: hex('#ddd0a8'), thumbLine: hex('#3a2414') };
jack(362, 82, 16, true, J, 'bassIn'); text('BASS', 362, 110, lab, I, 'center', 1); jack(362, 152, 16, false, J, 'rhythmIn'); text('RHYTHM', 362, 180, lab, I, 'center', 1);
[['VOLUME', 5.2, 456, 'volume'], ['TREBLE', 3.5, 580, 'treble'], ['BASS', 4.1, 704, 'bass']].forEach(([s, v, x, id]) => { scale(x, 114, 36, num, I); knob(x, 114, 31.5, valAng(v), K, id); dyn(id + 'Value', s + '  ' + v.toFixed(1), x, 190, lab, I, 'center', { track: 1.2, format: s + '  %.1f', w: 118 }); });
circuit3(776, 79, 78, kb, '700 13px "PT Sans"'); text('CIRCUIT', 815, 190, lab, I, 'center', 1.2);
const rule = y => { g.fillStyle = css(hex('#6b5439'), .8); g.fillRect(326, y, 528, 1); }; rule(214);
[['INPUT LEVEL', '-0.4', 350, 0, 'in'], ['OUTPUT LEVEL', '0.0', 624, 28, 'out']].forEach(([s, v, x, a, id], i) => { scale(x, 260, 23, num, I, true); knob(x, 260, 20, deg(a), { ...K, flutes: 26 }, id); text(s, x + 42, 247, lab, I, 'left', 1.2); dyn(id + 'Value', v, x + 203, 247.5, '700 13px "PT Sans"', I, 'center', { box: [x + 180, 237, 46, 20, 3], fill: css(kb.well), line: css(kb.line), format: '%.1f', w: 46 }); meter(x + 42, 270, 184, i ? .62 : .5, kb, id + 'Meter'); });
rule(306); cabRows(326, 328, 528, kb, { ui: '400 14px "PT Sans"', note: '400 12.5px "PT Sans"', small: '400 12.5px "PT Sans"' }, 130);
