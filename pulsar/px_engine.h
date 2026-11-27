/* PULSAR · VIBE FM: the C side of the engine (px_engine.cpp wraps engine/pulsar.h). AGPL-3.0-or-later
 * a drum machine for broken beats · Dark Funk Durcal design · Polaris Sound Lab · Mérida, Yucatán, México */
#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define PX_NT 16
#define PX_NS 64
#define PX_NPATS 16
/* the engine's parameter ids (engine/pulsar.h) – permanent */
enum { G_BPM, G_SWING, G_MASTER, G_REVSIZE, G_REVTONE, G_DLYTIME, G_DLYFB, G_DLYTONE, G_COMP, G_DRIVE, G_DUCKSRC, G_DUCKTIME, G_STUTLEN, G_HUMAN, G_WIDTH, G_NGLOBAL = 16 };
enum { T_MODE, T_SYN, T_SMP, T_TUNE, T_DECAY, T_TONE, T_SNAP, T_DRIVE, T_ERA, T_STRETCH, T_START, T_REV,
       T_CUT, T_RES, T_FTYPE, T_LEVEL, T_PAN, T_SENDR, T_SENDD, T_CHOKE, T_DUCK, T_SWING, T_ROLE, T_ATK, T_NPARAM = 24 };
#define TPID(t, k) (G_NGLOBAL + (t) * T_NPARAM + (k))
#define X_BASE (G_NGLOBAL + PX_NT * T_NPARAM)
enum { XG_XYON, XG_XYX, XG_XYY, XG_REPEAT, XG_VELSENS, XG_DV, XG_DVTONE, XG_LIMIT, XG_NGLOBAL = 8 };
#define XG_ID(k) (X_BASE + (k))
enum { XT_PUNCH, XT_COMP, XT_LOW, XT_HIGH, XT_OUT, XT_LOCK, XT_ROUTE, XT_HWNOTE, XT_NPARAM = 8 };
#define TXID(t, k) (X_BASE + XG_NGLOBAL + (t) * XT_NPARAM + (k))
#define PX_P_COUNT (X_BASE + XG_NGLOBAL + PX_NT * XT_NPARAM)
enum { F_STUTTER, F_ROLL, F_DRILL, F_GLITCH, F_REVERSE, F_TAPESTOP, F_CRUSH, F_FILTER, F_RISE, F_HALF, F_DOUBLE, F_GATE, F_DUB, F_WARP, F_DROP, F_FILL };
/* a step, 8 bytes (engine Step); a track: len, speed, dir, mute, 4 pad, then 64 steps; a pattern: len, swing, 6 pad, 16 tracks … */
typedef struct { int8_t vel; uint8_t prob, rat, rprob; int8_t mic, pit; uint8_t cond, slice; } px_step;
typedef struct { uint8_t len, speed, dir, mute, pad[4]; px_step s[PX_NS]; } px_track;

void  px_init(float sr);
void  px_process(float *l, float *r, int n);
void  px_param(int id, float v);
float px_param_get(int id);
uint8_t *px_pattern(int p);
int   px_pattern_size(void);
void  px_play(void);
void  px_stop(void);
int   px_playing(void);
void  px_select(int p, int mode);   /* 0 at the pattern's end, 1 at once, 2 at the next bar */
int   px_cur(void);
int   px_queued(void);
void  px_fx(int mask);
void  px_fill(int on);
void  px_pad(int t, int vel);
void  px_pad_up(int t);
void  px_host(int playing, float bpm, int sync);
const float *px_tele(void);
const float *px_scope(void);
int   px_scope_w(void);
int   px_nev(void);
void  px_ev(int i, int *t, int *at, int *vel, int *kind);
void  px_ev_clear(void);
int   px_nsmp(void);
void  px_rec(int on);
#ifdef __cplusplus
}
#endif
