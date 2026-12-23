# Supplied whale reference studies

## December 2026: the same species, rebuilt

The owner supplied a second model (`PC___Computer_-_BioShock_-_Animals_-_Whale.zip`, [REF-06](../docs/ASSET_REGISTER.md)) and asked for the same species with a similar mesh and texture. The archive is ripped from a game, so it was opened, measured and looked at, and nothing from it is in the repository or read at build time. The whale in the film is still original swept geometry with a procedural skin. She is no longer a humpback. The final whale follows the living animal, a rorqual, and is not meant to match the model.

Measured on the reference, in body lengths, and used as targets for `Rorqual` in `src/cetacean.h`:

| Feature | Reference |
|---|---|
| Half width at the widest | .13 |
| Height at the deepest, .40 along | .21 |
| Dorsal fin | .63 to .69 along, .04 high, hooked |
| Flippers | rooted at .35 to .50, reaching .20 from the midline, short and leaf shaped |
| Half span of the flukes | .13. The film uses .15, so they still read at a distance |

Taken from the look of it: a blunt head, slate back, a torn white edge that climbs behind the flipper, fine throat grooves that stop half way, pale blotches on the flukes and spots on the flippers.

## The first reference: a stuffed display whale

**Superseded** as a guide to the species. Kept as a record.

The uploaded `whale_Stuffed.obj` is used as a primary shape and surface reference for the film's living whales. It is a static display/stuffed whale model, so it is not substituted for the mother/calf animation rig.

## Measured source geometry

- 858 position vertices.
- 858 UV coordinates.
- 1,328 triangular faces.
- Source bounds: X -371.6996 to 371.6996, Y -208.6251 to 225.6830, Z -632.0234 to 1194.8724.
- Long axis is source Z; maximum overall width is about 743.4 units and vertical extent about 434.3 units.
- The OBJ is not watertight, consistent with a display mesh and its disconnected/open details.
- Material file references the supplied 2048x2048 diffuse map and 2048x2048 normal map.

## Visual features used as reference

- Broad, rounded rostrum and heavy shoulder/body mass.
- Dark blue-grey dorsal surface with pale, mottled underside.
- Strong ventral pleating/grooves running lengthwise.
- Long pectoral fins and broad, separated tail flukes.
- Small high-contrast eye and irregular pale patches/marks on the flippers and body.

## Comparison to the living film rig

The procedural `Humpback` of that time, since replaced by `Rorqual`, already had the right broad visual language: a swept deforming body, long pectoral fins, paired flukes, a pale pleated underside, tubercles, spots and a small illuminated eye. Its motion remains the authored mother/calf animation; the OBJ is a shape/material reference only.

The first render review shows the whale's eye, ventral grooves and mottled dorsal material remain legible in the close-up. Do not replace the living whale rig with the static reference mesh. Future whale refinements should focus on matching the source's heavier shoulder/rostrum silhouette and the contrast of its pale ventral grooves, while preserving the current animation and shot choreography.
