# Production notes

## Story and timing

A three-note signal passes between a lighthouse and a whale. She breaches and answers, and the lights of a city show in her eye. The lens goes back above the surface and sinks until the water line divides the frame. A lock opens in the rock under the tower, and a bathysphere runs out and down its track: the light was never only a warning to ships. The lens stays where it is, outside, and watches the whole way down. It is dark. A searchlight slides over the rock, two depth plates light up, crabs shift in the beam, and the whale goes by behind with her calf. The city shines faintly below from the first frame, and once the ball is out past the rock it comes up to its full light. The title rises and stays. Then the lens starts to draw back, slowly. Nothing cuts and nothing flashes: the same sea keeps moving in the same frame, and walls of glass come in from its edges and close round it. All of it, sign and city too, is standing in an Art Deco bottle in a quiet room close to Jones Beach, New York. Something very large goes by outside the window.

At 80 bpm each beat lasts 18 frames. Picture and stereo mix share an origin at frame zero.

| Signal | Note onsets in seconds | Frame indices | Pitches |
| --- | --- | --- | --- |
| Lighthouse | 6.75, 7.50, 9.00 | 162, 180, 216 | A4, D5, E5 |
| Whale | 24.00, 24.75, 26.25 | 576, 594, 630 | A3, D4, E4 |
| Farewell | 30.00, 30.75, 32.25 | 720, 738, 774 | A4, D5, E5 |
| In the bottle | 66.00, 66.75, 68.25 | 1584, 1602, 1638 | A5, D6, E6 |

The optic turns one panel per beat, and a panel faces the lens exactly on each note. The flash is the mechanism, not an overlay. Her body lands flat on the beat at 19.5 s.

The way down takes 21 seconds that were not in the film before, and the last move is drawn out by six. Two constants, `RIDE` and `DRAW`, hold them in `src/core.h`, `film.py` and `score.py`. `RIDE` has to stay a multiple of 1.5 s, so that the title still falls on a bar.

The film also skips 7.5 seconds of its own clock. A scene over the city stood there, and the whales have since moved into the descent. `GAP` and `SKIPPED` in `src/core.h` say where and how much. Film frames 0–683 are the same on both; from 684 on, the clock is 180 frames ahead. The renderer, `film.py` and the Python tests count film frames. `Cut`, `Plate` and the C++ tests count frames of the clock, and so do the times below.

Four clocks follow from that:

- `Cut::t` is the film's own. It drives the sea, the snow, the whale and the bathysphere, and the same things inside the bottle.
- `Cut::late` leaves the ride out and drives the title.
- `Pull::clock` is the time of the move back. It runs at half pace (`PACE`), so the move takes 12.4 seconds, from 64.5 to 76.9 s, while waves, whales and lamp keep their natural pace. The walls, the refraction and the change to the traced inside hang on it.
- `Cut::close` leaves out both and drives the last seconds: the whale beyond the window, the fade at 77.1 s and the lamp that goes out last.

The music is described in [the score map](docs/SCORE_MAP_V2.md).

## How a frame is made

1. `Cut` in `src/cut.h` turns an integer frame into a shot, camera, poses, weather and cue envelopes. Nothing is carried over from the previous frame, so any frame can be rendered alone, in any order, on any number of threads. Tests check this.
2. `src/model.h` builds the lighthouse, guardian, optic, lock, bathysphere, track, rock and city as meshes. `src/sights.h` adds what there is to see on the way down: depth plates, crabs, a diver, an arm, weed, bridges, a statue (its figure is JlJ's, in `src/colossus.h`), four names in neon and a second bathysphere on a line of its own. `src/dive.h` works out from the clock where the bathysphere is, how it stands on the track and where its searchlight points. `src/trace.h` traces them through a tree of bounding boxes, eight at a time. `src/solid.h` shades stone, bronze, glass and sea growth, and lights them from the lamp, the sky and the city.
3. `src/volume.h` integrates a synthetic cloud field once. `src/sky.h` lights it and draws the moon.
4. `src/sea.h` marches a view ray against the simulated wave height field, reflects the frame already drawn and adds whitecaps and foam.
5. `src/abyss.h` draws everything seen from under water: the moving surface overhead, the murk around the city with its pools of light and searchlights, shafts, plankton, a shoal and the water line that crosses the lens.
6. `src/cetacean.h` bends a sculpted body along a moving spine, poses it in three dimensions and rasterises it with a depth buffer. The close shot adds a lid, an iris and a curved reflection of the city.
7. `src/sign.h` casts the owner's logo as metal and `src/title.h` hauls it out of the water. It stays up and ends inside the bottle.
8. `src/bottle.h` puts the same tower, city, whales and bathysphere into one scene measured in centimetres. A ray bends into the glass, through it, into air or water, and out of the far side to the room, the desk and the window. The bottle has a true wall thickness. The last shot opens on the sea of the one before it, still running, seen through walls that are as clear as air and wider than the frame. As they close in they start to bend light. They enter the frame at 65.8 s, and between 67.1 and 68.9 s the traced inside of the bottle takes the place of the running sea. `Pull` in `src/cut.h` lays the move out in the picture and works out from it how large the tower and the city have to stand in the glass.
9. `src/optics.h` adds bloom, vignette, a highlight shoulder, grain and fades. FFmpeg downsamples, hashes each RGB frame and encodes BT.709 H.264 with stereo AAC.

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

- The whale is keyframed. Her wake, runoff and mist are art-directed. This is not a coupled whale and fluid simulation.
- Reflections in the sea reuse the pixels already in the frame, so anything outside the frame is missing from them.
- Light under water is an analytic field marched in eleven steps. It does not cast true shadows.
- The lighthouse beam in the wide shots is art-directed. It is not linked to the angle of the traced optic.
- The sky and the lens blur behind the guardian are layered plates.
- The whales in the bottle are drawn once and hung on drums inside the glass, so they keep the same side to the lens. The bottle holds a thin night of its own, which hides the room until the glass has closed.
- In the last shot the tower and the city change scale inside the bottle for the first eight and a half seconds of the move, so that the first frame matches the one before it.
- The bathysphere is one object on one track, in the running sea and in the bottle. It slows down over the roofs and all but stops in the bottle, so that it does not come near the rock. Its searchlight lights the rock and the crabs without casting shadows from them.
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
