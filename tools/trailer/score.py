# PULSAR trailer score: French house / Fukkk Offf at 124 BPM, every sound from PULSAR itself
import json
BPM = 124; BEAT = 60 / BPM; BAR = 4 * BEAT; S16 = BEAT / 4; BARS = 30; END = BARS * BAR; TOTAL = END + 4.2
def T(bar, beat=0, s16=0): return bar * BAR + beat * BEAT + s16 * S16
EV = []
def ev(t, *e): EV.append({'t': round(max(0.0, t), 4), 'ev': list(e)})
def btn(t, i, hold=0.04): ev(t, 3, i, 1, 0); ev(t + hold, 3, i, 0, 0)
def hold(t0, t1, i): ev(t0, 3, i, 1, 0); ev(t1, 3, i, 0, 0)
def pad(t0, t1, i): ev(t0, 1, i, 1, 0.9); ev(t1, 1, i, 0, 0)
def par(t, i, v): ev(t, 10, i, 0, v)
def enc(t, i, d): ev(t, 4, i, 0, d)
F = lambda k: k - 1; KP = lambda k: 9 + k          # pages: 1 PLAY 2 SOUND 3 SPACE 4 TRICKS 5 MIX 6 SEQ
SHIFT = 6; VE1, VE2 = 0, 1
P_STYLE, P_PAT, P_DRIVE, P_DV, P_XYON, P_XYX, P_XYY = 3, 4, 7, 8, 18, 19, 20
TR = dict(STUTTER=0, ROLL=1, DRILL=2, GLITCH=3, REVERSE=4, TSTOP=5, CRUSH=6, FILTER=7, RISE=8, HALF=9, DOUBLE=10, GATE=11, DUB=12, WARP=13, DROP=14, FILL=15)
pre = 0.05
btn(0.0, 23)
btn(END + 1.6, 22)
# INTRO: ROBOT DISCO · CHROME BOOGIE behind a shut DJ filter that opens over four bars (TRICKS page: XY on)
btn(0.01, KP(4)); btn(0.03, F(5)); par(0.02, P_XYX, -0.92)
for i in range(1, 61): par(T(0) + i * (T(4) - 0.15) / 60, P_XYX, -0.92 * (1 - i / 60) ** 1.6)
par(T(4) - 0.05, P_XYX, 0.0)
btn(T(4) - 0.1, KP(1))
# ROBOT DISCO: bar 8 MIRRORBALL OS, bar 10 the B variation, a fill into 12; the filter dances on bars 9 and 11
par(T(8) - pre, P_PAT, 4)
btn(T(10) - pre, F(3))
for b in (9, 11):
    for i in range(16): par(T(b) + i * S16 * 4, P_XYX, -0.55 * (1 - abs(i - 8) / 8))
    par(T(b + 1) - 0.02, P_XYX, 0)
hold(T(11, 3), T(12) - 0.02, F(4))
# DIRTY VOLTAGE: LIVE WIRE, the master's grit up; a ROLL and a RISE into 16
par(T(12) - pre, P_STYLE, 5); par(T(12) - pre + 0.01, P_DV, 0.55); par(T(12) - pre + 0.01, P_DRIVE, 0.35)
btn(T(14) - 0.2, KP(4))
pad(T(14, 3, 2), T(15) - 0.02, TR['STUTTER'])
pad(T(15), T(16) - 0.02, TR['RISE']); pad(T(15, 2), T(16) - 0.02, TR['ROLL'])
# MELTDOWN: the tricks on the pads – GLITCH, GATE, STUTTER, DRILL
par(T(16) - pre, P_PAT, 5); par(T(16) - pre, P_DV, 0.8)
pad(T(17, 3), T(18) - 0.02, TR['GLITCH'])
pad(T(18, 2), T(19) - 0.02, TR['GATE'])
pad(T(19, 2), T(19, 3), TR['STUTTER']); pad(T(19, 3), T(20) - 0.02, TR['DRILL'])
# BIG BEAT: the heavy kick, distorted and loud; DUB throws on bar 22
btn(T(20) - 0.01, KP(1)); par(T(20) - pre, P_STYLE, 6); par(T(20) - pre, P_PAT, 3); par(T(20) - pre, P_DV, 0.7); par(T(20) - pre, P_DRIVE, 0.55)
btn(T(22) - 0.2, KP(4)); pad(T(22, 2), T(23) - 0.02, TR['DUB']); pad(T(23, 2), T(24) - 0.02, TR['ROLL'])
# ROBOT DISCO again: SERVO FUNK with the filter pumping every bar (the French house move)
par(T(24) - pre, P_STYLE, 4); par(T(24) - pre, P_PAT, 5); par(T(24) - pre, P_DV, 0.15); par(T(24) - pre, P_DRIVE, 0.15)
for b in range(24, 28):
    for i in range(16): par(T(b) + i * S16 * 2 + T(0, 2), P_XYX, -0.7 * (i / 15) ** 1.4)
    par(T(b + 1) - 0.03, P_XYX, 0)
# PEAK: DIRTY VOLTAGE · ARC FLASH with the fill, then TAPE STOP to the end
par(T(28) - pre, P_STYLE, 5); par(T(28) - pre, P_PAT, 4); par(T(28) - pre, P_DV, 0.85); par(T(28) - pre, P_DRIVE, 0.3)
pad(T(29), T(29, 2) - 0.02, TR['FILL']); pad(T(29, 2), T(30) + 1.5, TR['TSTOP'])
EV.sort(key=lambda s: s['t'])
json.dump({'seconds': TOTAL, 'bpm': BPM, 'end': END, 'steps': EV}, open('score.json', 'w'))
print(len(EV), TOTAL)
