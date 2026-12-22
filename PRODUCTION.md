# Production notes

## Story and timing

A three-note signal passes between a lighthouse and a humpback. She breaches, answers, and leads us down past her calf to a city on the sea floor. The last shot sinks the lens until the water line divides the frame. A lock opens in the rock under the tower and a bathysphere is let down on its cable: the light was never only a warning to ships.

At 80 bpm each beat lasts 18 frames. Picture and stereo mix share an origin at frame zero.

| Signal | Note onsets in seconds | Frame indices | Pitches |
| --- | --- | --- | --- |
| Lighthouse | 6.75, 7.50, 9.00 | 162, 180, 216 | A4, D5, E5 |
| Whale | 24.00, 24.75, 26.25 | 576, 594, 630 | A3, D4, E4 |
| Farewell | 37.50, 38.25, 39.75 | 900, 918, 954 | A4, D5, E5 |

The optic turns one panel per beat, and a panel faces the lens exactly on each note. The flash is the mechanism, not an overlay. Her body lands flat on the beat at 19.5 s. The music is described in [the score map](docs/SCORE_MAP_V2.md).

## How a frame is made

1. `Cut` in `src/cut.h` turns an integer frame into a shot, camera, poses, weather and cue envelopes. Nothing is carried over from the previous frame, so any frame can be rendered alone, in any order, on any number of threads. Tests check this.
2. `src/model.h` builds the lighthouse, guardian, optic, lock, bathysphere, rock and city as meshes. `src/trace.h` traces them through a bounding volume hierarchy. `src/solid.h` shades stone, bronze, glass and sea growth, and lights them from the lamp, the sky and the city.
3. `src/volume.h` integrates a synthetic cloud field once. `src/sky.h` lights it and draws the moon.
4. `src/sea.h` marches a view ray against the simulated wave height field, reflects the frame already drawn and adds whitecaps and foam.
5. `src/abyss.h` draws everything seen from under water: the round window of sky overhead, the murk around the city, shafts, plankton, a shoal and the water line that crosses the lens.
6. `src/cetacean.h` bends a sculpted body along a moving spine, poses it in three dimensions and rasterises it with a depth buffer. The close shot adds a lid, an iris and a curved reflection of the city.
7. `src/type.h` reads glyph outlines from the pinned font file and fills them. `src/optics.h` adds bloom, vignette, a highlight shoulder, grain and fades. FFmpeg downsamples, hashes each RGB frame and encodes BT.709 H.264 with stereo AAC.

## What is approximated

- The whale is keyframed. Her wake, runoff and mist are art-directed. This is not a coupled whale and fluid simulation.
- Reflections in the sea reuse the pixels already in the frame, so anything outside the frame is missing from them.
- Light under water is an analytic field marched in eleven steps. It does not cast true shadows.
- The lighthouse beam in the wide shots is art-directed. It is not linked to the angle of the traced optic.
- The sky and the lens blur behind the guardian are layered plates.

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

`make test` covers staging, timing, determinism, exposure steps, the two-colour split, the title reveal and hold, every shot at small sizes, the solvers, the font hash, loudness and muxing. The measurements for the current master, and everything not yet verified, are in the [review log](docs/REVIEW_LOG.md).
