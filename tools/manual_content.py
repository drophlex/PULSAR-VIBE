# PULSAR · Vibe – the manual's content (English / Spanish). Built by tools/manual.py.
NAME = 'PULSAR'
COLOR = '#3ED6EA'
BG = '#0B0D12'
SHOTS = 'docs/images'
REPO = 'https://github.com/drophlex/PULSAR-VIBE'
DON = 'https://www.paypal.com/cgi-bin/webscr?cmd=_xclick&business=drophlex%40gmail.com&item_name=Support%20PULSAR&currency_code=USD&no_shipping=1'

def build(T, shot, table):
    k = lambda s: f'<span class="k">{s}</span>'
    P = []
    P.append(('cover', f'''
<div><h1>PULSAR</h1><div class="tag">{T('a drum machine for broken beats, for VIBE FM', 'una caja de ritmos para beats rotos, para VIBE FM')}</div>
<div class="ed">{T('Vibe edition · manual', 'edición Vibe · manual')} · v1.2.0</div></div>
{shot('stage')}
<div class="credit"><b>DARK FUNK DURCAL DESIGN · {T('BUILT AT', 'CONSTRUIDO EN')} POLARIS SOUND LAB</b><br>Yucatán, México<br>
Instagram @polaris.sound.lab · YouTube PolarisSoundLab · {REPO}<br><br>
{T('Free and open source (AGPL-3.0). 92 sounds, every one CC0 or public domain.', 'Gratis y de código abierto (AGPL-3.0). 92 sonidos, todos CC0 o dominio público.')}<br><br>
<a class="donate" href="{DON}">♥ {T('DONATE', 'DONAR')} · PayPal drophlex@gmail.com</a></div>'''))
    P.append(('', f'''
<h2><span class="n">1</span>{T('What it is', 'Qué es')}</h2>
<p class="lead">{T('Big beat, braindance, drill’n’bass, jungle and every broken rhythm in between – as easy to play live as a hardware box. 16 tracks of samples, breaks sliced and kept in time, and synthesis; 12 styles with 12 patterns each, every pattern with its B variation and its fill.',
 'Big beat, braindance, drill’n’bass, jungle y todo ritmo roto – tan fácil de tocar en vivo como una caja de hardware. 16 pistas de samples, breaks rebanados y a tiempo, y síntesis; 12 estilos con 12 patrones cada uno, cada patrón con su variación B y su fill.')}</p>
<h3>{T('Install', 'Instalar')}</h3>
<ul>
<li><b>VIBE FM VST</b>: {T('drop', 'arrastra')} <code>pulsar.zip</code> {T('onto the plug-in window.', 'a la ventana del plug-in.')}</li>
<li><b>{T('Browser', 'Navegador')}</b> (Playground): {T('drop', 'arrastra')} <code>pulsar.wasm</code> {T('onto the device.', 'sobre el aparato.')}</li>
<li><b>VIBE Box / VIBE FM</b>: {T('from The Firmware Hub, or the .zip on the card.', 'desde The Firmware Hub, o el .zip en la tarjeta.')}</li>
</ul>
<h3>{T('First minute', 'El primer minuto')}</h3>
<ul>
<li>{k('PLAY')} – ROBOT DISCO · CHROME BOOGIE.</li>
<li>{T('Encoder 1 or SHIFT + A: the style · DATA or encoder 2: the pattern.', 'Perilla 1 o SHIFT + A: el estilo · DATA o perilla 2: el patrón.')}</li>
<li>{k('F3')} A / B {T('– the variation, on the bar', '– la variación, en el compás')} · {k('F4')} FILL {T('(hold)', '(sostén)')} · {k('F5')} DROP {T('(hold: the kick goes)', '(sostén: se va el bombo)')}</li>
<li>{k('F1')} NEW · {k('F2')} VARY · {k('F6')} UNDO</li>
<li>{T('Play the pads: the 16 tracks, with velocity.', 'Toca los pads: las 16 pistas, con velocidad.')}</li>
</ul>
{shot('play_running', T('PLAY: all 16 tracks at once, the playhead, the style and the pattern.', 'PLAY: las 16 pistas a la vez, el cursor, el estilo y el patrón.'))}
'''))
    P.append(('', f'''
<h2><span class="n">2</span>{T('The controls', 'Los controles')}</h2>
{table([T('Control', 'Control'), T('What it does', 'Qué hace')], [
 ['Pads', T('the 16 tracks (velocity; NOTE REPEAT on TRICKS) · TRICKS page: the 16 tricks · MIX: mutes (SHIFT: solo) · SEQ: the steps', 'las 16 pistas (velocidad; NOTE REPEAT en TRICKS) · página TRICKS: los 16 trucos · MIX: mutes (SHIFT: solo) · SEQ: los pasos')],
 [T('Keys', 'Teclas'), T('the tracks too (C = track 1); MIDI channel 10’s drum notes play their track', 'también las pistas (Do = pista 1); las notas de batería del canal 10 tocan su pista')],
 ['A', T('the track · SHIFT + A: the style · SEQ: the step (SHIFT + A: the track – no pads needed)', 'la pista · SHIFT + A: el estilo · SEQ: el paso (SHIFT + A: la pista – sin necesidad de pads)')],
 ['B', T('the track’s sound, through all 92 · SHIFT + B: tempo · SEQ: velocity', 'el sonido de la pista, entre los 92 · SHIFT + B: tempo · SEQ: velocidad')],
 ['DATA · ENTER', T('the pattern · A / B variation (SEQ: the step on / off)', 'el patrón · variación A / B (SEQ: el paso on / off)')],
 [T('Encoders 1–4', 'Perillas 1–4'), T('the four values shown · SHIFT: the second row', 'los cuatro valores · SHIFT: la segunda fila')],
 ['K1–K6', 'PLAY · SOUND · SPACE · TRICKS · MIX · SEQ'],
 ['PLAY / STOP', T('PULSAR’s own (the DAW gives the tempo) · SHIFT + STOP: every trick off', 'propios (el DAW da el tempo) · SHIFT + STOP: apaga los trucos')],
 ['REC', T('the pads write what you play onto the steps', 'los pads escriben lo que tocas en los pasos')],
 ['HOME · MENU · RETURN', T('the controls · credits and donate · PLAY', 'los controles · créditos y donativo · PLAY')],
])}
{shot('help', '', half=True)}{shot('tricks', '', half=True)}
<div class="cap">{T('HOME, and the TRICKS page: hold a pad for a trick, SHIFT + pad latches it.', 'HOME, y la página TRICKS: sostén un pad para un truco, SHIFT + pad lo deja fijo.')}</div>
'''))
    P.append(('', f'''
<h2><span class="n">3</span>{T('The 16 tricks', 'Los 16 trucos')}</h2>
{table([T('Trick', 'Truco'), T('What it does', 'Qué hace')], [
 ['STUTTER · ROLL · DRILL', T('repeat the last slice (length on encoder 1) · every hit a roll · fast pitched ratchets on snares, hats, breaks', 'repite el último pedazo (largo en la perilla 1) · cada golpe un redoble · ratchets rápidos afinados')],
 ['GLITCH · REVERSE · T-STOP', T('random slices and doublings · the master backwards · the tape stops', 'pedazos al azar · el master al revés · la cinta se detiene')],
 ['CRUSH · FILTER · RISE', T('bit crush · the low-pass closes · the high-pass rises', 'bit crush · se cierra el pasa bajos · sube el pasa altos')],
 ['HALF · DOUBLE · GATE', T('half time · double time · a rhythmic gate', 'medio tiempo · doble tiempo · un gate rítmico')],
 ['DUB · WARP · DROP · FILL', T('every track into a long delay · the pitch wobbles · no kick · the fill', 'todo a un delay largo · el tono se tambalea · sin bombo · el fill')],
])}
<h3>SOUND · SPACE (K2 · K3)</h3>
<p>{T('The selected track: TUNE, DECAY, TONE, LEVEL; SHIFT: FILTER, RESONANCE, PAN, DRIVE. F3 / F4 choose its sound among the 92 (a break becomes a sliced break by itself). SPACE: reverb size, delay time and feedback, the track’s reverb send; SHIFT: tones, delay send, width; ERA (the sampler it came through: 12-bit 26k, 12-bit 40k, 8-bit, 16-bit punch), REVERSE, STRETCH (breaks keep their tempo), CHOKE groups.',
 'La pista elegida: TUNE, DECAY, TONE, LEVEL; SHIFT: FILTER, RESONANCE, PAN, DRIVE. F3 / F4 eligen su sonido entre los 92 (un break se rebana solo). SPACE: reverb, delay, el envío de la pista; SHIFT: tonos, envío al delay, ancho; ERA (el sampler por el que pasó), REVERSE, STRETCH (los breaks mantienen su tempo), grupos CHOKE.')}</p>
{shot('sound', '', half=True)}{shot('space', '', half=True)}
'''))
    P.append(('', f'''
<h2><span class="n">4</span>SEQ · MIX</h2>
<p class="lead">{T('Every step, playable without pads: A the step, B its velocity, ENTER on / off.', 'Cada paso, sin pads: A el paso, B su velocidad, ENTER on / off.')}</p>
{shot('seq', '', half=True)}{shot('mix', '', half=True)}
{table([T('SEQ value', 'Valor de SEQ'), T('What it does', 'Qué hace')], [
 ['VELOCITY · CHANCE', T('how hard · how often', 'qué tan fuerte · qué tan seguido')],
 ['RATCHET + SHAPE (F4)', T('1–8 hits in a step: even, crescendo, decrescendo, pitch up, pitch down, accelerate', '1–8 golpes por paso: parejos, crescendo, decrescendo, tono arriba, tono abajo, acelerando')],
 ['PITCH · MICRO', T('semitones · early or late, ±50 %', 'semitonos · antes o después, ±50 %')],
 ['CONDITION', T('always, 1:2 … 4:4, FILL, NOT FILL, FIRST, NOT FIRST', 'siempre, 1:2 … 4:4, FILL, NO FILL, PRIMERA, NO PRIMERA')],
 ['STEPS · SLICE · SPEED (F5)', T('the track’s length (polymeter) · the break slice · 1/8 … 1/64, triplets', 'el largo de la pista (polimetría) · el pedazo del break · 1/8 … 1/64, tresillos')],
])}
<p>{T('MIX: level, pan, duck (the kick pumps it) and PUNCH of the selected track, master and glue; pads 1–16 mute, SHIFT + pad solos; F5 MIDI out: every hit on channel 10 with the GM drum notes, sample-exact, plus MIDI clock. CV / gate follow the kick.',
 'MIX: nivel, paneo, duck (el bombo lo bombea) y PUNCH de la pista, master y glue; los pads silencian, SHIFT + pad hace solo; F5 MIDI out: cada golpe en el canal 10 con las notas GM, exacto al sample, y reloj MIDI. CV / gate siguen al bombo.')}</p>
<div class="tip">{T('Clean by design: the drive of every style is turned down and a -1 dBFS look-ahead limiter catches only the odd peak. DIRTY VOLTAGE (MIX / TRICKS, SHIFT) brings the grit back when you want it.', 'Limpio por diseño: el drive de cada estilo está bajo y un limitador look-ahead a -1 dBFS solo atrapa algún pico. DIRTY VOLTAGE (MIX / TRICKS, SHIFT) trae la suciedad cuando la quieras.')}</div>
'''))
    P.append(('', f'''
<h2><span class="n">5</span>{T('The styles', 'Los estilos')}</h2>
{table([T('Style', 'Estilo'), T('Feel', 'Carácter')], [
 ['FRACTAL RHYTHM', T('braindance: odd lengths, micro offsets, fragile against heavy', 'braindance: largos impares, micro desplazamientos')],
 ['HYPERBREAK', T('drill: chopped breaks, fast pitched ratchets, a sub line', 'drill: breaks picados, ratchets afinados, un sub')],
 ['CHEMICAL PRESSURE', T('big beat: heavy layered breaks, accents, build and drop', 'big beat: breaks pesados, acentos, subida y caída')],
 ['RIOT MACHINE', T('rave breaks, industrial kicks, stabs and risers', 'breaks rave, bombos industriales, stabs y risers')],
 ['ROBOT DISCO', T('four on the floor, an elastic bass, swung hats, the pump', 'cuatro por cuatro, un bajo elástico, hats con swing')],
 ['DIRTY VOLTAGE', T('dark electro house: dense kicks, mono bass, short stabs', 'electro house oscuro: bombos densos, bajo mono')],
 ['BIG BEAT · BRAINDANCE · DRILL N BASS · JUNGLE · BREAKBEAT · ELECTRO', T('the six classics', 'los seis clásicos')],
])}
<p>{T('Every style studies the technique of a scene, never a record: patterns are written by code, no loop or riff of anyone. Each has its own kit, tempo range and feel.', 'Cada estilo estudia la técnica de una escena, nunca un disco: los patrones los escribe el código, ningún loop ni riff de nadie. Cada uno tiene su kit, su rango de tempo y su carácter.')}</p>
<h3>{T('Credits', 'Créditos')}</h3>
{shot('about', '', half=True)}
<p>{T('Sounds: SM Drums (public domain), Big Rusty Drums, Frankensnare, Unruly Drums, Gogodze Phu Vol II (Karoryfer Samples, CC0), vintage rhythm machine samples from oramics/sampled (public domain), and sounds synthesized at Polaris Sound Lab (CC0). The list: SOUNDS.md. Built with the VIBE FM SDK (Apache-2.0, © Sven Trogus). Web and plug-in: https://github.com/drophlex/PULSAR',
 'Sonidos: SM Drums (dominio público), Big Rusty Drums, Frankensnare, Unruly Drums, Gogodze Phu Vol II (Karoryfer Samples, CC0), samples de cajas de ritmos antiguas de oramics/sampled (dominio público) y sonidos sintetizados en Polaris Sound Lab (CC0). La lista: SOUNDS.md. Hecho con el VIBE FM SDK. Web y plug-in: https://github.com/drophlex/PULSAR')}</p>
<p><a class="donate" href="{DON}">♥ {T('DONATE', 'DONAR')} · PayPal drophlex@gmail.com</a></p>
'''))
    return P
