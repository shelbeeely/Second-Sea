# Production notes

## Story and timing

See the [storyboard](docs/STORYBOARD.md) for the shots and review frames. The cue table uses the time of the film.

At 80 bpm each beat lasts 18 frames. Picture and both mixes, stereo and 5.1, share an origin at frame zero.

| Signal | Onsets in seconds | Frame indices | Sound |
| --- | --- | --- | --- |
| Whale | 6.00, 6.75, 8.25 | 144, 162, 198 | A3, D4, E4 |
| Lighthouse | 11.25, 12.00, 13.50 | 270, 288, 324 | Three silent flashes |
| Farewell | 22.50, 23.25, 24.75 | 540, 558, 594 | None: three flashes |

The optic turns one panel per beat, and a panel faces the lens exactly on each flash. The flash is the mechanism, not an overlay. Until 24 December 2026 the lighthouse had the notes as well, in horns and at the end as a music box. The owner asked for lightning and thunder instead. Now only the whale sings them.

The way down takes 21 seconds that were not in the story at first. The constant `RIDE` holds them in `src/core.h`, `film.py` and `score.py`. It has to stay a multiple of 1.5 s, so that the title still falls on a bar.

The clock runs in the order the scenes were made in, and the film takes pieces of it in another. `EDIT` in `src/core.h`, `film.py` and `score.py` says which: film frames 0–107 are clock frames 252–359 (the burning wreck), 108–251 are 540–683 (Jack over the city, then the eye), 252–359 are 144–251 (the lamp), and from 360 on the clock runs straight through from 720. Stretches that are in no piece are not in the film: at 15 s of the clock the whale once leapt out of the sea, and at 28.5 s a scene over the city stood there, whose whales have since moved into the descent. `onClock` and `film_time` go from the one to the other. The renderer, `film.py` and the Python tests count film frames. `Cut`, `Plate`, `src/storm.h` and the C++ tests count frames or seconds of the clock, and so do the times below, except in the table of the storm.

What the renderer calls film frames are 1,188 frames of the story at its own pace. The film dwells on the way down it. After its first 504 frames it waits 71 seconds at the lighthouse, while the lens sinks from frame 504 of the story to 612. Then it follows the bathysphere for 72.3 seconds, to frame 1187, and ends with 14 seconds of the lift. `shots/arrival.json` has the ride, `Shot::curve` in `director/main.cpp` the way the lens comes to rest, and `director/delivery.py` puts the parts together: 4,279 frames.

Three clocks follow from that:

- `Cut::t` is the story's. It drives the lens, the whale, the title and what the bathysphere passes.
- `Cut::now` is the time that really passes. Waves, clouds, rain, lightning, ice, weed and the turning lamp go by it, so they keep their own pace however long the film dwells. The baked sea is 44 seconds long. After that it goes round, with two seconds in which the end of it turns into its beginning (`Plate::swell`).
- `Cut::late` leaves the ride out and drives the title.

The music is described in [the score map](docs/SCORE_MAP_V2.md).

### The storm

Thunder follows the lightning. The times in this table are seconds of the film.

| Bolt at (frame) | What there is to see | Strength | Thunder at |
| --- | --- | --- | --- |
| 11.25 (270) | Behind the lamp, thin and soft | .45 | 11.85, a dull roll |
| 12.00 (288) | Nearer, with branches, beside the winged statue | .70 | 12.30, with some crack |
| 13.50 (324) | The big one. It strikes the winged statue and lights rain, stone and clouds | 1.15 | 13.54, a crack, then a roll that carries over the cut to the open sea |
| 18.65 (448) | A forked bolt far out over the sea, mirrored in the water | .62 | 19.62 |
| 22.50 (540) | A small bolt on the horizon | .30 | 23.40 |
| 23.25 (558) | A smaller one | .22 | 24.35 |
| 24.75 (594) | Only a glow in the cloud | .14 | 26.15 |
| 42.00 (1008) | A flicker on the horizon, above the water line | .10 | 42.70, one far roll through the water |

A bolt grows down in 1/24 s, flashes, flickers once more on the same path and fades over a quarter of a second. The limit is three flashes in any one second, with the lamp and the second flicker counted. Two pairs of strikes stand only 0.75 s apart, 11.25 and 12.00 s and 22.50 and 23.25 s, so there the flicker has to stay too faint to count. `STORM` in `src/storm.h` and `STRIKES` in `score.py` hold the same strikes, in seconds of `Cut::now`.

## How a frame is made

1. `Cut` in `src/cut.h` turns a moment into a shot, camera, poses, weather and cue envelopes. Nothing is carried over from the previous frame, so any frame can be rendered alone, in any order, on any number of threads. Tests check this. A moment need not be one of the 24 in a second: `--rate` draws true pictures between them, with the sea interpolated smoothly and each drop moved along its own path.
2. `src/model.h` builds the lighthouse, guardian, optic, lock, bathysphere, rock and city as meshes. `src/rapture.h` says what stands where, after the owner's map ([why](docs/RAPTURE_MAP.md)), and `src/landmarks.h` builds those places, their stops and the galleries of glass. `src/entrance.h` builds the arches, the round way in and the station behind it, with the lounge, tunnel, waiting room and Atrium beside it. `src/sights.h` adds what there is to see on the way down: depth plates, crabs, a diver, an arm, weed, a statue (its figure is JlJ's, in `src/colossus.h`), four names in neon and three more bathyspheres. `src/dive.h` works out from the clock where the bathysphere is, how it leans and where its searchlight points. `src/trace.h` traces them through a tree of bounding boxes, eight at a time. `src/solid.h` shades stone, bronze, glass and sea growth, and lights them from the lamp, the sky and the city.
3. `src/volume.h` is the storm as a body of air over the lighthouse: a closed deck some 640 m up, torn scraps under it, rain, and an opening to the north where the heads of far clouds stand in paler light. It drifts with the wind, has one place for every camera, and is lit by the moon, by the open sky and by each bolt from where that bolt is. `src/sky.h` looks into it through the lens and draws the moon behind it. `src/bolt.h` computes the lightning: a jagged channel with finer and finer branches. Clouds veil it, the tower stands in front of it, the sea mirrors it, and its light falls on everything around. Only the strike at 13.50 s comes forward to the statue. Rain and spray shine where a bolt or the beam meets them.
4. `src/sea.h` marches a view ray against the simulated wave height field, reflects the frame already drawn and adds whitecaps and foam. `src/chop.h` lays the short, steep waves of the wind over that field. It works them out from the time alone, so they are not baked.
5. `src/abyss.h` draws everything seen from under water: the moving surface overhead, the murk around the city with its pools of light and searchlights, the haze in which its silhouettes step back one behind the other, shafts, plankton, a shoal and the water line that crosses the lens.
6. The crash renderer draws the swimmer, wreckage and shoal against the city. At frame 252 the camera cuts directly to the wide storm. The mother and calf use the posed meshes in `src/cetacean.h` later in the city.
7. `src/sign.h` casts the owner's logo as metal and `src/title.h` hauls it out of the water.
8. `director/` draws the wait, the ride and the lift with the same renderer. It moves the bathysphere, the doors of the lock and the squid along the ride, and `src/descent.h` holds the city under the water line.
9. `src/optics.h` adds bloom, vignette, a highlight shoulder, grain and fades. FFmpeg downsamples, hashes each RGB frame and encodes BT.709 H.264 with stereo AAC. See [Two screens](#two-screens) for HDR targets.
10. `score.py` places every sound twice, in the stereo mix and in a room of five speakers and a subwoofer. Sounds move with what makes them. Water and glass muffle more with distance, and the bathysphere and the lock ring like metal. `deliver.py` puts the second beside the first in every `.mp4`, as AAC 5.1, for the viewer to choose, and `all` in an `.mkv` as well, as Dolby Digital 5.1 and as DTS 5.0. Stereo is the track that is on. The other also serves Spatial Audio: Android makes a room only of more than two channels that it decodes itself, and AAC is the one 5.1 that every phone has to decode.

## Two screens

The following notes describe the target pipeline for the Samsung TV and Pixel 10. See [delivery](docs/DELIVERY.md#versions-for-a-samsung-tv-and-a-pixel-10) for available presets and playback checks.

- **Grade.** The [visual bible](docs/VISUAL_BIBLE.md#scene-grades) gives scene brightness targets. The renderer on main rejects `--grade`. The current Pixel encoder uses static HDR10 metadata.
- **Near black.** Fine grain goes into the 10-bit signal, and the encoder gives dark areas more data. A test counts the steps in a dark gradient after encoding, so that nothing bands or is crushed.
- **Frame.** The TV version is drawn at 3840 × 1632. Twelve lines go at the top and at the bottom, and the rest lies on a black frame of 3840 × 2160. The phone version is delivered at 2424 × 1080. At 24 fps it is drawn at twice that, 4848 × 2160, and at 60 fps at one and a half times, 3636 × 1620. That is 56% of the pixels in each picture, and two and a half times as many pictures. For the phone the camera itself opens by about 2.4% at the top and at the bottom, round the same centre. Glow, metal and mirrored highlights are a little stronger there. Lettering keeps clear of the rounded corners and of the camera hole in the middle of the short side.
- **Motion.** Several moments of the open 180° shutter are averaged, never across a cut. Rain already has a trail and is not blurred twice.
- **Sound for the soundbar.** `soundbar.py` makes it from the 5.1 mix. It fades below 45 Hz, gives 2 dB at 80 to 120 Hz, takes 2 dB at 200 to 400 Hz, gives 1.5 dB at 2 to 4 kHz and is soft above 15 kHz. Deep notes are heard through their harmonics, at two, three and four times the pitch. Surround comes from crosstalk cancellation for a bar 20 inches wide at 2.5 m.
- **Sound for the phone's speakers.** `phone.py` makes it from the 5.1 mix as well. Bass is heard through harmonics the small speakers can play. A limiter that looks ahead protects the cracks of thunder. The stereo picture is wider, but loses no more than 1 dB when it is folded to mono. The two unequal speakers get gentle compensation. Nobody has measured the phone, so the test clip plays one passage with it and without.
- **Packing.** [deliver.py](deliver.py) assembles the rendered parts. See the [workflow](.github/workflows/render.yml) for job limits and retries.

Some numbers are not the ones the owner first asked for:

- **50 Mbps at the peak for the TV,** not 50 to 70 on average. Samsung's table for 2026 gives 50 Mbps for HEVC on its lowest UHD tier. The one for 2025 was not readable. The model may allow more.
- **AAC beside FLAC on the TV.** FLAC is missing from Samsung's lists of sound in video files. The test clip decides which comes first. DTS is left out, because Samsung says that its TVs of 2025 and 2026 do not play it.
- **HEVC and not AV1 on the phone,** so that both versions share one tested encoder.
- **VLC has to prove itself.** There are reports, some of them old, of VLC on Android turning HDR into ordinary video. The test clip shows it at once.
- **2,000 nits is what the file asks for.** Google lists 2,000 nits for HDR on the Pixel 10. The phone reaches that only in small areas, and lowers it with the brightness setting and with heat.

Nobody here has tried the files on the TV, the soundbar or the phone.

## What makes it fast

- Noise, exponentials, the murk and the whale's skin are computed eight values at a time with plain compiler vector types in `src/core.h`. Each lane does the same operations in the same order as the simple version, so the result is the same with AVX2, SSE2 or on ARM. `tests/lanes.cpp` checks this.
- Rays test eight boxes or eight triangles at once. The simple two-way tree is kept as the reference, and the few rays that meet a tie are walked again through it. The two can still disagree by a pixel or so on the distant lighthouse, where surfaces cross and rounding decides which is nearer.
- The fine noise lattice is a hash of its position, computed on the spot instead of being fetched from a four-megabyte table.
- The sea is marched only from the height of its tallest wave down.
- Each shot builds only the geometry it shows. The city has a million triangles and appears in three shots.
- Each core takes the next frame as soon as it is free. Frames leave in order. `JOBS` limits the cores, and the renderer lowers the number itself if memory is short.
- `deliver.py` can split the film into contiguous parts of equal work of twenty minutes or less. `--plan` first times every 40th frame on the machine it runs on, with the camera that was asked for, and gives every part three times as long as it should need. Parts are kept lossless and encoded together in one pass, so a join leaves no mark in the picture. The checksum of every joined frame is compared with the one its part recorded.

All parts of one film must come from the same bake. Blender's ocean differs in the last bit from run to run, so parts baked separately would not match where they meet.

## What is approximated

- The whale is keyframed. Her wake is art-directed. This is not a coupled whale and fluid simulation.
- Reflections in the sea reuse the pixels already in the frame, so anything outside the frame is missing from them.
- Light under water is an analytic field marched in eleven steps. It does not cast true shadows.
- The lighthouse beam in the wide shots is art-directed. It is not linked to the angle of the traced optic.
- A bolt is drawn, not simulated as a discharge. Thunder comes sooner after most bolts than it would over the distance in the picture.
- The glow on the whale at 10.5 to 15 s comes from a city that is not drawn there. It is a light, and the water below has a haze to match.
- The sky and the lens blur behind the guardian are layered plates.
- Everything is to one scale, ten units to a metre, in every scene: the doors of the lighthouse are 3.1 m high and the men beside it 4.6 m to their hands, the bathysphere 4.8 m across, the whale 30 m long.
- Frames 0–107 use the [burning slick](src/slick.h). A 384 × 96 vertical fluid slice runs at 36 Hz with three seconds of lead-in. Hot gas rises from six fuel pools. A pressure solve redistributes velocity as wind carries cooling soot away. The renderer interpolates heat and soot at each exposure time, including native 60 and VFR. The 11.5 MiB timeline lives in memory once per process, so workers can sample frames in any order without a bake file.
- [Crash lighting](src/crash.h) uses the same field for direct flame and broken reflections, with displacement from the baked ocean. Sparks follow short curved paths. Smoke is a single layer and cannot wrap around the wreck in depth. The underwater shot keeps its own fading firelight.
- The surface is in `src/lighthouse.h` (ice and spray), `src/sky.h` (the grey day) and `src/model.h` (`floes()`, `afloat()`, `bergs()`). `KNOCK` there and in `score.py` is the moment a berg touches the tower.
- The bathysphere follows a smooth path worked out beforehand (`Track::way`), and drifts and leans about it. Nothing on the screen carries it. Its searchlight lights the rock and the crabs without casting shadows from them.
- The plates, crabs, diver, arm, arches and stops are larger than life, so that they can be seen from this far away.
- The owner's logo page solves the water on its letters step by step. Here every frame has to stand alone, so the running film and the drips are worked out from the clock instead. They look alike but do not follow the same drops.

## What the library solvers do

Two scripts start Blender with factory settings and export little-endian float arrays.

| Generated data | Producer | Representation |
| --- | --- | --- |
| Wave cache | Blender Ocean, Phillips spectrum | 256 × 256 periodic samples of normal X, normal Y and height on a 58 m tile |
| Rain | Blender Newtonian particle emitter, RK4 | Position, velocity and radius after a two-second lead-in |
| Bell buoy | Blender rigid-body world using [Bullet](https://github.com/bulletphysics/bullet3) | Ocean-driven anchor, ballasted body, two hinge constraints and a separate clapper |

`film.py` rebuilds the solver caches when a solver file or the Blender version changes. For a completely clean run, move the ignored `build/` directory aside and run `make test`. A change to which frames need water also needs matching edits to the bake ranges in `physics.py` and `film.py`.

## Checks

`make test` covers staging, timing, determinism, exposure steps, the two-colour split, the title reveal and hold, the casting, lift and framing of the title sign, the way down from the dock to the station, the city against the map, the joins between story, wait and ride, that every name in lights can be read, that no whale comes near the surface, the disclaimer in every copy, every shot at small sizes, the solvers, loudness, the 5.1 mix, the two sound tracks to choose from, the films for a home cinema, muxing, the split into parts, one storm for picture and sound, and the fast arithmetic and ray tracing against their simple versions. The new light, sound and versions for two screens bring tests of their own in `tests/`: among them every target of the grade, the steps in a dark gradient after encoding, and every value in the table of versions. The measurements for the current master, and everything not yet verified, are in the [review log](docs/REVIEW_LOG.md).
