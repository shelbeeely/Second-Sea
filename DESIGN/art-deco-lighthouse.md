# The Second Sea — Art Deco lighthouse makeover

> **Historical.** This plan describes an earlier pass that drew the tower in `src/beacon.h`. That file is gone. The lighthouse is now traced geometry in `src/model.h`, and the film does show a city under the water. See the [review log](../docs/REVIEW_LOG.md).

This is a visual treatment of the existing 45-second film, not a new story or edit.

## Invariants
- Keep the lighthouse on its isolated rocky Atlantic island.
- Keep all seven shots, their frame ranges, camera choreography and timing.
- Keep the mother whale, calf, three-note call/answer, breach and original score. *(Of these the breach and the lighthouse's part of the call are gone, at the owner's request of 23 and 24 December 2026. The lamp flashes three times without a sound, and only the whale sings the three notes.)*
- Keep the deterministic, offline code-only asset pipeline. No generated image, video, audio, texture, mesh or font assets.
- Keep the existing original-cut branch available.

## Lighthouse visual brief
The building is a monumental, stepped Art Deco navigational tower on a small, rough basalt island. It should read as a compact skyscraper rather than a cylindrical coastal lighthouse.

- Tall, symmetrical, octagonal masonry massing with repeated setbacks and pronounced vertical ribs.
- Geometric low-relief ornament: stepped chevrons, sunbursts, fluting and tiered cornices.
- Deeply recessed narrow windows with restrained warm interior light.
- Weathered pale limestone/concrete, dark basalt, tarnished bronze and oxidized copper.
- Monumental original winged bronze guardian at the apex. Tall, upright wings frame a circular red emitter; the figure and emitter share one consistent silhouette between wide and close shots.
- Keep the existing rotating Fresnel optics readable inside/around the emitter; do not replace the lens with a generic glowing orb.
- Add mechanically plausible bronze framing, rivets, access rails and service details where shot scale supports them.
- Bronze louvres under the crown, on all eight sides: the tower is also the air intake of the city, and three mains go down the rock from it (owner's description of 24 December 2026).
- Weathering should be physically motivated: rain streaks under ledges, salt bloom, dark seams, oxidation in recesses and wet specular edges.

## Environment and grade
- Isolated small rocky Atlantic island; remove domestic cottages and dense tree/forest cues from the lighthouse shots.
- Cold petroleum-blue/green storm palette, dark Atlantic water, sea mist and wind-driven spray.
- Warm amber windows and restrained crimson/red beacon as the main warm accents.
- Maintain legibility and contrast at 1920x816; silhouette must work at thumbnail scale.
- Suggest a deep structure beneath the water only as subtle environmental storytelling. Do not reveal a city or change the plot.

## Implementation strategy
The current renderer is a custom C++ CPU rasterizer. The lighthouse is authored procedurally in `src/beacon.h`; it is not a Blender scene. Preserve this architecture for the first makeover pass. Use deterministic analytic geometry, masks, seeded noise and depth-aware compositing. Do not introduce a wholesale renderer migration as part of this visual change.

## Review gates
1. Build and run existing tests.
2. Render proof frames representing the wide lighthouse, beacon close-up, water reflection, breach, whale eye and final wide.
3. Review the guardian silhouette and tower proportions at both thumbnail and 100% scale.
4. Check the red emitter does not clip or obscure Fresnel detail.
5. Confirm lighthouse edits do not change shot timing, whale states, score events or frame inspector mappings.
6. Run the full test suite and create a fresh visual critique before accepting the finishing pass.

## Copyright and identity
Use an original winged guardian and original ornament language inspired by period Art Deco architecture. Do not reproduce the BioShock statue, logos, signage or copyrighted game assets verbatim.
