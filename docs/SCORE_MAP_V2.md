# V2 Score Map

**Status:** implemented in `score.py`, measured, **not yet approved by ear**.
**Creative authority:** [Creative Direction V2](CREATIVE_DIRECTION_V2.md)

Everything is synthesised in NumPy and SciPy from fixed seeds. There are no samples, plug-ins, recordings or generated audio.

## Idea

There are three notes, A–D–E: a fourth, then a step. Only the whale sings them (A3, D4, E4). She calls, the light answers with three flashes and no sound. The harmony withholds the third of D until the city comes on, where it arrives as D minor, and withholds it again in the last chord. It never turns to D major.

Until 2026-12-24 the lighthouse had the three notes first (A4, D5, E5), in two horns with an echo, and at the end as a music box, and one heard the clockwork that turns its lens. The owner asked for something else: "It's not feeling right anymore, swap it out for Lightning and thunder?" So thunder follows bolts that one can see. How far off a strike is decides how late its thunder comes, how bright it is and how much of the open sea answers it. The notes are hers alone now, and there is no horn under them.

On 2026-12-23 the owner asked for the cheerful brass tune on the way down to go, and for music in the mood of a reference recording supplied by the owner. Only general qualities were taken from it, such as pace, register and dynamics. Its melody, chords and sound were not used.

So nothing here has a tune to dance to. Low strings count time, two strokes to a beat and never a different length. Over them plays one solo violin, close enough to hear the bow. On the way down the bass sinks by half steps, D to B flat, one step to a bar of three beats. Short strings stir high in the dark, none of them together. When the city comes on, the violins climb slowly through A–D–E, the whale's own notes, to a high C. One great wave crests as the whole city lights up, at 43.5 s, and the theme comes to rest on the title chord. In the station there is a single thin violin note over a thread of chords.

The film waits 71 seconds at the lighthouse before the way down. There the score has a chord every ten beats, a cello now and then, the sea, the thunder going away and once a whale from far below. Nothing in it says how long it will take. `EDIT` in `score.py` gives that wait a stretch of the clock to itself (`HOLD`). The way down has 24 seconds of the story's clock and 72.3 in the film. Since 2026-12-28 every note and effect is composed at its real length: `ride()` reads the uneven pace from `shots/arrival.json`. Before that the finished 24 seconds were stretched, and it sounded like slow motion.

The picture cuts between two worlds, so the sound does too. Each ambience exists above and below the water, and one curve (`UNDER`) decides which side the lens is on. From her eye to the lamp the water opens into air as one becomes the other. Shot 4 settles between them.

## Map

80 bpm. One beat is 0.75 s, or 18 frames. On the way down the chords are about three times as long. The count keeps its pace. Times are those of the film.

| Time | Shot | Music | Sound against picture |
|---|---|---|---|
| 0–4.5 s | Undertow | Rises from nothing: an open fifth on D, then B flat and G. The count begins in the low strings | Under water: pressure, bubbles, the mother's low call. Over it a coarse brush from 0.8 s, stroke by stroke with the words. If the sign is asked for it is hauled up from 0.3 s, pours, drips and takes its weight with a bell at 2.2 s, and the brush begins at 2.5 s |
| 4.5–10.5 s | City below | Nearly silent, then the whale's three notes at 6.00, 6.75 and 8.25 s, with no horn under them. The last chord leans on what comes | Two-stroke heartbeat, close water. From 9.6 s the water opens into air and rain |
| 10.5–15 s | The call | D, then C, strings alone. The lamp flashes at 11.25, 12.00 and 13.50 s, silently | Rain on glass. Thunder at 11.85 s, a dull roll, at 12.30 s with some crack, and at 13.54 s, a crack and a long roll |
| 15–21 s | The second sea, the storm moves off | An open fifth on D, then B flat. One quiet violin from 16.1 s, solo cello | The roll goes on over the cut. Rain and wind die away, swell, buoy bell from the solver. Bolt at 18.65 s, thunder at 19.62 s |
| 0:21–1:32 | The wait | Open chords on D, B flat, G, A and C, one every 7.5 s, the last with the third. Solo cello between them | Surf and air, less rain. Far thunder at 0:23.4, 0:24.4, 0:26.2 and 0:42.7. Lock opens at 0:26 with a hiss of hydraulics, the bathysphere is off at 0:27.6, its motor dies away down the shaft. The mother calls from far below at 0:53 |
| 1:32–2:11 | The way down | The count, with only thin chords above it. The bass goes D, C sharp, C, B, B flat. Solo violin. Scattered short strings, more of them as the city nears | The motor of the bathysphere, whose pitch follows its speed and whose hull rings like metal, and bubbles. A relay and a bell for each depth plate. Claws on stone. The arm on the window. FINLEY catches. The mother's low call, the calf's answer |
| 2:11–2:35 | The city comes on | B flat minor, then D minor. Violins and violas an octave apart, led by the solo violin, then cellos. The wave: a wash of noise and low brass | Hum of the city. The other three names catch. A bell for each arch: A, D, E and A. A second bathysphere runs by. The hall of the station, the rim, and the berth |
| 2:35–2:44 | The craft is in | The count stops. Last chord at 2:38.5, D minor with an added ninth | Water, and the hum of the city |
| 2:44–2:58 | The lift | One thin violin, sinking from E to A over a thread of chords. B flat and C, then D without a third | Rams from 2:46.7, water off the hull, the berth at 2:57.5. The mother, outside, at 2:52. It fades with the picture |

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
- **All round:** rain, waves, deep water and the hum of the city, with water of their own for the speakers behind.
- **Behind:** the walls of the hall, and a good part of the whales' calls, the thunder and the great wave.
- **Subwoofer:** only what shakes the floor: thunder, heartbeat, the title chord, the whale, the arm on the window, the station.

Sounds move with what makes them, in both mixes, with a slight Doppler shift on the whales. Water and glass muffle a sound more the further off it is.

Folded down to two speakers it is the stereo mix again, within 2.5 dB in every second.

Every film has both mixes, and the viewer chooses. The second is also what a Pixel phone needs for Spatial Audio. The phone places the six channels round the head, so nothing is made for headphones beforehand.

## For one device

Two more mixes are made from `build/surround.wav`, for the [versions for a Samsung TV and a Pixel 10](DELIVERY.md#versions-for-a-samsung-tv-and-a-pixel-10). Both are stereo, 24 bits, 48 kHz. [PRODUCTION.md](../PRODUCTION.md#two-screens) says what is done to them.

- **Soundbar** (`soundbar.py`, `build/soundbar.wav`): for a bar 20 inches wide, about 8 feet away. Deep notes are heard through their harmonics, and the sound reaches beyond the ends of the bar.
- **Phone speakers** (`phone.py`, `build/phone.wav`): bass through harmonics, a limiter for the cracks of thunder, a wider picture that still folds to mono, and gentle compensation for two unequal speakers.

They suit the device they were made for and nothing else. Neither has been heard on it yet.

## Measured

`score.py` targets −16 LUFS integrated with a look-ahead limiter and prints loudness and peak on every run. `tests/test_film.py` checks loudness, peak, stereo width, clean ending, cue names and note times. In 5.1 it checks the same loudness, the six channels, the subwoofer, the fold-down and that the sea stays all round. It also checks the shape: the lone violin quiet but never lost, the wave and the climb to the title at least 6 dB louder, and the station quieter than either.

## Still required

- [ ] Listen to the thunder and to the whale's three notes without horns, in motion with the picture.
- [ ] Listen to the soundbar track on the bar and to the phone track on the phone. The test clips have both.
- [ ] Listen to the present score on headphones, on ordinary speakers and on a 5.1 system. No such listening is recorded yet. Measurements cannot judge tone, balance or taste.
- [ ] Compare against the previous score on identical ranges.
- [ ] Record the owner's decision here.
