# Lighthouse FBX proportion study

This report is based on the supplied `Lighthouse_in_a_Bottle.fbx` binary (FBX 7.4). The mesh arrays, polygon indices and object-parent transforms were decoded directly from the uploaded file. Coordinates below are in the individual object-parent frame after the object's local -90 degree X rotation and translation, before the common Sketchfab scene-root transform. This makes the relative lighthouse assembly dimensions useful independently of the bottle scene's overall placement.

## Measured components

| Object | Control points | Approx. bounds X | Approx. vertical Y | Approx. depth Z |
| --- | ---: | ---: | ---: | ---: |
| Lighthouse tower | 1,218 | -28.72 to 30.67 | 139.22 to 291.49 | -35.70 to 15.75 |
| Lighthouse Base | 1,205 | -44.95 to 46.82 | 132.44 to 150.06 | -42.64 to 35.04 |
| Statue | 777 | -6.57 to 8.53 | 291.44 to 335.26 | -12.95 to -7.17 |

The tower's overall vertical extent is approximately 152.3 model units and maximum width approximately 59.4 units (height-to-width ≈ 2.56). The separate base is approximately 91.8 units wide and 17.6 units tall. The statue is narrow: approximately 15.1 units wide and 43.8 units tall. This is a key correction to the first procedural pass: the guardian should read as a tall, narrow vertical sculpture, not a broad horizontal bird.

## Silhouette observations

The front orthographic silhouette is a sequence of distinct stepped masses:
- A wide, shallow plinth/base.
- A broad lower tower shoulder, approximately 59 units wide.
- A long recessed shaft that narrows to roughly 34 units wide.
- A pronounced upper setback/shoulder around the lantern transition, widening again to about 46 units.
- A compact upper cap, roughly 22 units wide.

The statue is a narrow, vertically elongated form with two sharply rising side blades/fins, a central spherical element and a long tapering lower support. Its wings are primarily vertical rather than spread horizontally. The existing Fresnel assembly should remain the luminous focal point in front of this silhouette.

## Implementation consequences

- Keep the lighthouse tower and base as separate visual masses.
- Use a narrow upper cap and broad stepped shoulder, rather than a uniform taper.
- Reduce repeated window size and brightness; let large recessed geometric panels and vertical relief define the tower.
- Darken the limestone and introduce restrained mineral mottling, damp seams and rain runnels.
- Replace the first-pass broad wing pose with two tall vertical bronze fins and a slender central support.
- Preserve the existing lens and its rotating Fresnel facets; the statue is a support/crown silhouette around it.

## Scope and remaining accuracy work

This is a measured proportion study, not a claim that the renderer now imports or reproduces the FBX mesh exactly. The current renderer-native reconstruction is still an analytic 2D pass. A later mesh-import milestone should decode evaluated FBX normals, UVs, material layers and all global transforms, then compare orthographic renders at matched scale. The supplied PBR maps remain the authoritative material reference for that future pass.
