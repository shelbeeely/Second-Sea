# V2 Score Map

**Status:** implemented in `score.py`, measured, **not yet approved by ear**.
**Creative authority:** [Creative Direction V2](CREATIVE_DIRECTION_V2.md)

Everything is synthesised in NumPy and SciPy from fixed seeds. There are no samples, plug-ins, recordings or generated audio.

## Idea

There are three notes, A–D–E: a fourth, then a step. Only the whale sings them (A3, D4, E4). The light asks with three flashes and no sound, and flashes three times more as she leaves. The harmony withholds the third of D until the city comes on, where it arrives as D minor, and withholds it again in the last chord. It never turns to D major.

Until 2026-12-24 the lighthouse had the three notes first (A4, D5, E5), in two horns with an echo, and at the end as a music box, and one heard the clockwork that turns its lens. The owner asked for something else: "It's not feeling right anymore, swap it out for Lightning and thunder?" So thunder follows bolts that one can see. How far off a strike is decides how late its thunder comes, how bright it is and how much of the open sea answers it. The notes are hers alone now, and there is no horn under them.

On 2026-12-23 the owner asked for the cheerful brass tune on the way down to go, and for music in the mood of a reference recording supplied by the owner. Only general qualities were taken from it, such as pace, register and dynamics. Its melody, chords and sound were not used.

So nothing here has a tune to dance to. Low strings count time, two strokes to a beat and never a different length. Over them plays one solo violin, close enough to hear the bow. On the way down the bass sinks by half steps, D to B flat, one step to a bar of three beats. Short strings stir high in the dark, none of them together. When the city comes on, the violins climb slowly through A–D–E, the whale's own notes, to a high C. One great wave crests as the whole city lights up, at 43.5 s, and the theme comes to rest on the title chord. While the lens draws back there is a single thin violin note. After it the bottle is almost silent, with one tiny roll of thunder behind the glass.

The picture cuts between two worlds, so the sound does too. Each ambience exists above and below the water, and one curve (`UNDER`) decides which side the lens is on. From her eye to the night sea it goes through near silence: a heartbeat, then nothing, then surf, while the picture is dark. Shot 5 settles between them. The last shot puts both of them behind glass, over four seconds and without a cut.

## Map

80 bpm. One beat is 0.75 s, or 18 frames.

| Time | Shot | Music | Sound against picture |
|---|---|---|---|
| 0–6 s | Open water | An open fifth on D, then B flat. One quiet violin from 1.1 s, solo cello | Rain, wind, swell, buoy bell from the solver. Bolt at 3.65 s, thunder at 4.62 s |
| 6–10.5 s | The call | D, then C, strings alone. The lamp flashes at 6.75, 7.50 and 9.00 s, silently | Rain on glass. Thunder at 7.35 s, a dull roll, at 7.80 s with some crack, and at 9.04 s, a crack and a long roll |
| 10.5–15 s | Undertow | The count begins in the low strings. The bass sinks from B flat to A and G, and breaks off into the hush of the eye | Hard cut to under water, which swallows the thunder: pressure, bubbles, the mother's low call |
| 15–21 s | Iris | Nearly silent, then the whale's three notes at 16.50, 17.25 and 18.75 s, with no horn under them | Two-stroke heartbeat, close water. The lid closes from 20.25 s: heartbeat, near silence, then surf |
| 21–25.5 s | The second sea | D minor. The lamp's farewell at 22.5, 23.25 and 24.75 s, silently | Far thunder at 23.40, 24.35 and 26.15 s. Lock opens at 24.2 s with a hiss of hydraulics. The bathysphere is off at 25.4 s |
| 25.5–36.0 s | The way down | The count, with only thin chords above it. The bass goes D, C sharp, C, B, B flat. Solo violin from 27.0 s. Scattered short strings, more of them as the city nears | The motor of the bathysphere, whose pitch follows its speed and whose hull rings like metal, and bubbles. A relay and a bell for each depth plate at 27.75 and 29.95 s. Claws on stone from 30.4 s. The arm on the window, 30.7 to 32.1 s. FINLEY catches at 32.9 s. The mother's low call from 33.7 s, the calf's answer from 36.3 s |
| 36.0–46.5 s | The city comes on | B flat minor, then D minor from 37.5 s. Violins and violas an octave apart, led by the solo violin, cellos from 43.5 s. The wave: a wash of noise from 41.3 s and low brass from 42.0 s, cresting at 43.5 s | Hum of the city from 37.4 s. The other three names catch at 37.5, 38.25 and 39.0 s. A bell for each arch at 40.5, 41.25, 42.0 and 42.75 s: A, D, E and A. A second bathysphere runs by from 40.6 s. The hall of the station from 42.6 s, one far roll of thunder through the water at 42.70 s, the rim at 43.65 s, and the berth at 46.35 s |
| 46.5–49.5 s | Title | The count stops at 48.0 s. Title chord at 48.0 s, D minor with an added ninth | The sign is hauled from 45.0 s, pours from 46.3 s, drips from 47.1 s and takes its weight at 48.0 s. The last drop lands at 49.02 s |
| 49.5–63.0 s | The bottle | One thin violin from 49.9 s, sinking from E to A over a thread of chords. Then almost nothing: the lamp flashes at 58.5, 59.25 and 60.75 s, silently. B flat and C, then D from 60.0 s without a third | The surf, the air and the hum of the city sink over four seconds as the walls come in, from 51.3 s until the lens rests at 55.0 s. A low glass ring swells with them, then a still room. The mother, outside the window, from 60.3 s. One tiny roll of thunder at 60.95 s, behind the glass |

## Voices

- **Thunder:** a crack, a body and a long low roll. Near strikes have more of the first, far ones only the last. Cue name `Thunder`.
- **Mother:** a glide through three vocal resonances near 210–420 Hz, with breath and a slow roughness.
- **Calf:** a shorter, cleaner glide with a resonance near 760 Hz. The timbre differs, not only the pitch.
- **Count:** short, biting bows in the low strings, doubled an octave up, with a hollow struck note above them on every other beat. Cue name `Low strings count`.
- **Violin alone:** one player on one string, close to the ear. The pitch slides from note to note, and the vibrato starts only once a note has settled. Cue name `Violin alone`.
- **Strings awake:** 230 short, scattered notes high up, each sliding a little. Cue name `Strings awake`.
- **The wave:** a wash of noise and a low thump, with three low horns under it. Cue names `The wave`, `Low brass`.
- **Arches:** struck glass on the whale's three notes, high up, and the first of them again an octave higher. Cue name `Arches`.
- **String theme:** seven violins and five violas that lean into each note from the last one. Cue names `Violins`, `Violas`, `Cellos`.
- **Strings:** two to five players per line, each with their own vibrato rate and slow pitch wander.
- **City:** transformer hum on D, filtered ventilation, and struck glass.
- **Metal:** the bathysphere and the lock ring in the tones of a struck body, each of which fades at its own pace (modal synthesis).

## In the room

The film is mixed twice from the same sounds. The stereo mix is as described above. The second, `build/surround.wav`, is 5.1 and gives every sound a place of its own (`ROOM` and `FLOOR` in `score.py`):

- **In front:** the music, the bells and the voices that carry the story.
- **All round:** rain, waves, deep water and the hum of the city, with water of their own for the speakers behind. As the glass closes they draw off to the front, and a quiet room stays round the listener.
- **Behind:** the walls of the hall, and a good part of the whales' calls, the thunder and the great wave.
- **Subwoofer:** only what shakes the floor: thunder, heartbeat, the title chord, the whale, the arm on the window, the station.

Sounds move with what makes them, in both mixes, with a slight Doppler shift on the whales. Water and glass muffle a sound more the further off it is.

Folded down to two speakers it is the stereo mix again, within 2.5 dB in every second.

Every film has both mixes, and the viewer chooses. The second is also what a Pixel phone needs for Spatial Audio. The phone places the six channels round the head, so nothing is made for headphones beforehand.

## For one device

Two more mixes are made from `build/surround.wav`, for the [versions for a Samsung TV and a Pixel 10](../README.md#versions-for-a-samsung-tv-and-a-pixel-10). Both are stereo, 24 bits, 48 kHz. [PRODUCTION.md](../PRODUCTION.md#two-screens) says what is done to them.

- **Soundbar** (`soundbar.py`, `build/soundbar.wav`): for a bar 20 inches wide, about 8 feet away. Deep notes are heard through their harmonics, and the sound reaches beyond the ends of the bar.
- **Phone speakers** (`phone.py`, `build/phone.wav`): bass through harmonics, a limiter for the cracks of thunder, a wider picture that still folds to mono, and gentle compensation for two unequal speakers.

They suit the device they were made for and nothing else. Neither has been heard on it yet.

## Measured

`score.py` targets −16 LUFS integrated with a look-ahead limiter and prints loudness and peak on every run. `tests/test_film.py` checks loudness, peak, stereo width, clean ending, cue names and note times. In 5.1 it checks the same loudness, the six channels, the subwoofer, the fold-down and that the sea leaves the speakers behind. It also checks the shape: the lone violin quiet but never lost, the wave and the climb to the title at least 6 dB louder, and the move back the quietest of the three.

## Still required

- [ ] Listen to the thunder and to the whale's three notes without horns, in motion with the picture.
- [ ] Listen to the soundbar track on the bar and to the phone track on the phone. The test clips have both.
- [ ] Listen to the present score on headphones, on ordinary speakers and on a 5.1 system. No such listening is recorded yet. Measurements cannot judge tone, balance or taste.
- [ ] Compare against the previous score on identical ranges.
- [ ] Record the owner's decision here.
