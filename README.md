<h1 align="center">P U L S A R · Vibe</h1>
<p align="center"><b>a drum machine for broken beats, a native Vibe for VIBE FM</b> · <i>una caja de ritmos para beats rotos, Vibe nativo para VIBE FM</i><br>
DARK FUNK DURCAL DESIGN · BUILT AT <b>POLARIS SOUND LAB</b> · YUCATÁN, MÉXICO<br>
<a href="https://www.instagram.com/polaris.sound.lab/">Instagram @polaris.sound.lab</a> · <a href="https://www.youtube.com/PolarisSoundLab">YouTube PolarisSoundLab</a></p>

<p align="center">
<a href="https://github.com/drophlex/PULSAR-VIBE/releases/latest"><b>⤓ Download (.zip / .wasm)</b></a> &nbsp;·&nbsp;
<a href="docs/video/PULSAR-VIBE-trailer.mp4"><b>▶ Trailer (62 s)</b></a> &nbsp;·&nbsp; <a href="https://youtube.com/shorts/olc0tBhNamg"><b>YouTube</b></a> &nbsp;·&nbsp; <a href="docs/video/PULSAR-VIBE-demo.mp4"><b>60-second walkthrough</b></a> &nbsp;·&nbsp;
<a href="manual/PULSAR-Vibe-Manual-EN.pdf"><b>📘 Manual (EN)</b></a> &nbsp;·&nbsp;
<a href="manual/PULSAR-Vibe-Manual-ES.pdf"><b>Manual (ES)</b></a> &nbsp;·&nbsp;
<a href="https://www.paypal.com/cgi-bin/webscr?cmd=_xclick&business=drophlex%40gmail.com&item_name=Support%20PULSAR&currency_code=USD&no_shipping=1"><b>♥ Donate</b></a>
</p>

<p align="center"><img src="docs/images/stage.png" width="900" alt="PULSAR: the stage"></p>

**English** · [Español](#español)

Big beat, braindance, drill'n'bass, jungle and every broken rhythm in between – as easy to play live as a hardware box, with far more depth. **12 styles × 12 patterns**, each with its **B variation** and its **fill**; **16 tracks** of samples, **breaks sliced and kept in time** at any tempo, and synthesis; **16 one-button tricks**; **92 sounds, every one CC0 or public domain**. Clean by design: a -1 dBFS look-ahead limiter, the drive turned down, DIRTY VOLTAGE when you want grit.

It runs in your DAW through VIBE FM VST, in the browser (the Playground) and on the VIBE FM hardware – the same `.wasm`. The engine is the one of the [web version and the VST3 / AU plug-in](https://github.com/drophlex/PULSAR); the styles and patterns are the web version's own generators (the DFD LIVE LAB's six families and six classics).

> **🏆 PULSAR is in the VIBE Box Challenge.** Voting on The Firmware Hub runs **19–26 December 2026**: [vote for it here](https://thefirmwarehub.com/lab/#contest) – one hub account, one vote (a link by mail, no password). Like it already? Give it a ♡ on [its card](https://thefirmwarehub.com/platform/#instruments) and tell a friend who makes music.
>
> **🏆 PULSAR participa en el VIBE Box Challenge.** La votación en The Firmware Hub es del **19 al 26 de diciembre de 2026**: [vota aquí](https://thefirmwarehub.com/lab/#contest) – una cuenta del hub, un voto (un enlace por correo, sin contraseña).

## ⚡ Quick start

1. Download `pulsar.zip` from the [latest release](https://github.com/drophlex/PULSAR-VIBE/releases/latest).
2. **DAW:** drop the `.zip` onto the VIBE FM VST window. **Browser:** drop `pulsar.wasm` onto the device in the Playground.
3. **PLAY.** Encoder 1 (or SHIFT + A) the style, DATA the pattern, F3 A / B, hold F4 for the fill.
4. Play the pads – then K4 TRICKS: hold a pad for a trick, SHIFT + pad latches it.

## What it uses that the FM-1 can't

| VIBE feature | in PULSAR |
|---|---|
| **480 × 320 screen** | the original LIVE view: 16 channel strips with their faders and pads lighting with every hit; the step row; six pages (PLAY · SOUND · SPACE · TRICKS · MIX · SEQ) |
| **16 velocity pads** | the 16 tracks (note repeat on TRICKS) · the 16 tricks · the mutes / solos · the steps |
| **4 knobs + A / B / DATA** | the page's values · A the track, B its sound (through all 92), DATA the pattern – as on every Vibe |
| **MIDI out** | every hit on channel 10 with the GM drum notes, sample-exact, and MIDI clock |
| **CV / Gate** | the kick's hits as gate, its velocity as CV |
| **The DAW** | the DAW's tempo; PLAY / STOP stay PULSAR's own, as in XO |
| **The stage** | the web version's LIVE view: 16 strips (fader, pad, MUTE), the patterns 1–12, the style, the step row, the 16 tricks, glue and volume |
| **The Editor** | 121 automatable parameters on 10 cards, the mixer (SDK 11: level, pan, mute, solo × 16), NEW / VARY / A-B buttons |
| **Extra memory** | 92 sounds (2.6 MB, ADPCM / μ-law in the `.wasm`, decoded once at start), 432 patterns |

## Controls

| | |
|---|---|
| **PADS** | the 16 tracks · TRICKS: the tricks (SHIFT: latch) · MIX: mutes (SHIFT: solo) · SEQ: the steps |
| **KEYS** | the tracks too (C = track 1); MIDI channel 10's drum notes play their track |
| **A / B / DATA** | the track / its sound / the pattern · SHIFT + A: the style · SHIFT + B: tempo · **SEQ page:** A the step, B its velocity, SHIFT + A the track, ENTER the step on / off – the whole sequencer works without pads |
| **ENTER** | A / B variation (SEQ: the step on / off) · held: FOCUS |
| **Encoders 1–4** | the four values shown (SHIFT: the second row) |
| **F1–F6** | the page's actions: NEW · VARY · A / B · FILL · DROP · UNDO on PLAY |
| **K1–K6, ◀ ▶** | PLAY · SOUND · SPACE · TRICKS · MIX · SEQ |
| **PLAY / STOP · REC** | PULSAR's own transport (SHIFT + STOP: every trick off) · the pads write steps |
| **HOME · MENU · RETURN** | what every control does · credits and donate · the PLAY page |

The full manual: [`manual/`](manual/), in English and Spanish. The sounds and their sources: [`SOUNDS.md`](SOUNDS.md).

## Build it

You need Zig 0.13.0, Node 18+ and the [VIBE FM SDK](https://github.com/Vibe-FM-SDK/vibe-fm-sdk):

```sh
git clone https://github.com/Vibe-FM-SDK/vibe-fm-sdk.git ../vibe-fm-sdk
SDK=../vibe-fm-sdk sh build.sh                       # -> build/pulsar.wasm + .zip
node ../vibe-fm-sdk/tools/vibe-check.mjs build/pulsar.wasm
```

`pulsar/pulsar_tables.h` and `pulsar/pulsar_samples.h` are generated by `tools/gen_vibe_tables.mjs` from `generator/` (the web version's `model.js` and `families.js`) and a checkout of drophlex/PULSAR's `sounds/` (`SOUNDS=../PULSAR/sounds sh build.sh`); without it the committed tables are used. GitHub Actions builds and checks every push and publishes a release when `pulsar/firmware.json`'s version is new.

Built with the VIBE FM SDK (Apache-2.0, © Sven Trogus). Patterns are written by code; no loop, riff or recording of anyone. No brand names of the original machines are used.

---

## Español

**Una caja de ritmos para beats rotos, como Vibe nativo.** **12 estilos × 12 patrones**, cada uno con su **variación B** y su **fill**; **16 pistas** de samples, **breaks rebanados y a tiempo**, y síntesis; **16 trucos de un botón**; **92 sonidos, todos CC0 o de dominio público**. Limpio por diseño, con DIRTY VOLTAGE cuando quieras suciedad.

- **Descarga** `pulsar.zip` del [último release](https://github.com/drophlex/PULSAR-VIBE/releases/latest) y arrástralo a VIBE FM VST (o el `.wasm` al Playground).
- **PLAY** · perilla 1 o **SHIFT + A** el estilo · **DATA** el patrón · **F3** A / B · sostén **F4** para el fill · **F1** NEW · **F2** VARY · **F6** UNDO.
- **Pads:** las 16 pistas · en **TRICKS** los 16 trucos (SHIFT fija) · en **MIX** mutes · en **SEQ** los pasos.
- **MIDI out** en el canal 10, reloj MIDI, **CV / gate** del bombo, tempo del DAW, **stage** y **Editor**.

El manual completo en español está en [`manual/`](manual/). El programa está en inglés.

**DARK FUNK DURCAL DESIGN · CONSTRUIDO EN POLARIS SOUND LAB · YUCATÁN, MÉXICO** — Gratis y de código abierto (AGPL-3.0). [Dona con PayPal](https://www.paypal.com/cgi-bin/webscr?cmd=_xclick&business=drophlex%40gmail.com&item_name=Support%20PULSAR&currency_code=USD&no_shipping=1).
