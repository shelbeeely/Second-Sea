# Supplied whale OBJ reference study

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

The current procedural `Humpback` in `src/cetacean.h` already has the right broad visual language: a swept deforming body, long pectoral fins, paired flukes, a pale pleated underside, tubercles, spots and a small illuminated eye. Its motion remains the authored mother/calf animation; the OBJ is a shape/material reference only.

The first render review shows the whale's eye, ventral grooves and mottled dorsal material remain legible in the close-up. Do not replace the living whale rig with the static reference mesh. Future whale refinements should focus on matching the source's heavier shoulder/rostrum silhouette and the contrast of its pale ventral grooves, while preserving the current animation and shot choreography.
