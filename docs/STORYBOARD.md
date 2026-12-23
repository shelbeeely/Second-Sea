# The Second Sea — Storyboard and Shot Specification

**Cut:** 51 seconds / 1,224 frames / 24 fps  
**Creative authority:** [Creative Direction V2](CREATIVE_DIRECTION_V2.md). This storyboard describes the current cut. It is not creative sign-off.  
**Frame ranges:** zero-based. Timecodes use frame ÷ 24.  
**Story rule:** The lighthouse is the anchor. The film goes under it and comes back to it. Then it backs away until the whole world is small enough to hold.

## Sequence overview

| Shot | Frames | Time | Name | Dramatic beat |
|---|---:|---:|---|---|
| 01 | 0–143 | 00:00–00:06 | Open water | A light alone on the Atlantic |
| 02 | 144–251 | 00:06–00:10.5 | The call | Three notes, three flashes, and who holds the lamp |
| 03 | 252–359 | 00:10.5–00:15 | Undertow | Under water, something vast rises toward the light |
| 04 | 360–539 | 00:15–00:22.5 | Breach | She breaks the surface and falls |
| 05 | 540–683 | 00:22.5–00:28.5 | Iris | Near silence, then she answers. A city lights her eye |
| 06 | 684–863 | 00:28.5–00:36 | Descent | Past mother and calf, down to the city |
| 07 | 864–1043 | 00:36–00:43.5 | The second sea | Both seas in one frame. The lock opens. Title |
| 08 | 1044–1223 | 00:43.5–00:51 | The bottle | One move from the lamp out through the glass. All of it stands in a bottle |

Shots 01, 06 and 07 were restaged after the owner supplied a split-level reference (REF-04 in the [asset register](ASSET_REGISTER.md)). Shot 08 was added at the owner's request on 2026-12-22 and made the film six seconds longer. The earlier headland and storm transit are in Git history and in the `original-cut` branch.

## Shot cards

### 01 — Open water (0–143)

- **Picture:** Wide. The tower stands on the horizon with no land in sight, its windows and lamp the only warmth. A buoy rides low on the right.
- **Camera:** Slow drift in.
- **Sound:** Rain, wind, swell, buoy bell, solo cello.
- **Review frames:** 41, 95, 143.

### 02 — The call (144–251)

- **Picture:** Starts on the Fresnel optic behind wet glass and pulls back to show the lantern: amber glass in a diagonal lattice, a copper dome with a whale's tail on it, and the tiled watch room and gallery below.
- **Sync:** An optic panel faces the lens at 162, 180 and 216.
- **Sound:** The signal: A4, D5, E5.
- **Review frames:** 144, 162, 180, 200, 216, 245.

### 03 — Undertow (252–359)

- **Picture:** Straight up at the surface. The storm sky is a bright disc ringed by foam. She crosses it from below, throat grooves lit by the lamp.
- **Sound:** Everything above is cut off. Pressure, bubbles, her low call.
- **Review frames:** 252, 300, 330, 359.

### 04 — Breach (360–539)

- **Picture:** Two thirds of her climbs out, hangs, twists and lands on her side. The tower keeps the scale.
- **Sync:** Break at 15.0 s, slap at 19.5 s (frame 468), flukes under at about 21.4 s.
- **Review frames:** 385, 440, 455, 468, 475, 494, 520.

### 05 — Iris (540–683)

- **Picture:** Her eye, a blink, then green light and a curved reflection of the city she is looking at.
- **Sync:** Her reply at 576, 594 and 630: A3, D4, E4.
- **Review frames:** 540, 560, 595, 630, 683.

### 06 — Descent (684–863)

- **Picture:** The lens falls from above her back to below her belly. The city rises into frame, and she passes behind its nearest tower. The calf follows with clear water between them.
- **Sound:** City hum, struck glass as lights appear, the calf answering high.
- **Review frames:** 684, 744, 772, 812, 846, 863.

### 07 — The second sea (864–1043)

- **Picture and timing:**
  1. 864–900: Farewell above the surface. Lamp, moon and storm clearing.
  2. 868–950: The lens sinks. The water line climbs to divide the frame, city below.
  3. 900, 918, 954: The light repeats its three notes.
  4. 941–975: The lock under the tower opens.
  5. 924–965: The sign rises in front of the great bell, first as a black shape. She crosses it and leaves behind the near tower.
  6. 956–1008: The sea heaps up over it. It breaks the surface at 966–970, S first, drags, then tears free with its feet clear at 986. It swings past its rest and settles on the title chord at 42 s, the moon over the space between its two words. The lamp crosses the letters on that chord.
  7. 970–1043: The bathysphere is let down on its cable. The calf crosses the great bell.
  8. 1008–1036: Title held with nothing in front of it. The drips thin out to one last heavy drop.
  9. 1036–1043: The lamp comes round and looks into the lens. The cut is made inside its light.
- **Acceptance gate:** At 50% scale the late frames must still show the lighthouse, the open lock, the lit bathysphere and its cable.
- **Review frames:** 864, 900, 930, 948, 962, 970, 985, 1000, 1015, 1036, 1043.

### 08 — The bottle (1044–1223)

- **Picture and timing:**
  1. 1044–1064: Out of the light, close on the amber lantern, an echo of shot 02.
  2. 1045–1165: One move straight back. The distance grows by equal ratios, so the lantern, the dome, the tower and the sea each get their time.
  3. 1099: The lens passes through the wall of the bottle, at 45.8 s.
  4. 1116, 1134, 1170: The light plays its three notes once more, tiny.
  5. 1120–1165: Water line, city, whales, stand, desk and the owner's letters come into frame.
  6. 1166–1202: Held. Cork, glass and letters inside the safe area. A whale far larger than the room passes the window, and her eye catches the light.
  7. 1202–1222: Fade to black, the lantern last.
- **Acceptance gate:** The bottle stands upright. At 50% scale the held frame must show the ocean, the lighthouse and the city as three things inside one bottle.
- **Review frames:** 1044, 1052, 1066, 1080, 1099, 1122, 1140, 1190.

## Storyboard review protocol

1. Render all listed review frames at delivery aspect ratio and at least 1280 × 544.
2. Make a contact sheet in shot order, with frame number and timecode.
3. Review first at fit-to-screen, then at 100%, then at 50% for final-reveal legibility.
4. Review adjacent frame pairs around every cut and every mechanical action.
5. Record issue, frame range, severity, owner/source file, fix and re-rendered frame IDs in `docs/REVIEW_LOG.md`.
6. Never approve from a single attractive still. Review motion, transitions, audio sync and the full cut.

## Status

Checks and open items for this cut are in the [review log](REVIEW_LOG.md). The owner has not yet approved the picture, title or sound.
