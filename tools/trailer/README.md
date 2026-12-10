# The trailer

`docs/video/PULSAR-VIBE-trailer.mp4` – the Vibe itself (the released `.wasm`, run block by block): every sound is PULSAR's own,
and the display, the stage and the pads are what it drew.

    python3 score.py                                 # score.json: the button presses, knob turns and parameter moves
    node render.mjs pulsar.wasm score.json      # vibe.wav, screen.mkv, stage.mkv, pads.json
    # master: compressor, limiter, loudnorm -> mix.wav
    python3 compose_cfg.py cfg.json      # picture.mkv (pip install cairocffi opencv-python soundfile)
