# City director

The director is a standalone C++17 CPU preview renderer for underwater exterior shots. It shares the trailer’s [district plan](../src/rapture.h) and math. It has its own meshes, lighting, camera and frame output. Editing [descent.json](../shots/descent.json) changes the director shot. The existing 63-second film still uses its original camera and renderer.

## First render on Linux or WSL2

From the repository root, install a compiler and JSON headers once. The optional viewer needs Tk and a display. FFmpeg is only needed for encoding or converting frame files.

```sh
sudo apt-get install build-essential nlohmann-json3-dev python3 python3-tk ffmpeg
make director
make test-director
build/director shots/descent.json preview build/city.ppm 2.5
ffmpeg -y -i build/city.ppm build/city.png
```

If system headers are unavailable, install `nlohmann_json` in the active Python environment before building. The Makefile detects its include directory. After compilation the CLI reads local files without Python, a display, network access, Blender or MCP.

## Direct a shot from a terminal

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

## Shot settings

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

The scene is a layout and lighting preview. Landmark towers are stand-ins. The detailed prison cavern, full trailer effects and production-quality shading remain separate work. Hard LOD switches can pop. The room effect samples a virtual wall behind the glass. There are no walkable rooms, flooding or air-water transitions.
