# Roadmap

The [native city director](DIRECTOR.md) provides CPU freecam, editable JSON shots, streaming and headless previews today. The real-time browser target below remains open.

The table tracks renderer improvements. See the [production checklist](ACTIVE_CHECKLIST.md) for film tasks and [delivery guide](DELIVERY.md) for available exports.

The film stays fully computed: no footage, no textures, no image generator. Every offline rendering improvement has to run on ordinary processors, because that is what renders the film. The browser backend may additionally use GPU acceleration. The everyday 720p render has to stay fast, so anything slow becomes an option for the large versions.

| Goal | Today | State |
|---|---|---|
| [1. Supersampled antialiasing](#1-supersampled-antialiasing) | 2 to 6 samples a pixel; 1080p is drawn a third larger and scaled down | Next step in progress |
| [2. Physically accurate motion blur](#2-physically-accurate-motion-blur) | Only the rain has a trail | Next step in progress |
| [3. Physically accurate light transport and reflections](#3-physically-accurate-light-transport-and-reflections) | Director shots support one reflected bounce and roughness sampling | In progress |
| [4. Ray-traced global illumination and caustics](#4-ray-traced-global-illumination-and-caustics) | Ambient light with traced occlusion; in the city each wall gets light from its lamps, signs and windows ([aura.h](../src/aura.h)); caustics as a computed pattern | In progress |
| [5. Volumetric clouds, fog and underwater scattering](#5-volumetric-clouds-fog-and-underwater-scattering) | The storm is one body of air, and the beams of the lamp end at what is solid; in the water the searchlights throw shadows and red goes first | In progress |
| [6. High-resolution fluid and ocean simulations](#6-high-resolution-fluid-and-ocean-simulations) | One baked wave field and two computed ones, with refraction and the rings of the rain; spray and splashes are drawn | In progress |
| [7. Real-time browser rendering](#7-real-time-browser-rendering) | Offline CPU renderer and prerecorded browser inspector | Open |
| [8. Subsurface scattering](#8-subsurface-scattering) | Skin, waves and leaves are lit on their surface only | In the film |
| [9. A graphics card for the film itself](#9-a-graphics-card-for-the-film-itself) | Everything runs on processors | Open, the owner decided: not yet |

The order is on purpose. Smooth edges and motion help every later step and are nearly there. Light transport comes before bounced light, because the second builds on the first. The sea comes last among the six image-quality improvements, because a finer one only shows once light and reflections can do something with it.

## 1. Supersampled antialiasing

- **Today:** traced buildings take 5 or 6 samples a pixel, the sea 3, the title sign 2 to 4.
- **In progress:** the Pixel 10 version is shown at 2424 × 1080. At 24 pictures a second it is drawn at 4848 × 2160, four drawn pixels for each one shown. At 60 it is drawn at 3636 × 1620, a little over two, to keep the render short.
- **Later:** spend samples where they are needed. Edges, glitter on the water and thin neon get more, smooth water and sky fewer. The same for the TV, drawn larger than 4K.
- **Done when:** masts, railings and neon stay calm while the camera moves, at the size each version is delivered in.

## 2. Physically accurate motion blur

- **Today:** raindrops leave a trail as long as the shutter is open. Everything else is sharp in every picture.
- **In progress:** `--shutter N` averages several true moments of a 180° shutter in linear light, before bloom and the tone curve, and never across a cut.
- **Later:** a time of its own for each ray instead of whole pictures averaged, which gives smooth blur without steps on fast things such as thrown spray, the turning beam and the rising sign.
- **Done when:** a bright point that crosses the picture leaves an even streak, with no separate copies to be seen.

## 3. Physically accurate light transport and reflections

- **Today** — [Director reflections](DIRECTOR.md#match-cut-and-reflections) trace the local scene on metal, glass and glossy surfaces. The film defaults to the original shading.
- **Next**
  1. Compare the single bounce against a multi-bounce reference on glass and water.
  2. One measured model for every material (microfacets with real values for bronze, brass, basalt and glass), so that nothing gives back more light than it receives.
  3. Sample the lights by how much they matter: lamp, lightning, neon, windows.
- **Done when:** a white room test returns exactly the light put into it, and the lamp can be seen in the wet stone beneath it.

## 4. Ray-traced global illumination and caustics

- **Today:** one ray a sample asks how open a point is to the sky. Light does not bounce from one surface to the next. The dancing light under water is the true focusing of a rippled surface, but of a small pattern of its own and not of the waves in the picture.
- **Next:**
  1. One bounce of indirect light, first in the lock and the station, where warm brass should colour the walls.
  2. More bounces with a filter that cleans the noise without smearing detail or flickering.
  3. Caustics from the film's own sea, and from the lamp's lens.
- **Done when:** the lock is lit by its lamps alone, without added ambient light, and the light on the sea floor moves with the waves above it.
- **Cost:** the largest of the six. It needs the filter from step 2 before it can be used in a whole film.

## 5. Volumetric clouds, fog and underwater scattering

- **Today:** `src/volume.h` is the storm as a body of air: each ray is followed through deck, scraps and rain, with the light of the moon, the open sky and the bolts, each from its place. Rain mist and sea haze are added by distance. Under water each ray collects glow from the city's lamps (`Murk` in `src/abyss.h`).
- **Next:**
  1. Clouds that change shape as they drift. Today only the wind carries them. (Lit from inside by lightning, from where the bolt is: done on 2026-12-31.)
  2. Fog as a real volume around the lighthouse, so that the beam and the rock cast shadows into it. The beams and the glow of the fires are followed through even, wet air since 2026-12-31 (`src/air.h`) and end at what is solid; nothing casts a shadow into it yet.
  3. Water that scatters light the way sea water does: red goes first, blue-green last, and light spreads forward. Shafts and halos then follow from the lamps instead of being drawn.
- **Done when:** the tower cuts a dark wedge into its own beam's fog, and a lamp's halo grows with distance by the measured numbers for clear ocean water.

## 6. High-resolution fluid and ocean simulations

- **Today:** Blender's ocean bakes one field of 256 × 256 points on a 58 m square, 24 times a second. Over it lies a wind sea of two fields of 512 × 512 points, 51 m and 6.4 m wide, worked out for each picture ([chop.h](../src/chop.h)); its foam comes from where its waves fold. Every drop of the rain makes a ring in it ([patter.h](../src/patter.h)), and what lies under it is seen bent through the waves ([dip.h](../src/dip.h)). Spray, the splash of the sign and the drops from it are drawn by rule.
- **Next:**
  1. A finer field, 1024 × 1024 or more, in several sizes that repeat at different distances, so that swell and ripples are both real.
  2. A baked fluid simulation where water meets something solid: surf on the rock, the bathysphere going under, the sign coming up.
  3. Foam and spray thrown by that simulation, not by rule.
- **Done when:** a wave that hits the rock breaks, runs up, and falls back as one body of water.
- **Cost:** storage and a long bake. Today's sea takes 1.2 GB; sixteen times the points take about sixteen times that unless they are compressed.

## 7. Real-time browser rendering

**Exclusive initial target:** Google Pixel 10 running Chrome on Android. Optimize for this device and browser only; desktop, other phones, other browsers and WebGL compatibility are explicitly deferred. This scope applies to the browser backend, not the existing offline renderer.

- **Today:** the C++ CPU renderer produces frames for FFmpeg; the browser inspector plays a finished movie. The browser does not render the world.
- **Goal:** a second rendering backend that computes the same procedural world live in a browser, with no prerecorded video or generated imagery. Keep the offline CPU renderer as the reference and preserve the existing non-commercial distribution rules.
- **Architecture:** share scene geometry, materials, camera choreography, simulation parameters, seeds and a continuous-time cinematic timeline. Evaluate reuse of C++ through WebAssembly; port expensive rasterization, BVH traversal, ray tracing and simulation to WebGPU/WGSL. Three.js WebGPU/TSL may handle conventional scene rendering where useful, without replacing custom optical algorithms. Keep browser-specific code under a separate web target.
- **Ordering:** establish shared interfaces early, alongside goals 1–6, so their improvements can be used by both backends. Do not block or reorder the existing offline work. Implement browser effects incrementally and retain independent feature switches.
- **Parity with goals 1–6:**
  1. Adaptive supersampling and temporal antialiasing/reconstruction, with true SSAA available.
  2. Continuous-time shutter integration in linear light, with motion vectors where useful; never sample across a cut.
  3. Shared energy-conserving materials, Fresnel transmission, scene-aware reflections and importance sampling.
  4. Configurable indirect lighting, denoising and caustics derived from the actual ocean and lens geometry.
  5. Dynamic volumetric clouds, lightning, shadowed fog and physically based underwater absorption and scattering.
  6. Cascaded GPU FFT ocean fields, targeting 1024 × 1024 or higher where practical; localized fluid-solid interaction, foam and spray. Use compressed simulation data where live simulation cannot meet the frame budget.
- **Playback:** preserve the 178-second film and its choreography. Synchronize audio with the cinematic clock, using Web Audio and procedural synthesis or precomputed procedural audio. Support seeking, pausing and refresh-independent animation at 24, 30, 60 and 120 fps, subject to Chrome scheduling and the device refresh rate.
- **Performance:** first target a stable 30 fps lighthouse/storm prototype on Pixel 10, then the underwater sequence. Then target sustained 60 fps and investigate 120 fps on the same Pixel 10 only. These are targets, not measured guarantees. Use dynamic resolution, reusable GPU resources, instancing, reduced-resolution volumetrics and adjustable ray/sample budgets. Profile actual Chrome WebGPU adapter limits and optional features at runtime; do not assume desktop GPU capabilities. Use a native 2424 × 1080 landscape presentation target (101:45, approximately 2.244:1). Fullscreen edge-to-edge presentation is required: no letterboxing, pillarboxing, stretching or permanent playback chrome. Recompose the original cinematic camera framing for this aspect ratio, preserving intended subjects and shot continuity rather than blindly cropping. Request fullscreen and landscape orientation following a user gesture; account for device pixel ratio, display cutout and Android/Chrome fullscreen restrictions. Keep essential controls and subjects within safe areas, while rendering the scene behind them. Verify actual fullscreen drawable dimensions on the physical Pixel 10; report any OS-imposed limitations. Dynamic internal rendering resolution may vary, but reconstruct to the native presentation target. Start below native internal resolution and adapt to measured GPU/CPU frame time, memory pressure and sustained thermal performance. Frame budgets are 33.3 ms at 30 fps, 16.7 ms at 60 fps and 8.3 ms at 120 fps. Test repeated full-trailer loops on the physical phone, recording dropped frames, frame-time percentiles, resolution, memory and thermal degradation; prioritize stable playback over peak FPS. Provide real-time, cinematic and progressive reference quality modes.
- **Delivery:** an offline-capable PWA, built and tested by GitHub Actions and deployable to GitHub Pages. Require Chrome WebGPU for live rendering; provide a clear diagnostic if unavailable. Do not spend initial development effort on alternative rendering backends or browser compatibility. Optional later features include free camera, director tools, bathysphere exploration, gyroscope viewing, spatial audio and live frame inspection.
- **Done when:** all shots of the film render live without video playback; the cinematic clock and audio remain synchronized; visual comparisons against CPU reference frames pass documented tolerances; physical Pixel 10 Chrome benchmarks report frame times, resolution, memory and sustained performance. Record results in the review log and obtain owner approval before changing defaults.
- **Determinism:** retain the existing CPU reference-frame requirement. GPU floating-point and driver differences may prevent bit-identical pixels across devices; require reproducible scene state and tolerance-based visual comparisons for the browser instead.
- **Cost:** GPU compute, memory bandwidth, mobile thermal limits and shader complexity. Full reference-quality multi-bounce transport at 120 fps is not a guaranteed deliverable.

## 8. Subsurface scattering

- **Today:** a surface is lit where the light falls on it, and nowhere else.
- **In the film since 2026-12-28** (`src/scatter.h`; `--plain scatter` leaves it out). In the whale's skin red light spreads farthest, blue the least. Light that enters the back of a wave comes out of its face, beaten water turns turquoise, and leaves of weed glow with what stands behind them. Fire and lightning shine through the crests, and Jack's hand glows red at its edges.
- **Next:** the same skin for the whales of the ride, which the director draws by its own way.
- **Done when:** the owner prefers it in every scene, and the everyday render stays fast.

## 9. A graphics card for the film itself

- **Today:** the renderer runs on ordinary processors only. A graphics card stays unused.
- **Next:** move the ray tracing first (city and tower), which takes most of the time, and keep the processor version as the reference.
- **Needs:** a machine with a graphics card. The free GitHub machines have none, and the owner chose to stay on them for now. Goal 7 needs much of the same work, so its shaders should be written to serve both.
- **Done when:** the same frames come out within a set tolerance, several times as fast.

## Rules for every step

- One goal at a time, each behind an option until it is better in every scene.
- The same frame always gives the same picture, on any machine.
- Before and after are compared in still pictures and in motion. The owner decides whether it becomes the film's new look.
- Measured render times go into the [review log](REVIEW_LOG.md) with each step.
