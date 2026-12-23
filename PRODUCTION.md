# Production notes

## Story and timing

A three-note signal passes between a lighthouse and a whale. She breaches, answers, and leads us down past her calf to a city on the sea floor. The lens rises and sinks again until the water line divides the frame. A lock opens in the rock under the tower, and a bathysphere runs out and down its track: the light was never only a warning to ships. The lens stays where it is, outside, and watches the whole way down. It is dark. A searchlight slides over the rock, two depth plates light up, crabs shift in the beam, and the whale goes by behind with her calf. Once the ball is out past the rock the water turns turquoise, and the city comes on from its great bell outward. The title rises, is held, and sinks for good. Then the lens starts to draw back. Nothing cuts and nothing flashes: the same sea keeps moving in the same frame, and walls of glass come in from its edges and close round it. All of it is standing in a bottle in a quiet room. Something very large goes by outside the window.

At 80 bpm each beat lasts 18 frames. Picture and stereo mix share an origin at frame zero.

| Signal | Note onsets in seconds | Frame indices | Pitches |
| --- | --- | --- | --- |
| Lighthouse | 6.75, 7.50, 9.00 | 162, 180, 216 | A4, D5, E5 |
| Whale | 24.00, 24.75, 26.25 | 576, 594, 630 | A3, D4, E4 |
| Farewell | 37.50, 38.25, 39.75 | 900, 918, 954 | A4, D5, E5 |
| In the bottle | 67.50, 68.25, 69.75 | 1620, 1638, 1674 | A5, D6, E6 |

The optic turns one panel per beat, and a panel faces the lens exactly on each note. The flash is the mechanism, not an overlay. Her body lands flat on the beat at 19.5 s.

The way down takes 21 seconds that were not in the film before. One constant, `RIDE`, holds them in `src/core.h`, `film.py` and `score.py`. It has to stay a multiple of 1.5 s, so that the title still falls on a bar. `Cut::t` is the film's own clock and drives the sea, the snow, the whale and the bathysphere. `Cut::late` leaves the ride out and drives what is scripted after it: the title, the move back and the room. The music is described in [the score map](docs/SCORE_MAP_V2.md).

## How a frame is made

1. `Cut` in `src/cut.h` turns an integer frame into a shot, camera, poses, weather and cue envelopes. Nothing is carried over from the previous frame, so any frame can be rendered alone, in any order, on any number of threads. Tests check this.
2. `src/model.h` builds the lighthouse, guardian, optic, lock, bathysphere, track, rock and city as meshes. `src/sights.h` adds what there is to see on the way down: depth plates, crabs, a diver, an arm, bridges, a statue, four names in neon and a submersible. `src/dive.h` works out from the clock where the bathysphere is, how it stands on the track and where its searchlight points. `src/trace.h` traces them through a tree of bounding boxes, eight at a time. `src/solid.h` shades stone, bronze, glass and sea growth, and lights them from the lamp, the sky and the city.
3. `src/volume.h` integrates a synthetic cloud field once. `src/sky.h` lights it and draws the moon.
4. `src/sea.h` marches a view ray against the simulated wave height field, reflects the frame already drawn and adds whitecaps and foam.
5. `src/abyss.h` draws everything seen from under water: the round window of sky overhead, the murk around the city, shafts, plankton, a shoal and the water line that crosses the lens.
6. `src/cetacean.h` bends a sculpted body along a moving spine, poses it in three dimensions and rasterises it with a depth buffer. The close shot adds a lid, an iris and a curved reflection of the city.
7. `src/sign.h` casts the owner's logo as metal and `src/title.h` hauls it out of the water and lets it sink again.
8. `src/bottle.h` puts the same tower, city, whales and bathysphere into one scene measured in centimetres. A ray bends into the glass, through it, into air or water, and out of the far side to the room, the desk and the window. The bottle has a true wall thickness. The last shot opens on the sea of the one before it, still running, seen through walls that are as clear as air and wider than the frame. As they close in they start to bend light, and by 66.5 s the traced inside of the bottle has taken the place of the running sea. `Pull` in `src/cut.h` lays the move out in the picture and works out from it how large the tower and the city have to stand in the glass.
9. `src/optics.h` adds bloom, vignette, a highlight shoulder, grain and fades. FFmpeg downsamples, hashes each RGB frame and encodes BT.709 H.264 with stereo AAC.

## What makes it fast

- Noise, exponentials, the murk and the whale's skin are computed eight values at a time with plain compiler vector types in `src/core.h`. Each lane does the same operations in the same order as the simple version, so the result is the same with AVX2, SSE2 or on ARM. `tests/lanes.cpp` checks this.
- Rays test eight boxes or eight triangles at once. The simple two-way tree is kept as the reference, and the few rays that meet a tie are walked again through it. The two can still disagree by a pixel or so on the distant lighthouse, where surfaces cross and rounding decides which is nearer.
- The fine noise lattice is a hash of its position, computed on the spot instead of being fetched from a four-megabyte table.
- The sea is marched only from the height of its tallest wave down.
- Each shot builds only the geometry it shows. The city has a million triangles and appears in three shots.
- The outline of the bottle is a smooth curve read from a table, and each pixel of that shot takes three samples. Only pixels where they disagree take six more.
- Each core takes the next frame as soon as it is free. Frames leave in order. `JOBS` limits the cores, and the renderer lowers the number itself if memory is short.
- `deliver.py` can split the film into contiguous parts of equal work, using the costs measured in `film.py`. Parts are kept lossless and encoded together in one pass, so a join leaves no mark in the picture. The checksum of every joined frame is compared with the one its part recorded.

All parts of one film must come from the same bake. Blender's ocean differs in the last bit from run to run, so parts baked separately would not match where they meet.

## What is approximated

- The whale is keyframed. Her wake, runoff and mist are art-directed. This is not a coupled whale and fluid simulation.
- Reflections in the sea reuse the pixels already in the frame, so anything outside the frame is missing from them.
- Light under water is an analytic field marched in eleven steps. It does not cast true shadows.
- The lighthouse beam in the wide shots is art-directed. It is not linked to the angle of the traced optic.
- The sky and the lens blur behind the guardian are layered plates.
- The whales in the bottle are drawn once and hung on drums inside the glass, so they keep the same side to the lens. The bottle holds a thin night of its own, which hides the room until the glass has closed.
- In the last shot the tower and the city change scale inside the bottle for about two seconds, so that the first frame matches the one before it.
- The bathysphere is one object on one track, in the running sea and in the bottle. Its searchlight lights the rock and the crabs without casting shadows from them.
- The plates, crabs, diver and arm are larger than life, so that they can be seen from this far away.
- Light does not focus through the glass onto the desk. The green and gold spill there is painted by formula.
- The owner's logo page solves the water on its letters step by step. Here every frame has to stand alone, so the running film, the drips and the spray are worked out from the clock instead. They look alike but do not follow the same drops.

## What the library solvers do

Three scripts start Blender with factory settings and export little-endian float arrays.

| Generated data | Producer | Representation |
| --- | --- | --- |
| Wave cache | Blender Ocean, Phillips spectrum | 256 × 256 periodic samples of normal X, normal Y and height on a 58 m tile |
| Rain | Blender Newtonian particle emitter, RK4 | Position, velocity and radius after a two-second lead-in |
| Bell buoy | Blender rigid-body world using [Bullet](https://github.com/bulletphysics/bullet3) | Ocean-driven anchor, ballasted body, two hinge constraints and a separate clapper |
| Breach | Blender Newtonian particle emitter, RK4 | Position, velocity, birth frame and radius for visible droplets |

`film.py` rebuilds the solver caches when a solver file or the Blender version changes. For a completely clean run, move the ignored `build/` directory aside and run `make test`. A change to which frames need water also needs matching edits to the bake ranges in `physics.py` and `film.py`.

## Checks

`make test` covers staging, timing, determinism, exposure steps, the two-colour split, the title reveal and hold, the casting, lift and framing of the title sign, the way down from the lock to the city, the glass of the bottle, what fits inside it, the unbroken join and the one move back from it, the disclaimer in every copy, every shot at small sizes, the solvers, loudness, muxing, the split into parts, and the fast arithmetic and ray tracing against their simple versions. The measurements for the current master, and everything not yet verified, are in the [review log](docs/REVIEW_LOG.md).
