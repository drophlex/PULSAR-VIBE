// PULSAR · VIBE FM: evaluates the web version's own generators and kits (generator/model.js, generator/families.js – the
// same files as drophlex/PULSAR) and writes them as C tables for the Vibe: 12 styles, their kits, 24 patterns each,
// and the sounds the kits use (16-bit, trimmed, CC0 / public domain – see SOUNDS.md).
//   node tools/gen_vibe_tables.mjs [path to PULSAR/sounds]   ->  pulsar/pulsar_tables.h, pulsar/pulsar_samples.h
import fs from 'fs'; import vm from 'vm';
const SOUNDS = process.argv[2] || '../PULSAR/sounds';
const ctx = { ES: {}, console }; vm.createContext(ctx);
for (const f of ['model.js', 'families.js']) vm.runInContext(fs.readFileSync('generator/' + f, 'utf8'), ctx, { filename: f });
const J = (s) => vm.runInContext(s, ctx);
const STY = ['FRACTAL RHYTHM', 'HYPERBREAK', 'CHEMICAL PRESSURE', 'RIOT MACHINE', 'ROBOT DISCO', 'DIRTY VOLTAGE', 'BIG BEAT', 'BRAINDANCE', 'DRILL N BASS', 'JUNGLE', 'BREAKBEAT', 'ELECTRO'];
const COL = ['#a77bff', '#46e0ff', '#ff5a36', '#ffc54d', '#c6ff3d', '#ff2e6a', '#ff8a3d', '#d18bff', '#3dd6ff', '#4dffb0', '#ffd84d', '#ff5ad1'];
const T = J('T'), DEF = { MODE: 0, SYN: 0, SMP: -1, TUNE: 0, DECAY: .5, TONE: .5, SNAP: .5, DRIVE: 0, ERA: 0, STRETCH: 1, START: 0, REV: 0, CUT: 1, RES: .1, FTYPE: 0, LEVEL: .72, PAN: 0, SENDR: 0, SENDD: 0, CHOKE: 0, DUCK: 0, SWING: 0, ROLE: 3, ATK: 0 };
const ROLES = J('ROLES'), SYN = J('SYN');
// ---- the sounds the kits use
const ids = []; const idOf = {};
const kits = STY.map((s) => J(`KITS[${JSON.stringify(s)}]`));
for (const k of kits) for (const x of k) if (x.m !== 'syn' && idOf[x.s] === undefined) { idOf[x.s] = ids.length; ids.push(x.s); }
function readWav(f) {
  const b = fs.readFileSync(f); let o = 12, fmt = null;
  while (o + 8 <= b.length) { const id = b.toString('ascii', o, o + 4), len = b.readUInt32LE(o + 4), d = o + 8;
    if (id === 'fmt ') fmt = { tag: b.readUInt16LE(d), ch: b.readUInt16LE(d + 2), rate: b.readUInt32LE(d + 4), bits: b.readUInt16LE(d + 14) };
    if (id === 'data') { const by = fmt.bits / 8, n = Math.floor(len / (by * fmt.ch)), a = new Float32Array(n);
      for (let i = 0; i < n; i++) { let s = 0; for (let c = 0; c < fmt.ch; c++) { const p = d + (i * fmt.ch + c) * by; s += fmt.tag === 3 ? b.readFloatLE(p) : by === 2 ? b.readInt16LE(p) / 32768 : by === 3 ? (b.readIntLE(p, 3)) / 8388608 : (b[p] - 128) / 128; } a[i] = s / fmt.ch; }
      return { a, rate: fmt.rate }; }
    o = d + len + (len & 1); }
  throw new Error('no data ' + f);
}
const SMP = []; let total = 0;
for (const id of ids) {
  const brk = id.includes('brk '); let { a, rate } = readWav(`${SOUNDS}/${id}.wav`);
  // one-shots: trimmed where they fall below -66 dB for good (at most 1.6 s), a 6 ms fade; breaks whole
  let end = a.length; if (!brk) { let pk = 0; for (const v of a) pk = Math.max(pk, Math.abs(v)); const th = pk * 0.0005; while (end > 1 && Math.abs(a[end - 1]) < th) end--; const long = /crash|ride|riser|drop|drone|cymbal|open|reese|stab|sub|boom/.test(id); end = Math.min(end, Math.round(rate * (long ? 1.6 : 0.85))); }
  const fade = Math.round(rate * 0.006), out = new Int16Array(end);
  for (let i = 0; i < end; i++) { const g = !brk && i > end - fade ? (end - i) / fade : 1; out[i] = Math.round(Math.max(-1, Math.min(1, a[i] * g)) * 32767); }
  const bpm = brk ? +(id.match(/(\d+)\s*$/) || [0, 0])[1] : 0;
  SMP.push({ id, out, rate, bpm, slices: brk ? 32 : 16, off: total }); total += end;
}
// ---- the patterns: sparse (track, step, the step's 8 bytes) after each track's length / speed / direction
const PAT = J('PAT');
function sparse(b) {
  const hdr = []; for (let t = 0; t < 16; t++) { const o = PAT.HDR + t * PAT.TRK; hdr.push(b[o] || 16, b[o + 1], b[o + 2]); }
  const st = [];
  for (let t = 0; t < 16; t++) for (let s = 0; s < 16; s++) { const o = PAT.HDR + t * PAT.TRK + 8 + s * 8; if (b[o]) st.push(t, s, ...b.slice(o, o + 8)); }
  return { hdr, st, n: st.length / 10 };
}
const PATS = [];   // per style: 24 { name, cplx, bytes }
for (const s of STY) {
  const list = [], fam = J(`FAM_PATTERNS[${JSON.stringify(s)}]`);
  if (fam) {
    fam.forEach(([name, seed, c], i) => { const set = J(`famPatternSet(${JSON.stringify(s)}, ${i})`); list.push({ name, c, A: set.A, B: set.B, F: set.F, bpm: J(`famPatternBPM(${JSON.stringify(s)}, ${i})`) }); });
  }
  const st = J(`STYLES[${JSON.stringify(s)}]`);
  let seed = 1000 + STY.indexOf(s) * 977;
  while (list.length < 12) { const k = list.length, c = [.2, .35, .5, .65, .8, .95][k % 6], sd = seed + k * 131;
    const A = J(`generate(${JSON.stringify(s)}, ${sd}, ${c})`), B = J(`vary(generate(${JSON.stringify(s)}, ${sd + 7}, ${Math.min(1, c + .15)}), ${sd + 3}, .35)`), F = J(`makeFill(generate(${JSON.stringify(s)}, ${sd}, ${c}), ${sd + 5})`);
    const r = J(`RNG(${sd})`); list.push({ name: (fam ? s.split(' ')[0] : s) + ' ' + String(k + 1).padStart(2, '0'), c, A, B, F, bpm: Math.round(st.bpm[0] + r() * (st.bpm[1] - st.bpm[0])) }); }
  PATS.push(list);
}
// ---- write the tables
const cs = (s) => JSON.stringify(s);
const fl = (v) => { const x = String(+(+v).toFixed(4)); return (x.includes('.') || x.includes('e') ? x : x + '.0') + 'f'; };
let h = `/* generated by tools/gen_vibe_tables.mjs from generator/model.js + generator/families.js (the web version's own) – do not edit */\n#pragma once\n#include <stdint.h>\n`;
h += `#define PX_NSTY ${STY.length}\n#define PX_NFAM 6\n#define PX_NPAT 12\n#define PX_NSMP ${SMP.length}\n`;
h += `static const char *const PX_STY_NAME[PX_NSTY] = { ${STY.map(cs).join(', ')} };\n`;
h += `static const uint32_t PX_STY_COL[PX_NSTY] = { ${COL.map((c) => '0x' + c.slice(1).toUpperCase()).join(', ')} };\n`;
h += `static const char *const PX_STY_DESC[PX_NSTY] = { ${STY.map((s) => cs(J(`STYLES[${cs(s)}]`).desc[0].replace(/[↔]/g, '-'))).join(',\n  ')} };\n`;
h += `typedef struct { float bpm_lo, bpm_hi, swing, drive, comp, human, dv, duck; } px_style_t;\nstatic const px_style_t PX_STY[PX_NSTY] = {\n${STY.map((s) => { const x = J(`STYLES[${cs(s)}]`); return `  { ${fl(x.bpm[0])}, ${fl(x.bpm[1])}, ${fl(x.swing)}, ${fl(x.drive)}, ${fl(x.comp)}, ${fl(x.human)}, ${fl(x.dv || 0)}, ${fl(x.duck || 0)} }`; }).join(',\n')} };\n`;
// kits: 16 tracks x the 24 track parameters (the web's applySound, with its default pans) and a name
h += `static const char *const PX_KIT_NAME[PX_NSTY][16] = {\n${kits.map((k) => '  { ' + k.map((x) => cs(x.n)).join(', ') + ' }').join(',\n')} };\n`;
const pans = { 3: -.18, 4: .2, 7: -.3, 8: .3, 9: .25, 11: -.2, 13: .35, 15: -.35 };
h += `static const float PX_KIT[PX_NSTY][16][24] = {\n${kits.map((k) => '  {\n' + k.map((x, t) => { const p = Object.assign({}, DEF);
  p.MODE = x.m === 'syn' ? 0 : x.m === 'smp' ? 1 : 2; p.ROLE = Math.max(0, ROLES.indexOf(x.role)); if (ROLES.indexOf(x.role) < 0) p.ROLE = 3;
  if (x.m === 'syn') p.SYN = SYN[x.s] || 0; else { p.SMP = idOf[x.s]; p.DECAY = x.m === 'brk' ? .35 : 1; }
  if (p.ROLE === 4) p.DUCK = .25; if (pans[t]) p.PAN = pans[t]; Object.assign(p, x.p || {});
  const arr = new Array(24).fill(0); for (const [k2, v] of Object.entries(p)) arr[T[k2]] = v; return '    { ' + arr.map(fl).join(', ') + ' }'; }).join(',\n') + ' }').join(',\n')} };\n`;
// patterns
const blob = []; const idx = [];
for (let si = 0; si < STY.length; si++) for (let pi = 0; pi < 12; pi++) { const P = PATS[si][pi];
  for (const which of ['A', 'B', 'F']) { const sp = sparse(P[which]); idx.push(blob.length, sp.n); blob.push(...sp.hdr, ...sp.st); } }
h += `static const char *const PX_PAT_NAME[PX_NSTY][PX_NPAT] = {\n${PATS.map((l) => '  { ' + l.map((p) => cs(p.name)).join(', ') + ' }').join(',\n')} };\n`;
h += `static const uint8_t PX_PAT_BPM[PX_NSTY][PX_NPAT] = {\n${PATS.map((l) => '  { ' + l.map((p) => p.bpm).join(', ') + ' }').join(',\n')} };\n`;
h += `static const float PX_PAT_CPLX[PX_NSTY][PX_NPAT] = {\n${PATS.map((l) => '  { ' + l.map((p) => fl(p.c)).join(', ') + ' }').join(',\n')} };\n`;
h += `/* [style][pattern][A, B, FILL]: offset into PX_PATDATA, number of steps; at the offset: 16 x (len, speed, dir), then n x (track, step, vel, prob, rat, rprob, mic, pit, cond, slice) */\n`;
h += `static const uint32_t PX_PAT_IDX[PX_NSTY * PX_NPAT * 3][2] = { ${Array.from({ length: idx.length / 2 }, (_, i) => `{${idx[i * 2]},${idx[i * 2 + 1]}}`).join(',')} };\n`;
h += `static const uint8_t PX_PATDATA[${blob.length}] = { ${blob.join(',')} };\n`;
h += `static const char *const PX_SMP_NAME[PX_NSMP] = { ${SMP.map((s) => cs(s.id)).join(', ')} };\n`;
h += `typedef struct { uint32_t off, len; uint16_t rate, bpm; uint8_t slices; } px_smp_t;\nstatic const px_smp_t PX_SMP[PX_NSMP] = { ${SMP.map((s) => `{${s.off},${s.out.length},${s.rate},${s.bpm},${s.slices}}`).join(',')} };\n`;
h += `#define PX_SMP_TOTAL ${total}\n`;
fs.writeFileSync('pulsar/pulsar_tables.h', h);
// the sounds as IMA ADPCM (4 bits a sample, each sound its own stream starting at predictor 0, index 0): the VIBE FM wants a
// .wasm under 4 MB; the firmware decodes them once at start into float
const STEP = [7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767];
const IDX = [-1, -1, -1, -1, 2, 4, 6, 8];
function adpcm(out) { const by = []; let pred = 0, ix = 0, hi = -1, se = 0, ne = 0;
  for (let i = 0; i < out.length; i++) { const x = out[i]; let st = STEP[ix], diff = x - pred, code = 0; if (diff < 0) { code = 8; diff = -diff; }
    let dq = st >> 3; if (diff >= st) { code |= 4; diff -= st; dq += st; } st >>= 1; if (diff >= st) { code |= 2; diff -= st; dq += st; } st >>= 1; if (diff >= st) { code |= 1; dq += st; }
    pred += code & 8 ? -dq : dq; pred = Math.max(-32768, Math.min(32767, pred)); ix = Math.max(0, Math.min(88, ix + IDX[code & 7]));
    se += x * x; ne += (x - pred) ** 2; if (hi < 0) hi = code; else { by.push(hi | (code << 4)); hi = -1; } }
  if (hi >= 0) by.push(hi); return { by, snr: 10 * Math.log10(se / Math.max(1, ne)) }; }
function mulaw(x) { const B = 0x84; let sign = 0; if (x < 0) { x = -x; sign = 0x80; } x = Math.min(x, 32635) + B; let exp = 7; for (let m = 0x4000; (x & m) === 0 && exp > 0; m >>= 1) exp--;
  return ~(sign | (exp << 4) | ((x >> (exp + 3)) & 15)) & 255; }
const bytes = []; const boff = []; const codec = []; let worst = 999, wid = '';
for (const s of SMP) { boff.push(bytes.length); const a = adpcm(s.out);
  if (a.snr >= 26) { codec.push(0); for (const b of a.by) bytes.push(b); if (a.snr < worst) { worst = a.snr; wid = s.id; } }
  else { codec.push(1); for (let i = 0; i < s.out.length; i++) bytes.push(mulaw(s.out[i])); } }
let d = `/* generated by tools/gen_vibe_tables.mjs: ${SMP.length} sounds, ${total} frames as IMA ADPCM (CC0 / public domain – SOUNDS.md) */\n#pragma once\n#include <stdint.h>\n`;
d += `static const uint32_t PX_SMP_BOFF[${SMP.length}] = { ${boff.join(',')} };\nstatic const uint8_t PX_SMP_CODEC[${SMP.length}] = { ${codec.join(',')} };   /* 0 IMA ADPCM, 1 8-bit mu-law */\n`;
d += `static const int16_t PX_ADPCM_STEP[89] = { ${STEP.join(',')} };\nstatic const int8_t PX_ADPCM_IDX[8] = { ${IDX.join(',')} };\n`;
d += `static const uint8_t PX_SMPDATA[${bytes.length}] = {\n`;
const parts = []; for (let i = 0; i < bytes.length; i += 48) parts.push(bytes.slice(i, i + 48).join(','));
d += parts.join(',\n') + '\n};\n';
fs.writeFileSync('pulsar/pulsar_samples.h', d);
// the credits of every sound used
const man = JSON.parse(fs.readFileSync(`${SOUNDS}/manifest.json`, 'utf8')); const byId = Object.fromEntries(man.map((m) => [m.id, m]));
let md = '# The sounds in PULSAR · Vibe\n\nEvery sound may be shared freely. They come from PULSAR (drophlex/PULSAR, `sounds/`), trimmed to 16-bit mono.\n\n| Sound | Source | Licence |\n|---|---|---|\n';
for (const s of SMP) { const m = byId[s.id] || {}; md += `| ${s.id} | ${m.src || 'PULSAR'} | ${m.lic || 'CC0'} |\n`; }
md += '\nOriginal libraries: SM Drums (Scott McLean, Tod Stillwell, Suleiman Ali) – Public Domain; Big Rusty Drums, Frankensnare, Unruly Drums, Gogodze Phu Vol II (Karoryfer Samples, D Smolken) – CC0 1.0; vintage rhythm machine samples from oramics/sampled – marked Public Domain. The designed, lab and DFD sounds were synthesized by Polaris Sound Lab (CC0). No brand names of the original machines are used.\n';
fs.writeFileSync('SOUNDS.md', md);
console.log(`${STY.length} styles, ${SMP.length} sounds (${(total * 2 / 1e6).toFixed(2)} MB), ${idx.length / 2} patterns (${blob.length} bytes)`);
console.log(`codecs: ${codec.filter((c) => !c).length} ADPCM (worst ${worst.toFixed(1)} dB, ${wid}), ${codec.filter((c) => c).length} mu-law; ${(bytes.length / 1e6).toFixed(2)} MB`);
