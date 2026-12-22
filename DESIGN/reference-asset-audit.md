# Uploaded reference asset audit

These two user-supplied archives are the primary visual/technical references for the makeover. They are not to be treated as generic mood-board images.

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

The FBX binary header identifies version 7400. Its embedded scene/object names include `Lighthouse`, `Lighthouse Base`, `Statue`, `Bottle`, and `Small Bottle001` through `Small Bottle006`. These are useful scene-structure clues: the lighthouse, its base, and statue are separately authored objects, while the glass bottle and small bottles are separate scene elements.

The supplied texture set is an actual PBR-style material package, not just a colour image. Preserve map semantics:
- Base colour: colour/albedo only; do not bake lighting into it.
- Normal: DirectX convention; invert green if the target renderer expects OpenGL convention.
- Metallic and roughness: linear data maps, never sRGB.
- AO: use as restrained contact/crevice occlusion, not as a global darkening overlay.
- Emissive: reserve for the actual emitter/light-bearing details.
- Opacity: inspect the relevant UV islands before using for glass or cutouts.

### How it should guide the lighthouse
Use the model as the primary proportion and silhouette reference for the lighthouse, base and statue. Preserve the distinctive separation of tower, base and guardian when reconstructing. Match the source's relative heights, setbacks, crown/guardian position, window placement and silhouette from orthographic comparisons before adding extra embellishment.

Use its supplied maps to guide material response and texture character. Reconstruct procedural equivalents only where the existing renderer cannot sample the original UV material maps. Do not replace source-specific details with generic Art Deco motifs.

### Import limitation
The current custom C++ renderer has no FBX import path. The available runtime used for this audit does not include Blender or Assimp, so this pass verified the FBX version, object names and accompanying maps, but did not yet extract mesh vertices, transforms, normals or UV coordinates from the FBX. Do not claim exact dimensional/vertex matching until an FBX-capable importer (Blender, Autodesk FBX SDK, Assimp or ufbx) is used to produce a geometry report and orthographic reference renders.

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
- Before claiming a close match, produce FBX geometry statistics and orthographic front/side/rear renders from an FBX-capable tool, then compare them against the renderer's procedural lighthouse.
