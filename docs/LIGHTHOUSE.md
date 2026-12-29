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

The renderer supplies missing wall backing, cornices, landing and lamp bases with procedural geometry. It assigns four existing surface finishes. This is an exterior approximation with no walkable interior. The separate inspection GLB has the solid globe, available small textures and nine reconstructed objects labeled by name. It is for inspection only.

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

## Optional hand geometry

Use the XR hand GLB from the private upload. Blender 4.3 bakes five poses from its rest rig. The renderer interpolates those poses at the existing wrist anchors in the surface reach, first-person swim and procedural fallback. The wide shot uses the full rig including its own hands.

```sh
blender -b --python-exit-code 1 -P director/reach.py -- local-assets/Do_Hand_DetailedRiggedAnimated_shared_16022026.glb local-assets/reach.bin
export SECOND_SEA_HAND="$PWD/local-assets/reach.bin"
```

With a prepared cache, only the export is needed. Set it before starting each worker. Unset it to use the procedural hands. Keep the original GLB private. Check finger separation against the fire at frames 44 and 73, then the underwater silhouette at 155.

## Underwater reveal and wide storm

The December 28 edit uses the supplied 3840 × 2160 underwater clip for the appearance of the city below the wreck. The reference continues into another location. The film keeps its own six-second underwater slot, with one edit shared by extended, jack and follow. What each camera sees of it is its own.

| Frames at 24 fps | Action | Check |
|---|---|---|
| 0–107 | Burning wreck and lighthouse at water level | Check Jack from behind in wide and his reaching hand in first person. |
| 108–251 | City below | Extended shows the lighthouse, waterline and Rapture together as Jack rises. Follow stays behind him underwater. Jack sees his own arms. |
| 252–359 | The call | Cut straight to the storm at 10.5 seconds. Keep the entire tower in view until the third bolt. Check lightning at 270, 288 and 324. Jack is on his way to the steps. |
| 360–503 | At the steps | He climbs out, goes up the western flight past the lamps and stands at the door on the east landing. |
| 504 onward | The second sea | Continue the storm move into the descent. Preserve the city whale and calf, their camera locks and the later bathysphere route. |

The opening has no whale insert, iris reflection, beacon close-up or transition flash. The three offscreen notes and thunder remain on their existing cues. No soundtrack, boarding, ascent or duration changes. The reference comparison pairs similar actions, so the two columns use different timestamps. The skyline needs more irregular building heights.

To review locally, render frames 108 through 251 and 252 through 359 with the same settings. Inspect the last split frame beside the first surface frame. The Director match preset uses the same crash sequence and enables its free camera for the surface. The prepared caches are in the production pack.

### Split-level recovery

The exterior camera uses the split in `src/descent.h` for frames 108–251.
The camera holds at story clock 39.65 s. The wave and weather simulation
samples seconds 60–66 so the lens stays clear of the later stair approach.
This is an independent storm phase. It is not a continuous water simulation
across the cuts. The swimmer uses local clip seconds 0–6. The start and end
of his lens-space path in `src/split_swimmer.h` are staged by eye. His head
reaches the moving wave before the cut to the existing swim. He is absent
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

Run `python assets/unpack.py` from the repository root. Both film and Director use
`local-assets/swimmer.bin`. Set `SECOND_SEA_SWIMMER` to another SSJ1 file for
comparison or an empty string to inspect the empty split. Without the pack the surface and split omit Jack and follow uses a procedural proxy.
Remove an older local swimmer.bin before unpacking the new revision.

At the surface the wide camera sees Jack facing the tower. The foreground
waterline follows a limited range of wave heights to retain his shoulders in
the crop. This is a staged waterline, without buoyancy simulation. The first
person view retains the hand. Compare with `build/renderer build/cache 480
--crash-pov jack 44 155` and the same command with `wide` (raw RGB24).
Underwater the spine curls and turns, the left arm reaches before the right,
and the knees flex out of phase. The last storm wide remains a distant tower
shot. No cut timing changed.

### Underwater recovery V4

The six-second underwater sequence (film frames 108–251) defaults to the
69-joint V4 body and hands. Wide and Follow use the same sampled, hip-relative
pose. Jack sees the arm triangles of that pose from a head-relative eye mount.
He watches his own hands, tilts his head with them, and the eye sits 34 cm back, so that both stay in the picture.
The existing root placement and attitude in `crash.h` and `split_swimmer.h`
remain the camera blocking; the V4 root transform is removed during export to
avoid moving or rotating him twice. The 6.4-second original action is sampled
into six seconds, without changing the film clock, city, shaft, vessel or
surface-to-steps path. The separate 59+8-joint SSJ1 cache remains the default at
the surface, swimming to the tower and on foot. Facial animation is excluded.

`assets/unpack.py` verifies and installs the new `underwater_v4.bin`. Set
`SECOND_SEA_RECOVERY_V4` to a different SSJ2 path, or to an empty string to
compare legacy motion. An explicitly set `SECOND_SEA_SWIMMER` takes precedence,
including the empty string used for empty-split tests. Invalid or missing V4
caches fall back to SSJ1, then to the existing procedural paths.

The source motion is independently authored, not recovered motion from the
game. In a private working folder, build the editable Blender master from
the owner-supplied DAE and adjacent textures, then pack its skin for the
native renderer:

```sh
blender -b --python-exit-code 1 -P director/recovery_v4_build.py -- /private/JackRyan.dae /private/v4 shots/jack-recovery-v4.json
blender -b /private/v4/Underwater_Rig.blend --python-exit-code 1 -P director/prepare_recovery_v4.py -- assets/underwater_v4.bin.xz
# Refresh its entry in assets/SHA256SUMS; replace the old local copy before unpacking.
python3 assets/unpack.py
make check-recovery-v4
```

SSJ2 stores little-endian counts, the original triangle indices and face
flags, a hip-relative rest mesh and up to five bone weights per vertex, then
769 samples of 69 rigid skin transforms (unit quaternions and decimetre
translations). The native evaluator interpolates at fractional film times
and blends dual quaternions to preserve volume. Runtime rendering does not
need Blender, a GLB loader or reference footage. The prepared asset is
439,692 bytes compressed; original model archives, Blender master, textures,
and reference recordings remain private.

The native test renders arm-ray coverage, checks fractional motion and
bounds, and rejects missing caches. A separate comparison of five sampled
native meshes to the Blender-evaluated mesh, with its root removed, found
0.067 mm RMS and 0.149 mm maximum vertex displacement due to quantization.
These are mesh-level checks only; the full composite, face visibility in
the existing exterior staging, and the first-person background alignment
need production review. There is no fluid, deformable clothing or face solver.

### The swim to the lighthouse

`src/swim.h` has one path in the lighthouse's own frame. Three cameras look at it: from outside, through his eyes
(`--crash-pov jack`) and from close behind (`--crash-pov follow`). He swims with an overarm stroke of 2.1 seconds, comes to
the foot of the western flight at frame 389, passes the four lamps and stands at the door at 499. The imported tower has a
bare wall there, without the doors, the lettering or the statues of the game. The gilded doors with the round R disc come from the
film's own model (`World::doorway`). `tests/blocking.cpp` checks his pace, that his eyes stay over the water, and where he ends.

To rebuild, work in a disposable private directory with JackRyan.dae and
MaleBodyJack_DIFF.png and MaleHeadJack_DIFF.png from the supplied archive.
Run `blender -b --python-exit-code 1 -P /absolute/path/to/director/jack.py`
with Blender 4.3. This replaces face.png, three.png, swim.png, Jack-Portrait.glb
Jack-Recovery.glb and swimmer.bin in that directory. The rig reconstructs 59 joints from bind
matrices, adds eight weighted twist joints across the upper arms, forearms, thighs and calves, and keeps the portrait geometry adjustable from 0 to 1. Hair and brow
tints are vertex colors. The single frontal reference leaves profile depth
approximate. Jack-Portrait is the rest model. Jack-Recovery includes the six-second action at 10 Hz in local space. The film supplies world motion. Both GLBs use multiple weight sets. Edit pose() to change motion.

SSJ1 has a four-byte magic, then little-endian uint32 vertex, triangle and
sample counts. The 12,576 uint16 index triples precede 61 samples at 10 Hz.
Each holds 7,116 signed int16 XYZ triples at 2,000 units per decimetre,
body first and head starting at vertex 4,809. Playback interpolates positions
and rebuilds smooth normals. Compress with xz -4 and refresh assets/SHA256SUMS
when replacing the pack. Unpacking retains existing local overrides.
