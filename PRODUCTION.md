# Production notes

## Story and timing

A three-note signal passes between a lighthouse and a whale. She rises towards it, stays under water and answers, and the lights of a city show in her eye. The lens goes back above the surface and sinks until the water line divides the frame. A lock opens in the rock under the tower, the first dock of the Rapture Metro, and a bathysphere swims out and down: the light was never only a warning to ships. The lens stays where it is, outside, and watches the whole way down. It is dark. A searchlight slides over the rock, two depth plates light up, crabs shift in the beam, an arm feels across the window, and the whale goes by behind with her calf. The city shines faintly below from the first frame, and once the ball is out past the rock it comes up to its full light. The ball crosses the roofs, looks the great statue in the face, and goes in under four arches that light up one after another. The title rises and stays. Then the lens starts to draw back, and rests close enough to read what it has left. Nothing cuts and nothing flashes: the same sea keeps moving in the same frame, and walls of glass come in from its edges and close round it. All of it, sign and city too, is standing in an Art Deco bottle in a quiet room close to Jones Beach, New York. Something very large goes by outside the window.

At 80 bpm each beat lasts 18 frames. Picture and both mixes, stereo and 5.1, share an origin at frame zero.

| Signal | Note onsets in seconds | Frame indices | Pitches |
| --- | --- | --- | --- |
| Lighthouse | 6.75, 7.50, 9.00 | 162, 180, 216 | A4, D5, E5 |
| Whale | 16.50, 17.25, 18.75 | 396, 414, 450 | A3, D4, E4 |
| Farewell | 22.50, 23.25, 24.75 | 540, 558, 594 | A4, D5, E5 |
| In the bottle | 58.50, 59.25, 60.75 | 1404, 1422, 1458 | A5, D6, E6 |

The optic turns one panel per beat, and a panel faces the lens exactly on each note. The flash is the mechanism, not an overlay.

The way down takes 21 seconds that were not in the film before, and the last move is drawn out by six. Two constants, `RIDE` and `DRAW`, hold them in `src/core.h`, `film.py` and `score.py`. `RIDE` has to stay a multiple of 1.5 s, so that the title still falls on a bar.

The film also skips 7.5 seconds of its own clock, twice. At 15 s the whale once leapt out of the sea, and at 28.5 s a scene over the city stood there, whose whales have since moved into the descent. `GAPS` and `SKIPPED` in `src/core.h` say where and how much. Film frames 0–359 are the same on both; from 360 on the clock is 180 frames ahead, and from 504 on 360 frames. The renderer, `film.py` and the Python tests count film frames. `Cut`, `Plate` and the C++ tests count frames of the clock, and so do the times below.

Four clocks follow from that:

- `Cut::t` is the film's own. It drives the sea, the snow, the whale and the bathysphere, and the same things inside the bottle.
- `Cut::late` leaves the ride out and drives the title.
- `Pull::clock` is the time of the closing walls. It runs at half pace (`PACE`), while waves, whales and lamp keep their natural pace. The walls, the refraction and the change to the traced inside hang on it. The lens itself goes by `Cut::late`: it draws back from 64.5 s, rests close from `CLOSE` to `LEAVE` (70.0 to 72.2 s) and has all of the bottle in the frame from `WHOLE` (75.7 s).
- `Cut::close` leaves out both and drives the last seconds: the fade at 77.1 s and the lamp that goes out last.

The music is described in [the score map](docs/SCORE_MAP_V2.md).

## How a frame is made

1. `Cut` in `src/cut.h` turns an integer frame into a shot, camera, poses, weather and cue envelopes. Nothing is carried over from the previous frame, so any frame can be rendered alone, in any order, on any number of threads. Tests check this.
2. `src/model.h` builds the lighthouse, guardian, optic, lock, bathysphere, rock and city as meshes. `src/rapture.h` says what stands where, after the owner's map ([why](docs/RAPTURE_MAP.md)), and `src/landmarks.h` builds those places, their stops and the galleries of glass. `src/entrance.h` builds the arches, the round way in and the station behind it, with the lounge, tunnel, waiting room and Atrium beside it. `src/sights.h` adds what there is to see on the way down: depth plates, crabs, a diver, an arm, weed, a statue (its figure is JlJ's, in `src/colossus.h`), four names in neon and three more bathyspheres. `src/dive.h` works out from the clock where the bathysphere is, how it leans and where its searchlight points. `src/trace.h` traces them through a tree of bounding boxes, eight at a time. `src/solid.h` shades stone, bronze, glass and sea growth, and lights them from the lamp, the sky and the city.
3. `src/volume.h` integrates a synthetic cloud field once. `src/sky.h` lights it and draws the moon.
4. `src/sea.h` marches a view ray against the simulated wave height field, reflects the frame already drawn and adds whitecaps and foam.
5. `src/abyss.h` draws everything seen from under water: the moving surface overhead, the murk around the city with its pools of light and searchlights, shafts, plankton, a shoal and the water line that crosses the lens.
6. `src/cetacean.h` bends a sculpted body along a moving spine, poses it in three dimensions and rasterises it with a depth buffer. The close shot adds a lid, an iris and a curved reflection of the city.
7. `src/sign.h` casts the owner's logo as metal and `src/title.h` hauls it out of the water. It stays up and ends inside the bottle.
8. `src/bottle.h` puts the same tower, city, whales and bathysphere into one scene measured in centimetres. A ray bends into the glass, through it, into air or water, and out of the far side to the room, the desk and the window. The bottle is 32.5 cm tall. Everything else is a ratio of that (`src/flask.h`): a third as wide, walls of 0.015 and a foot of 0.06 of the height. Under the city stands the south face of its mountain (`src/seamount.h`). The last shot opens on the sea of the one before it, still running, seen through walls that are as clear as air and wider than the frame. As they close in they start to bend light. They enter the frame at 65.8 s, and between 67.1 and 68.9 s the traced inside of the bottle takes the place of the running sea. `Pull` in `src/cut.h` lays the move out in the picture and works out from it how large the tower and the city have to stand in the glass.
9. `src/optics.h` adds bloom, vignette, a highlight shoulder, grain and fades. FFmpeg downsamples, hashes each RGB frame and encodes BT.709 H.264 with stereo AAC.
10. `score.py` places every sound twice, in the stereo mix and in a room of five speakers and a subwoofer. `deliver.py` puts the second beside the first in every `.mp4`, as AAC 5.1, for the viewer to choose, and `all` in an `.mkv` as well, as Dolby Digital 5.1 and as DTS 5.0. Stereo is the track that is on. The other also serves Spatial Audio: Android makes a room only of more than two channels that it decodes itself, and AAC is the one 5.1 that every phone has to decode.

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
- The sky and the lens blur behind the guardian are layered plates.
- The whales in the bottle are drawn once and hung on drums inside the glass, so they keep the same side to the lens. The bottle holds a thin night of its own, which hides the room until the glass has closed.
- In the last shot the tower and the city change scale inside the bottle for the first eight and a half seconds of the move, so that the first frame matches the one before it.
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

`make test` covers staging, timing, determinism, exposure steps, the two-colour split, the title reveal and hold, the casting, lift and framing of the title sign, the way down from the dock to the station, the city against the map, the proportions of the bottle, what fits inside it and can be read in it, the unbroken join and the one move back from it, that every name in lights can be read, that no whale comes near the surface, the disclaimer in every copy, every shot at small sizes, the solvers, loudness, the 5.1 mix, the two sound tracks to choose from, the films for a home cinema, muxing, the split into parts, and the fast arithmetic and ray tracing against their simple versions. The measurements for the current master, and everything not yet verified, are in the [review log](docs/REVIEW_LOG.md).
