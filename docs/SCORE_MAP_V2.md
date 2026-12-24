# V2 Score Map

**Status:** implemented in `score.py`, measured, **not yet approved by ear**.
**Creative authority:** [Creative Direction V2](CREATIVE_DIRECTION_V2.md)

Everything is synthesised in NumPy and SciPy from fixed seeds. There are no samples, plug-ins, recordings or generated audio.

## Idea

The signal is three notes, A–D–E: a fourth, then a step. The light asks (A4, D5, E5). The whale sings the same shape an octave lower (A3, D4, E4). The light says it once more as she leaves. The harmony withholds the third of D until the city comes on, where it arrives as D minor, and withholds it again in the last chord. It never turns to D major.

On 2026-12-23 the owner asked for the cheerful brass tune on the way down to go, and for music in the mood of a reference recording supplied by the owner. Only general qualities were taken from it, such as pace, register and dynamics. Its melody, chords and sound were not used.

So nothing here has a tune to dance to. Low strings count time, two strokes to a beat and never a different length. Over them plays one solo violin, close enough to hear the bow. On the way down the bass sinks by half steps, D to B flat, one step to a bar of three beats. Short strings stir high in the dark, none of them together. When the city comes on, the violins climb slowly through A–D–E, the light's own notes, to a high C. One great wave crests as the whole city lights up, at 43.5 s, and the theme comes to rest on the title chord. While the lens draws back there is a single thin violin note, then the music box.

The picture cuts between two worlds, so the sound does too. Each ambience exists above and below the water, and one curve (`UNDER`) decides which side the lens is on. Shot 5 settles between them. The last shot puts both of them behind glass, over four seconds and without a cut.

## Map

80 bpm. One beat is 0.75 s, or 18 frames.

| Time | Shot | Music | Sound against picture |
|---|---|---|---|
| 0–6 s | Open water | An open fifth on D, then B flat. One quiet violin from 1.1 s, solo cello | Rain, wind, swell, buoy bell from the solver, distant thunder |
| 6–10.5 s | The call | Signal in two horns at 6.75, 7.50 and 9.00 s | Rain on glass, optic drive, one detent per beat, shutter relay, thunder at 10.1 s |
| 10.5–15 s | Undertow | The count begins in the low strings. The bass sinks from B flat to A and G, and breaks off into the hush of the eye | Hard cut to under water: pressure, bubbles, the mother's low call |
| 15–21 s | Iris | Nearly silent, then the reply at 16.50, 17.25 and 18.75 s | Two-stroke heartbeat, close water |
| 21–25.5 s | The second sea | D minor. Farewell at 22.5, 23.25 and 24.75 s | Lock opens at 24.2 s with a hiss of hydraulics. The bathysphere is off at 25.4 s |
| 25.5–36.0 s | The way down | The count, with only thin chords above it. The bass goes D, C sharp, C, B, B flat. Solo violin from 27.0 s. Scattered short strings, more of them as the city nears | The motor of the bathysphere, whose pitch follows its speed, and bubbles. A relay and a bell for each depth plate at 27.75 and 29.95 s. Claws on stone from 30.4 s. The arm on the window, 30.7 to 32.1 s. FINLEY catches at 32.9 s. The mother's low call from 33.7 s, the calf's answer from 36.3 s |
| 36.0–46.5 s | The city comes on | B flat minor, then D minor from 37.5 s. Violins and violas an octave apart, led by the solo violin, cellos from 43.5 s. The wave: a wash of noise from 41.3 s and low brass from 42.0 s, cresting at 43.5 s. The signal once in far horns from 42.0 s | Hum of the city from 37.4 s. The other three names catch at 37.5, 38.25 and 39.0 s. A bell for each arch at 40.5, 41.25, 42.0 and 42.75 s: A, D, E and A. A second bathysphere runs by from 40.6 s. The hall of the station from 42.6 s, the rim at 43.65 s, and the berth at 46.35 s |
| 46.5–49.5 s | Title | The count stops at 48.0 s. Title chord at 48.0 s, D minor with an added ninth | The sign is hauled from 45.0 s, pours from 46.3 s, drips from 47.1 s and takes its weight at 48.0 s. The last drop lands at 49.02 s |
| 49.5–63.0 s | The bottle | One thin violin from 49.9 s, sinking from E to A over a thread of chords. The signal as a music box, an octave up, at 58.5, 59.25 and 60.75 s. B flat and C, then D from 60.0 s without a third | The surf, the air and the hum of the city sink over four seconds as the walls come in, from 51.3 s until the lens rests at 55.0 s. A low glass ring swells with them, then a still room. The mother, outside the window, from 60.3 s |

## Voices

- **Signal:** two detuned horns whose upper partials open with loudness, an octave overtone, and one echo off the weather. Cue name `Signal`.
- **Mother:** a glide through three vocal resonances near 210–420 Hz, with breath and a slow roughness.
- **Calf:** a shorter, cleaner glide with a resonance near 760 Hz. The timbre differs, not only the pitch.
- **Count:** short, biting bows in the low strings, doubled an octave up, with a hollow struck note above them on every other beat. Cue name `Low strings count`.
- **Violin alone:** one player on one string, close to the ear. The pitch slides from note to note, and the vibrato starts only once a note has settled. Cue name `Violin alone`.
- **Strings awake:** 230 short, scattered notes high up, each sliding a little. Cue name `Strings awake`.
- **The wave:** a wash of noise and a low thump, with three low horns under it. Cue names `The wave`, `Low brass`.
- **Arches:** struck glass on the signal's own three notes, high up, and the first of them again an octave higher. Cue name `Arches`.
- **Music box:** struck glass, an octave above the signal. Cue name `Music box`.
- **String theme:** seven violins and five violas that lean into each note from the last one. Cue names `Violins`, `Violas`, `Cellos`.
- **Strings:** two to five players per line, each with their own vibrato rate and slow pitch wander.
- **City:** transformer hum on D, filtered ventilation, and struck glass.

## In the room

The film is mixed twice from the same sounds. The stereo mix is as described above. The second, `build/surround.wav`, is 5.1 and gives every sound a place of its own (`ROOM` and `FLOOR` in `score.py`):

- **In front:** the music, the light, the bells and the voices that carry the story.
- **All round:** rain, waves, deep water and the hum of the city, with water of their own for the speakers behind. As the glass closes they draw off to the front, and a quiet room stays round the listener.
- **Behind:** echoes, the walls of the hall, and a good part of the whales' calls, the thunder and the great wave.
- **Subwoofer:** only what shakes the floor: thunder, heartbeat, the title chord, the whale, the arm on the window, the station.

Folded down to two speakers it is the stereo mix again, within 2.5 dB in every second.

Every film has both mixes, and the viewer chooses. The second is also what a Pixel phone needs for Spatial Audio. The phone places the six channels round the head, so nothing is made for headphones beforehand.

## Measured

`score.py` targets −16 LUFS integrated with a look-ahead limiter and prints loudness and peak on every run. `tests/test_film.py` checks loudness, peak, stereo width, clean ending, cue names and note times. In 5.1 it checks the same loudness, the six channels, the subwoofer, the fold-down and that the sea leaves the speakers behind. It also checks the shape: the lone violin quiet but never lost, the wave and the climb to the title at least 6 dB louder, and the move back the quietest of the three.

## Still required

- [ ] Listen to the present score on headphones, on ordinary speakers and on a 5.1 system. No such listening is recorded yet. Measurements cannot judge tone, balance or taste.
- [ ] Compare against the previous score on identical ranges.
- [ ] Record the owner's decision here.
