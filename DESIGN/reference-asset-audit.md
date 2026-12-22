# Uploaded reference asset audit

These two user-supplied archives are the primary visual/technical references for the makeover. They are not generic mood-board images.

## Lighthouse in a Bottle

Archive contents:
- `Lighthouse_in_a_Bottle.fbx` — FBX 7.4 binary scene, approximately 25 MB.
- `images/Material_49_Base_Color.tga.png` — 2048x2048 RGBA.
- `images/Material_49_Normal_DirectX.tga.png` — 2048x2048 normal map.
- `images/Material_49_Emissive.tga.png` — 2048x2048 emissive map.
- `images/Material_49_Metallic.tga.png` — 2048x2048 metallic map.
- `images/Material_49_Roughness.tga.png` — 2048x2048 roughness map.
- `images/Material_49_Mixed_AO.tga.png` — 2048x2048 ambient-occlusion map.
- `images/Material_49_Opacity.jpg` — 2048x2048 opacity map.
- `background.jpeg` — 1920x1080 grayscale background/reference image.

The FBX header identifies version 7400. Its scene includes separately named `Lighthouse`, `Lighthouse Base`, `Statue`, `Doorframe`, `Wall Emblem`, multiple `Lantern` objects, `Bottle`, `Water`, `Rock01` through `Rock04`, and numerous small display props. This confirms the reference is a composed scene, not a single undifferentiated lighthouse mesh.

A lightweight binary FBX 7.4 array reader was used to inspect key mesh payloads without Blender/Assimp. The principal geometry arrays contain:
- Lighthouse: 3,654 control-point coordinate values per primitive (1,218 control points); polygon-index arrays of 2,298 and 6 entries across two material primitives.
- Lighthouse Base: 3,615 coordinate values (1,205 control points); polygon-index arrays of 6,267 and 117 entries.
- Statue: 2,331 coordinate values (777 control points); polygon-index arrays of 3,357 and 177 entries.
- Doorframe: 4,083 coordinate values (1,361 control points); polygon-index arrays of 1,605 and 561 entries.
- Wall Emblem: 1,059 coordinate values (353 control points); polygon-index array of 984 entries.

These are control-point counts, not final triangulated vertex counts. FBX polygon-index entries encode polygon corners and negative values mark polygon ends. The same control-point arrays can be reused by multiple material primitives, so do not add primitive counts as if they were unique vertices.

The supplied texture set is a PBR-style material package:
- Base colour: colour/albedo only; do not bake lighting into it.
- Normal: DirectX convention; invert green if the target renderer expects OpenGL convention.
- Metallic and roughness: linear data maps, never sRGB.
- AO: restrained contact/crevice occlusion, not a global darkening overlay.
- Emissive: reserve for actual emitter/light-bearing details.
- Opacity: inspect the relevant UV islands before using for glass or cutouts.

### How it should guide the lighthouse

Use the FBX as the primary proportion and silhouette reference for the lighthouse, base and statue. Preserve the separately authored tower/base/guardian relationships. Match relative heights, setbacks, crown/guardian position, window placement and silhouette from orthographic comparisons before adding extra embellishment. Doorframe, wall emblem and lantern objects are also source-specific details to inspect, not generic details to replace.

Use the supplied maps to guide material response and texture character. Reconstruct procedural equivalents only where the existing renderer cannot sample the original UV material maps. Do not replace source-specific details with generic Art Deco motifs.

### Remaining FBX extraction work

The binary parser has verified mesh coordinate arrays and polygon-index arrays, but has not yet produced the full evaluated scene hierarchy, global transforms, normals, per-corner UV mapping or orthographic reference renders. Those are required before claiming exact dimensional matching. The next extraction pass should produce a transform-aware geometry report and front/side/rear renders with an FBX-capable importer (Blender, Autodesk FBX SDK, Assimp or ufbx), or extend the current parser to decode the remaining FBX layers and connections.

## BioShock whale OBJ

Archive contents:
- `Whale/whale_Stuffed.obj`
- `Whale/whale_Stuffed.mtl`
- `Whale/whale_stuffed_diffuse.png` — 2048x2048 RGB.
- `Whale/whale_stuffed_NormalMap.png` — 2048x2048 normal map.

Geometry inspection of the OBJ:
- 858 vertices.
- 1,328 triangular faces.
- 858 UV coordinates.
- Not watertight (expected for a display/stuffed model with open or disconnected surfaces).
- Bounds in source coordinates: X 743.3992, Y 434.3081, Z 1826.8958.
- The source material references the diffuse map as both ambient and diffuse texture and the normal map as bump.

This model is a stuffed/display whale, not the living mother/calf animation model. Its dorsal/ventral texture layout, flipper and tail treatment, body proportions and surface detailing are useful references for whale species cues and material construction, but do not directly substitute it for the living whale rigs. Preserve the film's original swimming mother and calf silhouettes and motion.

## Reference policy
- Use these supplied files as primary references for visual accuracy.
- Do not silently substitute stock images or generic generated assets.
- Do not add AI-generated image/video/audio/texture/mesh assets.
- Keep any imported source geometry as a reference or explicitly documented asset; procedural reconstruction remains deterministic and reviewable.
- Before claiming a close match, produce FBX geometry statistics and orthographic front/side/rear renders, then compare them against the renderer's procedural lighthouse.
