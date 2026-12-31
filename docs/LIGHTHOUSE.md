# Lighthouse static layout

Use a private copy of the base 142/56 Lighthouse BSM. Keep the source and generated files under ignored local-assets. Run these from the checkout root with NumPy and the native director installed.

```sh
python -m director.check_lighthouse local-assets/0-Lighthouse.bsm
python -m director.lighthouse local-assets/0-Lighthouse.bsm local-assets/Lighthouse-v3
build/director local-assets/Lighthouse-v3/scene.json inspect StaticMeshActor_180
build/director local-assets/Lighthouse-v3/scene.json preview build/entrance.ppm 5
```

Choose a new output directory for each import. If using the prepared archive, unpack under local-assets and skip both Python commands.

## Reading the scene

- layout.json preserves source locations, rotator ticks, uniform scale, mesh IDs, zero-based face ranges, material IDs, skin overrides and modifier references. A zero reference is empty. Join the actor's bindings to materials by numeric ID. Modifiers are recorded only.
- scene.json uses the last entrance sign as origin. X, Z, Y become director X, Y, Z. The default --scale 0.1 is a working estimate. Verify against known dimensions before transferring to production. The five-second camera move is for inspection only.
- OBJ variants share geometry across matching rotations and bindings. They carry UV0 and usemtl bsm_ID_finish tags. The native preview approximates green lettering, lights, stone and brass by name, with metal as fallback. The importer embeds available BC1 diffuse mips as #bsm_rgb comments. Other OBJ readers can ignore them. Material graphs, transparency and moving actors remain open.
- assetsOnly removes generated city geometry in the director. Existing shots and all three film cameras keep their usual world. The layout keeps 894 opaque placements. One unbound BatPath guide and 14 additive LightBeamShader volumes are recorded separately from opaque geometry.

The package check covers 910 static actors, including one without a mesh, 259 mesh definitions, 104 actors with skin arrays and the four sign sections. The importer validates triangle ranges and bounds. This reader assumes the observed Lighthouse serialization and trusted local input.

## Shading and route review

Reimport older scenes to get texture data. The reader validates mip dimensions and decodes small diffuse maps for 160 material references. Generated tags use one UV per position. The director clips UVs at the near plane, uses perspective-correct interpolation and bilinear wrapping, then adds contact shading, angle-dependent environment highlights and wavelength-dependent attenuation. Set `render.surfaceDetail` to false for the basic layout shader. This switch does not change film quality. For the production cameras, the entrance uses green lettering, light spill tied to each inscription and patina-dependent variation in the metal finish. Both cameras keep the existing ray tracer and timing.

Use `layout.json` to inspect Diffuse, NormalMap, SpecularColorMap and Emissive references where present. Only diffuse images are sampled. Low-resolution mips cannot restore fine lettering. The unmodified final sign in the layout still ends at CIT. Production adds the Y.

The 106 points in `routeGuide` are in director coordinates, from the centers of welded four-corner BatPath sections. The importer checks ring sizes and triangle continuity. This path includes the final upward bend. Use it for spatial comparisons only. The source motion study below decodes BathyPath_Full and Full52a separately. The five-second preview is a straight test move, independent of the guide and the film.

## Surface lighthouse in the film

The production ray tracer accepts a prepared coast mesh for the surface shots. From the checkout root with the project requirements installed, use a fresh destination.

```sh
python -m director.coast local-assets/0-Lighthouse.bsm local-assets/coast.tri
export SECOND_SEA_LIGHTHOUSE="$PWD/local-assets/coast.tri"
build/renderer build/cache 960 324 420 456 > build/coast.rgb
ffmpeg -f rawvideo -pixel_format rgb24 -video_size 960x408 -i build/coast.rgb build/coast-%02d.png
```

The last two commands require a built renderer and baked caches. With the prepared coast.tri, skip the Python step. Set the environment variable before starting a renderer or director process. Unset it to use the procedural tower. Keep the same setting on every render worker. Render workers load the prepared mesh.

The 142/56 exporter places 65 exterior components using the map transforms. It keeps the wings, halo and stair assembly and removes the solid globe by connected component. The working lens, lamp cage, submerged lock and foundation stay in the renderer. A uniform fit places the globe at the film origin and the water surface at −368. This is a film scale estimate. The assembly faces the wing span toward the opening camera. The stairs face sideways relative to the statue.

The renderer supplies missing wall backing, cornices, landing and lamp bases with procedural geometry. The map's stairs end at the mean sea and are hollow below: the renderer continues them by twelve steps and puts the islet under them (`World::island`). `make check-blocking` looks at it from the sea. It assigns four existing surface finishes. This is an exterior approximation with no walkable interior. The separate inspection GLB has the solid globe, available small textures and nine reconstructed objects labeled by name. It is for inspection only.

Compare frames 324, 420 and 456 at the same exposure in both modes. Check the optic, wing silhouette and entrance against gameplay before approving the shot.

## Source motion study

Use the original local 142/56 base map, NumPy and SciPy. The layout argument points to a prepared directory containing layout.json, scene.json and its assets. Use a fresh output directory and a layout without source-ride.json.

```sh
python -m director.motion 0-Lighthouse.bsm local-assets/Motion --layout local-assets/Lighthouse-v3
build/director local-assets/Lighthouse-v3/source-ride.json preview build/ride.ppm 126
```

The five known wrappers yield 13 clips. The decoder removes overlapping spline block samples and checks quaternion lengths. Names follow metadata order. NPZ stores seconds, local transforms (translation XYZ, rotation XYZW and scale XYZ) and optional reference XYZ and yaw. CSV uses the reference when available and otherwise reports the first local track. Skeleton binding and event timing remain unverified.

The inspection scene uses the BatPath origin, reference translation and yaw, and a provisional 65 degree lens. BathyPath_Full has 6,001 samples over approximately 200 seconds including the end hold. Review the rings at 124, 126 and 132 seconds. All film cameras retain their shared edit.

## Prepared neon kit

Unpack Rapture-Neon-Assets.zip and point the compiler at the directory containing bindings.json. It requires NumPy and FFmpeg. Skip compilation if using the prepared neon.bin.

```sh
python -m director.neon local-assets/Neon local-assets/neon.bin
export SECOND_SEA_NEON="$PWD/local-assets/neon.bin"
build/director shots/arrival.json preview build/neon.ppm 54
```

Set the variable on each worker before launch. Unset it for the procedural signs. SSN1 stores 15 little-endian panels with triangle UVs and RGBA atlases. The four main signs, Collection, walking figure and hotel can use imported geometry. Other panels remain unmounted. Source mip resolution varies from 64 to 256 pixels. The tracer samples diffuse and emission separately, uses the existing reflection and bloom passes and approximates the gas intensity. Check the lettering in motion before approving brightness.

## Opening reference

Match 37192.webp from the waterline. In first person keep the wreck and dark reaching hand on the left and the beacon near 70 percent across the frame. Preserve deep teal troughs, warm fuel reflections, slanting rain and a lavender backlight behind the tower. Check frames 19, 44 and 73 for silhouette separation and wave occlusion. The wider film crop and the tower's apparent size still need review.

## Jack's hands

The surface reach, first-person swim, underwater arms and exterior body all
use the same weighted mesh and articulated fingers from the required Jack rig.
The opening hand remains framed at the existing wrist anchor. There is no
separate hand mesh, enable switch or procedural substitute.

## The island

The imported tower stands on a [small rocky island](RAPTURE_MAP.md#the-rock). The 142/56 Lighthouse map has two visible `RockSmallB` actors on the −X, −Z side. Both cross mean sea level. Together they cover only part of the shoreline. The map also contains underwater structures, including the tunnel connection.

**From the map** — The two rocks use the same transform as the tower and stairs. The renderer assigns them basalt. To regenerate the prepared vertices and faces from the private map, run the following from the checkout root and rebuild the renderer and director.

```sh
python3 -m director.island local-assets/0-Lighthouse.bsm > src/island.h
```

**Reconstructed** — `World::isle` and `World::island` in `src/model.h` form the supporting shelf and basalt between the stairs and tower. Both flights continue twelve steps underwater. The shaft and lock retain their film geometry. Inspect the shelf in a wave trough from −Z and check both flights from +X.

**Room for it**, in film units, 10 to the metre. The tower is at x = 0, z = 0, the door on +x, Jack's flight on +z. Mean sea -368. At the steps the storm piles it up and the bottom flattens the rollers (`Ocean::shoal`): there it stands from -366 to -356, and the lowest steps of the map are always covered (owner, 2026-12-31). Before, it fell to -402 and bared them all.

| What | Where |
|---|---|
| Foundation it can stand on | An octagon 84 from the middle, top at -404 (`shaft`, in the `tower` mesh) |
| Head of the shaft, further out | An octagon 112 from the middle, top at -436 (`casing`, in the `rock` mesh). Open in front, x from -64 to 64 and z over 84: the bathysphere comes out below, so no rock there |
| Jack's lane | He swims in from (11, 126) to (37, 56), at the height of the sea, stands up there with the water at his hip, and goes up the flight (`Swim::WAY`). Keep the rock out of it, and out of the way of the second flight on -z |
| Wide lens on the steps | At (38, -343, 147) from frame 408 on. Rock in front of the steps can hide him |
| The berg that knocks | `KNOCKED`: it stops at x = -80, z = 34, at 38.8 s of the story, and `score.py` has the clang. If the shore lies further out it has to stop there |
| Floes | None nearer than 182 to the middle |
| Surf and spray | `src/sea.h` and `src/lighthouse.h` use the same contour. The renderer casts 720 horizontal rays against the finished tower mesh 0.3 m over the mean sea, half a metre below where it stands there. Waves modulate foam and spray around that fixed contour |

**Checks.** `stands()` in `tests/blocking.cpp`: rock under the stairs, none through a step, room for Jack. Then `make check-lighthouse check-blocking check-jack` and `director/check_world.py`. Look at Wide 255, 300, 360, 430, 700 and 1100, Follow 384 and 430, Jack 168 to 250 and 365 to 492.

## Underwater reveal and wide storm

The December 28 edit uses the supplied 3840 × 2160 underwater clip for the appearance of the city below the wreck. The reference continues into another location. The film keeps its own six-second underwater slot, with one edit shared by extended, jack and follow. What each camera sees of it is its own.

| Frames at 24 fps | Action | Check |
|---|---|---|
| 0–143 | City below | Extended shows the lighthouse, waterline and Rapture together, the cabin of DF-0301 going down and Jack coming out of it. Follow stays behind him, first in the cabin. Jack sees his own legs and arms. |
| 144–251 | Burning wreck and lighthouse at water level | Check Jack from behind in wide and his reaching hand in first person. |
| 252–359 | The call | Cut straight to the storm at 10.5 seconds. Keep the entire tower in view until the third bolt. Check lightning at 270, 288 and 324. Jack is on his way to the steps. Tower and burning tail hold still in the picture, and at 344 it cuts to the steps. |
| 360–503 | At the steps | He climbs out, goes up the western flight past the lamps and stands at the door on the east landing. |
| 504 onward | The second sea | Cut to the whole city under the water line, which holds still from there on. Preserve the city whale and calf, their camera locks and the later bathysphere route. |

The opening has no whale insert, iris reflection, beacon close-up or transition flash. The three offscreen notes and thunder remain on their existing cues. No soundtrack, boarding, ascent or duration changes. The reference comparison pairs similar actions, so the two columns use different timestamps. The skyline needs more irregular building heights.

To review locally, render frames 0 through 251 and 252 through 359 with the same settings. Inspect the last split frame, 143, beside the first surface frame. The Director match preset uses the same crash sequence and enables its free camera for the surface. The prepared caches are in the production pack.

### Split-level recovery

The exterior camera uses the split in `src/descent.h` for frames 0–143.
The camera holds at story clock 39.65 s. The wave and weather simulation
samples seconds 60–66 so the lens stays clear of the later stair approach.
This is an independent storm phase. It is not a continuous water simulation
across the cuts. The swimmer uses local clip seconds 0–6. His
path in `src/plunge.h` is the one all three films use. His head is just
under the surface at the cut to the existing swim. He is absent
from the later split because he has entered the tower by then.

For a matched pair, use the same production environment and cache.
Frame 155 is Director frame -1441 in the extended cut.

```sh
python3 assets/unpack.py
python3 -c 'from director.delivery import Cut; Cut("extended")'
export SECOND_SEA_LIGHTHOUSE=local-assets/coast.tri
build/renderer build/cache 640 155 > film.rgb
build/director build/trailer.json raw -1441 -1440 640 > director.rgb
cmp film.rgb director.rgb
```

### Wide swimmer

Run `python3 assets/unpack.py` from the repository root. Film and Director
require `local-assets/jack.bin` and `local-assets/jack.jtx`; missing or corrupt data stops rendering with
an installation error, rather than dropping Jack or rendering a substitute.

At the surface the wide camera sees Jack facing the tower, from 5 m behind the
lens of the other two films (`Storm::BACK`, the owner's choice). The foreground
waterline follows a limited range of wave heights to retain his shoulders in
the crop. This is a staged waterline, without buoyancy simulation. The first
person view retains the hand. Compare with `build/renderer build/cache 480
--crash-pov jack 44 155` and the same command with `wide` (raw RGB24).
Underwater the spine curls and turns, the left arm reaches before the right,
and the knees flex out of phase. The last storm wide remains a distant tower
shot. No cut timing changed.

### Underwater recovery V4

The 69-joint V4 body is now the single rig throughout the film. Recovery
(frames 0–143), surface reach, travel (swim, steps, door) and stand (in
the tunnel) are separate authored motions evaluated by the same native skin
sampler. They share one bind mesh, weight set and face flags; Jack's own
view leaves out the triangles of his head and neck, and nothing else.
The recovery keys and weights are unchanged byte for byte. The original
6.4-second recovery maps into six film seconds; root placement, city,
water, vessel, camera blocking and the film clock remain unchanged.
No facial animation is included.

Build the editable master in a private folder using the supplied DAE and
textures, then prepare the rig. See [asset setup](../assets/README.md) for the companion diffuse maps and UVs.

```sh
blender -b --python-exit-code 1 -P director/recovery_v4_build.py -- /private/JackRyan.dae /private/v4 shots/jack-recovery-v4.json
blender -b /private/v4/Underwater_Rig.blend --python-exit-code 1 -P director/prepare_jack.py -- assets/jack.bin.xz
python3 -m director.dress_jack    # his motion on the lighthouse, in the cabin and in the tunnel; writes the packet, its checksum and local-assets/jack.bin
make check-jack check-blocking check-cabin
```

The export of Blender is SSJ3, the finished packet SSJ5 (`director/jack_rig.py`
reads both). It has little-endian mesh counts, triangle indices and face masks, a
hip-relative bind mesh and up to five weights per vertex, a left-wrist
anchor, then five dense arrays of 69 rigid skin transforms: recovery with
769 original samples, surface 721, travel 1,309, stand 1,273 and board 1,633; then the give of
his clothes as 32 shapes and how much of each there is thirty times a second. The
native evaluator blends dual quaternions and interpolates at fractional film times. Blender and reference video are not runtime
dependencies. The old SSJ1 and separate SSJ2 caches have been removed.
The original underwater animation was independently authored, not extracted
from the game; `director/act_jack.py` writes travel, stand and board with two-bone
reaches, so that hands and boots go to places in the world. Board is in the room of
the [cabin](DIRECTOR.md#passenger-viewport) itself, and there his eyes lead: the rest of him is put under them.

Pullover and trousers are cloth, simulated once in `director/dress_jack.py`: threads
that hardly stretch, cut up to 15% wider than he is, heavy in the air and nearly
weightless in the water, which drags at them. They are sewn on at collar, cuffs, belt and
shoes and cannot go into him. The packet keeps only how far each point leaves the
skin before it is posed, to 3 mm on average. So it stays one mesh on one rig, the
same for every camera, and nothing is simulated while a frame is drawn.

`make check-jack` checks all motions, finite geometry, fractional recovery,
that his own view is the same body without the head, that his face hides none of
it from both of his eyes, that he does not look into his clothes from within, that his clothes move, stay on him
and stay whole at the seams,
and missing/corrupt asset rejection. `make check-blocking` holds his boots, his
hands on the lowest steps and his palm at the door to the stone (6 cm for a boot and for the palm at the door, 9 cm for the hands on the steps). The previous V4 native-to-Blender
comparison found 0.067 mm RMS and 0.149 mm maximum displacement, and the
recovery keys and bind data are byte-identical. The surface silhouette,
door reach, foot placement and camera framing of the consolidated rig
still need production review.

### The swim to the lighthouse

`src/swim.h` has one path in the lighthouse's own frame. Three cameras look at it: from outside, through his eyes
(`--crash-pov jack`) and from close behind (`--crash-pov follow`). He swims with an overarm stroke of 2.1 seconds, comes to
the foot of the western flight at frame 389, passes the four lamps and stands at the door at 499. The imported tower has a
bare wall there, without the doors, the lettering or the statues of the game. The gilded doors with the round R disc come from the
film's own model (`World::doorway`). `tests/blocking.cpp` checks his pace, that his eyes stay over the water, and where he ends.

The travel motion is written by `director/act_jack.py`, which has the same path: change both and pack him again.
In `jack` the lens sits on the bone of his head (`Swim::eyes`), smoothed over a fifth of a second, and his eyes turn to
what he looks at (`Swim::gaze`): the lamps, his hands on the lowest steps, his boots, the landing, the door. Sky, sea and
rain are drawn wide and level and turned with his head (`Swim::Own`); where he looks steeply down the stone is traced again.
His body is in the traced world for its shadows (`Swim::cast`), by the storm and by the four lamps, for every camera.
