# Welcome Center and Medical Pavilion

[One Rapture](ONE_RAPTURE.md) is the required world model. Individual map exports are inspection inputs. Use the joined scene for all cameras.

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

Open Second-Sea.html locally in a WebGL2 browser. The combined build applies the port geometry and scenery selection once, before any camera is chosen. The station and interiors live in the same scene. There is no separate exterior export.

## Shared cameras

Wide, Jack and Follow are camera mounts on a single 95 second inspection clock. Play moves the same craft along the same centerline. Jack looks through the forward opening of the moving Medical vehicle copy. The stationary craft at Medical remains in place. The final walkway sample is excluded from the vehicle path. Approach time seeks to the same instant in any view. The location menu, dragging and WASD select Free without resetting the clock. Use Q/E for height and Shift for speed.

Run the optional browser regression with Playwright and Chromium installed.

```sh
python -m director.check_continuous local-assets/Second-Sea.glb
python -m director.check_shared_view local-assets/Second-Sea.html
```

The browser check compares the clock and full vehicle transform across the four views and resumes playback. The geometry check samples five approach chords and three short passage rays. These checks do not certify clearance of the camera or hull.

The Lighthouse pool aligns with the eastern Welcome pool above the three tunnel sections. Eight WallTechAnimF placements around the two copies of the loading room agree to within 0.0051 model metres after a quarter turn and translation. Scale is provisional. The combined build hides duplicate geometry and the transfer door, removes editor backdrops and clips partitions around the shaft and doorways. The openings are inferred. The individual district GLBs retain their original partitions. Four out-of-tolerance Lighthouse polygons are omitted and reported.

A separate Welcome exterior study node adds a segmented collar, bronze ribs, pier lights and a stepped crown. These inferred details use the original tunnel and pillar positions. The script hides selected scenery near the route, including rocks and a duplicate building from Welcome. The hidden node indices remain in scene extras. Inspect distant views and the reverse face for gaps before adopting the changes in production.

The browser adds water, fog, lighting and the moving craft to the static GLB. The C++ director uses the same port generator and a prepared copy of the joined room triangles. See [native registration and limits](ONE_RAPTURE.md#native-registration). This preview has no walking collision, moving doors or guaranteed clearance in narrow shafts.
