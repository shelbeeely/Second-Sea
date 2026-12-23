# V2 Score Map

**Status:** implemented in `score.py`, measured, **not yet approved by ear**.
**Creative authority:** [Creative Direction V2](CREATIVE_DIRECTION_V2.md)

Everything is synthesised in NumPy and SciPy from fixed seeds. There are no samples, plug-ins, recordings or generated audio.

## Idea

The signal is three notes, A–D–E: a fourth, then a step. The light asks (A4, D5, E5). The whale sings the same shape an octave lower (A3, D4, E4). The light says it once more as she leaves. The harmony withholds the third of D until the breach, where it arrives as D minor, and saves D major for the farewell, the title and the bottle.

The way down starts as a lark and ends as a lament, at the owner's request. A small band plays a jaunty original tune in F: muted trumpet and tuba, plucked and bowed strings, brushes, swung in threes at two of its beats to one of the film's. It falls away as the whale goes by. B flat minor takes the smile out of it, and the violins begin a slow theme that climbs through A–D–E, the light's own notes, to a high C at 59.25 s with the whole city lit. It comes to rest on the title chord.

The picture cuts between two worlds, so the sound does too. Each ambience exists above and below the water, and one curve (`UNDER`) decides which side the lens is on. Shot 7 settles between them. The last shot puts both of them behind glass, over two seconds and without a cut.

## Map

80 bpm. One beat is 0.75 s, or 18 frames.

| Time | Shot | Music | Sound against picture |
|---|---|---|---|
| 0–6 s | Open water | Open fifths over D, solo cello | Rain, wind, swell, buoy bell from the solver, distant thunder |
| 6–10.5 s | The call | Signal in two horns at 6.75, 7.50 and 9.00 s | Rain on glass, optic drive, one detent per beat, shutter relay, thunder at 10.1 s |
| 10.5–15 s | Undertow | Suspended B flat and C, rising bass | Hard cut to under water: pressure, bubbles, the mother's low call |
| 15–22.5 s | Breach | D minor lands. Horns carry the counter-line | Break of the surface at 15.0 s, body slap at 19.5 s on the beat, flukes under at 21.35 s |
| 22.5–28.5 s | Iris | Nearly silent, then the reply at 24.00, 24.75 and 26.25 s | Two-stroke heartbeat, close water |
| 28.5–36 s | Descent | F major ninth, climbing to the widest chord in the film | City hum, glass notes for the lights, calf answering high |
| 36–40.5 s | The second sea | D major. Farewell at 37.50, 38.25 and 39.75 s | Lock opens at 39.2 s with a hiss of hydraulics. The bathysphere is off at 40.4 s |
| 40.5–51 s | The way down | The band, over F, D7, G minor, C7, F, G minor. It thins out from 48 s | Motor and rail joints. A relay and a bell for each depth plate at 43.35 and 46.15 s. Claws on stone from 47.1 s. The mother's low call from 48.7 s, the calf's answer from 51.3 s |
| 51–61.5 s | The city comes on | B flat minor, then D minor and down by steps. Violins and violas an octave apart, cellos from 58.5 s, the signal once in far horns from 57 s | Hum of the city from 52.4 s. The four names catch from 55.7 s. A submersible crosses from 55.6 s. The arm on the window, 59.1 to 60.7 s |
| 61.5–64.5 s | Title | Title chord at 63.0 s, D major | The sign is hauled from 60 s, pours from 61.3 s, drips from 62.1 s and takes its weight at 63 s. The last drop lands at 64.02 s |
| 64.5–72 s | The bottle | A thread of G, then B flat, C and D major. The signal as a music box, an octave up, at 67.50, 68.25 and 69.75 s | The surf, the air and the hum of the city sink over two seconds as the walls come in, from 65.1 to 67 s. A low glass ring swells with them, then a still room. The mother, outside the window, from 69.3 s |

## Voices

- **Signal:** two detuned horns whose upper partials open with loudness, an octave overtone, and one echo off the weather. Cue name `Signal`.
- **Mother:** a glide through three vocal resonances near 210–420 Hz, with breath and a slow roughness.
- **Calf:** a shorter, cleaner glide with a resonance near 760 Hz. The timbre differs, not only the pitch.
- **Band:** muted trumpet (the horn with a harder tongue and a shorter tail), tuba, plucked basses, plucked and bowed strings on the off-beats, brushes. Cue names `Muted trumpet`, `Tuba`, `Fiddles`, `Brushes`.
- **String theme:** seven violins and five violas that lean into each note from the last one. Cue names `Violins`, `Violas`, `Cellos`.
- **Strings:** two to six players per line, each with their own vibrato rate and slow pitch wander.
- **City:** transformer hum on D, filtered ventilation, and struck glass.

## Measured

`score.py` targets −16 LUFS integrated with a look-ahead limiter and prints loudness and peak on every run. `tests/test_film.py` checks loudness, peak, stereo width, clean ending, cue names and note times.

## Still required

- [ ] Listen on headphones and on ordinary speakers. No one has done this yet. Measurements cannot judge tone, balance or taste.
- [ ] Compare against the previous score on identical ranges.
- [ ] Record the owner's decision here.
