**PULSAR 1.2 · a native Vibe for VIBE FM.** New in 1.2: a new face, in the Polaris Sound Lab design language – graphite panels on a fine grid, square edges and hairlines, one colour per page (PLAY orange, SOUND cyan, SPACE violet, TRICKS gold, MIX lime, SEQ pink), numbered tabs, knobs and tricks, FIG. labels, faders with a scale and each track's colour on its strip, and a stage to match. Only the picture changed: the engine, the controls, the touch areas and the sound are exactly as in 1.1.3.

**In 1.1:** the original PULSAR look – the LIVE view's 16 channel strips with their faders and pads, the step row, the tricks, cyan on deep night blue – on the screen and the stage.

**New in 1.1.3 – touch and the remote's knobs:** tap what you see – the tabs open their page; in the row under them, the style and the pattern step to the next, A / B switches the variation and PLAY / STOP starts it; a tap on a step in the grid switches it, as before. The knobs report where they stand (vibe_led_ring, SDK 29), so on the VIBE's iPad page the knobs and rings turn along with the values. Built with the current VIBE FM SDK.

**New in 1.1.2 – the sequencer from the knobs:** on the SEQ page, SHIFT + A now picks the track, so with A (the step), B (its velocity) and ENTER (on / off) the whole sequencer works without pads – on the VIBE box and in the plug-in. HOME lists the SEQ controls.

 A drum machine for broken beats: 12 styles x 12 patterns with B and fill, 16 tricks, 92 CC0 sounds.

- `pulsar.zip`: drop it onto the VIBE FM VST window.
- `pulsar.wasm`: drop it onto the device in the VIBE FM Playground.
- `manual/`: the manual in English and Spanish.

It uses the 480 × 320 screen, the 16 velocity pads (the drums, the tricks, the steps, the mutes), the four knobs plus A / B / DATA, sample-exact MIDI out on channel 10, MIDI clock, CV / gate (the kick), the DAW's tempo, the stage and the Editor.

Built and checked by GitHub Actions with the VIBE FM SDK (`vibe-check` passes).

DARK FUNK DURCAL DESIGN · BUILT AT POLARIS SOUND LAB · YUCATÁN, MÉXICO · Instagram @polaris.sound.lab · YouTube PolarisSoundLab
Free and open source (AGPL-3.0) · Donate: https://www.paypal.com/cgi-bin/webscr?cmd=_xclick&business=drophlex%40gmail.com&item_name=Support%20PULSAR&currency_code=USD&no_shipping=1
