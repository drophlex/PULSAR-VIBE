# DFD ACID ENGINE · the trailer's picture: the real Vibe (display, stage, pads) in a Designers-Republic frame, cut to the beat
#   python3 compose.py            -> picture.mkv          python3 compose.py 3.5 20 33   -> stills
import sys, json, subprocess, math
import numpy as np, cv2, cairocffi as cairo, soundfile as sf

W, H, FPS = 1920, 1080, 30
S = json.load(open('score.json'))
BPM = S['bpm']; BEAT = 60 / BPM; BAR = 4 * BEAT; S16 = BEAT / 4; END = S['end']; TOTAL = S['seconds']
NF = int(TOTAL * FPS)
PADS = json.load(open('pads.json'))
audio, SR = sf.read('mix.wav'); mono = audio.mean(1)
vib, _ = sf.read('vibe.wav'); vmono = vib.mean(1)

LIME = (0xC1, 0xFF, 0x3A); CYAN = (0x3A, 0xD6, 0xFF); RED = (0xFF, 0x2E, 0x4C); HAZ = (0xFF, 0xD2, 0x1A); WHITE = (240, 240, 236); MAG = (0xFF, 0x4F, 0xD8)
CFG = json.load(open(sys.argv[1]))
hexc = lambda h: tuple(int(h.lstrip('#')[i:i + 2], 16) for i in (0, 2, 4))
SECT = [(x[0], x[1], hexc(x[2]), x[3]) for x in CFG['sections']]
SUBS = {int(k): v for k, v in CFG.get('subs', {}).items()}
DIRTY = CFG.get('dirty', [])
BASEC = hexc(CFG['color'])
# the pulse and the tears, from the sound itself: onsets of the lows (< 150 Hz) and of the mids (1-6 kHz)
def onsets(lo, hi, thr):
    hop = SR // 200; n = len(mono) // hop; X = np.zeros(n)
    from numpy.fft import rfft, rfftfreq
    fr = rfftfreq(1024, 1 / SR); band = (fr >= lo) & (fr < hi); w = np.hanning(1024)
    for i in range(2, n - 3):
        seg = mono[i * hop - 512:i * hop + 512]
        if len(seg) == 1024: X[i] = np.sqrt((np.abs(rfft(seg * w))[band] ** 2).sum())
    d = np.diff(X, prepend=0).clip(0); d /= d.max() + 1e-9; out = []; last = -1
    for i in range(1, n - 1):
        if d[i] > thr and d[i] >= d[i - 1] and d[i] >= d[i + 1] and (i - last) * hop / SR > 0.18: out.append(i * hop / SR); last = i
    return out
KICKS = onsets(30, 150, CFG.get('kick_thr', 0.25)); CLAPS = onsets(1000, 6000, 0.3)
def sect(t):
    bar = t / BAR; cur = SECT[0]
    for s in SECT:
        if bar >= s[0] - 1e-6: cur = s
    return cur
def since(t, hits):
    d = [t - h for h in hits if h <= t + 1e-6]
    return min(d) if d else 99
def mix(a, b, k): return tuple(int(a[i] + (b[i] - a[i]) * k) for i in range(3))
def rgb(c, a=1.0): return (c[0] / 255, c[1] / 255, c[2] / 255, a)

# the audio, per frame: level and 40 log bands of the acid alone
def level(t):
    i = int(t * SR); s = mono[max(0, i - 1600):i + 1]
    return float(np.sqrt((s ** 2).mean())) if len(s) else 0.0
BANDS = 40; win = np.hanning(2048); freqs = np.fft.rfftfreq(2048, 1 / SR); edges = np.geomspace(40, 12000, BANDS + 1)
bidx = [np.where((freqs >= edges[k]) & (freqs < edges[k + 1]))[0] for k in range(BANDS)]
def spectrum(t):
    i = int(t * SR); s = vmono[max(0, i - 2048):i]
    if len(s) < 2048: return np.zeros(BANDS)
    X = np.abs(np.fft.rfft(s * win)); out = np.array([X[b].max() if len(b) else 0 for b in bidx])
    return np.clip((20 * np.log10(out + 1e-6) + 10) / 50, 0, 1)
def scope(t, n=900):
    i = int(t * SR); s = vmono[max(0, i - 2400):i]
    if len(s) < 2400: s = np.zeros(2400)
    z = np.where((s[:-1] < 0) & (s[1:] >= 0))[0]; o = z[0] if len(z) and z[0] < 1200 else 0   # a steady trace: start on a rising zero
    s = s[o:o + 1200]; s = np.interp(np.linspace(0, len(s) - 1, n), np.arange(len(s)), s)
    return s / max(0.12, np.abs(s).max())

# the Vibe's own pictures
capS = cv2.VideoCapture('screen.mkv'); capT = cv2.VideoCapture('stage.mkv')

# ---------------------------------------------------------------- layout
DX, DY, DW, DH = 64, 196, 1056, 704           # the display, 2.2x, pixel-sharp
TX, TY, TW, TH = 1172, 196, 684, 385          # the stage
PX, PY, PC, PG = 1172, 610, 64, 10            # the pads
SPX, SPY, SPW, SPH = 1488, 610, 368, 290      # the spectrum

def text(cr, s, x, y, size, col, font='Anton', bold=False, anchor='l', spacing=0.0, alpha=1.0):
    cr.select_font_face(font, cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_BOLD if bold else cairo.FONT_WEIGHT_NORMAL)
    cr.set_font_size(size)
    if spacing:
        widths = [cr.text_extents(ch)[4] + spacing for ch in s]; tw = sum(widths) - spacing
    else:
        tw = cr.text_extents(s)[4]
    x0 = x - (tw if anchor == 'r' else tw / 2 if anchor == 'c' else 0)
    cr.set_source_rgba(*rgb(col, alpha))
    if spacing:
        cx = x0
        for ch, w in zip(s, widths): cr.move_to(cx, y); cr.show_text(ch); cx += w
    else:
        cr.move_to(x0, y); cr.show_text(s)
    return tw

def static_layer():
    surf = cairo.ImageSurface(cairo.FORMAT_ARGB32, W, H); cr = cairo.Context(surf)
    cr.set_source_rgb(0.035, 0.035, 0.04); cr.paint()
    # a fine grid, the DR way: thin lines, registration marks, numbers
    cr.set_line_width(1)
    for x in range(0, W, 48): cr.set_source_rgba(1, 1, 1, 0.035 if x % 192 else 0.07); cr.move_to(x + 0.5, 0); cr.line_to(x + 0.5, H); cr.stroke()
    for y in range(0, H, 48): cr.set_source_rgba(1, 1, 1, 0.035 if y % 192 else 0.07); cr.move_to(0, y + 0.5); cr.line_to(W, y + 0.5); cr.stroke()
    for (x, y) in [(DX - 22, DY - 22), (DX + DW + 22, DY - 22), (DX - 22, DY + DH + 22), (DX + DW + 22, DY + DH + 22), (TX + TW + 22, TY - 22), (TX + TW + 22, SPY + SPH + 22)]:
        cr.set_source_rgba(1, 1, 1, 0.5); cr.set_line_width(1.5)
        cr.move_to(x - 10, y); cr.line_to(x + 10, y); cr.move_to(x, y - 10); cr.line_to(x, y + 10); cr.stroke()
        cr.arc(x, y, 5, 0, 2 * math.pi); cr.stroke()
    # frames around the panels
    for (x, y, w, h) in [(DX, DY, DW, DH), (TX, TY, TW, TH), (SPX, SPY, SPW, SPH)]:
        cr.set_source_rgba(1, 1, 1, 0.16); cr.set_line_width(2); cr.rectangle(x - 7, y - 7, w + 14, h + 14); cr.stroke()
    text(cr, 'FIG.02 — STAGE', TX, TY + TH + 22, 15, (150, 150, 150), 'Anonymous Pro', True, spacing=1.5)
    text(cr, CFG.get('fig4', 'FIG.04 — SPECTRUM'), SPX, SPY + SPH + 22, 15, (150, 150, 150), 'Anonymous Pro', True, spacing=1.5)
    text(cr, 'FIG.03 — PADS', PX, SPY + SPH + 22, 15, (150, 150, 150), 'Anonymous Pro', True, spacing=1.5)
    surf.flush()
    return np.ndarray((H, W, 4), np.uint8, surf.get_data()).copy()
BASE = static_layer()

def put_img(frame, img, x, y, w, h, interp):
    frame[y:y + h, x:x + w, :3] = cv2.resize(img, (w, h), interpolation=interp)

def draw_frame(fi, scr, stg):
    t = fi / FPS
    frame = BASE.copy()
    bar = t / BAR; s = sect(t); acc = s[2]
    lv = level(t); dk = since(t, KICKS); dc = since(t, CLAPS)
    kp = math.exp(-dk * 9) if dk < 1 else 0          # the kick's pulse
    dirty = any(d0 <= bar < d1 for d0, d1 in DIRTY)
    intro = t < 2 * BAR; outro = t >= END
    # ---- the Vibe
    if not intro and not outro:
        put_img(frame, scr, DX, DY, DW, DH, cv2.INTER_NEAREST)
        put_img(frame, stg, TX, TY, TW, TH, cv2.INTER_AREA)
        # scanlines on the display
        frame[DY:DY + DH:3, DX:DX + DW, :3] = (frame[DY:DY + DH:3, DX:DX + DW, :3] * 0.72).astype(np.uint8)
    surf = cairo.ImageSurface.create_for_data(memoryview(frame.reshape(-1)), cairo.FORMAT_ARGB32, W, H); cr = cairo.Context(surf)
    if not intro and not outro:
        # the panel frames light up with the kick
        cr.set_source_rgba(*rgb(acc, 0.25 + 0.75 * kp)); cr.set_line_width(3)
        cr.rectangle(DX - 7, DY - 7, DW + 14, DH + 14); cr.stroke()
        # pads
        row = PADS[min(fi, len(PADS) - 1)]
        for k in range(16):
            r, g, b, l = row[k]; x = PX + (k % 4) * (PC + PG); y = PY + (k // 4) * (PC + PG) + 3
            c = mix((28, 28, 32), (r, g, b), l)
            if l > 0.6:
                cr.set_source_rgba(r / 255, g / 255, b / 255, 0.25 * l); cr.rectangle(x - 6, y - 6, PC + 12, PC + 12); cr.fill()
            cr.set_source_rgb(c[0] / 255, c[1] / 255, c[2] / 255); cr.rectangle(x, y, PC, PC); cr.fill()
        # spectrum: 40 bars of the acid alone
        sp = spectrum(t); bw = SPW / BANDS
        for k, v in enumerate(sp):
            h = v * (SPH - 20); c = mix(acc, WHITE, max(0, v - 0.75) * 3)
            cr.set_source_rgb(c[0] / 255, c[1] / 255, c[2] / 255); cr.rectangle(SPX + k * bw + 1, SPY + SPH - h, bw - 2, h); cr.fill()
    # ---- the header: the name, the section, the counters
    if not intro and not outro:
        text(cr, CFG['name'], 64, 140, 92, acc)
        text(cr, CFG['tagline'], 66, 172, 20, (200, 200, 200), 'Anonymous Pro', True, spacing=2)
        name = s[1]
        for b0 in sorted(SUBS):
            if b0 >= s[0] and bar >= b0: name = s[1] + ' / ' + SUBS[b0]
        tw = text(cr, name, W - 64, 104, 54, WHITE, anchor='r')
        cr.set_source_rgba(*rgb(acc)); cr.rectangle(W - 64 - tw - 22, 62, 10, 44); cr.fill()
        b_i = int(bar) + 1; be = int((t % BAR) / BEAT) + 1
        text(cr, f'BAR {b_i:02d}.{be}   ·   124 BPM   ·   POLARIS SOUND LAB — YUCATÁN, MX', W - 64, 140, 19, (170, 170, 170), 'Anonymous Pro', True, anchor='r', spacing=1.2)
        # chevrons: one lights per beat
        for k in range(4):
            on = k == be - 1
            text(cr, '›', W - 64 - (3 - k) * 26, 172, 40, acc if on else (70, 70, 70), 'Archivo Black', anchor='r')
    # ---- the ticker
    if not intro:
        cr.set_source_rgba(*rgb(acc)); cr.rectangle(0, 968, W, 66); cr.fill()
        msg = '  ' + CFG['ticker'] + '  '
        cr.select_font_face('Anton'); cr.set_font_size(40); mw = cr.text_extents(msg)[4]
        off = -(t * 140) % mw
        for k in range(-1, 3):
            cr.set_source_rgb(0.04, 0.04, 0.05); cr.move_to(off + k * mw - mw, 1016); cr.show_text(msg)
    # ---- the line under the section (a typed-on caption, lower left of the display)
    if not intro and not outro and s[0] > 0:
        st = s[0] * BAR; k = min(len(s[3]), int((t - st) / 0.022))
        if t - st < 4 * BAR - 0.3:
            cap = s[3][:k]
            cr.select_font_face('Anonymous Pro', cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_BOLD); cr.set_font_size(24)
            w_ = cr.text_extents(s[3])[4]
            cr.set_source_rgba(0, 0, 0, 0.9); cr.rectangle(DX - 7, DY + DH + 14, w_ + 56, 46); cr.fill()
            cr.set_source_rgba(*rgb(acc)); cr.rectangle(DX - 7, DY + DH + 14, 8, 46); cr.fill()
            text(cr, cap + ('_' if int(t * 6) % 2 else ' '), DX + 22, DY + DH + 46, 24, WHITE, 'Anonymous Pro', True)
    # ---- the intro: the acid's own waveform, the name typed on 16ths
    if intro:
        cr.set_source_rgb(0.02, 0.02, 0.025); cr.paint()
        y0 = 720; sc = scope(t)
        cr.set_line_width(3); cr.set_source_rgba(*rgb(BASEC, 0.95))
        for i, v in enumerate(sc):
            x = 60 + i * (W - 120) / len(sc); (cr.move_to if i == 0 else cr.line_to)(x, y0 - v * 190 * (0.4 + lv * 3))
        cr.stroke()
        n16 = int(t / S16)
        title = CFG['name']; shown = title[:max(0, min(len(title), n16 - 6))]
        text(cr, 'POLARIS SOUND LAB PRESENTS', 64, 130, 22, (180, 180, 180), 'Anonymous Pro', True, spacing=3, alpha=min(1, t * 2))
        if shown: text(cr, shown, 64, 330, 190, BASEC)
        text(cr, CFG['tagline'], 64, 400, 26, WHITE, 'Anonymous Pro', True, spacing=1.5, alpha=min(1, max(0, (t - 2.2) * 2)))
        text(cr, CFG['note'], W - 64, 1040, 18, (130, 130, 130), 'Anonymous Pro', True, anchor='r', spacing=1.5)
    # ---- the section slam: a lime flash, then the name huge, for half a bar
    for b0, nm, ac, _ in SECT[1:]:
        st = b0 * BAR; d = t - st
        if 0 <= d < BAR * 0.5:
            k = d / (BAR * 0.5)
            a = 1 if k < 0.7 else 1 - (k - 0.7) / 0.3
            cr.set_source_rgba(0.02, 0.02, 0.025, 0.93 * a); cr.paint()
            if d < 2 / FPS + 1e-6:
                cr.set_source_rgba(*rgb(ac)); cr.paint()
            size = 300 * (1.08 - 0.08 * min(1, k * 3))
            cr.select_font_face('Anton'); cr.set_font_size(size); tw_ = cr.text_extents(nm)[4]
            if tw_ > W - 120: size *= (W - 120) / tw_
            text(cr, nm, W / 2, H / 2 + size * 0.36, size, ac, anchor='c', alpha=a)
            text(cr, f'{b0 + 1:02d}  ///  {nm}  ///  124 BPM', W / 2, H / 2 + size * 0.36 + 70, 24, WHITE, 'Anonymous Pro', True, anchor='c', spacing=3, alpha=a)
    # ---- the end card
    if outro:
        d = t - END
        cr.set_source_rgb(0.02, 0.02, 0.025); cr.paint()
        if d < 2 / FPS: cr.set_source_rgba(*rgb(BASEC)); cr.paint()
        a = min(1, d * 3)
        text(cr, CFG['name'], 64, 420, 210, BASEC, alpha=a)
        text(cr, CFG['end_line'], 70, 490, 32, WHITE, 'Anonymous Pro', True, spacing=2, alpha=min(1, max(0, d * 3 - 0.6)))
        for i, ln in enumerate([CFG['repo'], 'www.polarissoundlab.com', 'instagram  @polaris.sound.lab']):
            text(cr, ln, 70, 640 + i * 56, 38, (230, 230, 230) if i else BASEC, 'Anonymous Pro', True, alpha=min(1, max(0, d * 3 - 1.2 - i * 0.4)))
        cr.set_source_rgba(*rgb(BASEC, a)); cr.rectangle(0, 968, W, 66); cr.fill()
        text(cr, 'DARK FUNK DURCAL DESIGN  ///  POLARIS SOUND LAB  ///  YUCATÁN, MÉXICO', W / 2, 1016, 40, (10, 10, 12), anchor='c', alpha=a)
    surf.flush(); del cr, surf
    # ---- the glitch: on the DIRTY bars, RGB apart and slices torn on the claps; a little shake on every kick
    img = frame
    if dirty and not outro:
        sh = int(4 + 22 * math.exp(-dk * 12))
        img[:, :, 2] = np.roll(img[:, :, 2], sh, 1); img[:, :, 0] = np.roll(img[:, :, 0], -sh, 1)
        if dc < 0.12:
            rs = np.random.default_rng(fi)
            for _ in range(7):
                y = int(rs.integers(0, H - 60)); hh = int(rs.integers(8, 60)); img[y:y + hh] = np.roll(img[y:y + hh], int(rs.integers(-90, 90)), 1)
    if not intro and not outro and kp > 0.05:
        z = 1 + 0.014 * kp
        M = np.float32([[z, 0, W / 2 * (1 - z)], [0, z, H / 2 * (1 - z) + 3 * kp]])
        img = cv2.warpAffine(img, M, (W, H), flags=cv2.INTER_LINEAR, borderMode=cv2.BORDER_REPLICATE)
    return img

def frames_at(times):
    for t in times:
        fi = int(float(t) * FPS)
        capS.set(cv2.CAP_PROP_POS_FRAMES, fi); capT.set(cv2.CAP_PROP_POS_FRAMES, fi)
        _, a = capS.read(); _, b = capT.read()
        cv2.imwrite(f'still_{t}.jpg', draw_frame(fi, a, b)[:, :, :3], [cv2.IMWRITE_JPEG_QUALITY, 90])

if __name__ == '__main__':
    if len(sys.argv) > 2: frames_at(sys.argv[2:]); sys.exit()
    ff = subprocess.Popen(['ffmpeg', '-y', '-loglevel', 'error', '-f', 'rawvideo', '-pix_fmt', 'bgra', '-s', f'{W}x{H}', '-r', str(FPS), '-i', '-',
                           '-c:v', 'libx264', '-preset', 'veryfast', '-crf', '17', '-pix_fmt', 'yuv420p', 'picture.tmp.mkv'], stdin=subprocess.PIPE)
    blank = np.zeros((320, 480, 3), np.uint8); blankT = np.zeros((540, 960, 3), np.uint8)
    for fi in range(NF):
        ok, a = capS.read(); ok2, b = capT.read()
        if not ok: a = blank
        if not ok2: b = blankT
        ff.stdin.write(draw_frame(fi, a, b).tobytes())
        if fi % 300 == 0: print(fi, flush=True)
    ff.stdin.close(); ff.wait()
    import os; os.rename('picture.tmp.mkv', 'picture.mkv'); print('done')
