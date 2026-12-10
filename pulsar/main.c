/* SPDX-License-Identifier: AGPL-3.0-or-later
 * PULSAR – a drum machine for broken beats, as a native Vibe for VIBE FM (VIBE FM SDK 28).
 * DARK FUNK DURCAL DESIGN · BUILT AT POLARIS SOUND LAB · YUCATÁN, MÉXICO
 * Instagram @polaris.sound.lab · YouTube PolarisSoundLab · donate: PayPal drophlex@gmail.com
 *
 * The engine of the web version and the plug-in (engine/pulsar.h, unchanged): 16 tracks of samples, breaks (sliced, kept in
 * time) and synthesis, ratchets with six shapes, chance, conditions, micro timing, polymeter, chokes, sidechain ducking,
 * 16 performance tricks, a look-ahead limiter. The DFD LIVE LAB's six families and six classic styles (the web version's
 * own generators, tools/gen_vibe_tables.mjs): 12 styles x 12 patterns, each with its B variation and its fill, and their
 * kits – 92 sounds, CC0 / public domain (SOUNDS.md).
 * What the FM-1 could not: the 480 x 320 screen (all 16 tracks at once), 16 velocity pads (the drums, the tricks, the steps),
 * the knobs + A / B / DATA, MIDI out (every hit, sample-exact) and clock, CV / gate (the kick), the DAW's tempo, the stage,
 * the Editor, the memory for 92 sounds.
 *
 * Two flows (VIBE_PARALLEL_AUDIO): the audio flow owns the engine. The control flow sends it every change through one ring
 * of commands (one writer, one reader) and whole patterns through a swap; it reads back what the engine shows.
 */
#include "vibe.h"
#include "vibe_dsp.h"
#include "vibe_gfx.h"
#include "px_engine.h"
#include "pulsar_tables.h"
size_t strlen(const char *s);
char *strcpy(char *d, const char *s);

VIBE_PARALLEL_AUDIO

#define VERSION "1.2.0"
/* 1.2 (Polaris identity): graphite and paper white, square panels, a hairline grid, one accent per page; the role
   colours stay – they are the tracks' identity */
#define C_BG     0x0A0A0B
#define C_NIGHT  0x101012
#define C_PANEL  0x151517
#define C_BTN    0x1B1B1E
#define C_LINE   0x29292D
#define C_LINE2  0x3D3D43
#define C_DIM    0x7C7C82
#define C_TXT    0xF2F2EE
#define C_TXT2   0xB8B8B3
#define C_GRID   0x121214
#define C_HOT    0xFF5A36
#define C_CYAN   0x3ED6EA
#define C_LIME   0xC6FF3D
#define C_GOLD   0xFFC54D
#define C_PINK   0xFF2E6A
#define C_VIOLET 0xA77BFF
static const uint32_t ROLE_COL[6] = { 0xFF5A36, 0x46E0FF, 0xC6FF3D, 0xA77BFF, 0xFFC54D, 0xFF7AD9 };
static const char *const TRICK[16] = { "STUTTER", "ROLL", "DRILL", "GLITCH", "REVERSE", "T-STOP", "CRUSH", "FILTER", "RISE", "HALF", "DOUBLE", "GATE", "DUB", "WARP", "DROP", "FILL" };
static const uint8_t TRACK_NOTES[16] = { 36, 38, 39, 42, 46, 40, 41, 37, 45, 51, 35, 56, 62, 54, 49, 75 };

/* ---------------------------------------------------------------------------------------------- shared between the flows */
typedef struct { int op, a, b; float v; } cmd_t;
enum { Q_PARAM = 1, Q_PAD, Q_PADUP, Q_FX, Q_FILL, Q_SELECT, Q_PLAY, Q_STOP, Q_PANIC };
static cmd_t CQ[1024];
static volatile int cq_w, cq_r;
static uint8_t XP[8704];                      /* the swap: one pattern (the engine's bytes) for slot xslot */
static volatile int xslot, pat_req, pat_ack;
static volatile int a_playing, a_cur = 0, a_queued = -1, midi_on = 1, cv_track = 0;
static float SR;
static int PSZ;
static void q(int op, int a, int b, float v) { int w = cq_w, nx = (w + 1) & 1023; if (nx == cq_r) return; CQ[w].op = op; CQ[w].a = a; CQ[w].b = b; CQ[w].v = v; VIBE_RELEASE(); cq_w = nx; }

/* ---------------------------------------------------------------------------------------------- the control flow's state */
static uint8_t ED[4][8704];                   /* the patterns: 0 = A, 1 = B, 2 = FILL, 3 = UNDO */
static int dirty_slot[3], style = 4, patn = 0, sel = 0, step = 0, page, shift, help, about, rec, var_b, fill_held, tricks_latched, tricks_held;
static int mute[16], solo[16], save_due; static uint64_t save_at;
static float pv[1024];                        /* the control flow's copy of every engine value */
static uint32_t rs = 0x2545F491u;
static uint32_t rnd(void) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return rs; }
static float rndf(void) { return (float)(rnd() >> 8) * (1.0f / 16777216.0f); }
static int rint_(int n) { return n > 0 ? (int)(rndf() * n) % n : 0; }
static int a_host_running(void);
static void mark_save(void) { save_due = 1; save_at = vibe_frames() + (uint64_t)(SR * 3); }
static px_track *trk(int slot, int t) { return (px_track *)(ED[slot] + 8 + t * (int)sizeof(px_track)); }
static px_step *stp(int slot, int t, int s) { return &trk(slot, t)->s[s & 63]; }
static int edit_slot(void) { return var_b ? 1 : 0; }
static void push(int slot) { dirty_slot[slot] = 1; }
static void push_due(void)                    /* one pattern at a time, when the audio took the last one */
{
  if (pat_req != pat_ack) return;
  for (int s = 0; s < 3; s++) if (dirty_slot[s]) { for (int i = 0; i < PSZ; i++) XP[i] = ED[s][i]; xslot = s; dirty_slot[s] = 0; VIBE_RELEASE(); pat_req++; return; }
}
static void setp(int id, float v) { pv[id] = v; q(Q_PARAM, id, 0, v); mark_save(); }
static void routes(void)                      /* mute and solo: the track's route (the patterns keep their own) */
{
  int any = 0; for (int t = 0; t < 16; t++) any |= solo[t];
  for (int t = 0; t < 16; t++) { float r = (mute[t] || (any && !solo[t])) ? 4.0f : 0.0f; if (pv[TXID(t, XT_ROUTE)] != r) setp(TXID(t, XT_ROUTE), r); }
}

/* ---------------------------------------------------------------------------------------------- patterns from the tables */
static void clear_pat(uint8_t *b)
{
  for (int i = 0; i < PSZ; i++) b[i] = 0;
  b[0] = 16;
  for (int t = 0; t < 16; t++) { px_track *k = (px_track *)(b + 8 + t * (int)sizeof(px_track)); k->len = 16; k->speed = 1;
    for (int s = 0; s < 64; s++) { k->s[s].prob = 100; k->s[s].rat = 1; k->s[s].rprob = 100; k->s[s].slice = 255; } }
  uint8_t *lanes = b + 8 + 16 * (int)sizeof(px_track) + 128;
  for (int l = 0; l < 12; l++) for (int s = 0; s < 64; s++) lanes[l * 68 + 4 + s] = 255;
}
static void decode(int sty, int pn, int which, uint8_t *b)
{
  clear_pat(b);
  const uint32_t *ix = PX_PAT_IDX[(sty * PX_NPAT + pn) * 3 + which]; const uint8_t *d = PX_PATDATA + ix[0];
  for (int t = 0; t < 16; t++) { px_track *k = (px_track *)(b + 8 + t * (int)sizeof(px_track)); k->len = d[t * 3]; k->speed = d[t * 3 + 1]; k->dir = d[t * 3 + 2]; }
  d += 48;
  for (uint32_t n = 0; n < ix[1]; n++, d += 10) { px_track *k = (px_track *)(b + 8 + d[0] * (int)sizeof(px_track)); uint8_t *s = (uint8_t *)&k->s[d[1]]; for (int j = 0; j < 8; j++) s[j] = d[2 + j]; }
}
static void kit(int sty)                      /* the style's kit and its master feel – kept clean: the drive the web scaled by 0.3, halved again */
{
  for (int t = 0; t < 16; t++) for (int k = 0; k < 24; k++) setp(TPID(t, k), PX_KIT[sty][t][k]);
  const px_style_t *s = &PX_STY[sty];
  setp(G_SWING, s->swing); setp(G_DRIVE, s->drive * 0.15f); setp(G_COMP, s->comp); setp(G_HUMAN, s->human); setp(XG_ID(XG_DV), 0); setp(XG_ID(XG_LIMIT), 1);
  if (s->duck > 0) { static const int D[7] = { 3, 4, 5, 6, 10, 13, 15 }; for (int i = 0; i < 7; i++) setp(TPID(D[i], T_DUCK), s->duck); }
  routes();
}
static void load(int sty, int pn, int with_kit)
{
  for (int i = 0; i < PSZ; i++) ED[3][i] = ED[edit_slot()][i];
  if (with_kit || sty != style) kit(sty);
  style = sty; patn = pn;
  decode(sty, pn, 0, ED[0]); decode(sty, pn, 1, ED[1]); decode(sty, pn, 2, ED[2]);
  if (!a_host_running()) setp(G_BPM, (float)PX_PAT_BPM[sty][pn]);
  push(0); push(1); push(2); mark_save();
}
/* the web's vary(): the kick and the snare stay, the rest moves a little */
static void vary(uint8_t *b, float amount)
{
  for (int t = 0; t < 16; t++) { px_track *k = (px_track *)(b + 8 + t * (int)sizeof(px_track)); int L = k->len ? k->len : 16;
    for (int s = 0; s < L; s++) { px_step *x = &k->s[s];
      if (x->vel && t > 1 && rndf() < amount * 0.25f) { x->vel = 0; continue; }
      if (x->vel && x->slice != 255 && rndf() < amount * 0.4f) x->slice = (uint8_t)rint_(32);
      if (x->vel && rndf() < amount * 0.12f) { static const int R[3] = { 2, 3, 4 }, M[3] = { 0, 1, 3 }; x->rat = (uint8_t)(R[rint_(3)] | (M[rint_(3)] << 4)); }
      if (!x->vel && t > 1 && rndf() < amount * 0.06f) { px_step *p = &k->s[(s + L - 1) % L]; if (p->vel) { *x = *p; x->vel = (int8_t)(p->vel - 40 < 25 ? 25 : p->vel - 40); if (p->slice != 255) x->slice = (uint8_t)((p->slice + 1) % 32); } } } }
}

/* ---------------------------------------------------------------------------------------------- the parameters (the host's) */
enum { K_ENG, K_MUTE, K_SOLO, K_STYLE, K_PAT, K_MIDI, K_SEL };
typedef struct { int kind, a; } pmap_t;
#define NPAR 128
static vibe_param PL[NPAR]; static const char *GR[NPAR]; static pmap_t PM[NPAR]; static int npar;
static char IDB[NPAR][20], NMB[NPAR][24];
static const char *const CH_ONOFF[] = { "OFF", "ON" };
static const char *const CH_DLY[] = { "1/64", "1/32", "3/64", "1/16", "3/32", "1/8", "3/16", "1/4" };
static const char *const CH_STUT[] = { "1/8", "1/16", "1/32", "1/16T" };
static const char *const CH_REP[] = { "OFF", "1/8", "1/16", "1/32", "1/16T" };
static const char *const CH_PATN[] = { "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12" };
static void addp(const char *id, const char *name, float lo, float hi, float def, const char *unit, int steps, const char *const *ch, const char *grp, int kind, int a)
{
  vibe_param p = { id, name, lo, hi, def, unit, steps, ch }; PL[npar] = p; GR[npar] = grp; PM[npar].kind = kind; PM[npar].a = a; npar++;
}
static void params_build(void)
{
  addp("bpm", "Tempo", 40, 240, 120, "BPM", 0, 0, "PLAY \xC2\xB7 GROOVE", K_ENG, G_BPM);
  addp("swing", "Swing", 0, 0.6f, 0, "", 0, 0, "PLAY \xC2\xB7 GROOVE", K_ENG, G_SWING);
  addp("human", "Human", 0, 1, 0, "", 0, 0, "PLAY \xC2\xB7 GROOVE", K_ENG, G_HUMAN);
  addp("style", "Style", 0, PX_NSTY - 1, 4, "", PX_NSTY, PX_STY_NAME, "PLAY \xC2\xB7 STYLE", K_STYLE, 0);
  addp("pattern", "Pattern", 1, PX_NPAT, 1, "", PX_NPAT, CH_PATN, "PLAY \xC2\xB7 STYLE", K_PAT, 0);
  addp("master", "Master", 0, 1, 0.8f, "", 0, 0, "MIX \xC2\xB7 MASTER", K_ENG, G_MASTER);
  addp("comp", "Glue", 0, 1, 0.3f, "", 0, 0, "MIX \xC2\xB7 MASTER", K_ENG, G_COMP);
  addp("drive", "Drive", 0, 1, 0, "", 0, 0, "MIX \xC2\xB7 MASTER", K_ENG, G_DRIVE);
  addp("dirty", "Dirty Voltage", 0, 1, 0, "", 0, 0, "MIX \xC2\xB7 MASTER", K_ENG, XG_ID(XG_DV));
  addp("dirty_tone", "Dirty Tone", 0, 1, 0.6f, "", 0, 0, "MIX \xC2\xB7 MASTER", K_ENG, XG_ID(XG_DVTONE));
  addp("width", "Width", 0, 1, 1, "", 0, 0, "MIX \xC2\xB7 MASTER", K_ENG, G_WIDTH);
  addp("duck_time", "Duck Time", 0.02f, 1, 0.35f, "", 0, 0, "MIX \xC2\xB7 MASTER", K_ENG, G_DUCKTIME);
  addp("rev_size", "Reverb Size", 0, 1, 0.5f, "", 0, 0, "SPACE \xC2\xB7 REVERB & DELAY", K_ENG, G_REVSIZE);
  addp("rev_tone", "Reverb Tone", 0, 1, 0.6f, "", 0, 0, "SPACE \xC2\xB7 REVERB & DELAY", K_ENG, G_REVTONE);
  addp("dly_time", "Delay Time", 0, 7, 3, "", 8, CH_DLY, "SPACE \xC2\xB7 REVERB & DELAY", K_ENG, G_DLYTIME);
  addp("dly_fb", "Delay Feedback", 0, 0.95f, 0.4f, "", 0, 0, "SPACE \xC2\xB7 REVERB & DELAY", K_ENG, G_DLYFB);
  addp("dly_tone", "Delay Tone", 0, 1, 0.6f, "", 0, 0, "SPACE \xC2\xB7 REVERB & DELAY", K_ENG, G_DLYTONE);
  addp("stutter_len", "Stutter Length", 0, 3, 1, "", 4, CH_STUT, "TRICKS \xC2\xB7 TRICKS", K_ENG, G_STUTLEN);
  addp("xy_on", "XY Pad", 0, 1, 0, "", 2, CH_ONOFF, "TRICKS \xC2\xB7 TRICKS", K_ENG, XG_ID(XG_XYON));
  addp("xy_x", "XY Filter", 0, 1, 0, "", 0, 0, "TRICKS \xC2\xB7 TRICKS", K_ENG, XG_ID(XG_XYX));
  addp("xy_y", "XY Space", 0, 1, 0, "", 0, 0, "TRICKS \xC2\xB7 TRICKS", K_ENG, XG_ID(XG_XYY));
  addp("repeat", "Note Repeat", 0, 4, 0, "", 5, CH_REP, "TRICKS \xC2\xB7 TRICKS", K_ENG, XG_ID(XG_REPEAT));
  addp("midi_out", "MIDI Out", 0, 1, 1, "", 2, CH_ONOFF, "MIX \xC2\xB7 MASTER", K_MIDI, 0);
  for (int t = 0; t < 16; t++) {
    char *id; char n[4]; vg_itoa(t + 1, n);
    id = IDB[npar]; strcpy(id, "mix_"); strcpy(id + strlen(id), n); strcpy(id + strlen(id), "_level");
    strcpy(NMB[npar], "T"); strcpy(NMB[npar] + strlen(NMB[npar]), n); strcpy(NMB[npar] + strlen(NMB[npar]), " Level");
    addp(id, NMB[npar], 0, 1, 0.72f, "", 0, 0, "MIX \xC2\xB7 LEVELS", K_ENG, TPID(t, T_LEVEL));
  }
  for (int t = 0; t < 16; t++) { char n[4]; vg_itoa(t + 1, n); char *id = IDB[npar]; strcpy(id, "mix_"); strcpy(id + strlen(id), n); strcpy(id + strlen(id), "_pan");
    strcpy(NMB[npar], "T"); strcpy(NMB[npar] + strlen(NMB[npar]), n); strcpy(NMB[npar] + strlen(NMB[npar]), " Pan"); addp(id, NMB[npar], -1, 1, 0, "", 0, 0, "MIX \xC2\xB7 PANS", K_ENG, TPID(t, T_PAN)); }
  for (int t = 0; t < 16; t++) { char n[4]; vg_itoa(t + 1, n); char *id = IDB[npar]; strcpy(id, "mix_"); strcpy(id + strlen(id), n); strcpy(id + strlen(id), "_mute");
    strcpy(NMB[npar], "T"); strcpy(NMB[npar] + strlen(NMB[npar]), n); strcpy(NMB[npar] + strlen(NMB[npar]), " Mute"); addp(id, NMB[npar], 0, 1, 0, "", 2, CH_ONOFF, "MIX \xC2\xB7 MUTES", K_MUTE, t); }
  for (int t = 0; t < 16; t++) { char n[4]; vg_itoa(t + 1, n); char *id = IDB[npar]; strcpy(id, "mix_"); strcpy(id + strlen(id), n); strcpy(id + strlen(id), "_solo");
    strcpy(NMB[npar], "T"); strcpy(NMB[npar] + strlen(NMB[npar]), n); strcpy(NMB[npar] + strlen(NMB[npar]), " Solo"); addp(id, NMB[npar], 0, 1, 0, "", 2, CH_ONOFF, "MIX \xC2\xB7 SOLOS", K_SOLO, t); }
  for (int t = 0; t < 16; t++) { char n[4]; vg_itoa(t + 1, n); char *id = IDB[npar]; strcpy(id, "tune_"); strcpy(id + strlen(id), n);
    strcpy(NMB[npar], "T"); strcpy(NMB[npar] + strlen(NMB[npar]), n); strcpy(NMB[npar] + strlen(NMB[npar]), " Tune"); addp(id, NMB[npar], -24, 24, 0, "st", 0, 0, "SOUND \xC2\xB7 TUNE", K_ENG, TPID(t, T_TUNE)); }
  addp("mix_select", "Selected Track", 1, 16, 1, "", 16, 0, "MIX \xC2\xB7 LEVELS", K_SEL, 0);
}
static int pidx_eng(int eng) { for (int i = 0; i < npar; i++) if (PM[i].kind == K_ENG && PM[i].a == eng) return i; return -1; }
static void host_sync(void)                   /* tell the host what changed here (the DAW records it) */
{
  static float last[NPAR]; static int init;
  for (int i = 0; i < npar; i++) {
    float v; switch (PM[i].kind) { case K_ENG: v = pv[PM[i].a]; break; case K_MUTE: v = (float)mute[PM[i].a]; break; case K_SOLO: v = (float)solo[PM[i].a]; break;
      case K_STYLE: v = (float)style; break; case K_PAT: v = (float)(patn + 1); break; case K_MIDI: v = (float)midi_on; break; default: v = (float)(sel + 1); }
    if (!init || v != last[i]) { last[i] = v; if (init) vibe_param_set(i, v); }
  }
  init = 1;
}

/* ---------------------------------------------------------------------------------------------- storage */
typedef struct { uint32_t magic; int32_t style, patn, sel, page, var_b, midi; uint8_t mute[16], solo[16]; float p[PX_P_COUNT]; } saved_t;
#define MAGIC 0x50554C53u
static void save_now(void)
{
  static saved_t s; s.magic = MAGIC; s.style = style; s.patn = patn; s.sel = sel; s.page = page; s.var_b = var_b; s.midi = midi_on;
  for (int t = 0; t < 16; t++) { s.mute[t] = (uint8_t)mute[t]; s.solo[t] = (uint8_t)solo[t]; }
  for (int i = 0; i < PX_P_COUNT; i++) s.p[i] = pv[i];
  vibe_store_write("state.bin", &s, (int)sizeof s);
  vibe_store_write("patterns.bin", ED, PSZ * 3);
  save_due = 0;
}
static int load_saved(void)
{
  static saved_t s;
  if (vibe_store_read("state.bin", &s, (int)sizeof s) != (int)sizeof s || s.magic != MAGIC) return 0;
  if (vibe_store_read("patterns.bin", ED, PSZ * 3) != PSZ * 3) return 0;
  style = s.style % PX_NSTY; patn = s.patn % PX_NPAT; sel = s.sel & 15; page = s.page % 6; var_b = s.var_b & 1; midi_on = s.midi & 1;
  for (int t = 0; t < 16; t++) { mute[t] = s.mute[t] & 1; solo[t] = s.solo[t] & 1; }
  for (int i = 0; i < PX_P_COUNT; i++) setp(i, s.p[i]);
  return 1;
}

/* ---------------------------------------------------------------------------------------------- pages */
enum { PG_PLAY, PG_SOUND, PG_SPACE, PG_TRICKS, PG_MIX, PG_SEQ };
static const char *const PG_NAME[6] = { "PLAY", "SOUND", "SPACE", "TRICKS", "MIX", "SEQ" };
static const uint32_t PG_COL[6] = { C_HOT, C_CYAN, C_VIOLET, C_GOLD, C_LIME, C_PINK };   /* 1.2: one accent per page */
#define ACC (PG_COL[page])
static const char *const SOFT[6][6] = {
  { "NEW", "VARY", "A / B", "FILL", "DROP", "UNDO" },
  { "TRACK <", "TRACK >", "SOUND <", "SOUND >", "MUTE", "SOLO" },
  { "TRACK <", "TRACK >", "ERA", "REVERSE", "STRETCH", "CHOKE" },
  { "STUTTER", "ROLL", "DRILL", "TAPE STOP", "XY PAD", "LATCH" },
  { "TRACK <", "TRACK >", "MUTE", "SOLO", "MIDI", "CLEAR" },
  { "TRACK <", "TRACK >", "STEP", "SHAPE", "SPEED", "CLEAR" },
};
/* knobs: >= 0 an engine id; -1.. the selected track's / step's; 1000 + n: the play page's own */
#define S_TUNE -1
#define S_DECAY -2
#define S_TONE -3
#define S_LEVEL -4
#define S_CUT -5
#define S_RES -6
#define S_PAN -7
#define S_DRV -8
#define S_REV -9
#define S_DLY -10
#define S_DUCK -11
#define S_PUNCH -12
#define Q_VEL -20
#define Q_PROB -21
#define Q_RAT -22
#define Q_PIT -23
#define Q_MIC -24
#define Q_COND -25
#define Q_LEN -26
#define Q_SLICE -27
#define P_STYLE 1000
#define P_PATN 1001
static const int KNOB[6][8] = {
  { P_STYLE, P_PATN, G_BPM, G_SWING, G_HUMAN, G_COMP, XG_ID(XG_DV), G_MASTER },
  { S_TUNE, S_DECAY, S_TONE, S_LEVEL, S_CUT, S_RES, S_PAN, S_DRV },
  { G_REVSIZE, G_DLYTIME, G_DLYFB, S_REV, G_REVTONE, G_DLYTONE, S_DLY, G_WIDTH },
  { G_STUTLEN, XG_ID(XG_XYX), XG_ID(XG_XYY), XG_ID(XG_REPEAT), XG_ID(XG_DV), XG_ID(XG_DVTONE), G_DRIVE, G_COMP },
  { S_LEVEL, S_PAN, S_DUCK, G_MASTER, S_PUNCH, G_DUCKTIME, G_COMP, G_WIDTH },
  { Q_VEL, Q_PROB, Q_RAT, Q_PIT, Q_MIC, Q_COND, Q_LEN, Q_SLICE },
};
static int a_host_running(void) { const vibe_transport_info *tp = vibe_transport(); return tp->has && tp->bpm > 0; }
static void play_toggle(void) { q(a_playing ? Q_STOP : Q_PLAY, 0, 0, 0); }
static void select_var(int b) { var_b = b; q(Q_SELECT, b, a_playing ? 2 : 1, 0); }
static void sound_step(int d)                 /* B: the selected track's sound, through the 92 */
{
  int t = sel; float m = pv[TPID(t, T_MODE)];
  if (m < 0.5f) { setp(TPID(t, T_MODE), 1); setp(TPID(t, T_SMP), 0); return; }
  int s = (int)pv[TPID(t, T_SMP)]; s = (s + d + PX_NSMP * 8) % PX_NSMP;
  int brk = PX_SMP[s].bpm > 0; setp(TPID(t, T_SMP), (float)s); setp(TPID(t, T_MODE), brk ? 2.0f : 1.0f);
}
static int trick_mask(void) { return tricks_latched | tricks_held; }
static void soft_press(int f, int down)
{
  if (page == PG_PLAY && f == 3) { fill_held = down; q(Q_FILL, down, 0, 0); if (a_playing) q(Q_SELECT, down ? 2 : var_b, 2, 0); return; }
  if (page == PG_PLAY && f == 4) { if (down) tricks_held |= 1 << F_DROP; else tricks_held &= ~(1 << F_DROP); q(Q_FX, trick_mask(), 0, 0); return; }
  if (page == PG_TRICKS && f < 4) { static const int TB[4] = { F_STUTTER, F_ROLL, F_DRILL, F_TAPESTOP }; int b = 1 << TB[f];
    if (down) tricks_held |= b; else tricks_held &= ~b; q(Q_FX, trick_mask(), 0, 0); return; }
  if (!down) return;
  int es = edit_slot();
  switch (page) {
  case PG_PLAY:
    if (f == 0) { for (int i = 0; i < PSZ; i++) ED[3][i] = ED[es][i]; int pn = rint_(PX_NPAT); patn = pn; decode(style, pn, 0, ED[0]); decode(style, pn, 1, ED[1]); decode(style, pn, 2, ED[2]); rs ^= (uint32_t)vibe_frames(); vary(ED[0], 0.35f); vary(ED[1], 0.45f); push(0); push(1); push(2); }
    if (f == 1) { for (int i = 0; i < PSZ; i++) ED[3][i] = ED[es][i]; rs ^= (uint32_t)vibe_frames() * 2654435761u; vary(ED[es], 0.5f); push(es); }
    if (f == 2) select_var(!var_b);
    if (f == 5) { for (int i = 0; i < PSZ; i++) { uint8_t x = ED[es][i]; ED[es][i] = ED[3][i]; ED[3][i] = x; } push(es); }
    mark_save(); break;
  case PG_SOUND:
    if (f == 0) sel = (sel + 15) & 15; if (f == 1) sel = (sel + 1) & 15;
    if (f == 2) sound_step(-1); if (f == 3) sound_step(1);
    if (f == 4) { mute[sel] = !mute[sel]; routes(); } if (f == 5) { solo[sel] = !solo[sel]; routes(); }
    break;
  case PG_SPACE:
    if (f == 0) sel = (sel + 15) & 15; if (f == 1) sel = (sel + 1) & 15;
    if (f == 2) setp(TPID(sel, T_ERA), (float)(((int)pv[TPID(sel, T_ERA)] + 1) % 5));
    if (f == 3) setp(TPID(sel, T_REV), pv[TPID(sel, T_REV)] > 0.5f ? 0 : 1);
    if (f == 4) setp(TPID(sel, T_STRETCH), pv[TPID(sel, T_STRETCH)] > 0.5f ? 0 : 1);
    if (f == 5) setp(TPID(sel, T_CHOKE), (float)(((int)pv[TPID(sel, T_CHOKE)] + 1) % 4));
    break;
  case PG_TRICKS:
    if (f == 4) setp(XG_ID(XG_XYON), pv[XG_ID(XG_XYON)] > 0.5f ? 0 : 1);
    if (f == 5) { tricks_latched = 0; q(Q_FX, trick_mask(), 0, 0); }
    break;
  case PG_MIX:
    if (f == 0) sel = (sel + 15) & 15; if (f == 1) sel = (sel + 1) & 15;
    if (f == 2) { mute[sel] = !mute[sel]; routes(); } if (f == 3) { solo[sel] = !solo[sel]; routes(); }
    if (f == 4) midi_on = !midi_on;
    if (f == 5) { for (int t = 0; t < 16; t++) mute[t] = solo[t] = 0; routes(); }
    mark_save(); break;
  case PG_SEQ: {
    if (f == 0) sel = (sel + 15) & 15; if (f == 1) sel = (sel + 1) & 15;
    px_step *x = stp(es, sel, step);
    if (f == 2) { if (x->vel) x->vel = 0; else x->vel = 100; push(es); }
    if (f == 3) { x->rat = (uint8_t)((x->rat & 15) | ((((x->rat >> 4) + 1) % 6) << 4)); push(es); }
    if (f == 4) { px_track *k = trk(es, sel); k->speed = (uint8_t)((k->speed + 1) % 6); push(es); }
    if (f == 5) { px_track *k = trk(es, sel); for (int s = 0; s < 64; s++) k->s[s].vel = 0; push(es); }
    mark_save(); break; }
  }
}
static float acc[8];
static int det(int slot, float v) { acc[slot] += v; int d = (int)acc[slot]; acc[slot] -= (float)d; return d; }
static void seq_knob(int k, int d)
{
  int es = edit_slot(); px_step *x = stp(es, sel, step); px_track *tk = trk(es, sel); int v;
  switch (k) {
  case Q_VEL: v = x->vel + d * 4; x->vel = (int8_t)(v < 0 ? 0 : v > 127 ? 127 : v); break;
  case Q_PROB: v = x->prob + d * 5; x->prob = (uint8_t)(v < 0 ? 0 : v > 100 ? 100 : v); break;
  case Q_RAT: v = (x->rat & 15) + d; x->rat = (uint8_t)((v < 1 ? 1 : v > 8 ? 8 : v) | (x->rat & 0xF0)); break;
  case Q_PIT: v = x->pit + d; x->pit = (int8_t)(v < -24 ? -24 : v > 24 ? 24 : v); break;
  case Q_MIC: v = x->mic + d * 4; x->mic = (int8_t)(v < -50 ? -50 : v > 50 ? 50 : v); break;
  case Q_COND: v = x->cond + d; x->cond = (uint8_t)((v + 14 * 8) % 14); break;
  case Q_LEN: v = tk->len + d; tk->len = (uint8_t)(v < 1 ? 1 : v > 16 ? 16 : v); if (step >= tk->len) step = tk->len - 1; break;
  case Q_SLICE: v = (x->slice == 255 ? -1 : x->slice) + d; x->slice = (uint8_t)(v < 0 ? 255 : v > 31 ? 31 : v); break;
  }
  push(es); mark_save();
}
static const float SLOT_LO[16] = { 0 };
static void eng_turn(int id, float v, int slot)
{
  (void)SLOT_LO;
  int pi = pidx_eng(id); float lo = 0, hi = 1; int steps = 0;
  if (pi >= 0) { lo = PL[pi].min; hi = PL[pi].max; steps = PL[pi].steps; }
  if (id == G_BPM) { setp(id, vd_clamp(pv[id] + v, 40, 240)); return; }
  if (steps > 1) { int d = det(slot, v); if (d) setp(id, vd_clamp(pv[id] + d, lo, hi)); return; }
  setp(id, vd_clamp(pv[id] + v * (hi - lo) / 100.0f, lo, hi));
}
static void knob(int k, float v)
{
  int slot = k + (shift ? 4 : 0), i = KNOB[page][slot], t = sel;
  if (i == P_STYLE) { int d = det(slot, v); if (d) load((style + d + PX_NSTY * 8) % PX_NSTY, patn, 1); return; }
  if (i == P_PATN) { int d = det(slot, v); if (d) load(style, (patn + d + PX_NPAT * 8) % PX_NPAT, 0); return; }
  if (i >= 0) { eng_turn(i, v, slot); return; }
  if (i <= Q_VEL) { int d = det(slot, v); if (d) seq_knob(i, d); return; }
  switch (i) {
  case S_TUNE: { int d = det(slot, v); if (d) setp(TPID(t, T_TUNE), vd_clamp(pv[TPID(t, T_TUNE)] + d, -24, 24)); return; }
  case S_DECAY: setp(TPID(t, T_DECAY), vd_clamp(pv[TPID(t, T_DECAY)] + v * 0.01f, 0, 1)); return;
  case S_TONE: setp(TPID(t, T_TONE), vd_clamp(pv[TPID(t, T_TONE)] + v * 0.01f, 0, 1)); return;
  case S_LEVEL: setp(TPID(t, T_LEVEL), vd_clamp(pv[TPID(t, T_LEVEL)] + v * 0.01f, 0, 1)); return;
  case S_CUT: setp(TPID(t, T_CUT), vd_clamp(pv[TPID(t, T_CUT)] + v * 0.01f, 0, 1)); return;
  case S_RES: setp(TPID(t, T_RES), vd_clamp(pv[TPID(t, T_RES)] + v * 0.01f, 0, 1)); return;
  case S_PAN: setp(TPID(t, T_PAN), vd_clamp(pv[TPID(t, T_PAN)] + v * 0.02f, -1, 1)); return;
  case S_DRV: setp(TPID(t, T_DRIVE), vd_clamp(pv[TPID(t, T_DRIVE)] + v * 0.01f, 0, 1)); return;
  case S_REV: setp(TPID(t, T_SENDR), vd_clamp(pv[TPID(t, T_SENDR)] + v * 0.01f, 0, 1)); return;
  case S_DLY: setp(TPID(t, T_SENDD), vd_clamp(pv[TPID(t, T_SENDD)] + v * 0.01f, 0, 1)); return;
  case S_DUCK: setp(TPID(t, T_DUCK), vd_clamp(pv[TPID(t, T_DUCK)] + v * 0.01f, 0, 1)); return;
  case S_PUNCH: setp(TXID(t, XT_PUNCH), vd_clamp(pv[TXID(t, XT_PUNCH)] + v * 0.01f, 0, 1)); return;
  }
}

/* ---------------------------------------------------------------------------------------------- init */
static uint16_t STAGE[960 * 540];
static int crv_steps(const char *tab, const char *card, float *pts, int max)
{
  (void)tab; (void)card; int n = 16 < max ? 16 : max;
  for (int s = 0; s < n; s++) pts[s] = stp(edit_slot(), sel, s)->vel / 127.0f;
  return n;
}
static const vibe_card CARDS[] = {
  { "STYLE", 6, "12 styles x 12 patterns, each with a B variation and a fill" }, { "GROOVE", 6, 0 },
  { "MASTER", 6, "glue, drive, Dirty Voltage and the -1 dBFS look-ahead limiter" }, { "REVERB & DELAY", 6, 0 },
  { "TRICKS", 6, "16 one-button tricks on the pads (TRICKS page)" }, { "TUNE", 12, 0 },
  { "LEVELS", 12, 0 }, { "PANS", 12, 0 }, { "MUTES", 6, 0 }, { "SOLOS", 6, 0 },
};
void vibe_on_init(float sample_rate)
{
  SR = sample_rate;
  px_init(sample_rate);
  PSZ = px_pattern_size(); if (PSZ > (int)sizeof XP) PSZ = (int)sizeof XP;
  for (int i = 0; i < PX_P_COUNT && i < 1024; i++) pv[i] = px_param_get(i);
  params_build();
  vibe_notes(VIBE_NOTES);
  vibe_params(PL, npar);
  vibe_param_groups(GR);
  vibe_editor_cards(CARDS, (int)(sizeof CARDS / sizeof CARDS[0]));
  vibe_editor_accent(C_HOT);
  vibe_editor_tab_color("PLAY", C_HOT); vibe_editor_tab_color("SOUND", C_CYAN); vibe_editor_tab_color("SPACE", C_VIOLET); vibe_editor_tab_color("TRICKS", C_GOLD); vibe_editor_tab_color("MIX", C_LIME);
  vibe_editor_control(3, VIBE_CTL_MENU);
  vibe_editor_control(pidx_eng(XG_ID(XG_XYX)), VIBE_CTL_XY_X); vibe_editor_control(pidx_eng(XG_ID(XG_XYY)), VIBE_CTL_XY_Y);
  for (int i = 0; i < npar; i++) if (PL[i].min < 0) vibe_editor_control(i, VIBE_CTL_BIPOLAR);
  vibe_editor_curve("STYLE", crv_steps);
  vibe_editor_button("STYLE", "NEW", 1); vibe_editor_button("STYLE", "VARY", 2); vibe_editor_button("STYLE", "A / B", 3);
  vibe_param_help(8, "Dirty Voltage: parallel grit for dark electro - zero keeps PULSAR clean");
  vibe_param_help(6, "Glue: the master compressor (the limiter at -1 dBFS stays on)");
  vibe_stage(STAGE, 960, 540, C_BG, 0);
  vf_mode(VF_ON_HOLD); vf_clicks(1);
  vibe_clock_out(1);
  if (!load_saved()) { page = PG_PLAY; load(4, 0, 1); }      /* it plays at once: ROBOT DISCO · CHROME BOOGIE */
  else { push(0); push(1); push(2); routes(); }
  q(Q_SELECT, var_b, 1, 0);
  vibe_tempo_set(pv[G_BPM]);
  vibe_label(VB_PLAY, "PLAY"); vibe_label(VB_STOP, "STOP"); vibe_label(VB_REC, "REC");
  for (int k = 0; k < 6; k++) vibe_label(VB_K1 + k, PG_NAME[k]);
}

/* ---------------------------------------------------------------------------------------------- events */
static float pad_flash[16];
static void hit(int t, int vel)
{
  q(Q_PAD, t, vel, 0); pad_flash[t] = 1;
  if (rec && a_playing) {                       /* REC: the hit lands on the nearest step of that track */
    const float *tl = px_tele(); int es = edit_slot(); px_track *k = trk(es, t); int L = k->len ? k->len : 16;
    int s = ((int)tl[16 + t] + 1) % L; px_step *x = &k->s[s]; x->vel = (int8_t)vel; if (!x->prob) x->prob = 100; if (!(x->rat & 15)) x->rat = 1;
    push(es); mark_save();
  }
}
static void pad(int i, int down, float v)
{
  if (i < 0 || i > 15) return;                  /* (a bigger grid: the base 4 x 4 only) */
  int vel = (int)(v * 127.0f); if (vel < 1) vel = 1;
  if (page == PG_SEQ) { if (!down) return; int L = trk(edit_slot(), sel)->len; if (i >= L) return; step = i; px_step *x = stp(edit_slot(), sel, i);
    if (shift) x->vel = (int8_t)(x->vel ? (x->vel > 100 ? 70 : 127) : 127); else x->vel = x->vel ? 0 : (int8_t)(vel < 60 ? 100 : vel); push(edit_slot()); mark_save(); return; }
  if (page == PG_TRICKS) { int b = 1 << i;
    if (shift && down) { tricks_latched ^= b; } else if (down) tricks_held |= b; else tricks_held &= ~b;
    q(Q_FX, trick_mask(), 0, 0); return; }
  if (page == PG_MIX) { if (down) { if (shift) solo[i] = !solo[i]; else mute[i] = !mute[i]; routes(); mark_save(); } return; }
  if (down) { sel = i; hit(i, vel); } else q(Q_PADUP, i, 0, 0);
}
static void stage_event(const vibe_event *e);
void vibe_on_event(const vibe_event *e)
{
  if (help || about) {
    if (e->type == VIBE_EV_BUTTON && e->down && (e->id == VB_HOME || e->id == VB_RETURN || e->id == VB_MENU)) { help = about = 0; return; }
    if (e->type != VIBE_EV_NOTE && e->type != VIBE_EV_PARAM && e->type != VIBE_EV_SAVE && e->type != VIBE_EV_TRANSPORT) return;
  }
  int id, r = vf_event(e, &id);
  if (r != VF_NO) return;
  switch (e->type) {
  case VIBE_EV_NOTE: {                          /* keys: C = track 1 … D#' = track 16; MIDI ch 10's drum notes play their track */
    int t = -1; for (int k = 0; k < 16; k++) if (TRACK_NOTES[k] == e->id) t = k;
    if (t < 0) t = ((e->id - 48) % 16 + 16) % 16;
    int vel = (int)(e->value * 127.0f); if (vel < 1) vel = 1;
    if (e->down) { sel = t; hit(t, vel); } else q(Q_PADUP, t, 0, 0);
    break; }
  case VIBE_EV_PAD: pad(e->id, e->down, e->value); break;
  case VIBE_EV_ENCODER:
    if (e->id <= VE_4) knob(e->id, e->value);
    else if (e->id == VE_A) { static float a; a += e->value; int dd = (int)a; a -= (float)dd;
      if (dd) { if (page == PG_SEQ && shift) sel = (sel + dd + 160) & 15; else if (page == PG_SEQ) { int L = trk(edit_slot(), sel)->len; step = ((step + dd) % L + L) % L; } else if (shift) load((style + dd + PX_NSTY * 8) % PX_NSTY, 0, 1); else sel = (sel + dd + 160) & 15; } }
    else if (e->id == VE_B) { static float b; b += e->value; int dd = (int)b; b -= (float)dd; if (!dd) break;
      if (page == PG_SEQ) seq_knob(Q_VEL, dd); else if (shift) setp(G_BPM, vd_clamp(pv[G_BPM] + dd, 40, 240)); else sound_step(dd); }
    else if (e->id == VE_DATA) { static float c; c += e->value; int dd = (int)c; c -= (float)dd; if (!dd) break;
      load(style, (patn + dd + PX_NPAT * 8) % PX_NPAT, 0); }
    break;
  case VIBE_EV_BUTTON:
    if (e->id == VB_SHIFT) { shift = e->down; break; }
    if (e->id >= VB_F1 && e->id <= VB_F6) { soft_press(e->id - VB_F1, e->down); break; }
    if (!e->down) break;
    if (e->id >= VB_K1 && e->id <= VB_K6) page = e->id - VB_K1;
    else if (e->id == VB_LEFT) page = (page + 5) % 6;
    else if (e->id == VB_RIGHT) page = (page + 1) % 6;
    else if (e->id == VB_PLAY) play_toggle();
    else if (e->id == VB_STOP) { q(Q_STOP, 0, 0, 0); if (shift) { tricks_latched = tricks_held = 0; q(Q_FX, 0, 0, 0); } }
    else if (e->id == VB_REC) rec = !rec;
    else if (e->id == VB_HOME) help = 1;
    else if (e->id == VB_MENU) about = 1;
    else if (e->id == VB_RETURN) { page = PG_PLAY; rec = 0; }
    else if (e->id == VB_ENTER || e->id == VB_DATA_PUSH) { if (page == PG_SEQ) soft_press(2, 1); else select_var(!var_b); }
    else if (e->id == VB_OCT_DOWN) { int o = vibe_keys_octave_get(); if (o > 0) vibe_keys_octave(o - 1); }
    else if (e->id == VB_OCT_UP) { int o = vibe_keys_octave_get(); if (o < 7) vibe_keys_octave(o + 1); }
    break;
  case VIBE_EV_PARAM:
    if (e->id < npar) { const pmap_t *m = &PM[e->id];
      switch (m->kind) {
      case K_ENG: pv[m->a] = e->value; q(Q_PARAM, m->a, 0, e->value); break;
      case K_MUTE: mute[m->a] = e->value > 0.5f; routes(); break;
      case K_SOLO: solo[m->a] = e->value > 0.5f; routes(); break;
      case K_STYLE: if ((int)e->value != style) load((int)e->value % PX_NSTY, 0, 1); break;
      case K_PAT: if ((int)e->value - 1 != patn) load(style, ((int)e->value - 1 + PX_NPAT) % PX_NPAT, 0); break;
      case K_MIDI: midi_on = e->value > 0.5f; break;
      case K_SEL: sel = ((int)e->value - 1) & 15; break;
      } }
    break;
  case VIBE_EV_EDITOR: if (e->id >= 1 && e->id <= 3) { int pg = page; page = PG_PLAY; soft_press(e->id == 1 ? 0 : e->id == 2 ? 1 : 2, 1); page = pg; } break;
  case VIBE_EV_PEDAL: if (e->id == VIBE_PEDAL_SWITCH) { int pg = page; page = PG_PLAY; soft_press(3, e->down); page = pg; } break;
  case VIBE_EV_TOUCH:
    if (e->id == VIBE_TOUCH_DOWN && VIBE_TOUCH_Y(e) < 34) { int p = VIBE_TOUCH_X(e) / 80; if (p >= 0 && p < 6) page = p; }
    else if (e->id == VIBE_TOUCH_DOWN && VIBE_TOUCH_Y(e) < 60) {   /* 1.1.3 (README: Touch): the info row as drawn – style, pattern, A / B, PLAY */
      int x = VIBE_TOUCH_X(e);
      if (x >= 405) play_toggle();
      else if (x >= 372) select_var(!var_b);
      else if (x < 170) load((style + 1) % PX_NSTY, patn, 1);
      else if (x < 330) load(style, (patn + 1) % PX_NPAT, 0);
      mark_save(); }
    else if (e->id == VIBE_TOUCH_DOWN && (page == PG_PLAY || page == PG_MIX || page == PG_SEQ) && VIBE_TOUCH_Y(e) >= 62 && VIBE_TOUCH_Y(e) < 178 && VIBE_TOUCH_X(e) >= 36) {
      int s = (VIBE_TOUCH_X(e) - 36) / 27, t = (VIBE_TOUCH_Y(e) - 62) * 16 / 116; if (s >= 0 && s < 16 && t >= 0 && t < 16) { sel = t; step = s; px_step *x = stp(edit_slot(), t, s); x->vel = x->vel ? 0 : 100; push(edit_slot()); mark_save(); } }
    break;
  case VIBE_EV_STAGE: stage_event(e); break;
  case VIBE_EV_SAVE: save_now(); break;
  default: break;
  }
  push_due();
}

/* ---------------------------------------------------------------------------------------------- the audio flow */
static int off_at[16], host_was, own_run;
void vibe_on_audio(const float *in, float *l, float *r, int n)
{
  (void)in;
  int pq = pat_req;
  if (pq != pat_ack) { VIBE_ACQUIRE(); uint8_t *d = px_pattern(xslot); for (int i = 0; i < PSZ; i++) d[i] = XP[i]; pat_ack = pq; }
  while (cq_r != cq_w) { VIBE_ACQUIRE(); cmd_t c = CQ[cq_r]; cq_r = (cq_r + 1) & 1023;
    switch (c.op) {
    case Q_PARAM: px_param(c.a, c.v); if (c.a == G_BPM) vibe_tempo_set(c.v); break;
    case Q_PAD: px_pad(c.a, c.b); break;
    case Q_PADUP: px_pad_up(c.a); break;
    case Q_FX: px_fx(c.a); break;
    case Q_FILL: px_fill(c.a); break;
    case Q_SELECT: px_select(c.a, c.b); break;
    case Q_PLAY: if (!px_playing()) { px_play(); vibe_transport_out(1); own_run = 1; } break;
    case Q_STOP: if (px_playing()) { px_stop(); vibe_transport_out(0); own_run = 0; vibe_midi_send(0xB9, 123, 0); vibe_gate_out(0); } break;
    } }
  const vibe_transport_info *tp = vibe_transport();
  int hs = tp->has && tp->bpm > 0;
  px_host(tp->has && tp->playing, tp->bpm, hs);
  host_was = hs;
  px_process(l, r, n);
  for (int i = 0; i < n; i++) { l[i] = vd_clamp(l[i], -1, 1); r[i] = vd_clamp(r[i], -1, 1); }
  /* MIDI out: every hit on channel 10 (the GM drum notes), a note-off 40 ms later; the chosen track on CV / gate */
  int ne = px_nev();
  for (int k = 0; k < ne; k++) { int t, at, vel, kind; px_ev(k, &t, &at, &vel, &kind); if (kind || t < 0 || t > 15) continue; if (at >= n) at = n - 1; if (at < 0) at = 0;
    if (midi_on) { if (off_at[t]) vibe_midi_send_at(0x89, TRACK_NOTES[t], 0, at); vibe_midi_send_at(0x99, TRACK_NOTES[t], (uint8_t)vel, at); off_at[t] = (int)(SR * 0.04f); }
    if (t == cv_track) { vibe_cv_out(vd_clamp(vel / 127.0f * 5.0f, 0, 5)); vibe_gate_out(1); } }
  px_ev_clear();
  for (int t = 0; t < 16; t++) if (off_at[t]) { off_at[t] -= n; if (off_at[t] <= 0) { off_at[t] = 0; if (midi_on) vibe_midi_send(0x89, TRACK_NOTES[t], 0); if (t == cv_track) vibe_gate_out(0); } }
  a_playing = px_playing(); a_cur = px_cur(); a_queued = px_queued();
}

/* ---------------------------------------------------------------------------------------------- drawing */
static void cat(char *b, const char *s) { strcpy(b + strlen(b), s); }
static void text_es(const char *u, int x, int y, int font, uint32_t c, int align)
{
  char plain[128]; int accs[8], na = 0, j = 0;
  for (int i = 0; u[i] && j < 127; i++) { unsigned char a = (unsigned char)u[i], b = (unsigned char)u[i + 1];
    if (a == 0xC3 && (b == 0x89 || b == 0x81 || b == 0x8D || b == 0x93)) { if (na < 8) accs[na++] = j; plain[j++] = b == 0x89 ? 'E' : b == 0x81 ? 'A' : b == 0x8D ? 'I' : 'O'; i++; } else plain[j++] = (char)a; }
  plain[j] = 0;
  int w = vg_text_width(plain, font), x0 = align == VG_CENTER ? x - w / 2 : align == VG_RIGHT ? x - w : x;
  vg_text(plain, x0, y, font, c, VG_LEFT);
  for (int k = 0; k < na; k++) { char pre[128]; for (int i = 0; i < accs[k]; i++) pre[i] = plain[i]; pre[accs[k]] = 0; char one[2] = { plain[accs[k]], 0 };
    float cx = (float)(x0 + (accs[k] ? vg_text_width(pre, font) : 0)) + vg_text_width(one, font) * 0.55f; vg_line(cx - 1, (float)y - 0.5f, cx + 2.5f, (float)y - 3.5f, 1.6f, c); }
}
static uint32_t tcol(int t) { int r = (int)pv[TPID(t, T_ROLE)]; return ROLE_COL[r < 0 || r > 5 ? 3 : r]; }
static const char *snd_name(int t)
{
  if (pv[TPID(t, T_MODE)] < 0.5f) return "SYNTH"; int s = (int)pv[TPID(t, T_SMP)]; if (s < 0 || s >= PX_NSMP) return "--";
  const char *n = PX_SMP_NAME[s]; const char *sl = n; for (const char *p = n; *p; p++) if (*p == '/') sl = p + 1; return sl;
}
static void pct(float v, char *b) { vg_itoa((int)(v * 100 + (v >= 0 ? 0.5f : -0.5f)), b); cat(b, "%"); }
static void knob_info(int i, char *nm, char *v, float *fr)
{
  int t = sel; *fr = -1;
  if (i == P_STYLE) { strcpy(nm, "STYLE"); strcpy(v, PX_STY_NAME[style]); *fr = (float)style / (PX_NSTY - 1); return; }
  if (i == P_PATN) { strcpy(nm, "PATTERN"); vg_itoa(patn + 1, v); *fr = (float)patn / (PX_NPAT - 1); return; }
  if (i >= 0) { int pi = pidx_eng(i); strcpy(nm, pi >= 0 ? PL[pi].name : "--"); float x = pv[i];
    if (pi >= 0 && PL[pi].choices && PL[pi].steps > 1) { int k = (int)(x - PL[pi].min + 0.5f); strcpy(v, PL[pi].choices[k < 0 ? 0 : k >= PL[pi].steps ? PL[pi].steps - 1 : k]); }
    else if (i == G_BPM) vg_ftoa(x, 1, v); else pct(x, v);
    if (pi >= 0) *fr = (x - PL[pi].min) / (PL[pi].max - PL[pi].min); return; }
  px_step *x = stp(edit_slot(), sel, step); px_track *k = trk(edit_slot(), sel);
  static const char *const RM[6] = { "EVEN", "CRESC", "DECRESC", "PITCH UP", "PITCH DN", "ACCEL" };
  static const char *const CN[14] = { "ALWAYS", "1:2", "2:2", "1:3", "2:3", "3:3", "1:4", "2:4", "3:4", "4:4", "FILL", "!FILL", "FIRST", "!FIRST" };
  switch (i) {
  case S_TUNE: strcpy(nm, "TUNE"); { int tv = (int)pv[TPID(t, T_TUNE)]; if (tv > 0) { strcpy(v, "+"); char o[6]; vg_itoa(tv, o); cat(v, o); } else vg_itoa(tv, v); cat(v, " st"); } *fr = (pv[TPID(t, T_TUNE)] + 24) / 48; return;
  case S_DECAY: strcpy(nm, "DECAY"); pct(pv[TPID(t, T_DECAY)], v); *fr = pv[TPID(t, T_DECAY)]; return;
  case S_TONE: strcpy(nm, "TONE"); pct(pv[TPID(t, T_TONE)], v); *fr = pv[TPID(t, T_TONE)]; return;
  case S_LEVEL: strcpy(nm, "LEVEL"); pct(pv[TPID(t, T_LEVEL)], v); *fr = pv[TPID(t, T_LEVEL)]; return;
  case S_CUT: strcpy(nm, "FILTER"); pct(pv[TPID(t, T_CUT)], v); *fr = pv[TPID(t, T_CUT)]; return;
  case S_RES: strcpy(nm, "RESONANCE"); pct(pv[TPID(t, T_RES)], v); *fr = pv[TPID(t, T_RES)]; return;
  case S_PAN: strcpy(nm, "PAN"); pct(pv[TPID(t, T_PAN)], v); *fr = (pv[TPID(t, T_PAN)] + 1) / 2; return;
  case S_DRV: strcpy(nm, "DRIVE"); pct(pv[TPID(t, T_DRIVE)], v); *fr = pv[TPID(t, T_DRIVE)]; return;
  case S_REV: strcpy(nm, "REVERB SEND"); pct(pv[TPID(t, T_SENDR)], v); *fr = pv[TPID(t, T_SENDR)]; return;
  case S_DLY: strcpy(nm, "DELAY SEND"); pct(pv[TPID(t, T_SENDD)], v); *fr = pv[TPID(t, T_SENDD)]; return;
  case S_DUCK: strcpy(nm, "DUCK"); pct(pv[TPID(t, T_DUCK)], v); *fr = pv[TPID(t, T_DUCK)]; return;
  case S_PUNCH: strcpy(nm, "PUNCH"); pct(pv[TXID(t, XT_PUNCH)], v); *fr = pv[TXID(t, XT_PUNCH)]; return;
  case Q_VEL: strcpy(nm, "VELOCITY"); if (x->vel) vg_itoa(x->vel, v); else strcpy(v, "OFF"); *fr = x->vel / 127.0f; return;
  case Q_PROB: strcpy(nm, "CHANCE"); vg_itoa(x->prob, v); cat(v, "%"); *fr = x->prob / 100.0f; return;
  case Q_RAT: strcpy(nm, "RATCHET"); vg_itoa(x->rat & 15, v); cat(v, "x "); cat(v, RM[(x->rat >> 4) % 6]); return;
  case Q_PIT: strcpy(nm, "PITCH"); vg_itoa(x->pit, v); cat(v, " st"); return;
  case Q_MIC: strcpy(nm, "MICRO"); vg_itoa(x->mic, v); cat(v, "%"); return;
  case Q_COND: strcpy(nm, "CONDITION"); strcpy(v, CN[x->cond % 14]); return;
  case Q_LEN: strcpy(nm, "STEPS"); vg_itoa(k->len, v); return;
  case Q_SLICE: strcpy(nm, "SLICE"); if (x->slice == 255) strcpy(v, "FOLLOW"); else vg_itoa(x->slice + 1, v); return;
  }
  nm[0] = v[0] = 0;
}
static int soft_lit(int f)
{
  int m = trick_mask();
  switch (page) {
  case PG_PLAY: return f == 2 ? var_b : f == 3 ? fill_held : f == 4 ? (m >> F_DROP) & 1 : 0;
  case PG_SOUND: return f == 4 ? mute[sel] : f == 5 ? solo[sel] : 0;
  case PG_SPACE: return f == 2 ? pv[TPID(sel, T_ERA)] > 0.5f : f == 3 ? pv[TPID(sel, T_REV)] > 0.5f : f == 4 ? pv[TPID(sel, T_STRETCH)] > 0.5f : f == 5 ? pv[TPID(sel, T_CHOKE)] > 0.5f : 0;
  case PG_TRICKS: { static const int TB[4] = { F_STUTTER, F_ROLL, F_DRILL, F_TAPESTOP }; return f < 4 ? (m >> TB[f]) & 1 : f == 4 ? pv[XG_ID(XG_XYON)] > 0.5f : f == 5 ? tricks_latched != 0 : 0; }
  case PG_MIX: return f == 2 ? mute[sel] : f == 3 ? solo[sel] : f == 4 ? midi_on : 0;
  case PG_SEQ: return f == 2 ? stp(edit_slot(), sel, step)->vel != 0 : 0;
  }
  return 0;
}
static void draw_grid(int x0, int y0, int cw, int rh, int names, int big)   /* all 16 tracks: the steps, the playhead, the hits */
{
  const float *tl = px_tele(); int es = a_cur <= 1 ? a_cur : 2;
  for (int t = 0; t < 16; t++) {
    int y = y0 + t * rh; px_track *k = trk(es, t); int L = k->len ? k->len : 16, ph = (int)tl[16 + t];
    uint32_t c = tcol(t); int off = mute[t] || pv[TXID(t, XT_ROUTE)] > 3.5f;
    if (!names) { vg_rect(x0 - 26, y, 20, rh - 1, off ? C_LINE : vg_mix(C_PANEL, c, 0.25f + 0.75f * vd_clamp(tl[32 + t] * 3, 0, 1))); if (t == sel) vg_frame(x0 - 28, y - 1, 24, rh + 1, 1, C_TXT); }
    if (names) { char nm[10]; int j; const char *s = PX_KIT_NAME[style][t]; for (j = 0; j < 9 && s[j]; j++) nm[j] = s[j]; nm[j] = 0;
      if (t == sel) vg_rect(x0 - names, y, names - 4, rh - 1, vg_mix(C_BG, c, 0.25f));
      vg_text(nm, x0 - names + 4, y + (rh - (big ? 15 : 14)) / 2, big ? VG_BOLD : VG_SMALL, off ? C_LINE : t == sel ? C_TXT : vg_mix(c, C_TXT, 0.4f), VG_LEFT);
      float fl = vd_clamp(tl[32 + t] * 3, 0, 1); vg_rect(x0 - 6, y + 1, 3, rh - 3, vg_mix(C_PANEL, c, fl)); }
    for (int s = 0; s < 16; s++) {
      int x = x0 + s * cw; uint32_t bg = (s / 4) & 1 ? 0x101018 : 0x16161F;
      if (s >= L) { vg_rect(x, y, cw - 1, rh - 1, 0x0A0A0E); continue; }
      vg_rect(x, y, cw - 1, rh - 1, bg);
      px_step *x8 = &k->s[s];
      if (x8->vel) { float a = 0.35f + 0.65f * x8->vel / 127.0f; vg_rect(x + 1, y + 1, cw - 3, rh - 3, off ? C_LINE : vg_mix(bg, c, a));
        if ((x8->rat & 15) > 1) for (int j = 1; j < (x8->rat & 15); j++) vg_rect(x + 1 + j * (cw - 3) / (x8->rat & 15), y + 1, 1, rh - 3, bg);
        if (x8->prob < 100) vg_rect(x + 1, y + rh - 3, (cw - 3) * x8->prob / 100, 1, C_TXT); }
      if (a_playing && s == ph) { if (rh >= 6) vg_frame(x, y, cw - 1, rh - 1, 1, C_TXT); else vg_rect(x, y, cw - 1, rh - 1, vg_mix(bg, C_TXT, x8->vel ? 0.6f : 0.12f)); }
      if (page == PG_SEQ && t == sel && s == step && rh >= 6) vg_frame(x, y, cw - 1, rh - 1, 2, C_PINK);
    }
  }
}
static void abbrev(int t, char *o)            /* a strip's name in 4 letters: KICK, SNAR, BRKA … */
{
  const char *s = PX_KIT_NAME[style][t]; int sp = -1, n = 0; for (int i = 0; s[i]; i++) if (s[i] == ' ') sp = i;
  if (sp > 0 && s[sp + 1] && !s[sp + 2]) { int j = 0; for (int i = 0; i < sp && j < 3; i++) if (i == 0 || (s[i] != 'A' && s[i] != 'E' && s[i] != 'I' && s[i] != 'O' && s[i] != 'U')) o[j++] = s[i]; o[j++] = s[sp + 1]; o[j] = 0; return; }
  for (int i = 0; s[i] && n < 6; i++) if (s[i] != ' ') o[n++] = s[i]; o[n] = 0;
}
/* 1.2: the Polaris frame – a hairline grid, registration marks, FIG. labels */
static void grid_bg(int w, int h, int step)
{
  for (int x = step; x < w; x += step) vg_rect(x, 0, 1, h, C_GRID);
  for (int y = step; y < h; y += step) vg_rect(0, y, w, 1, C_GRID);
}
static void regmark(int x, int y, uint32_t c) { vg_rect(x - 5, y, 11, 1, c); vg_rect(x, y - 5, 1, 11, c); }
static void draw_tabs(void)
{
  vg_rect(0, 0, 480, 30, C_NIGHT);
  for (int p = 0; p < 6; p++) { int x = p * 80; char b[16]; b[0] = '0'; b[1] = (char)('1' + p); b[2] = ' '; b[3] = 0; cat(b, PG_NAME[p]);
    if (p == page) { vg_rect(x, 0, 80, 30, ACC); vg_text(b, x + 40, 7, VG_BOLD, C_BG, VG_CENTER); }
    else { vg_text(b, x + 40, 7, VG_BOLD, C_DIM, VG_CENTER); if (p > 0 && p != page + 1) vg_rect(x, 8, 1, 14, C_LINE2); } }
  vg_rect(0, 30, 480, 2, ACC);
}
static void draw_header(void)
{
  draw_tabs();
  char b[48], n[12];
  vg_rect(0, 36, 4, 22, ACC);
  vg_text(PX_STY_NAME[style], 12, 39, VG_MED, C_TXT, VG_LEFT);
  vg_text(PX_PAT_NAME[style][patn], 190, 39, VG_MED, C_TXT2, VG_LEFT);
  const float *tl = px_tele(); vg_ftoa(tl[1], 0, n); strcpy(b, n); vg_text(b, 372, 37, VG_BIG, ACC, VG_RIGHT);
  vg_text(a_cur == 2 ? "FILL" : a_cur == 1 ? "B" : "A", 380, 39, VG_MED, a_cur == 2 ? C_GOLD : C_TXT, VG_LEFT);
  uint32_t pc = rec ? C_PINK : a_playing ? C_LIME : C_LINE2;
  if (rec || a_playing) vg_rect(414, 37, 60, 20, pc); else { vg_rect(414, 37, 60, 20, C_BTN); vg_frame(414, 37, 60, 20, 1, pc); }
  vg_text(rec ? "REC" : a_playing ? "PLAY" : "STOP", 444, 39, VG_BOLD, rec || a_playing ? C_BG : C_DIM, VG_CENTER);
}
/* the LIVE view: 16 channel strips – the name in its colour, the fader, the pad that lights with every hit, MUTE */
static void draw_strips(int x0, int y0, int sw, int h, int big)
{
  const float *tl = px_tele();
  for (int t = 0; t < 16; t++) {
    int x = x0 + t * sw, s = t == sel, off = mute[t] || pv[TXID(t, XT_ROUTE)] > 3.5f; uint32_t c = tcol(t);
    vg_rect(x + 1, y0, sw - 2, h, s ? vg_mix(C_PANEL, c, 0.10f) : C_PANEL); vg_frame(x + 1, y0, sw - 2, h, 1, s ? ACC : C_LINE);
    vg_rect(x + 1, y0, sw - 2, 2, off ? C_LINE2 : c);                                   /* the track's colour, as a rule */
    char nm[12]; if (big) { const char *k = PX_KIT_NAME[style][t]; int j = 0; for (; k[j] && j < 9; j++) nm[j] = k[j]; nm[j] = 0; } else abbrev(t, nm);
    vg_text(nm, x + sw / 2, y0 + (big ? 8 : 3 + (t & 1) * 12), big ? VG_BOLD : VG_SMALL, off ? C_DIM : s ? C_TXT : vg_mix(c, C_TXT, 0.25f), VG_CENTER);
    int fy0 = y0 + (big ? 34 : 32), fh = h - (big ? 34 + 96 : 32 + 30), fx = x + sw / 2;
    vg_rect(fx, fy0, 1, fh, C_LINE2);
    for (int g = 0; g <= 4; g++) vg_rect(fx - (big ? 6 : 3), fy0 + g * fh / 4, big ? 4 : 2, 1, C_LINE2);   /* fader scale */
    float lv = pv[TPID(t, T_LEVEL)]; int ky = fy0 + (int)((1 - lv) * fh);
    vg_rect(fx - (big ? 1 : 0), ky, big ? 3 : 2, fy0 + fh - ky, off ? C_LINE2 : c);
    vg_rect(fx - (big ? 9 : 5), ky - (big ? 3 : 2), big ? 19 : 11, big ? 6 : 4, off ? C_DIM : s ? C_TXT : c);   /* a square cap */
    float f = vd_clamp(tl[32 + t] * 3 + pad_flash[t], 0, 1);
    int py = fy0 + fh + (big ? 14 : 6), ps = big ? sw - 12 : sw - 8;
    vg_rect(x + (sw - ps) / 2, py, ps, big ? 40 : 14, off ? C_BTN : vg_mix(C_BTN, c, 0.12f + 0.88f * f));
    if (big) { if (mute[t]) vg_rect(x + 5, py + 48, sw - 10, 22, C_PINK); else { vg_rect(x + 5, py + 48, sw - 10, 22, C_BTN); vg_frame(x + 5, py + 48, sw - 10, 22, 1, C_LINE2); }
      vg_text(solo[t] ? "SOLO" : "MUTE", x + sw / 2, py + 52, VG_SMALL, mute[t] ? C_BG : solo[t] ? C_LIME : C_TXT2, VG_CENTER); }
    else if (mute[t] || solo[t]) vg_text(mute[t] ? "M" : "S", x + sw / 2, py + 16, VG_SMALL, mute[t] ? C_PINK : C_LIME, VG_CENTER);
  }
}
/* the step row of the selected track, as at the bottom of the web's LIVE view */
static void draw_steprow(int x0, int y0, int sw, int h, int big)
{
  const float *tl = px_tele(); px_track *k = trk(edit_slot(), sel); int L = k->len ? k->len : 16, ph = (int)tl[16 + sel]; uint32_t c = tcol(sel);
  for (int s = 0; s < 16; s++) {
    int x = x0 + s * sw, on = s < L && k->s[s].vel;
    uint32_t col = s >= L ? C_NIGHT : on ? vg_mix(C_BTN, c == ROLE_COL[4] ? C_GOLD : c, 0.4f + 0.6f * k->s[s].vel / 127.0f) : ((s / 4) & 1 ? C_BTN : C_PANEL);
    vg_rect(x + 2, y0, sw - 4, h, col); if (!on && s < L) vg_frame(x + 2, y0, sw - 4, h, 1, C_LINE);
    if (a_playing && s == ph) vg_frame(x + 2, y0, sw - 4, h, 2, C_TXT);
    if (page == PG_SEQ && s == step) vg_frame(x + 1, y0 - 1, sw - 2, h + 2, 2, ACC);
    if ((k->s[s].rat & 15) > 1 && on) for (int j = 1; j < (k->s[s].rat & 15); j++) vg_rect(x + 2 + j * (sw - 4) / (k->s[s].rat & 15), y0 + 3, 1, h - 6, C_BG);
    if (big) { char n[4]; vg_itoa(s + 1, n); vg_text(n, x + sw / 2, y0 + h - 18, VG_SMALL, on ? C_BG : C_DIM, VG_CENTER); }
  }
}
static void draw_trickbtn(int x, int y, int w, int h, int i, int on, int big)
{
  uint32_t ac = big ? C_GOLD : ACC;
  if (on) vg_rect(x, y, w, h, ac); else { vg_rect(x, y, w, h, C_BTN); vg_frame(x, y, w, h, 1, C_LINE2); }
  vg_text(TRICK[i], x + w / 2, y + (big ? 7 : h / 2 - 12), w < 60 ? VG_SMALL : VG_BOLD, on ? C_BG : C_TXT, VG_CENTER);
  char n[4]; n[0] = (char)('0' + (i + 1) / 10); n[1] = (char)('0' + (i + 1) % 10); n[2] = 0; vg_text(n, x + w / 2, y + (big ? 24 : h / 2 + 3), VG_SMALL, on ? C_BG : C_DIM, VG_CENTER);
}
static void draw_main(void)
{
  if (page == PG_TRICKS) { int m = trick_mask();
    for (int i = 0; i < 16; i++) draw_trickbtn(8 + (i % 8) * 58, 64 + (i / 8) * 56, 54, 50, i, (m >> i) & 1, 0);
    return; }
  if (page == PG_SOUND || page == PG_SPACE) {
    uint32_t c = tcol(sel); char b[40], n[6];
    vg_rect(8, 62, 464, 116, C_PANEL); vg_frame(8, 62, 464, 116, 1, C_LINE); vg_rect(8, 62, 4, 116, c);
    vg_text(page == PG_SOUND ? "FIG.02 - THE SOUND" : "FIG.03 - THE SPACE", 462, 68, VG_SMALL, C_DIM, VG_RIGHT);
    vg_itoa(sel + 1, n); strcpy(b, n); cat(b, "  \xC2\xB7  "); cat(b, PX_KIT_NAME[style][sel]); vg_text(b, 22, 66, VG_BIG, c, VG_LEFT);
    static const char *const ERA[5] = { "CLEAN", "12-BIT 26K", "12-BIT 40K", "8-BIT 28K", "16-BIT PUNCH" };
    strcpy(b, (int)pv[TPID(sel, T_MODE)] == 2 ? "BREAK  \xC2\xB7  " : (int)pv[TPID(sel, T_MODE)] == 1 ? "SAMPLE  \xC2\xB7  " : "SYNTH  \xC2\xB7  "); cat(b, snd_name(sel));
    vg_text(b, 22, 96, VG_SMALL, C_TXT2, VG_LEFT);
    static const char *const ROLE[6] = { "KICK", "SNARE", "HAT", "PERC", "BREAK", "CYMBAL" };
    vg_rect(22, 120, 96, 22, ACC); vg_text(ERA[(int)pv[TPID(sel, T_ERA)] % 5], 70, 123, VG_SMALL, C_BG, VG_CENTER);
    vg_rect(124, 120, 64, 22, C_BTN); vg_frame(124, 120, 64, 22, 1, C_LINE2); vg_text(ROLE[(int)pv[TPID(sel, T_ROLE)] % 6], 156, 123, VG_SMALL, C_TXT2, VG_CENTER);
    if (mute[sel] || solo[sel]) vg_text(mute[sel] ? "MUTED" : "SOLO", 22, 150, VG_BOLD, mute[sel] ? C_PINK : C_LIME, VG_LEFT);
    draw_steprow(218, 128, 15, 30, 0);
    return;
  }
  if (page == PG_SEQ) { draw_steprow(8, 62, 29, 44, 0); draw_grid(36, 112, 27, 4, 0, 0); return; }
  draw_strips(0, 60, 30, 118, 0);
}
static void draw_knobs(void)                 /* the original's knobs: a ring with its cyan arc, the name, the value */
{
  for (int k = 0; k < 4; k++) {
    int x = k * 120, a = KNOB[page][k + (shift ? 4 : 0)], bq = KNOB[page][k + (shift ? 0 : 4)];
    char nm[40], v[40], n2[40], v2[40]; float fr, fr2;
    knob_info(a, nm, v, &fr); knob_info(bq, n2, v2, &fr2);
    if (fr >= 0) vibe_led_ring(VE_1 + k, vd_clamp(fr, 0, 1), 0);   /* 1.1.3 (SDK 29): a remote's knob turns to it */
    for (int j = 0; nm[j]; j++) if (nm[j] >= 'a' && nm[j] <= 'z') nm[j] = (char)(nm[j] - 32);
    for (int j = 0; n2[j]; j++) if (n2[j] >= 'a' && n2[j] <= 'z') n2[j] = (char)(n2[j] - 32);
    { int L = (int)strlen(nm); while (L > 3 && vg_text_width(nm, VG_SMALL) > 60) nm[--L] = 0; L = (int)strlen(v); while (L > 3 && vg_text_width(v, strlen(v) > 7 ? VG_MED : VG_BIG) > 62) v[--L] = 0; }
    vg_rect(x + 5, 182, 110, 96, C_PANEL); vg_frame(x + 5, 182, 110, 96, 1, C_LINE);
    { char ix[4]; ix[0] = '0'; ix[1] = (char)('1' + k + (shift ? 4 : 0)); ix[2] = 0; vg_text(ix, x + 10, 184, VG_SMALL, shift ? C_GOLD : ACC, VG_LEFT); }
    float cx = x + 30.0f, cy = 214, f = fr < 0 ? 0 : vd_clamp(fr, 0, 1);
    vg_circle(cx, cy, 16, C_LINE2); vg_circle(cx, cy, 13, C_PANEL);
    for (int s = 0; s <= 20; s++) { float aa = 0.375f + 0.75f * s / 20.0f; if (s / 20.0f > f || fr < 0) break;
      vg_circle(cx + 14.5f * vd_sin(aa + 0.25f), cy + 14.5f * vd_sin(aa), 1.8f, ACC); }
    { float aa = 0.375f + 0.75f * f; vg_line(cx, cy, cx + 10 * vd_sin(aa + 0.25f), cy + 10 * vd_sin(aa), 2, C_TXT);
      vg_rect(x + 13, 238, 94, 1, C_LINE);  }
    vg_text(nm, x + 52, 194, VG_SMALL, C_TXT2, VG_LEFT);
    vg_text(v, x + 52, 210, strlen(v) > 7 ? VG_MED : VG_BIG, C_TXT, VG_LEFT);
    vg_text(n2, x + 13, 244, VG_SMALL, C_DIM, VG_LEFT);
    vg_text(v2, x + 13, 260, VG_SMALL, C_TXT2, VG_LEFT);
    if (k == 0) vibe_link_page(PG_NAME[page]);
    { char ln[12], lv[12]; int j; for (j = 0; j < 11 && nm[j]; j++) ln[j] = nm[j]; ln[j] = 0; for (j = 0; j < 11 && v[j]; j++) lv[j] = v[j]; lv[j] = 0; vibe_link_encoder(VE_1 + k, ln, lv); }
  }
  if (page != PG_SEQ) vibe_led_ring(VE_A, sel / 15.0f, 0);          /* A = the track, DATA = the pattern */
  vibe_led_ring(VE_DATA, PX_NPAT > 1 ? patn / (float)(PX_NPAT - 1) : 0, 0);
  for (int f = 0; f < 6; f++) { int x = f * 80, lit = soft_lit(f);
    if (lit) vg_rect(x + 3, 286, 74, 30, ACC); else { vg_rect(x + 3, 286, 74, 30, C_BTN); vg_frame(x + 3, 286, 74, 30, 1, C_LINE2); }
    vg_text(SOFT[page][f], x + 40, 293, VG_BOLD, lit ? C_BG : C_TXT, VG_CENTER); }
}
static const char *const HELP_ROWS[] = {
  "PADS", "play the 16 tracks", "KEYS", "the tracks too", "A / B", "track / its sound", "DATA", "the pattern", "SHIFT + A", "the style",
  "ENTER", "A / B variation", "ENC 1-4", "values shown", "SHIFT+ENC", "second row", "F1-F6", "page actions",
  "TRICKS page", "pads = 16 tricks", "SHIFT+PAD", "latch a trick", "MIX page", "pads = mutes", "SEQ page", "pads = steps",
  "REC", "pads write steps", "PLAY/STOP", "own (DAW tempo)", "SHIFT+STOP", "tricks off", "MENU", "credits, donate", "SEQ: A / B", "step / velocity", "SEQ: SHIFT+A", "the track", "SEQ: ENTER", "step on / off" };
static void spaced(const char *s, char *o) { int j = 0; for (int i = 0; s[i] && j < 60; i++) { o[j++] = s[i]; if (s[i + 1]) o[j++] = ' '; } o[j] = 0; }
static void draw_about(void)
{
  vg_clear(C_BG); grid_bg(480, 320, 24); char sp[64];
  vg_rect(0, 0, 480, 6, C_HOT);
  vg_text("FIG.00 - ABOUT", 16, 16, VG_SMALL, C_DIM, VG_LEFT); vg_text("VERSION " VERSION, 464, 16, VG_SMALL, C_DIM, VG_RIGHT);
  spaced("PULSAR", sp); vg_text(sp, 240, 40, VG_BIG | VG_X2, C_TXT, VG_CENTER);
  vg_text("a drum machine for broken beats", 240, 96, VG_SMALL, C_TXT2, VG_CENTER);
  vg_rect(40, 122, 400, 1, C_LINE2); regmark(40, 122, C_DIM); regmark(440, 122, C_DIM);
  vg_text("DARK FUNK DURCAL DESIGN", 240, 134, VG_MED, C_TXT, VG_CENTER);
  vg_text("BUILT AT POLARIS SOUND LAB", 240, 156, VG_MED, C_TXT, VG_CENTER);
  text_es("YUCAT\xC3\x81N, M\xC3\x89XICO", 240, 178, VG_MED, C_HOT, VG_CENTER);
  vg_text("Instagram @polaris.sound.lab  -  YouTube PolarisSoundLab", 240, 206, VG_SMALL, C_TXT2, VG_CENTER);
  vg_rect(100, 230, 280, 32, C_GOLD); vg_text("DONATE  -  PayPal: drophlex@gmail.com", 240, 238, VG_BOLD, C_BG, VG_CENTER);
  vg_text("92 sounds, CC0 / public domain  -  free and open source (AGPL-3.0)", 240, 274, VG_SMALL, C_DIM, VG_CENTER);
  vg_text("MENU or RETURN closes", 240, 296, VG_SMALL, C_DIM, VG_CENTER);
}
static int leds_ok;
static void leds(void)
{
  static uint32_t pc[16]; static float pl[16]; const float *tl = px_tele(); int m = trick_mask();
  for (int i = 0; i < 16; i++) {
    uint32_t c; float lv;
    if (page == PG_SEQ) { px_track *k = trk(edit_slot(), sel); int L = k->len ? k->len : 16;
      c = i >= L ? 0 : k->s[i].vel ? tcol(sel) : 0x202030; lv = i >= L ? 0 : k->s[i].vel ? 0.3f + 0.6f * k->s[i].vel / 127.0f : 0.15f;
      if (a_playing && i == (int)tl[16 + sel]) { c = 0xFFFFFF; lv = 1; } else if (i == step) { c = 0xFFFFFF; lv = 0.35f; } }
    else if (page == PG_TRICKS) { c = C_GOLD; lv = (m >> i) & 1 ? 1 : (tricks_latched >> i) & 1 ? 0.6f : 0.12f; }
    else if (page == PG_MIX) { c = tcol(i); lv = mute[i] ? 0.04f : solo[i] ? 1 : 0.35f; }
    else { c = tcol(i); float f = vd_clamp(tl[32 + i] * 3 + pad_flash[i], 0, 1); lv = mute[i] ? 0.04f : 0.18f + 0.82f * f; if (i == sel) lv = vd_maxf(lv, 0.4f); }
    pad_flash[i] *= 0.7f;
    lv = (float)(int)(lv * 20) / 20.0f;
    if (!leds_ok || c != pc[i] || lv != pl[i]) { vibe_led_pad(i, c, lv); pc[i] = c; pl[i] = lv; }
  }
  static int last[16]; int now[16];
  for (int f = 0; f < 6; f++) now[f] = soft_lit(f); for (int k = 0; k < 6; k++) now[6 + k] = page == k; now[12] = a_playing; now[13] = rec;
  for (int j = 0; j < 14; j++) if (!leds_ok || now[j] != last[j]) { last[j] = now[j];
    if (j < 6) vibe_led_button(VB_F1 + j, PG_COL[page], now[j] ? 1.0f : 0.08f);
    else if (j < 12) vibe_led_button(VB_K1 + j - 6, PG_COL[j - 6], now[j] ? 1.0f : 0.12f);
    else if (j == 12) vibe_led_button(VB_PLAY, C_HOT, now[j] ? 1.0f : 0.1f);
    else vibe_led_button(VB_REC, C_PINK, now[j] ? 1.0f : 0.1f); }
  static int lab = -1; if (lab != page) { lab = page; for (int f = 0; f < 6; f++) vibe_label(VB_F1 + f, SOFT[page][f]); }
  leds_ok = 1;
}
void vibe_on_draw(uint16_t *fb)
{
  (void)fb;
  push_due();
  host_sync();
  if (save_due && vibe_frames() >= save_at) save_now();
  leds();
  if (help) { static char tt[32]; strcpy(tt, "PULSAR - "); cat(tt, PG_NAME[page]); vg_controls(tt, HELP_ROWS, (int)(sizeof HELP_ROWS / sizeof HELP_ROWS[0] / 2)); return; }
  if (about) { draw_about(); return; }
  vg_clear(C_BG); grid_bg(480, 320, 24);
  draw_header();
  draw_main();
  draw_knobs();
  vf_begin();
  for (int k = 0; k < 4; k++) vf_encoder(VE_1 + k, k * 120 + 5, 182, 110, 96);
  for (int f = 0; f < 6; f++) vf_key(VB_F1 + f, f * 80 + 3, 286, 74, 30);
  vf_end(ACC);
}

/* ---------------------------------------------------------------------------------------------- the stage: the web's LIVE view */
#define SX0 24
#define SW_ 57
#define SY0 70
#define SH_ 318
static const int MKN[4] = { G_DRIVE, G_COMP, G_HUMAN, G_MASTER };
void vibe_on_stage(uint16_t *fb, int w, int h)
{
  (void)fb; (void)w; (void)h; char b[64], n[12], sp[40]; int m = trick_mask();
  vg_clear(C_BG); grid_bg(960, 540, 24);
  vg_rect(0, 0, 6, 66, C_HOT);                                                    /* the brand mark */
  spaced("PULSAR", sp); vg_text(sp, 22, 8, VG_BIG, C_TXT, VG_LEFT);
  vg_text("FIG.01 - LIVE VIEW", 24, 34, VG_SMALL, C_HOT, VG_LEFT); vg_text("a drum machine for broken beats", 24, 49, VG_SMALL, C_DIM, VG_LEFT);
  if (a_playing) vg_rect(250, 12, 112, 30, C_LIME); else { vg_rect(250, 12, 112, 30, C_BTN); vg_frame(250, 12, 112, 30, 1, C_LINE2); }
  vg_text(a_playing ? "STOP" : "PLAY", 306, 19, VG_BOLD, a_playing ? C_BG : C_TXT, VG_CENTER);
  vg_text("BPM", 378, 20, VG_SMALL, C_DIM, VG_LEFT); vg_ftoa(px_tele()[1], 0, n); vg_text(n, 412, 12, VG_BIG, C_HOT, VG_LEFT);
  vg_rect(470, 12, 200, 30, C_BTN); vg_frame(470, 12, 200, 30, 1, C_LINE2); vg_rect(470, 12, 3, 30, C_HOT);
  strcpy(b, "<  "); cat(b, PX_STY_NAME[style]); cat(b, "  >"); vg_text(b, 570, 19, VG_BOLD, C_TXT, VG_CENTER);
  vg_text("PATTERN", 686, 20, VG_SMALL, C_DIM, VG_LEFT);
  for (int p = 0; p < 12; p++) { int bx = 748 + (p % 6) * 32, by = 10 + (p / 6) * 22, on = p == patn;
    if (on) vg_rect(bx, by, 28, 19, C_HOT); else { vg_rect(bx, by, 28, 19, C_BTN); vg_frame(bx, by, 28, 19, 1, C_LINE); }
    vg_text(CH_PATN[p], bx + 14, by + 2, VG_SMALL, on ? C_BG : C_TXT, VG_CENTER); }
  { static const char *const SB[4] = { "NEW", "VARY", "A / B", "UNDO" };
    for (int k = 0; k < 4; k++) { int bx = 470 + k * 70, lit = k == 2 && var_b;
      if (lit || k == 0) vg_rect(bx, 48, 64, 16, lit ? C_CYAN : C_HOT); else { vg_rect(bx, 48, 64, 16, C_BTN); vg_frame(bx, 48, 64, 16, 1, C_LINE2); }
      vg_text(SB[k], bx + 32, 48, VG_SMALL, lit || k == 0 ? C_BG : C_TXT, VG_CENTER); } }
  vg_text(PX_PAT_NAME[style][patn], 250, 50, VG_SMALL, C_TXT2, VG_LEFT);
  vg_rect(0, 66, 960, 1, C_LINE2);
  draw_strips(SX0, SY0, SW_, SH_, 1);
  regmark(SX0 - 10, SY0 - 2, C_DIM); regmark(SX0 + 16 * SW_ + 10, SY0 - 2, C_DIM);
  /* the step row */
  { char nm[16]; strcpy(nm, PX_KIT_NAME[style][sel]); vg_rect(24, 398, 3, 36, tcol(sel)); vg_text(nm, 32, 400, VG_BOLD, tcol(sel), VG_LEFT); vg_text("FIG.02 - STEPS", 32, 418, VG_SMALL, C_DIM, VG_LEFT); }
  draw_steprow(128, 396, 52, 40, 1);
  /* the tricks, the master knobs */
  for (int i = 0; i < 16; i++) draw_trickbtn(24 + i * 50, 450, 46, 44, i, (m >> i) & 1, 1);
  static const char *const MN[4] = { "DRIVE", "GLUE", "HUMAN", "VOLUME" };
  for (int k = 0; k < 2; k++) { float cx = 848 + k * 58.0f, cy = 466, v = vd_clamp(pv[MKN[k == 0 ? 1 : 3]], 0, 1);
    vg_circle(cx, cy, 15, C_LINE2); vg_circle(cx, cy, 12, C_BG);
    for (int st = 0; st <= 16; st++) { float aa = 0.375f + 0.75f * st / 16.0f; if (st / 16.0f > v) break; vg_circle(cx + 13.5f * vd_sin(aa + 0.25f), cy + 13.5f * vd_sin(aa), 1.5f, C_HOT); }
    float aa = 0.375f + 0.75f * v; vg_line(cx, cy, cx + 9 * vd_sin(aa + 0.25f), cy + 9 * vd_sin(aa), 2, C_TXT);
    pct(v, b); vg_text(MN[k == 0 ? 1 : 3], (int)cx, 484, VG_SMALL, C_DIM, VG_CENTER); vg_text(b, (int)cx, 498, VG_SMALL, C_TXT, VG_CENTER); }
  vg_rect(0, 516, 960, 24, C_HOT);
  vg_text("DARK FUNK DURCAL DESIGN  \xC2\xB7  BUILT AT POLARIS SOUND LAB  \xC2\xB7  INSTAGRAM @polaris.sound.lab  \xC2\xB7  DONATE: PayPal drophlex@gmail.com", 480, 520, VG_BOLD, C_BG, VG_CENTER);
}
static void stage_event(const vibe_event *e)
{
  int x = VIBE_STAGE_X(e), y = VIBE_STAGE_Y(e);
  if (e->id == VIBE_STAGE_UP) { tricks_held = 0; q(Q_FX, trick_mask(), 0, 0); return; }
  if (e->id == VIBE_STAGE_WHEEL) { if (x >= SX0 && x < SX0 + 16 * SW_ && y >= SY0 && y < SY0 + SH_) { int t = (x - SX0) / SW_; setp(TPID(t, T_LEVEL), vd_clamp(pv[TPID(t, T_LEVEL)] + e->value * 0.03f, 0, 1)); } return; }
  if (e->id != VIBE_STAGE_DOWN) return;
  if (x >= 250 && x < 362 && y >= 12 && y < 42) { play_toggle(); return; }
  if (x >= 470 && x < 670 && y >= 12 && y < 42) { load((style + (x < 570 ? PX_NSTY - 1 : 1)) % PX_NSTY, 0, 1); return; }
  for (int p = 0; p < 12; p++) { int bx = 748 + (p % 6) * 32, by = 10 + (p / 6) * 22; if (x >= bx && x < bx + 28 && y >= by && y < by + 19) { load(style, p, 0); return; } }
  for (int k = 0; k < 4; k++) { int bx = 470 + k * 70; if (x >= bx && x < bx + 64 && y >= 48 && y < 64) { int pg = page; page = PG_PLAY; soft_press(k == 0 ? 0 : k == 1 ? 1 : k == 2 ? 2 : 5, 1); page = pg; return; } }
  if (x >= SX0 && x < SX0 + 16 * SW_ && y >= SY0 && y < SY0 + SH_) { int t = (x - SX0) / SW_; sel = t;
    int fy0 = SY0 + 34, fh = SH_ - 34 - 96, py = fy0 + fh + 14;
    if (y >= py + 48) { mute[t] = !mute[t]; routes(); mark_save(); }
    else if (y >= py) hit(t, 110);
    else if (y >= fy0) setp(TPID(t, T_LEVEL), vd_clamp(1 - (float)(y - fy0) / fh, 0, 1));
    return; }
  if (y >= 396 && y < 436 && x >= 128 && x < 128 + 16 * 52) { int s = (x - 128) / 52; step = s; px_step *p = stp(edit_slot(), sel, s); p->vel = p->vel ? 0 : 100; push(edit_slot()); mark_save(); return; }
  for (int i = 0; i < 16; i++) { int bx = 24 + i * 50; if (x >= bx && x < bx + 46 && y >= 450 && y < 494) { tricks_held |= 1 << i; q(Q_FX, trick_mask(), 0, 0); return; } }
}
