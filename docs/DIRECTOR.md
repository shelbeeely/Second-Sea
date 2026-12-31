# Second Sea director

The C++ director and the trailer executable share [the film pipeline](../src/pipeline.h). Choose the JSON by what you want to direct.

| Shot | What the camera controls | What gets rendered |
|---|---|---|
| [film.json](../shots/film.json) | Reframe the complete image with zoom, pan, roll and exposure | Original five shots, including their timed simulations, transitions, lighting, atmosphere and optical print |
| [rapture.json](../shots/rapture.json) | Position, target, vertical field of view and roll of the 3D city | Original ray-traced skyline inside the descent, with authored foreground layers |
| [facade.json](../shots/facade.json) | Approach the HOTEL sign and upper windows | Progressive exterior geometry on stepped Art Deco towers |
| [arrival.json](../shots/arrival.json) | Keyed bathysphere POV with a separate playback clock | Passenger reference for the animated bathysphere |
| [bathysphere.json](../shots/bathysphere.json) | Ride just ahead of the hull | The animated dive through the city |
| [whales.json](../shots/whales.json) | Move alongside the mother | Animated meshes in the production city |
| [match.json](../shots/match.json) | Use the film opening, then frame the wide storm from frame 252 | The opening through frame 359 |
| [descent.json](../shots/descent.json) | Fast freecam, block placement and visibility diagnostics | Simplified rasterized layout with different geometry and shading |

## First render on Linux or WSL2

From the repository root, install a compiler and JSON headers once. The optional viewer needs Tk and a display. FFmpeg is only needed for encoding or converting frame files.

```sh
sudo apt-get install build-essential nlohmann-json3-dev python3 python3-tk ffmpeg
make director
make test-director
build/director shots/descent.json preview build/city.ppm 2.5
ffmpeg -y -i build/city.ppm build/city.png
```

If system headers are unavailable, install `nlohmann_json` in the active Python environment before building. The Makefile detects its include directory. The native CLI needs no display, network access or MCP. Layout works immediately. Production also needs the solver cache below.

## Fast city previews

After the bake, use the arrival shot for freecam with the actual ride geometry. Run from the repository root.

```sh
python3 director/freecam.py shots/arrival.json --preview geometry --hide-signs
python3 director/freecam.py shots/arrival.json --preview draft
SECOND_SEA_PREVIEW=geometry SECOND_SEA_HIDE_SIGNS=1 build/director shots/arrival.json preview build/lock.ppm 54
SECOND_SEA_PREVIEW=draft build/director shots/arrival.json session
```

Send one JSON request per line in a session, for example `{"op":"preview","time":54,"output":"build/54.ppm"}`. Keep the process open to reuse the scene. Restart it to change presets.

- **geometry** uses a 160 × 68 depth-shaded view of the city meshes used for picking. Use it for framing, occlusion and spacing. It skips caustics, cinematic shading, particles, port mask and optical effects. The wide film camera retains its composite renderer.
- **draft** uses 320 × 136 with one city sample, no reflection samples and no extra close façade detail. Check the light and haze here. Use full quality for final lettering, reflections and edge checks.
- **--hide-signs** removes the four mounted sign assemblies and their supports, theater storefront displays and neon walker in ride previews. The station inscription stays visible. Use it independently of either preset. These switches do not load replacement meshes.

Omit the flags and unset both environment variables to return to the authored settings. Delivery commands `raw`, `raw60` and `rawvfr` ignore the preview environment. Run `python3 director/check_preview.py` to check the modes and compare a delivery frame byte for byte.

For focused reference checks, run `python3 director/compare_arrival.py /path/to/36692.mp4 --range 51 57.4 --width 320`. Add `--motion` for a 4 fps comparison over just that interval. The comparison script controls its own resolution and sampling.

## Direct the original film

Run `make bake` once after installing the [film dependencies](../README.md#build-on-linux-or-wsl2). The same Blender physics, sky cache and procedural score serve both executables. A shot JSON edit requires no compilation or physics regeneration. These examples use the production renderer.

```sh
make director bake
build/director shots/film.json preview build/strike.ppm 13.5
build/director shots/rapture.json preview build/city.ppm 2.5
python3 film.py frame 924 --width 640 --shot shots/rapture.json -o build/city.png
python3 film.py movie --start 864 --end 984 --width 960 --shot shots/rapture.json -o build/take.mp4
make test-director-film
```

**Timing.** The edit uses 24 fps and the cinema aspect ratio. Director times are seconds relative to `production.start`, an absolute film frame. The film CLI uses absolute frame numbers. For example, 2.5 seconds after 864 is frame 924. The movie end is exclusive. The film CLI sets the render width, resamples the image and trims the original stereo score to the same range. The director's own sequence command uses JSON dimensions and produces silent frames. Without `--shot` it draws the film.

**Native 60 fps.** After `make director bake` and `python3 director/trailer.py`, run `build/director build/trailer.json raw60 4050 4110 320 > build/second.rgb` for one second of 320 × 136 RGB24 pictures. The exclusive range uses absolute 60 Hz ticks. The ride occupies [1530, 5868), and the film [−3990, 6708). Use `shots/arrival.json` with the same ticks for its passenger view. Run `python3 director/check_native.py` for fractional motion and splice checks. The existing `raw` command keeps its 24 fps numbering.

**Full film.** Start with `film.json` for any frame of the story, 0 through 1187. The neutral settings preserve the film image. Keys adjust the finished linear image before optical bloom, grading and grain. Zoom 1 is full frame. Positive panX moves the framing right and positive panY moves it down, measured as fractions of width and height. Increase zoom to keep the rotated crop inside the image. These are framing controls on the authored camera. For example, add a key without changing source code.

```sh
echo '{"zoom":1.2,"panX":0.03,"panY":0,"roll":1,"exposure":1.05}' > build/reframe.json
build/director shots/film.json key 13.5 build/reframe.json > build/reframed.json
python3 film.py frame 324 --width 640 --shot build/reframed.json -o build/strike.png
```

**3D city.** Use `production.mode` set to `city` within frames 360–1187. With `composite` true, the film's split shot uses the JSON camera for the skyline. The sea, bathysphere, title and other foreground effects keep their authored choreography. The city only appears when revealed by the waterline. Large moves can break alignment with these layers. Check the composite before committing a move.

The mother and calf swim in city coordinates. Their bodies, fins and tails deform before projection and participate in depth tests and ray picks. With the composite enabled, the camera returns to the authored lens over the last 24 frames before frame 1188. Set `production.returnFrames` to change the duration or use zero to switch that off.

Set `composite` to false for isolated underwater exploration and ray picking. This traces the production city and translated coast meshes together, with underwater haze, scattering, marine snow and optical print. Screen-space foreground effects are omitted in this view. `python3 director/freecam.py shots/rapture.json` drives the production camera at the shot's start frame. It can be slow on CPU. Reduce the JSON dimensions to 320 × 136 for scouting. Full-film framing uses the CLI instead of the viewer.

## Anybody's eyes, at any moment

The film runs once, in one world. Whose eyes these are is a choice of the director's, and it changes the lens and nothing else.

| Name | Whose eyes |
|---|---|
| `wide` (or `extended`), `jack`, `follow` | The three films |
| `suit`, `dinner`, `rocker`, `sport`, `worker`, `shirtwaist`, `gown`, `costume`, `bobbysoxer`, `capri` | The [ten passengers](WARDROBE.md#the-passengers-of-df-0301), each from their own seat, from the first frame to the last |

- **On a page.** `python3 -m director.desk` draws all thirteen at once, small, and puts [the page](../director/desk.html) beside them in `build/desk/`. Run the film, touch whose eyes you want, and copy the cut that comes of it. It takes about an hour on four cores.
- **Live.** `python3 director/freecam.py build/trailer.json --preview draft`: the menu Eyes, or Tab and Backspace, changes them while the film runs (Space). To fly or drag is to step out of their head and go on from there. The cut is written to `build/cut.txt`.
- **In a session** of `build/director`: `{"op":"povs"}` lists them. `"pov":"gown"` in a `preview`, `raw`, `live` or `sample` is for that one request, `{"op":"pov","pov":"gown"}` until another is chosen, and `"camera"` in a request still puts a free lens anywhere. Times reach from the first frame, -92 s, to the last.
- **As a cut.** `SECOND_SEA_CUT="jack gown@0:40 extended@1:02"` for `film.py` and `deliver.py`, the field `povs` in the render workflow, or `povs` with `time` and `pov` under `production.ride` in a shot. A single name is a whole film of theirs. The sound is heard from where those eyes are.

A passenger's lens is that of Jack's opening, 35° high, with one exposure throughout. Their heads hang at first. As the cabin levels out they come up and turn to the city, and later after the bathysphere, as far as a neck and two eyes go ([passengers.h](../src/passengers.h)). To 0:11 the opening's own water draws the picture, from 0:14 the city's, and in between one gives way to the other in the dark. `python3 director/check_pov.py` checks all of it, in two minutes.

## The film's own ride

[The arrival shot](../shots/arrival.json) runs 3,775 frames at 24 fps for every camera, from boarding to the platform of the Welcome Center. All deliveries begin with the same 504 frames, but for Jack's own arms at 0:05 in `jack`. Select `jack` for his eyes, `extended` for the wide camera or `follow` for the lens behind the craft. That one is `production.ride.follow`: director times `from` and `to`, the distance `back`, the height `above`, the swing `aside`, in units of 10 cm. [check_follow.py](../director/check_follow.py) checks that it touches nothing and keeps the craft in sight.

| Film frames | Director time | Wide view | Passenger view |
|---|---|---|---|
| 504–2207 | −71 to 0 s exclusive | Lighthouse, launch and waterline | Cabin, shaft and projector |
| 2208–3942 | 0 to 72.29 s exclusive | City and title | Exterior reveal and docking |
| 3943–4278 | 72.29 to 86.29 s exclusive | Station exterior | Rise to the platform |

Preview the lamp pass at director time 80.29 s. The raw 24 fps range is 2347 through 2683 exclusive for the lift alone.

The film CLI numbers the film from zero. Raw director commands retain the production frame offset: take 1,596 from a film frame. See [passenger timing](DELIVERY.md#passenger-timing).

```sh
make director bake
python3 director/trailer.py
build/director build/trailer.json preview build/wide.ppm 36
build/director shots/arrival.json preview build/passenger.ppm 36
SECOND_SEA_CUT=jack python3 film.py movie --width 640 -o build/passenger.mp4
make trailer TRAILER_WIDTH=640
python3 director/check_arrival.py
```

### One route, two views

See [city reconstruction](CITY_REBUILD.md) for tower placement, crossing geometry, water attenuation, searchlight power and clearance tests.

Edit `shots/arrival.json` to change the bathysphere path. Exterior keys use seconds from the projector blackout, 92 seconds into the film and 71 into the [passenger clock](DELIVERY.md#passenger-timing). Use negative preview times for boarding in either view. Position, target and roll drive the craft at the lock, at the station and in the lift, the same for every camera. The passenger lens also uses the keyed field of view, exposure and shutter. The hull is hidden from the passenger lens. Between `leaves` and `arrives` it takes `production.ride.film.route`: points in city coordinates that it passes looking along its way, at one pace over the open water and, by `slows` (from, to, how much is left of the pace), at a calmer one over the city. The passenger sits in this craft and looks out over its bow, through a lens of `fov` degrees. The keys in between only carry the clock, his exposure and shutter: as a route they stall, back up and look sideways. After a change run `python3 -m director.trailer` and `director/check_arrival.py`, which checks pace, bearing and clearance, `director/check_follow.py` and `director/check_world.py`.

Both views use the same walkway, sign placements and entrance asset.

`production.ride.flight` places the tail of DF-0301. `sinks` and `strikes` are the ride seconds at which it goes under and hits the tunnel; `sinks` must match `Flight::SINKS` in `src/flight.h`. Each entry of `views` replaces the camera of the lift from `from` to `to`, with a `dip` to dark at the join. The first begins once the bathysphere has docked, 2.3 seconds before the strike: Jack's start is timed to that (`stand` in `director/act_jack.py`). When the last one begins Jack has gone by. The cut leaves out his walk and most of the slide, 11 seconds (`Flight::GLIDE`), and the torn end touches the rocks at `lands`. From then on the tail lies there. The last view stays open past its `to`, so a longer film (`ascent.seconds`) goes on with it. The state of the tail depends on the time alone, never on the camera or the view. After a change of `strikes` or `lands` the bay breaks differently: put both into `tests/breach.cpp` and copy the line `CLANKS` that `make check-breach` prints to `score.py`.

`make trailer` regenerates `build/trailer.json` with `production.ride.view` set to `film`. The original film renderer keeps its own lens, split waterline, whale animation, atmosphere and title. The keyed `sourceFrame` is sampled in fractions, so nothing is held. Sea, sky and weather go by the time that really passes (`Cut::now`), not by the keyed one, and so do the whales, the second bathysphere and the sign (`Cut::ride`). The score follows the same curve and is not stretched. `ride.tagline` says when the words under the sign begin, how fast they are written, and where.

The director's `sample` result includes the selected route’s `vehicle` pose and active `view`. The film camera reports the lighthouse lens in city coordinates and its off-axis center. Use the passenger configuration for ray picking. Optional `exteriors` intervals are scouting tools only. The trailer ignores them. The route, lens angles and scale are estimates from the supplied gameplay. Optional private stills supply the eight passenger projector slides.

### Check the ride against the capture

Run from the repository root after building the director and baking the film. Use the full 2560 × 1440, 60 fps capture `36692.mp4`. Ride zero is approximately 04:30.300 in this recording. The statue at ride 22.7 s corresponds to 04:53.000. Check the closing shutter near 05:40.900. This alignment is a visual estimate. The tool recognizes the filename. For a renamed copy, supply `--offset 270.3`. Other files default to zero for clips already trimmed to the ride. The comparison requires FFmpeg and ImageMagick with DejaVu Sans.

```sh
python3 director/compare_arrival.py /path/to/36692.mp4 --width 320
python3 director/compare_arrival.py /path/to/36692.mp4 --width 240 --motion
```

The comparison temporarily disables exterior cuts to preserve the original passenger angle. Open `build/arrival-review/review.jpg` for stills or `build/arrival-review/motion.mp4` for a silent 4 fps timing check. Each pair shows the capture on the left and a center crop of the wider engine frame on the right. The individual PPM files retain the entire cinema frame. Stills show both clocks. Seeks stop at least 50 ms before the end of the source file. Use `--full` to keep the production reflection, sampling and façade settings. Check `render.log` for the mesh selected for each frame. Keep the capture and review outputs local.

### Passenger viewport

The passenger is Jack, on the one rig of the film. He bows under the hatch, steps on its sill, pulls the lever, turns and goes down on one knee, for the window is low: 1.15 m is the height of a kneeling man's eyes. The lens is on the bone of his head (`Room::eyes`). He sees his boots at the sill, his shadow before the window, and once, in the shaft from 0:30 to 0:34, his own hands and knees. From 7.6 s of the wait his head is still and looks level, so the hatch round the picture is drawn once. The camera that follows sees the same man go in. `make check-cabin` holds his boots, his hand on the lever and his eyes against that room. [cabin.hpp](../director/cabin.hpp) holds that cabin and what passes its window where the city does not reach: the dock, the shaft with its marks at 10 and 18 fathoms, the lamps of the lock and the landing. They are solid rooms in metres, marched by distance, with their own lamps and shadows. [boarding.hpp](../director/boarding.hpp) moves through them on the clock of the wait. Private stills under `local-assets/projector/` take their place if there are any.

The same hatch frames the ride from the projector to the landing, and what it hides is not drawn. `production.ride.port` is `true` in [arrival.json](../shots/arrival.json). Set it to `false` for the bare view of the city, for a whole shot or in a single request of a session. `lock` is the second of the ride at which the craft begins to climb between the lamps. `shutter` draws up the canvas. `tint` is three linear RGB multipliers for the passenger's ride only.

```jsonl
{"op":"preview","time":47,"output":"build/cabin.ppm"}
{"op":"preview","time":47,"port":false,"output":"build/full.ppm"}
```

`python3 director/check_port.py` checks that the cabin covers both sides and nothing in the middle. The rooms, their sizes and the colour are estimates from the capture by eye.

## Lighthouse entrance

The [station inspection](../shots/entrance.json) and [ride](../shots/arrival.json) resolve `production.intoCityObj` relative to the JSON file. Keep the original 3ds Max export at `local-assets/into_the_cit.obj`. The repository excludes local assets. Preview metadata reports `INTO_CITY` when the replacement is active. If the file is missing, `allowProceduralEntrance` enables the original sign. Set it to false to require the mesh. A malformed or incompatible file fails validation.

The supplied 408-vertex mesh contains **INTO THE CIT**. The adapter faces the beveled surface toward the camera, fits its curved baseline to the final ring, and adds a matching extruded Y. It uses the renderer's station shader. The three earlier inscriptions and the station structure remain procedural. The adapter is specific to this coordinate system. It leaves ordinary OBJ import and the original trailer alone.

The reference view around 60.4 seconds places the arch above the transit seal with the lamps brighter than the inscription. The shot widens its lens as it approaches, and the local station dims the last sign with a brief blue glint on its right. The comparison uses the height of the frame because the render is wider than the reference. Frame 2062 is the closest frame in the extended cut.

```sh
build/director shots/entrance.json preview build/lettering.ppm 4
build/director shots/arrival.json preview build/approach.ppm 60.4
python3 film.py frame 2062 --shot shots/arrival.json --width 960 -o build/approach.png
```

## Exterior detail

Use [facade.json](../shots/facade.json) to scout the HOTEL exterior. Render frame 1008 to see the sign, then 1056 for a tighter look at the windows.

```sh
python3 film.py frame 1008 --shot shots/facade.json --width 960 -o build/hotel.png
build/director shots/facade.json pick 480 204 2
```

In production city mode, the director uses the original tower setbacks. Set `production.floorHeightMetres` to a value from 2.4 to 5.0 to change the spacing of the window rows on stepped towers. The 3.2 m default gives 32 film units per row. This is an artistic estimate. The distant shader and the near geometry share the same grid, even when the extra geometry is disabled. The original trailer keeps its authored spacing.

The hotel pass at 00:42 in the supplied descent clip shows paired lights separated by a narrow crossbar. At 900 × 506, one column around x = 335 has pairs approximately 19 pixels tall near y = 72, 191 and 310. Allowing for an intervening row gives an estimated 60-pixel pitch. The design uses 34% of the pitch for the opening and divides it at the midpoint. Perspective and unlit rooms limit the precision of that estimate. The walkway around 00:30 is closer to the lens than the hotel. The overhead 4K clip primarily shows the spacing of the skyline. Neither provides an absolute length reference.

The director builds one additional ray-tracing mesh per frame for nearby details. The distance to each wall, row or bay determines its detail. This works in isolated and composite city shots. Imported assets and other building styles keep their existing geometry.

| Approximate range at default scale | Detail introduced |
|---|---|
| 24 m | Individually illuminated tube letters and backing on qualifying front walls |
| 18.5 m | Bronze ribs with rounded edges |
| 13.5 m | Pipe and conduit runs in edge bays |
| 11 m | Upper and lower glass panes recessed behind projecting frames |
| 9 m | Pipe clamps, vent boxes and louvers |
| 7.6 m | Raised brass relief on reinforcing plates |
| 6.2 m | Rounded bronze trim and transoms |

Set `production.facadeScale` between 0 and 2. The default is 1. A value of 2 doubles the ranges and increases memory and build time. Zero disables the extra mesh. These are design distances at ten film units per metre, pending a known-size reference. Some parts switch discretely, so review moving shots for visible transitions. The windows reuse the existing room lights and approximate reflections without modeling indoor spaces.

Preview JSON reports generated counts under `facades`, including nearby geometry outside the frame. A pick on the new geometry returns `"subject":"facade"`. The words on the signs are procedural placeholders.

## Camera locks

Use a top-level `lock` in isolated city shots. Start with [bathysphere.json](../shots/bathysphere.json). The simulation clock drives the mount at 24 fps. Film frames 876–923 cover the approach to the statue.

```sh
build/director shots/bathysphere.json sample 1
python3 film.py movie --shot shots/bathysphere.json --start 876 --end 924 --width 480 -o build/ride.mp4
```

| Mode | Example lock | Behavior |
|---|---|---|
| Track | `{"subject":"mother","mode":"track"}` | Keep the keyed camera position and look at the subject |
| Follow | `{"subject":"bathysphere","mode":"follow","offset":[0,35,-140]}` | Move with the subject and look back at it |
| POV | `{"subject":"bathysphere","mode":"pov","bank":true}` | Look forward from the subject, including its bank |

Offsets use right, up and forward in film units (10 per metre). The default bathysphere POV sits 31 units forward of the center, just outside the hull. There is no cabin overlay or collision avoidance. Set `bank` to false for a level horizon. The optional `aim` vector shifts the target in the same axes. For POV the target starts 100 units ahead of the camera. Keys retain field of view and roll in all modes. Keep valid position and target values for the unlocked view.

Subjects include `bathysphere`, `mother`, `calf` and named map anchors returned by `list`. Whale mounts use the nose and body orientation while the animal is present. Static anchors face negative Z. In a session each request can override the shot lock or release it with `"lock":null`. An explicit camera also releases the lock unless the request supplies both. Try these lines with `build/director shots/bathysphere.json session`.

```jsonl
{"op":"sample","time":1}
{"op":"preview","time":1,"lock":{"subject":"bathysphere","mode":"follow"},"output":"build/chase.ppm"}
{"op":"sample","time":1,"lock":null}
```

## Match cut and reflections

For frames 0–359, use `production.mode` set to `match`. The eye is at the origin in iris radii. The same lens maps into the lighthouse in Fresnel radii. Keep the origin in front of the camera through the overlap. This is a timed optical dissolve between two spaces. The storm and the descent retain their own clocks.

Set `production.reflectionSamples` from 0 to 8. Zero retains the original environment shading and is the film default. City and match default to one specular ray. Try four for wider, softer reflections on rough metal. More samples cost CPU time. Glossy surfaces, window panes and glass domes trace nearby geometry with a single bounce and distance-dependent attenuation. Misses use the environment. The opening cornea samples the animated skyline from a fixed vantage with a view-dependent reflection direction. The effect retains the authored fade into the lamp. This approximation omits multiple reflected bounces and indirect diffuse lighting.

## Production queries

In production, list and inspect report named map anchors. Compose uses a landmark's approximate layout center. Only isolated city mode has a single 3D ray for pick. Local OBJ additions use their full-detail geometry, with bronze shading, in both city views. The distance setting controls imported mesh residency. The film's existing landmarks share a baked mesh, so replacement, layout LOD controls, proxy room effects and near queries remain layout-only.

## Scout a layout from a terminal

Claude Code and Codex can run the same commands. All coordinates are world units, with Y up, east along +X and north along −Z. Positions use the stylized trailer map scale. Camera targets are absolute points. Output is JSON on stdout, with errors on stderr and a nonzero exit status.

```sh
d=build/director
s=shots/descent.json
$d "$s" list
$d "$s" inspect "Fontaine Futuristics"
$d "$s" near 140 4
$d "$s" pick 480 204 2.5
$d "$s" sample 2.5
$d "$s" compose "Welcome Center" 60 80 220 > build/pose.json
$d "$s" key 3 build/pose.json > shots/alternate.json
$d shots/alternate.json preview build/alternate.ppm 3
```

- `list` returns named anchors and total counts. `near RADIUS [SECONDS]` searches instance bounds from the camera. `inspect ID` returns the base, bounds, center, prototype, yaw and mesh paths.
- `pick X Y [SECONDS]` returns the visible surface, point and normal at a top-left-origin pixel. Empty water returns null. For a distant cluster, approach it or increase `render.lod` to resolve individual buildings.
- `compose ID DX DY DZ` aims the first camera at the bounds center from the given world offset. Check for obstructions with a preview. `key TIME CAMERA.json` inserts or replaces a pose and prints the entire revised shot. Write to a new file alongside the original to preserve relative paths. Redirecting to the input would truncate it.
- `session` accepts one JSON request per line and keeps mesh data resident between requests. Each line gets a JSON result or error. Restart a session after editing scene settings. To iterate on a pose, pass a camera object directly.

```sh
build/director shots/descent.json session <<'REQUESTS'
{"op":"near","time":4,"radius":90}
{"op":"preview","output":"build/look.ppm","camera":{"position":[65,265,128],"target":[-178,45,-315],"fov":44,"roll":2}}
{"op":"pick","x":480,"y":204,"time":0}
REQUESTS
```

## Fly and save a pose

Run `python3 director/freecam.py shots/descent.json`. Drag to look, use W/S to fly, A/D to strafe, Q/E to descend or climb, left Shift to accelerate, Z/X to roll and I/O to zoom. Enter saves a new camera JSON under `build/` for the key command. F5 reloads the shot from disk at its first key. Escape exits. Movement has no collision or surface restrictions. Lower width and height together for faster navigation.

## Layout shot settings

Edit the JSON directly. Each one-shot invocation rereads it. No rebuild is required.

| Field | Meaning |
|---|---|
| `keys` | Ordered keyframes starting at zero seconds. Each has time, position, target, vertical fov in degrees and optional roll in degrees. Position and target must remain distinct throughout the move. |
| `ease` | Outgoing interpolation per key. `smooth` eases to rest, `linear` moves uniformly and `hold` cuts at the next key. Roll interpolates numerically, so 0 to 360 makes a full turn. |
| `fps` | Integer 1–240. The final key sets the exclusive end time. One key produces one frame. |
| `seed` | Unsigned integer controlling procedural layout. Keep it fixed when comparing shots. |
| `render` | Width, height, view distance and LOD multiplier. Higher LOD keeps detail farther away. Toggle occlusion for comparisons. Rooms adds view-dependent recessed interiors to nearby lit windows. |
| `lighting` | Linear RGB water tint, exponential fog density and exposure multiplier. |
| `assets` | Optional array of local mesh instances. Paths resolve relative to the JSON file. |

Render into a fresh directory to avoid stale frames from a longer take.

```sh
take=$(mktemp -d build/take.XXXXXX)
build/director shots/descent.json sequence "$take"
ffmpeg -framerate 24 -i "$take/%06d.ppm" -c:v libx264 -pix_fmt yuv420p \
  -metadata comment="$(python3 -c 'import film; print(film.DISCLAIMER)')" "$take/shot.mp4"
```

Use the fps returned by the director. The example produces 120 silent frames. Keep the [fan-work notice](../DISCLAIMER.md) with exports.

## Local extracted geometry

Keep your own exported static meshes and private shot files under ignored `local-assets/`. The public sample uses only generated geometry. The director does not extract Unreal packages. Export triangulated Y-up OBJ files or convert a local GLB, PLY, STL or OBJ with the optional helper. It flattens scene transforms and prints an instance entry with dimensions. Use `--z-up` for Z-up inputs and `--scale` to convert units.

```sh
python3 -m pip install trimesh numpy
python3 director/import_mesh.py local-assets/arch.glb local-assets/arch.obj
```

For a shot under `shots/`, replace the assets array with entries like this. Omit medium and low if only one mesh exists.

```json
[
  {
    "id": "arch-west",
    "file": "../local-assets/arch.obj",
    "medium": "../local-assets/arch-mid.obj",
    "low": "../local-assets/arch-low.obj",
    "position": [-178, 12, -560],
    "size": [36, 54, 10],
    "yaw": 25
  }
]
```

To substitute a local mesh for a stand-in, use an existing landmark name as the ID, add `"replace": true` and omit position to inherit the map anchor. For example, `{"id":"Arcadia","replace":true,"file":"../local-assets/garden.obj","size":[85,60,85]}` replaces the Arcadia tower. Inspecting a mesh loads its full-detail geometry and reports vertex and triangle counts.

The origin is bottom center. Size specifies full X/Y/Z extents before yaw in degrees about Y. All LODs fit these dimensions. Repeat a path with different IDs and poses to share geometry. Imported geometry uses a common metal finish. Texture maps, skeletal animation, materials and game-specific shaders are outside this version.

## How visibility works

A 256-unit XZ grid groups shared mesh instances. Cells are visited near to far. Projected bounds outside the frame drop out. The depth buffer rejects fully covered bounds only when every sample is closer than the nearest possible surface. Bounds crossing the near plane stay eligible. Triangles are clipped before projection.

At LOD 1, individual objects switch at 185 and 600 units from their bounds. Beyond 860 units from a cell, the procedural buildings collapse into a merged skyline. Imported meshes remain independent. Up to four asynchronous file reads run at once. Freecam draws proxies during loading. Offline frames wait for all requested meshes. Leaving the distance range evicts inactive meshes. Memory scales with the selected in-range geometry. There is no hard byte budget.

The layout scene is a lighting and placement preview. Landmark towers are stand-ins. The detailed prison cavern, full trailer effects and production-quality shading remain separate work. Hard LOD switches can pop. The room effect samples a virtual wall behind the glass. There are no walkable rooms, flooding or air-water transitions.
