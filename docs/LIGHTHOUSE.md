# Lighthouse static layout

Use a private copy of the base 142/56 Lighthouse BSM. Keep the source and generated files under ignored local-assets. Run these from the checkout root with NumPy and the native director installed.

```sh
python -m director.check_lighthouse local-assets/0-Lighthouse.bsm
python -m director.lighthouse local-assets/0-Lighthouse.bsm local-assets/Lighthouse
build/director local-assets/Lighthouse/scene.json inspect StaticMeshActor_180
build/director local-assets/Lighthouse/scene.json preview build/entrance.ppm 5
```

Choose a new output directory for each import. If using the prepared archive, unpack under local-assets and skip both Python commands.

## Reading the scene

- layout.json preserves source locations, rotator ticks, uniform scale, mesh IDs, zero-based face ranges, material IDs, skin overrides and modifier references. A zero reference is empty. Join the actor's bindings to materials by numeric ID. Modifiers are recorded only.
- scene.json uses the last entrance sign as origin. X, Z, Y become director X, Y, Z. The default --scale 0.1 is a working estimate. Verify against known dimensions before transferring to production. The five-second camera move is for inspection only.
- OBJ variants share geometry across matching rotations and bindings. They carry UV0 and usemtl bsm_ID_finish tags. The native preview approximates green lettering, lights, stone and brass by name, with metal as fallback. Original texture sampling, material graphs, transparency and moving actors are outside this pass.
- assetsOnly removes generated city geometry in the director. Existing shots and both film cameras keep their usual world. The original guide geometry is visible and may obstruct views.

The package check covers 910 static actors, including one without a mesh, 259 mesh definitions, 104 actors with skin arrays and the four sign sections. The importer validates triangle ranges and bounds. This reader assumes the observed Lighthouse serialization and trusted local input.
