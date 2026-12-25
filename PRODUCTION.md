# Production notes

## Story and timing

It begins under water. A whale rises towards a light, and the glow of a city comes up from below and lies on her belly. The lights of that city show in her eye. She sings three notes, her iris lights up, the lens goes into it, and it is the lamp of a lighthouse. The lamp flashes three times into a storm, without a sound, and lightning stands behind it. The strongest bolt strikes the winged statue that carries the lamp. Its thunder rolls out over the open sea. There the storm moves off and the moon comes out, while the lens drifts and sinks until the water line divides the frame. A lock opens in the rock under the tower, the first dock of the Rapture Metro, and a bathysphere swims out and down: the light was never only a warning to ships. The lens stays where it is, outside, and watches the whole way down. It is dark. A searchlight slides over the rock, two depth plates light up, crabs shift in the beam, an arm feels across the window, and the whale goes by behind with her calf. The city shines faintly below from the first frame, and once the ball is out past the rock it comes up to its full light. The ball crosses the roofs, looks the great statue in the face, and goes in under four arches that light up one after another. The title rises and stays. Then the lens starts to draw back, and rests close enough to read what it has left. Nothing cuts, and no flash hides the join: the same sea keeps moving in the same frame, and walls of glass come in from its edges and close round it. All of it, sign and city too, is standing in an Art Deco bottle in a quiet room close to Jones Beach, New York. Something very large goes by outside the window.

At 80 bpm each beat lasts 18 frames. Picture and both mixes, stereo and 5.1, share an origin at frame zero.

| Signal | Onsets in seconds | Frame indices | Sound |
| --- | --- | --- | --- |
| Lighthouse | 6.75, 7.50, 9.00 | 162, 180, 216 | None: three flashes |
| Whale | 16.50, 17.25, 18.75 | 396, 414, 450 | A3, D4, E4 |
| Farewell | 22.50, 23.25, 24.75 | 540, 558, 594 | None: three flashes |
| In the bottle | 58.50, 59.25, 60.75 | 1404, 1422, 1458 | None: three flashes |

The optic turns one panel per beat, and a panel faces the lens exactly on each flash. The flash is the mechanism, not an overlay. Until 24 December 2026 the lighthouse had the notes as well, in horns and at the end as a music box. The owner asked for lightning and thunder instead. Now only the whale sings them.

The way down takes 21 seconds that were not in the film before, and the last move is drawn out by six. Two constants, `RIDE` and `DRAW`, hold them in `src/core.h`, `film.py` and `score.py`. `RIDE` has to stay a multiple of 1.5 s, so that the title still falls on a bar.

The clock runs in the order the scenes were made in, and the film takes pieces of it in another. `EDIT` in `src/core.h`, `film.py` and `score.py` says which: film frames 0–107 are clock frames 252–359 (the whale), 108–251 are 540–683 (her eye), 252–359 are 144–251 (the lamp), and from 360 on the clock runs straight through from 720. Stretches that are in no piece are not in the film: at 15 s of the clock the whale once leapt out of the sea, and at 28.5 s a scene over the city stood there, whose whales have since moved into the descent. `onClock` and `film_time` go from the one to the other. The renderer, `film.py` and the Python tests count film frames. `Cut`, `Plate`, `src/storm.h` and the C++ tests count frames or seconds of the clock, and so do the times below, except in the table of the storm.

Four clocks follow from that:

- `Cut::t` is the film's own. It drives the sea, the snow, the whale and the bathysphere. Inside the bottle `Pull::still` takes its place: it runs down from 68.2 s and stands from `CLOSE` on.
- `Cut::late` leaves the ride out and drives the title.
- `Pull::clock` is the time of the closing walls. It runs at half pace (`PACE`), while the lamp keeps its natural pace. The walls, the refraction and the change to the traced inside hang on it. The lens itself goes by `Cut::late`: it draws back from 64.5 s, rests close from `CLOSE` to `LEAVE` (70.0 to 72.2 s) and has all of the bottle in the frame from `WHOLE` (75.7 s).
- `Cut::close` leaves out both and drives the last seconds: the fade at 77.1 s and the lamp that goes out last.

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

There is no bolt and no thunder in the bottle. There only the lamp moves.

A bolt grows down in 1/24 s, flashes, flickers once more on the same path and fades over a quarter of a second. The limit is three flashes in any one second, with the lamp and the second flicker counted. Two pairs of strikes stand only 0.75 s apart, 11.25 and 12.00 s and 22.50 and 23.25 s, so there the flicker has to stay too faint to count. `STORM` in `src/storm.h` and `STRIKES` in `score.py` hold the same strikes, in seconds of the clock.

## How a frame is made

1. `Cut` in `src/cut.h` turns a moment into a shot, camera, poses, weather and cue envelopes. Nothing is carried over from the previous frame, so any frame can be rendered alone, in any order, on any number of threads. Tests check this. A moment need not be one of the 24 in a second: `--rate` draws true pictures between them, with the sea interpolated smoothly and each drop moved along its own path.
2. `src/model.h` builds the lighthouse, guardian, optic, lock, bathysphere, rock and city as meshes. `src/rapture.h` says what stands where, after the owner's map ([why](docs/RAPTURE_MAP.md)), and `src/landmarks.h` builds those places, their stops and the galleries of glass. `src/entrance.h` builds the arches, the round way in and the station behind it, with the lounge, tunnel, waiting room and Atrium beside it. `src/sights.h` adds what there is to see on the way down: depth plates, crabs, a diver, an arm, weed, a statue (its figure is JlJ's, in `src/colossus.h`), four names in neon and three more bathyspheres. `src/dive.h` works out from the clock where the bathysphere is, how it leans and where its searchlight points. `src/trace.h` traces them through a tree of bounding boxes, eight at a time. `src/solid.h` shades stone, bronze, glass and sea growth, and lights them from the lamp, the sky and the city.
3. `src/volume.h` integrates a synthetic cloud field once. `src/sky.h` lights it and draws the winter sun and the light that slants through the cloud. `src/bolt.h` computes the lightning: a jagged channel with finer and finer branches. Clouds veil it, the tower stands in front of it, the sea mirrors it, and its light falls on everything around. Only the strike at 13.50 s comes forward to the statue. Rain and spray shine where a bolt or the beam meets them.
4. `src/sea.h` marches a view ray against the simulated wave height field, reflects the frame already drawn and adds whitecaps and foam.
5. `src/abyss.h` draws everything seen from under water: the moving surface overhead, the murk around the city with its pools of light and searchlights, the haze in which its silhouettes step back one behind the other, shafts, plankton, a shoal and the water line that crosses the lens.
6. `src/cetacean.h` bends a sculpted body along a moving spine, poses it in three dimensions and rasterises it with a depth buffer. `Cut::glow` lights her belly green, with a little amber, as she rises. The close shot adds a lid, an iris and a curved reflection of the city. At the end of it the lens goes into the iris, which turns into the lamp's own glass (`Cut::turning`). Under a small flash (`Plate::kindle`) `Plate::becomes` changes what is round it, in linear light, before any bloom.
7. `src/sign.h` casts the owner's logo as metal and `src/title.h` hauls it out of the water. It sinks again before the inside of the bottle is traced.
8. `src/bottle.h` puts the same tower, city and bathysphere into one scene measured in centimetres. A ray bends into the glass, through it, into air or water, and out of the far side to the room, the desk and the window. The bottle is 32.5 cm tall. Everything else is a ratio of that (`src/flask.h`): a third as wide, walls of 0.015 and a foot of 0.06 of the height. Under the city stands the south face of its mountain (`src/seamount.h`). The last shot opens on the sea of the one before it, still running, seen through walls that are as clear as air and wider than the frame. As they close in they start to bend light. They enter the frame at 65.8 s, and between 67.1 and 68.9 s the traced inside of the bottle takes the place of the running sea. Twice the lens rests, close at the glass and with all of it in the frame (`Pull::rest`). Then nothing in the bottle moves but the lamp, so one flat picture is drawn and used again, and only the pixels that see the lamp or its light are traced anew. `build/bottle still` checks that this is the same to the last bit. `Pull` in `src/cut.h` lays the move out in the picture and works out from it how large the tower and the city have to stand in the glass.
9. `src/optics.h` adds bloom, vignette, a highlight shoulder, grain and fades. FFmpeg downsamples, hashes each RGB frame and encodes BT.709 H.264 with stereo AAC. With `--grade` the picture leaves before the curve for eight bits, through `src/grade.h`: see [Two screens](#two-screens).
10. `score.py` places every sound twice, in the stereo mix and in a room of five speakers and a subwoofer. Sounds move with what makes them. Water and glass muffle more with distance, and the bathysphere and the lock ring like metal. `deliver.py` puts the second beside the first in every `.mp4`, as AAC 5.1, for the viewer to choose, and `all` in an `.mkv` as well, as Dolby Digital 5.1 and as DTS 5.0. Stereo is the track that is on. The other also serves Spatial Audio: Android makes a room only of more than two channels that it decodes itself, and AAC is the one 5.1 that every phone has to decode.

## Two screens

The 720p film is made for any screen. Two more versions are made for the owner's own, a Samsung 55" Crystal UHD with an onn 20" soundbar and a Pixel 10. The [README](README.md#versions-for-a-samsung-tv-and-a-pixel-10) has the table of both, how each preset is started and how to play the files.

- **Grade.** Every scene has its own exposure, black level, contrast, highlights and colour for each screen, in `src/grade.h`. Cuts switch at once. Inside a continuous shot the grade glides over one second. The scenes are still computed in the 32-bit space in which every colour was chosen. ACEScg is used for the grade alone. The targets in nits are in the [Visual Bible](docs/VISUAL_BIBLE.md#scene-grades), and a test holds each of them to within 15%.
- **Near black.** Fine grain goes into the 10-bit signal, and the encoder gives dark areas more data. A test counts the steps in a dark gradient after encoding, so that nothing bands or is crushed.
- **Frame.** The TV version is drawn at 3840 × 1632. Twelve lines go at the top and at the bottom, and the rest lies on a black frame of 3840 × 2160. The phone version is delivered at 2424 × 1080. At 24 fps it is drawn at twice that, 4848 × 2160, and at 60 fps at one and a half times, 3636 × 1620. That is 56% of the pixels in each picture, and two and a half times as many pictures. For the phone the camera itself opens by about 2.4% at the top and at the bottom, round the same centre. Glow, metal and mirrored highlights are a little stronger there. Lettering keeps clear of the rounded corners and of the camera hole in the middle of the short side.
- **Motion.** Several moments of the open 180° shutter are averaged, never across a cut. Rain already has a trail and is not blurred twice.
- **Sound for the soundbar.** `soundbar.py` makes it from the 5.1 mix. It fades below 45 Hz, gives 2 dB at 80 to 120 Hz, takes 2 dB at 200 to 400 Hz, gives 1.5 dB at 2 to 4 kHz and is soft above 15 kHz. Deep notes are heard through their harmonics, at two, three and four times the pitch. Surround comes from crosstalk cancellation for a bar 20 inches wide at 2.5 m.
- **Sound for the phone's speakers.** `phone.py` makes it from the 5.1 mix as well. Bass is heard through harmonics the small speakers can play. A limiter that looks ahead protects the cracks of thunder. The stereo picture is wider, but loses no more than 1 dB when it is folded to mono. The two unequal speakers get gentle compensation. Nobody has measured the phone, so the test clip plays one passage with it and without.
- **Packing.** `deliver.py` has the presets. The large ones are split into many small parts, and up to 20 machines take one after another. A part that fails can be repeated alone. Each machine encodes its own part, because lossless parts in 4K and HDR could overfill the one that packs. `hdr10plus_tool`, at a pinned version, adds HDR10+ to the second copies of the test clips. Every value in the table is read back from the finished file.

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
- The bottle is a distance field with flat walls and cut corners (`src/flask.h`), which a ray walks through in a few steps, and each pixel of that shot takes three samples. Only pixels where they disagree take six more.
- Each core takes the next frame as soon as it is free. Frames leave in order. `JOBS` limits the cores, and the renderer lowers the number itself if memory is short.
- `deliver.py` can split the film into contiguous parts of equal work, using the costs measured in `film.py`. Parts are kept lossless and encoded together in one pass, so a join leaves no mark in the picture. The checksum of every joined frame is compared with the one its part recorded.

All parts of one film must come from the same bake. Blender's ocean differs in the last bit from run to run, so parts baked separately would not match where they meet.

## What is approximated

- The whale is keyframed. Her wake is art-directed. This is not a coupled whale and fluid simulation.
- Reflections in the sea reuse the pixels already in the frame, so anything outside the frame is missing from them.
- Light under water is an analytic field marched in eleven steps. It does not cast true shadows.
- The lighthouse beam in the wide shots is art-directed. It is not linked to the angle of the traced optic.
- A bolt is drawn, not simulated as a discharge. Thunder comes sooner after most bolts than it would over the distance in the picture.
- The glow on the whale at 10.5 to 15 s comes from a city that is not drawn there. It is a light, and the water below has a haze to match.
- The sky and the lens blur behind the guardian are layered plates.
- There is no sun, no whale and no sign in the bottle, at the owner's request. The clouds have closed over the sun before the walls come in, the whales are gone in the haze, and the sign has sunk. The bottle holds a thin night of its own, which hides the room until the glass has closed.
- Everything is to one scale, ten units to a metre, in every scene: the round door of the lighthouse is 2.5 m across and the men beside it 4.6 m to their hands, the bathysphere 4.8 m across, the whale 30 m long. In the last shot tower and city grow smaller together, by one and the same factor (`Pull` in `src/cut.h`).
- The surface is in `src/lighthouse.h` (ice and ships, spray), `src/sky.h` (the grey day) and `src/model.h` (`floes()`, `afloat()`, `shipping()`). `KNOCK` there and in `score.py` is the moment a berg touches the tower.
- The bathysphere follows a smooth path worked out beforehand (`Track::way`), and drifts and leans about it. Nothing on the screen carries it. In the bottle it lies at its berth, out of sight. Its searchlight lights the rock and the crabs without casting shadows from them.
- The ridge the city stands on has been narrowed for the bottle: its sides are cut where the glass is, and only the south face is built.
- The plates, crabs, diver, arm, arches and stops are larger than life, so that they can be seen from this far away.
- Light does not focus through the glass onto the desk. The green and gold spill there is painted by formula.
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

`make test` covers staging, timing, determinism, exposure steps, the two-colour split, the title reveal and hold, the casting, lift and framing of the title sign, the way down from the dock to the station, the city against the map, the proportions of the bottle, what fits inside it and can be read in it, the unbroken join and the one move back from it, that every name in lights can be read, that no whale comes near the surface, the disclaimer in every copy, every shot at small sizes, the solvers, loudness, the 5.1 mix, the two sound tracks to choose from, the films for a home cinema, muxing, the split into parts, one storm for picture and sound, and the fast arithmetic and ray tracing against their simple versions. The new light, sound and versions for two screens bring tests of their own in `tests/`: among them every target of the grade, the steps in a dark gradient after encoding, and every value in the table of versions. The measurements for the current master, and everything not yet verified, are in the [review log](docs/REVIEW_LOG.md).
