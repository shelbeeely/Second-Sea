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
- assetsOnly removes generated city geometry in the director. Existing shots and both film cameras keep their usual world. The layout keeps 894 opaque placements. One unbound BatPath guide and 14 additive LightBeamShader volumes are recorded separately from opaque geometry.

The package check covers 910 static actors, including one without a mesh, 259 mesh definitions, 104 actors with skin arrays and the four sign sections. The importer validates triangle ranges and bounds. This reader assumes the observed Lighthouse serialization and trusted local input.

## Shading and route review

Reimport older scenes to get texture data. The reader validates mip dimensions and decodes small diffuse maps for 160 material references. Generated tags use one UV per position. The director clips UVs at the near plane, uses perspective-correct interpolation and bilinear wrapping, then adds contact shading, angle-dependent environment highlights and wavelength-dependent attenuation. Set `render.surfaceDetail` to false for the basic layout shader. This switch does not change film quality. For the production cameras, the entrance uses green lettering, light spill tied to each inscription and patina-dependent variation in the metal finish. Both cameras keep the existing ray tracer and timing.

Use `layout.json` to inspect Diffuse, NormalMap, SpecularColorMap and Emissive references where present. Only diffuse images are sampled. Low-resolution mips cannot restore fine lettering. The unmodified final sign in the layout still ends at CIT. Production adds the Y.

The 106 points in `routeGuide` are in director coordinates, from the centers of welded four-corner BatPath sections. The importer checks ring sizes and triangle continuity. This path includes the final upward bend. Use it for spatial comparisons only. The Havok BathyPath_Full and Full52a animation timing has yet to be decoded. The five-second preview is a straight test move, independent of the guide and the film.
