# V2 Score Map

**Status:** implemented in `score.py`, measured, **not yet approved by ear**.
**Creative authority:** [Creative Direction V2](CREATIVE_DIRECTION_V2.md)

Everything is synthesised in NumPy and SciPy from fixed seeds. There are no samples, plug-ins, recordings or generated audio.

## Idea

The signal is three notes, A–D–E: a fourth, then a step. The light asks (A4, D5, E5). The whale sings the same shape an octave lower (A3, D4, E4). The light says it once more as she leaves. The harmony withholds the third of D until the breach, where it arrives as D minor, and withholds it again in the last chord. It never turns to D major.

On 2026-12-23 the owner asked for the cheerful brass tune on the way down to go, and for music in the mood of a reference recording supplied by the owner. Only general qualities were taken from it, such as pace, register and dynamics. Its melody, chords and sound were not used.

So nothing here has a tune to dance to. Low strings count time, two strokes to a beat and never a different length. Over them plays one solo violin, close enough to hear the bow. On the way down the bass sinks by half steps, D to B flat, one step to a bar of three beats. Short strings stir high in the dark, none of them together. When the city comes on, the violins climb slowly through A–D–E, the light's own notes, to a high C at 59.25 s. One great wave crests as the whole city lights up, from 57 to 60 s, and the theme comes to rest on the title chord. While the lens draws back there is a single thin violin note, then the music box.

The picture cuts between two worlds, so the sound does too. Each ambience exists above and below the water, and one curve (`UNDER`) decides which side the lens is on. Shot 7 settles between them. The last shot puts both of them behind glass, over four seconds and without a cut.

## Map

80 bpm. One beat is 0.75 s, or 18 frames.

| Time | Shot | Music | Sound against picture |
|---|---|---|---|
| 0–6 s | Open water | An open fifth on D, then B flat. One quiet violin from 1.1 s, solo cello | Rain, wind, swell, buoy bell from the solver, distant thunder |
| 6–10.5 s | The call | Signal in two horns at 6.75, 7.50 and 9.00 s | Rain on glass, optic drive, one detent per beat, shutter relay, thunder at 10.1 s |
| 10.5–15 s | Undertow | The count begins in the low strings. The bass sinks from B flat to A and G | Hard cut to under water: pressure, bubbles, the mother's low call |
| 15–22.5 s | Breach | D minor lands. Horns carry the counter-line | Break of the surface at 15.0 s, body slap at 19.5 s on the beat, flukes under at 21.35 s |
| 22.5–28.5 s | Iris | Nearly silent, then the reply at 24.00, 24.75 and 26.25 s | Two-stroke heartbeat, close water |
| 28.5–36 s | The passing | F major ninth, then G, B flat and C, growing until 33 s. The count returns, and the solo violin looks down on the city | City hum, glass notes for the lights, calf answering high |
| 36–40.5 s | The second sea | D minor. Farewell at 37.50, 38.25 and 39.75 s | Lock opens at 39.2 s with a hiss of hydraulics. The bathysphere is off at 40.4 s |
| 40.5–51 s | The way down | The count, with only thin chords above it. The bass goes D, C sharp, C, B, B flat. Solo violin from 42 s. Scattered short strings, more of them as the city nears | Motor and rail joints. A relay and a bell for each depth plate at 43.35 and 46.15 s. Claws on stone from 47.1 s. The mother's low call from 48.7 s, the calf's answer from 51.3 s |
| 51–61.5 s | The city comes on | B flat minor, then D minor from 52.5 s. Violins and violas an octave apart, led by the solo violin, cellos from 58.5 s. The wave: a wash of noise from 56.3 s and low brass from 57 s, cresting at 58.5 s. The signal once in far horns from 57 s | Hum of the city from 52.4 s. The four names catch from 55.7 s. A submersible crosses from 55.6 s. The arm on the window, 59.1 to 60.7 s |
| 61.5–64.5 s | Title | The count stops at 63 s. Title chord at 63.0 s, D minor with an added ninth | The sign is hauled from 60 s, pours from 61.3 s, drips from 62.1 s and takes its weight at 63 s. The last drop lands at 64.02 s |
| 64.5–78 s | The bottle | One thin violin from 64.9 s, sinking from E to A over a thread of chords. The signal as a music box, an octave up, at 73.50, 74.25 and 75.75 s. B flat and C, then D from 75 s without a third | The surf, the air and the hum of the city sink over four seconds as the walls come in, from 65.5 to 69.5 s. A low glass ring swells with them, then a still room. The mother, outside the window, from 75.3 s |

## Voices

- **Signal:** two detuned horns whose upper partials open with loudness, an octave overtone, and one echo off the weather. Cue name `Signal`.
- **Mother:** a glide through three vocal resonances near 210–420 Hz, with breath and a slow roughness.
- **Calf:** a shorter, cleaner glide with a resonance near 760 Hz. The timbre differs, not only the pitch.
- **Count:** short, biting bows in the low strings, doubled an octave up, with a hollow struck note above them on every other beat. Cue name `Low strings count`.
- **Violin alone:** one player on one string, close to the ear. The pitch slides from note to note, and the vibrato starts only once a note has settled. Cue name `Violin alone`.
- **Strings awake:** 230 short, scattered notes high up, each sliding a little. Cue name `Strings awake`.
- **The wave:** a wash of noise and a low thump, with three low horns under it. Cue names `The wave`, `Low brass`.
- **Music box:** struck glass, an octave above the signal. Cue name `Music box`.
- **String theme:** seven violins and five violas that lean into each note from the last one. Cue names `Violins`, `Violas`, `Cellos`.
- **Strings:** two to five players per line, each with their own vibrato rate and slow pitch wander.
- **City:** transformer hum on D, filtered ventilation, and struck glass.

## Measured

`score.py` targets −16 LUFS integrated with a look-ahead limiter and prints loudness and peak on every run. `tests/test_film.py` checks loudness, peak, stereo width, clean ending, cue names and note times. It also checks the shape: the lone violin quiet but never lost, the wave and the climb to the title at least 6 dB louder, and the move back the quietest of the three.

## Still required

- [ ] Listen to the present score on headphones and on ordinary speakers. No such listening is recorded yet. Measurements cannot judge tone, balance or taste.
- [ ] Compare against the previous score on identical ranges.
- [ ] Record the owner's decision here.
