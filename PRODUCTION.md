# Production notes

## Story and timing

A three-note signal passes between a lighthouse and a humpback. The last wide shot reveals a second, smaller swimmer, then uncovers the concealed bathysphere lock beneath the lighthouse. The lock doors retract around a pressure-rated capsule and a cable drops below the waterline: the beacon is the entrance to Rapture, not merely a warning to ships. The lantern and the iris carry the same rhythmic figure at different scales; the final descent answers that motif in a lower register. At 80 bpm each beat occupies 18 frames. The picture and stereo mix share an absolute origin at frame zero.

| Signal | Note onsets in seconds | Frame indices | Musical pitches |
| --- | --- | --- | --- |
| Lighthouse | 6.75, 7.50, 9.00 | 162, 180, 216 | A4, D5, E5 |
| Whale | 24.00, 24.75, 26.25 | 576, 594, 630 | A3, D4, E4 |
| Farewell | 37.50, 38.25, 39.75 | 900, 918, 954 | A4, D5, E5 |

The bell follows the extrema of the simulated clapper relative to its housing. The calls use integrated pitch curves with several harmonics. The piano has separate partial decay times and detuned unisons. The final reveal adds a descending pressure-motor glide, low bowed pedal, three falling piano notes and deterministic cable/lock impacts. Independent filtered noise feeds surf and rain. A seeded impulse response places the instruments and effects in stereo. The event list covers discrete sounds. The continuous noise beds and reverb tails are defined in `score.py`.

## How a frame is made

1. `Cut` in `src/cut.h` derives the shot, pose, lamp, visibility, weather and cue envelopes from an integer frame. World placement uses 1920 × 816 design coordinates. Positive Y points down, positive Z points toward the lens.
2. `src/volume.h` integrates a 64-slice synthetic cloud field along a light direction and a viewing direction. `src/sky.h` supplies sky radiance, the lunar disc and terrain. Moving foreground layers provide parallax.
3. `src/cetacean.h` sweeps sculpted cross sections along an animated spine. The fin and fluke surfaces share the body motion. A CPU triangle rasterizer interpolates normals and surface coordinates through a depth buffer. The close shot adds a moving iris, lid and glints.
4. The lighthouse and landscape use analytic shapes, procedural materials and atmospheric layers. In the final shot, an arched pressure lock, retracting split doors, brass guide rails and a porthole-fronted bathysphere emerge from the rock beneath the tower. The waterline crosses the capsule and its cable, implying the submerged transit to Rapture without cutting away from the lighthouse. The Fresnel pattern is driven by the radius within each rotating panel. Glass beads refract a second sample of the frame. The tower has a stylized, illustrated finish.
5. `src/sea.h` projects a perspective water plane, samples the simulated surface at several scales and deflects lookup coordinates in the current scene's radiance buffer. The lighting uses a Fresnel approximation and analytical reflections for the lamp and moon. This is a screen-space technique. Offscreen geometry and multiple internal reflections are approximated.
6. The shoreline, buoy, spray and rain are composited in depth order. The whale is keyframed. Its wake, runoff and mist are art-directed secondary effects. The breach uses a particle solver and a projected wave profile. It does not solve a fully coupled whale–fluid interaction.
7. `src/type.h` draws the title with curves and line segments. `src/optics.h` combines seven scales of highlight bloom with vignette, a soft highlight shoulder, grain and fades. FFmpeg downsamples the render, records RGB frame hashes, and encodes BT.709 H.264 with stereo AAC.

## What the library solvers do

All three scripts start Blender with factory settings. They export little-endian float arrays and never render pictures in Blender.

| Generated data | Producer | Representation |
| --- | --- | --- |
| Wave cache | Blender Ocean, Phillips spectrum | 256 × 256 periodic samples of normal X, normal Y and height on a 58 m tile |
| Rain | Blender Newtonian particle emitter, RK4 | Position, velocity and radius after a two-second lead-in |
| Bell buoy | Blender rigid-body world using [Bullet](https://github.com/bulletphysics/bullet3) | Ocean-driven anchor, ballasted body, two hinge constraints and a separate clapper |
| Breach | Blender Newtonian particle emitter, RK4 | Position, velocity, birth frame and radius for visible droplets |

`film.py` rebuilds the solver caches when a solver file or Blender version changes. For a completely clean run, move the ignored `build/` directory aside and run `make test`. Adjustments to cuts that change which frames need water also require matching edits to the bake ranges in `physics.py` and `film.py`.

## Rapture gateway pass

The chosen story direction is the lost entrance: the film keeps its original lighthouse, storm, mother whale and calf, but the final wide shot now reveals the bathysphere lock concealed beneath the tower. The entrance is held back until late in the final shot so the lighthouse first reads as a solitary beacon, then as a threshold. The pressure doors slide clear of the capsule, the lock lamps wake, and the cable disappears beneath the waterline. The score now supports the reveal with a low motor descent, a descending three-note answer and mechanical pressure-lock/cable Foley. These are all synthesised in `score.py`; no recorded or generated audio assets are introduced.

## Review history

The first full cut was 1280 × 544. An independent reviewer identified the calf passing through a fluke, a scale jump at the 36-second edit, a visible fin seam, a hard horizon and a wake that vanished early. The revised pass changed the camera trajectory, separated the paths, joined the flukes at a common tangent, blended the pectoral root and extended the spray decay. The shore received irregular foam and atmospheric depth. Refracted details survive the brightest lantern pulses.

After the full-resolution pass a luminance check found a discontinuity at frame 266. The water close-up now excludes the offscreen ridge layer. The affected shot was rendered again and the video was joined at shot boundaries, retaining the original continuous soundtrack. A new encode of the same RGB frames may have different H.264 packets at those boundaries.

## Reference checks

- The complete 1,080-frame delivery decoded successfully. Both tracks last exactly 45 seconds. Integrated loudness measured −14.2 LUFS and true peak measured −2.5 dBTP.
- A second bake matched all 1,298 binary cache files and the stereo WAV on the same machine. Individually rendered PNGs matched the delivery's pre-encode frame hashes at 41, 183, 252, 265, 266, 314, 359, 475, 595, 744 and 980.
- The geometry test samples the calf's profile against the adult's flukes and pectorals. It measured a closest sampled distance of 36.41 design pixels at frame 745. This is a regression check on projected silhouettes.
- The inspector contains 1,080 states, 1,080 reference hashes, 168 audio events and 18 source files. The release was checked for valid JavaScript and data consistency. Interactive video seeking still needs verification in the target browser.

The delivery MP4 SHA-256 is `6b675805f21491f43e420e80182d51bb393d3b72e2b9440ed33e0bca003098de`. The uncompressed source WAV SHA-256 is `62fb5cb000566b9ef6bd3b29f40f60ca3fe680d5f39fd5f45d866ada4da8c59b`.
