# The Second Sea — Storyboard and Shot Specification

**Cut:** 178.29 seconds / 4,279 frames / 24 fps. There is only this one  
**Creative authority:** [Creative Direction V2](CREATIVE_DIRECTION_V2.md). This storyboard describes the current cut. It is not creative sign-off.  
**Frame ranges:** zero-based. Timecodes use frame ÷ 24.  
**Story rule:** The lighthouse is the anchor. The film goes under it, and does not come back.

## Sequence overview

| Shot | Frames | Time | Name | Dramatic beat |
|---|---:|---:|---|---|
| 01 | 0–143 | 00:00–00:06 | The cabin, the city below | Jack in the flooded cabin, dark before the burning water. It slides away, he turns over, and Rapture is under him. He rises |
| 02 | 144–251 | 00:06–00:10.5 | Undertow | He is up. Burning fuel and the broken airliner at sea level. “Would you kindly”. Cut directly to the wide storm |
| 03 | 252–359 | 00:10.5–00:15 | The call | Three silent flashes of the lamp, three bolts. Jack swims towards it |
| 04 | 360–3942 | 00:15–02:44.3 | The second sea | One take. A light on the winter Atlantic by night, among ice and the burning wreck, the storm moves off, the moon comes through the cloud and the lens sinks, for more than a minute. Both seas in one frame. The lock opens, and we watch the bathysphere go all the way down, over the city and in under the arches |
| 05 | 3943–4278 | 02:44.3–02:58.3 | The lift | Up to the platform of the Welcome Center. The tail strikes the tunnel. Once Jack has gone by, it slides off and comes to rest by Adonis. Dark |

Each film keeps one point of view from start to finish (the owner, 2026-12-28). All use the same clock, and show Jack under water and his swim to the lighthouse:

| Frames | `extended`, from outside | `jack`, his eyes | `follow`, from behind |
|---|---|---|---|
| 0–143 | From the water line: the fire on the sea, the cabin going down under it, Jack coming out of it over the city | Over the seats, his legs before him, the fire past the torn end; then the city between his knees | In the cabin behind him, then below him against the fire, then over the city |
| 144–251 | Up in the burning water as the words are written | The same, with his hand | The same, from behind |
| 252–503 | The whole tower and the burning tail under three bolts. At 344 a cut to the steps, where he swims in and climbs out | His arms stroke. The steps, the lamps, his hand on the door | 5 m behind him, up to the door |
| 504–1079 | Back out into the long wait | Over the sill, the lever, on one knee at the window, the shaft; once he looks at his hands | He goes in. Then behind the craft down the shaft |
| 1080–3942 | The split view, the ride | The slides, the city through the hatch | Behind the craft to the ring. It goes in alone |
| 3943–4278 | Ring, tunnel from outside, the tail coming to rest beyond the tunnel Jack stands in | The landing, the tunnel, the tail coming to rest through the glass | Ring, then behind Jack in both tunnels |

The shot cards below describe the wide view. Frame 144 is a hard cut from the city to the surface, where he comes up, and 252 another to the wide storm. Frame 344 is a cut to the steps and 504 one to the city; the lens itself holds still. The mother and calf appear during the city descent. See the [opening review](LIGHTHOUSE.md#underwater-reveal-and-wide-storm) for the reference and checks.

## Shot cards

### 01 — The cabin, the city below (0–143)

- **Picture:** After the trailer of the rebuilt BioShock and the owner's word, "Jack is also in the cabin of the plane. Match the trailer" (2026-12-30). Out of black we are in the cabin of DF-0301, or in the ten metres of it that are left: full of water, leaning back, its torn end up at the [fuel that burns on the sea](../src/fuel.h). Rows of seats, racks, hanging wires. Eight [passengers](../src/passengers.h) are still strapped into them: one sunk over the arm of his seat, others with their hands afloat, in suits, a fedora, a flat cap. What they had with them drifts by: a green handbag, a blue bag, a shoe, a flask, a pipe, a camera, a spoon, hats, a yellow case, a life vest, papers, and a torn string that loses its pearls. Air runs out along the roof. The cabin slides away from round Jack (0:00–0:02.3), he turns over before the fire (0:02–0:03.3), a jet engine that has hung before him nose first tears off its piece of the wing, comes at him and cuts down past his right side in its own air (0:02.6–0:04), it gets dark, and the city stands under him with a shoal over its streets. Hold it through frame 143. Bent ribs, seats and torn skin go down over the city, after the owner's clip. All of it is made of [bodies](../src/debris.h) that knock against him, the seats, the walls and one another. The wide film sees the same from the water line: the fire on the sea, the cabin going down under it and Jack coming out of its end. The whales appear later in the city.
- **Sync:** Her three notes at 36, 54 and 90: A3, D4, E4. Nobody else sings them.
- **Sound:** A heartbeat (Jack's film only), the hull that groans as it goes, air, the fire dull overhead, her notes, cases that knock as they meet, the engine that groans, tears and roars by, then the water opens into air and rain as the surface returns.
- **Review frames:** 8, 20, 30, 46, 62, 70, 84, 96, 130, 143, 144.

### 02 — Undertow (144–251)

- **Picture:** After a painting from the owner (2026-12-28). The tail of DF-0301 stands in the swell on the left, its fuel burning on the water round it ([a liquid](../src/fuel.h): it runs out in tongues, tears where a crest breaks, and lies dark and smooth where it does not burn; the flames stand up to 14 m high, yellow where they are hottest, red where they tear, and go over into black smoke), smoke and floating luggage, the wing on the right. Behind the flames stands the lighthouse with its lamp, under the moon and a storm sky, half in sea haze. An opened gift box drifts by. The lens rides rollers of up to 5 or 6 m.
- **Sound:** He breaks the surface. Fuel roar, gale and rain, a low impact, one far thunder and the first distant whale call.
- **Review frames:** 150, 192, 222, 251.

**Title (all three films).** By default “Would you kindly” alone, stacked as in the owner's GIF of 2026-12-29, “Would” over “you” to the left of the lighthouse and “kindly” to its right, painted from 0:06.8 to 0:08.7 and there until the cut. With `SECOND_SEA_TITLE=sign`, the sign breaks out of the swell between the tail and the lighthouse, S first, behind Jack and before the fires. It is still at 0:08.4. "Would you kindly" is painted under it until 0:09.9 and stands until the cut. `src/title.h` has the times.

### 03 — The call (252–359)

- **Picture:** Cut to open water with the full lighthouse on the right. Keep its base, crown and the surrounding storm in frame together until the third bolt at 324. Then the lens goes in over the water to the steps on the right of the tower. The last bolt meets the guardian's wing.
- **Sync:** An optic panel faces the lens at 270, 288 and 324, and the bolts stand in the same frames. The lamp flashes without a sound.
- **Sound:** Rain on glass. Thunder at 11.85 s, a dull roll, at 12.30 s with some crack, and at 13.54 s, a crack and then a roll that goes on over the open sea.
- **Review frames:** 252, 270, 288, 308, 324, 353.

### 04 — The second sea (360–3942)

Continue the wide storm move without a cut. The lens approaches the waterline and the underwater city becomes visible below the tower.

The view does not change. The lens never follows the bathysphere and never goes inside it. The owner confirmed this after supplying a video of the same descent seen from within.

- **Picture and timing:**

| Time | Frames | Picture | Sound |
|---|---|---|---|
| 0:15–0:21 | 360–503 | At the steps. Jack swims in, climbs out at 0:16, goes up past the lamps and stands at the gilded door ([swim.h](../src/swim.h)). The lens stands at the steps from 0:14.3, frame 344, and holds still | Rain and wind that die away, swell, buoy bell, one quiet violin, solo cello. Thunder at 0:19.6, a second after its bolt |
| 0:21–1:32 | 504–2207 | The wait. A cut to the whole city under the water line, which is there at once and holds still (owner, 2026-12-31). Until then the lens drew back for 15 seconds and sank for 40. A school of herring comes in from the right with saithe after it, and a basking shark crosses. At 0:22.5, 0:23.3 and 0:24.8 small bolts stand on the horizon, each weaker, and one last flicker at 0:42. Ships pass behind the ice | Surf, air, far thunder. A chord every ten beats, and a solo cello now and then. The mother calls once from far below at 0:53 |
| 0:26–1:32 | 624–2207 | The dock under the tower opens at 0:26. The bathysphere goes down the shaft from 0:27.7 and swims out to the right of the tower, its searchlight ahead of it | Hydraulics let go, a heavy clunk, and a motor that dies away down the shaft |
| 1:32–1:46 | 2208–2543 | On the way. Two depth plates light up: 10 FATHOMS (1:38), 18 FATHOMS (1:44) | Low strings count time. The hum of the screw, bubbles, a small bell for each plate. One violin, close, while the bass sinks by half steps |
| 1:41–1:51 | 2419–2678 | A giant squid comes up out of the dark ahead of it, looks it over and swirls away, tail first | Claws on stone. Skin over wet glass |
| 1:52–2:37 | 2695–3786 | The mother passes once, close to the lens and nearly a quarter of the frame long, over the lit city from the left edge to the right. She turns from her back to her pale, pleated belly. The calf passes far behind, among the towers | Her low call. The calf answers. Short, scattered strings stir round the violin |
| 1:49–2:17 | 2613–3288 | Past the rock and over the roofs, by FINLEY, under a gallery of glass and round to the bronze figure with raised arms. The city comes up to its full light: pools of teal between dark towers, lava in channels between the houses, Hephaestus in amber water, Arcadia thick with weed | The violins climb through the whale's three notes. Hum of the city, tubes catching |
| 2:11–2:24 | 3152–3450 | The other three names: BELLA MIA'S, SIR PRIZE, FLEET HALL | The tubes, one after another |
| 2:28–2:36 | 3555–3741 | It turns its back on the lens and goes in. The arches light above it: ALL GOOD THINGS, OF THIS EARTH, FLOW, INTO THE CITY. It stands dark in a ring of lamps and is in the green hall of the station | One bell for each arch, on the whale's notes, A–D–E and A. One great wave |
| 2:36.5–2:44 | 3756–3942 | The craft is in. The lamp, the sea and the lit city hold still. Until 2026-12-28 the sign rose here | The count stops. The strings come to rest on the last chord, D minor |

- **Acceptance gate:** At 50% scale the late frames must show the lighthouse, the open dock, the four lit arches and the city. The four names, the statue's face and the great bell must stay clear of the second bathysphere. Ours makes one trip.
- **Review frames:** 360, 401, 448, 455, 480, 503, 504, 520, 560, 624, 750, 1008, 1500, 2000, 2207, 2208, 2350, 2505, 2580, 2700, 2900, 3100, 3300, 3450, 3555, 3631, 3741, 3840, 3942.

### 05 — The lift (3943–4278)

- **Picture:** A cut to the round way in, close by: INTO THE CITY, a ring of cyan and warm lamps, and behind it the hall. The bathysphere rises 3.5 m to the platform, from 2:46.7 to 2:57.5, while the lens draws a little nearer. At 2:48.4 (2:49.6 in the bathysphere, once it has docked) the view changes to the glass tunnel by the Atrium. The tail of DF-0301 comes down on it at 2:50.7. After a dip to dark it lies overgrown against rocks, with Adonis behind it. Over the last second and a half it goes dark. The last picture is black.
- **Sound:** One thin violin note, sinking, over a thread of chords. Rams, water running off the hull, the berth. The mother once more, from outside. The last chord has no third.
- **Review frames:** 3942, 3943, 4010, 4040, 4066, 4076, 4100, 4180, 4236, 4260, 4278.

## Storyboard review protocol

1. Render all listed review frames at delivery aspect ratio and at least 1280 × 544.
2. Make a contact sheet in shot order, with frame number and timecode.
3. Review first at fit-to-screen, then at 100%, then at 50% for final-reveal legibility.
4. Review adjacent frame pairs around every cut and every mechanical action.
5. Record issue, frame range, severity, owner/source file, fix and re-rendered frame IDs in `docs/REVIEW_LOG.md`.
6. Never approve from a single attractive still. Review motion, transitions, audio sync and the full cut.

## Status

Checks and open items for this cut are in the [review log](REVIEW_LOG.md). The owner has not yet approved the picture, title or sound.

For the versions in HDR, review the same frames in the grade of that screen, and the frames of the [scene grades](VISUAL_BIBLE.md#scene-grades). At 60 fps look at the way from her eye to the sea and at every bolt in motion.
