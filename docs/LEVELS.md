# Welcome Center and Medical Pavilion

Run from the repository root with NumPy and Pillow installed.

```sh
python -m director.levels local-assets/1-Welcome.bsm local-assets/1-Medical.bsm
```

Each input gets a sibling .glb and .actors.json. Running again replaces those outputs. Keep the original 142/56 packages local.

Open either GLB in Blender. The first scene separates rooms and props, façade candidates and windows by mesh name. The second holds suspected effects and city scenery. Inspect the actual sightlines before treating a façade as part of a building. Transparent materials, moving objects and original lighting are unfinished. Colored surfaces mark missing diffuse previews. Available BC1 mips are embedded up to 256 pixels per side. Mesh variants preserve actor skin overrides.

| Map | Placed / total static actors | Façade candidates | Window candidates | Embedded previews |
| --- | --- | --- | --- | --- |
| Welcome | 3258 / 3258 | 44 | 173 | 224 |
| Medical | 3695 / 3697 | 39 | 107 | 264 |

Both GLBs passed Khronos glTF Validator with zero errors and warnings. Check counts on reimport. Actor JSON preserves source transforms and unresolved entries. GLB uses X,Z,Y and 0.01 metres per source unit, based on the provisional Lighthouse scale of 0.1 director units and ten director units per metre. Check against the dock before aligning the separate map origins. No production cameras or film assets are changed.

## Compiled architecture

Toggle BSP architecture in the first scene to isolate the static props. The second scene also holds candidate invisible polygons (flag bit 0). The reader selects the largest Model, checks every referenced point against its node plane and triangulates the convex polygons. The limit is 0.3 source units. UVs use the surface base point and texture axes divided by the original texture dimensions where available. Shader transforms and transparency still need visual comparison.

| Map | BSP polygons | Flagged | Triangles including flagged | Max plane error in source units |
| --- | ---: | ---: | ---: | ---: |
| Welcome | 3555 | 69 | 10099 | 0.0337 |
| Medical | 7125 | 184 | 20684 | 0.25 |

These surfaces describe the compiled map. They do not establish a sealed outer hull or a shared origin between maps.

## Continuous world study

Run from the repository root with the three local 142/56 maps. The commands write generated files alongside the inputs. They leave the film and its timing untouched.

```sh
python -m director.levels local-assets/0-Lighthouse.bsm local-assets/1-Welcome.bsm local-assets/1-Medical.bsm
python -m director.continuous local-assets
npm install --no-save --package-lock=false three@0.188.0 esbuild@0.28.2
npx esbuild director/explore.js --bundle --minify --outfile=local-assets/viewer.js
python -m director.pack_world local-assets/Second-Sea.glb local-assets/viewer.js
```

Open Second-Sea.html locally in a WebGL2 browser. Drag to turn, hold the arrows or WASD to fly, use Q/E for height and Shift for speed. Ride starts at the shaft and tracks the recovered centerline with a provisional extension to the landing. The slider scrubs this camera. The location menu moves the camera instantly for inspection. The full scene stays resident. The water ring, lighting and fog are viewer aids. The GLB contains the three districts in one scene. Camera bookmarks and path samples are in scene extras.

The Lighthouse pool aligns with the eastern Welcome pool above the three tunnel sections. Eight WallTechAnimF placements around the two copies of the loading room agree to within 0.0051 model metres after a quarter turn and translation. Scale is provisional. The combined build hides duplicate geometry and the transfer door, removes editor backdrops and clips partitions around the shaft and doorways. The openings are inferred. The individual district GLBs retain their original partitions. Four out-of-tolerance Lighthouse polygons are omitted and reported.

This is a free-camera inspection build. It has no collision controller, animated cabin or moving doors. The shaft and passage checks do not certify a walkable route. Verify exterior gaps, transparency, light volumes, air/water boundaries, floor heights and map overlaps before production integration. The desktop scene can be heavy on phones.

Check the three short passage probes with `python -m director.check_continuous local-assets/Second-Sea.glb`.

## Exterior camera study

After building the continuous world, run these commands from the repository root with the viewer dependencies installed.

```sh
python -m director.exterior local-assets
python -m director.check_continuous local-assets/Second-Sea-Exterior.glb
npx esbuild director/explore.js --bundle --minify --outfile=local-assets/viewer.js
python -m director.pack_world local-assets/Second-Sea-Exterior.glb local-assets/viewer.js
```

Open Second-Sea-Exterior.html and press Follow to track a copy of Medical's vehicle for the final approach. The 19 second camera study uses six route samples and an estimated camera offset. Pause and scrub to inspect the entrance. Choosing a location resets the camera to free flight and restores the full Ride timeline. The GLB contains the architecture. The viewer adds the moving vehicle and camera.

A separate Welcome exterior study node adds a segmented collar, bronze ribs, pier lights and a stepped crown. These inferred details use the original tunnel and pillar positions. The script hides selected scenery near the route, including rocks and a duplicate building from Welcome. The hidden node indices remain in scene extras. Inspect distant views and the reverse face for gaps before adopting the changes in production.

Five centerline chords and the three opening probes passed. These are thin rays. Vehicle volume, the interpolated trajectory, camera clearance and the rest of the envelope still need review. No production shot settings change.
