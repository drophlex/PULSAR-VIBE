// PULSAR · VIBE FM: the engine of the web version and the plug-in (engine/pulsar.h, unchanged) behind a small C API for the
// Vibe (main.c). Built freestanding (no libc, no heap, no exceptions); memset / memcpy come from the VIBE FM SDK.
// a drum machine for broken beats · Dark Funk Durcal design · Polaris Sound Lab · Yucatán · AGPL-3.0-or-later
#include "../engine/pulsar.h"
#include "px_engine.h"
#include "pulsar_tables.h"
#include "pulsar_samples.h"

inline void *operator new(decltype(sizeof(0)), void *p) noexcept { return p; }   // placement new (no <new> without libc)
// The engine and the sound pool live in zeroed memory (.bss: nothing in the .wasm, no constructor at load time).
alignas(pulsar::Engine) static unsigned char Emem[sizeof(pulsar::Engine)];
static pulsar::Engine &E = *reinterpret_cast<pulsar::Engine *>(Emem);
static float POOLMEM[PX_SMP_TOTAL + 64];

extern "C" {
void px_init(float sr) {
  new (Emem) pulsar::Engine(); E.init(sr, POOLMEM); E.poolCap = PX_SMP_TOTAL + 64;
  for (int i = 0; i < PX_NSMP; i++) {                    // the sounds: 16-bit in the .wasm, float in the pool (once, here)
    const px_smp_t &s = PX_SMP[i]; float *w = E.poolWrite();
    const uint8_t *b = PX_SMPDATA + PX_SMP_BOFF[i]; int pred = 0, ix = 0;
    if (PX_SMP_CODEC[i]) {                               // 8-bit mu-law (the bright ones: hats, cymbals, noise)
      for (uint32_t k = 0; k < s.len; k++) { int u = ~b[k] & 255, ex = (u >> 4) & 7, m = u & 15, x = ((m << 3) + 0x84) << ex; x -= 0x84; w[k] = (u & 0x80 ? -x : x) * (1.0f / 32768.0f); }
    } else for (uint32_t k = 0; k < s.len; k++) {     // IMA ADPCM, two samples a byte (low nibble first)
      int code = (b[k >> 1] >> ((k & 1) * 4)) & 15, st = PX_ADPCM_STEP[ix], dq = st >> 3;
      if (code & 4) dq += st; if (code & 2) dq += st >> 1; if (code & 1) dq += st >> 2;
      pred += code & 8 ? -dq : dq; pred = pred < -32768 ? -32768 : pred > 32767 ? 32767 : pred;
      ix += PX_ADPCM_IDX[code & 7]; ix = ix < 0 ? 0 : ix > 88 ? 88 : ix;
      w[k] = pred * (1.0f / 32768.0f);
    }
    E.addSample((int)s.len, (float)s.rate, (float)s.bpm, s.slices);
  }
}
void px_process(float *l, float *r, int n) { E.process(l, r, n); E.teleUpdate(); }
void px_param(int id, float v) { E.setParam(id, v); }
float px_param_get(int id) { return id >= 0 && id < pulsar::P_COUNT ? E.params[id] : 0.f; }
uint8_t *px_pattern(int p) { return (uint8_t *)&E.pat[p < 0 ? 0 : p >= pulsar::NPAT ? pulsar::NPAT - 1 : p]; }
int px_pattern_size(void) { return (int)sizeof(pulsar::Pattern); }
void px_play(void) { E.play(); }
void px_stop(void) { E.stop(); }
int px_playing(void) { return E.playing ? 1 : 0; }
void px_select(int p, int mode) { E.select(p, mode == 1, mode == 2); }
int px_cur(void) { return E.cur; }
int px_queued(void) { return E.queued; }
void px_fx(int mask) { E.liveFX = (uint16_t)mask; if (!E.playing) E.fxNow = (uint16_t)mask; }
void px_fill(int on) { E.fillHeld = on != 0; }
void px_pad(int t, int vel) { E.padDown(t, vel); }
void px_pad_up(int t) { E.padUp(t); }
void px_host(int playing, float bpm, int sync) { E.hostSync = sync != 0; E.hostPlaying = playing != 0; E.hostBpm = bpm; }
const float *px_tele(void) { return E.tele; }
const float *px_scope(void) { return E.scope; }
int px_scope_w(void) { return E.scopeW; }
int px_nev(void) { return E.nev; }
void px_ev(int i, int *t, int *at, int *vel, int *kind) { *t = E.ev[i].t; *at = E.ev[i].at; *vel = E.ev[i].vel; *kind = E.ev[i].kind; }
void px_ev_clear(void) { E.nev = 0; }
int px_nsmp(void) { return E.nSmp; }
void px_rec(int on) { E.rec = on != 0; E.perfTake = false; }
}
