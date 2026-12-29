# Welcome Center and Medical Pavilion

Run from the repository root with NumPy and Pillow installed.

```sh
python -m director.levels local-assets/1-Welcome.bsm local-assets/1-Medical.bsm
```

Each input gets a sibling .glb and .actors.json. Running again replaces those outputs. Keep the original 142/56 packages local.

Open either GLB in Blender. The first scene separates rooms and props, façade candidates and windows by mesh name. The second holds suspected effects and city scenery. Inspect the actual sightlines before treating a façade as part of a building. Transparent materials, moving objects, BSP surfaces and original lighting are unfinished. Colored surfaces mark missing diffuse previews. Available BC1 mips are embedded up to 256 pixels per side. Mesh variants preserve actor skin overrides.

| Map | Placed / total static actors | Façade candidates | Window candidates | Embedded previews |
| --- | --- | --- | --- | --- |
| Welcome | 3258 / 3258 | 44 | 173 | 197 |
| Medical | 3695 / 3697 | 39 | 107 | 225 |

Both GLBs passed Khronos glTF Validator with zero errors and warnings. Check counts on reimport. Actor JSON preserves source transforms and unresolved entries. GLB uses X,Z,Y and 0.01 metres per source unit, based on the provisional Lighthouse scale of 0.1 director units and ten director units per metre. Check against the dock before aligning the separate map origins. No production cameras or film assets are changed.
