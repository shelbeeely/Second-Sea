# V2 Score Map

**Status:** implemented in `score.py`, measured, **not yet approved by ear**.
**Creative authority:** [Creative Direction V2](CREATIVE_DIRECTION_V2.md)

Everything is synthesised in NumPy and SciPy from fixed seeds. There are no samples, plug-ins, recordings or generated audio.

## Idea

The signal is three notes, A–D–E: a fourth, then a step. The light asks (A4, D5, E5). The whale sings the same shape an octave lower (A3, D4, E4). The light says it once more as she leaves. The harmony withholds the third of D until the breach, where it arrives as D minor, and saves D major for the farewell, the title and the bottle.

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
| 36–43.5 s | The second sea | D major. Farewell at 37.50, 38.25 and 39.75 s. Title chord at 42.0 s | Lock opens at 39.2 s, hoist and motor from 40.4 s. The sign is hauled from 39 s, pours from 40.3 s, drips from 41.1 s and takes its weight at 42 s. The last drop lands at 43.02 s |
| 43.5–51 s | The bottle | A thread of G, then B flat, C and D major. The signal as a music box, an octave up, at 46.50, 47.25 and 48.75 s | The surf, the air and the hum of the city sink over two seconds as the walls come in, from 44.1 to 46 s. A low glass ring swells with them, then a still room. The mother, outside the window, from 48.3 s |

## Voices

- **Signal:** two detuned horns whose upper partials open with loudness, an octave overtone, and one echo off the weather. Cue name `Signal`.
- **Mother:** a glide through three vocal resonances near 210–420 Hz, with breath and a slow roughness.
- **Calf:** a shorter, cleaner glide with a resonance near 760 Hz. The timbre differs, not only the pitch.
- **Strings:** two to six players per line, each with their own vibrato rate and slow pitch wander.
- **City:** transformer hum on D, filtered ventilation, and struck glass.

## Measured

`score.py` targets −16 LUFS integrated with a look-ahead limiter and prints loudness and peak on every run. `tests/test_film.py` checks loudness, peak, stereo width, clean ending, cue names and note times.

## Still required

- [ ] Listen on headphones and on ordinary speakers. No one has done this yet. Measurements cannot judge tone, balance or taste.
- [ ] Compare against the previous score on identical ranges.
- [ ] Record the owner's decision here.
