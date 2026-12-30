# Asset and Reference Register

**Purpose:** Keep source references, procedural approximations and generated build artifacts distinguishable.  
**Rule:** Never mark an asset as integrated merely because it was inspected or discussed.

## Reference assets

| ID | Asset / source | Intended use | Integration status | Notes |
|---|---|---|---|---|
| REF-01 | User-supplied lighthouse model/FBX (tower, base and statue components referenced in source comments) | Silhouette, proportions, object separation and ornament reference | Reference only. No model file is in the repository or read at build time | The earlier `src/architecture.h` plate that followed this reference was replaced by original traced geometry in `src/model.h` |
| REF-02 | User-supplied whale/cetacean model references | Body proportions, pectoral/fluke anatomy and eye close-up | Reference-led; confirm exact filename/path | Runtime whale is swept procedural geometry in `src/cetacean.h`, not an imported mesh unless separately documented. |
| REF-04 | Vertical motion-poster video supplied by the owner (December 2026) | Mood only: split-level framing, steel-blue sky over a green drowned city, a whale crossing between the two | Not in the repository, not read by the build | Its title plaque, tagline, wordmark, credits and statue are deliberately not reproduced. Creator and rights: **unknown** |
| REF-05 | "Lighthouse in a Bottle", FBX model and textures supplied by the owner on 2026-12-22 | Idea only: a small world in a corked bottle on a stand | Reference only. The archive holds no license or author, so nothing from it is in the repository or read at build time. The bottle drawn after the idea was original (PROC-11) and is out of the film since 2026-12-28 | `Lighthouse_in_a_Bottle.zip`, SHA-256 `2f03389d4622053bace49c49b0daf73e8b5cdb1f957dc18b3244cf713c6678b7`. The owner asked for the film to end this way, with the bottle standing upright |
| REF-06 | Whale model with diffuse and normal maps, supplied by the owner on 2026-12-22 as the species to match | Body proportions, fin shapes and the pattern of the skin | Measured and looked at only. **Ripped from a BioShock game**, so nothing from it is in the repository or read at build time | `PC___Computer_-_BioShock_-_Animals_-_Whale.zip`, SHA-256 `97aa694a27d7ed5063b5243bc0c528a27d7ae9ecd8d9577acbbb566782e7d2cd`. Measurements in the [whale study](../DESIGN/whale-reference-study.md) |
| REF-07 | Five pictures of the game's lighthouse, supplied by the owner on 2026-12-22: a concept sketch, a view of the in-game model, collection cover art, a medal and a silhouette | Massing, proportions and the pose of the figure | Looked at and measured only. Not in the repository, not read by the build | Rights holder: 2K / Take-Two. The owner asked for the tower to be accurate to the game. See the guardrails below |
| REF-08 | Pictures of bathyspheres, supplied by the owner on 2026-12-23: seven views of the game's bathysphere, one of travel under water, and one of a round ball; and the [Wikipedia article on the bathysphere](https://en.wikipedia.org/wiki/Bathysphere) | That it is a round ball, where the window and the lamps sit, and that it runs on a track | Looked at only. Not in the repository, not read by the build | Rights holder of the game pictures: 2K / Take-Two. The others: **unknown** |
| REF-09 | A script and a treatment of the descent, written or supplied by the owner on 2026-12-23 | Order of events, depth plates, the four names, the arm on the glass | Followed at the owner's request, seen from outside instead of from within. The music followed it too until the owner supplied REF-10 | Some of the names also occur in BioShock. See the guardrails below |
| REF-10 | A reference recording supplied by the owner on 2026-12-23 | Mood of the music only: pace, register and dynamics | Not in the repository, not read by the build | The rights belong to others, and no permission is recorded. Title and file name are left out of these notes on purpose. Its melody, chords and sound were not used. The score is original (PROC-07) |
| REF-11 | Three photographs of Art Deco bottles, supplied by the owner on 2026-12-23 | Shape and style of the bottle: stepped shoulders, heavy foot, fine lines | Looked at only. Not in the repository, not read by the build | Their brand names, labels and patterns are not used. The bottle (PROC-11) was an own design and is out of the film |
| REF-12 | Five pictures of neon signs, supplied by the owner on 2026-12-23 | How neon looks: tubes over painted panels, stepped fronts, colours | Looked at only. Not in the repository, not read by the build | No sign, word or picture from them is used. The four signs (PROC-12) are own designs |
| REF-13 | A picture of the game's city seen from above, supplied by the owner on 2026-12-23 | Light only: a bright island in dark water, pools of teal, searchlights, warm and cold windows | Looked at only. Not in the repository, not read by the build | Rights holder: 2K / Take-Two or the artist, unknown. No building or layout is copied |
| REF-14 | A map of the game's city and notes on where things lie in it, supplied by the owner on 2026-12-23 | Where each place stands to the others, what is at the edge, which have weed about them, that Hephaestus sits on a hot vent | Measured: the positions of thirteen places, in pixels, are in `src/rapture.h`. The picture itself is not in the repository and not read by the build | The city now follows its layout and uses its place names, at the owner's request. Its artwork is not used. Rights holder of the design: 2K / Take-Two. See [Where Things Are](RAPTURE_MAP.md) |
| REF-15 | A video of the descent in the game, supplied by the owner on 2026-12-23 | The route of the bathysphere, that it runs on no track, the order of what it passes, the whale | Looked at only. Not in the repository, not read by the build. Its sound was not used | Rights holder: 2K / Take-Two. The film keeps its own view from outside |
| REF-16 | Pictures of the arches, the entrance, the gate and the hall of the Bathysphere Station, supplied by the owner on 2026-12-23 | The four inscriptions, the ring of lamps, the green hall behind it | Looked at only. Not in the repository, not read by the build | Rights holder: 2K / Take-Two or the artist, unknown. Rebuilt from code in `src/entrance.h`, and **meant to resemble** them |
| REF-17 | Four pictures of glass walkways and four of concept art of the city, supplied by the owner on 2026-12-23 | How the galleries of glass are ribbed, lit and overgrown; the shape of the great dome; the whale among the towers | Looked at only. Not in the repository, not read by the build | Rights holder: 2K / Take-Two or the artist, unknown |
| REF-18 | Two pictures of the BIOSHOCK badge, supplied by the owner on 2026-12-23 for the band on the bottle's neck | The badge itself: a round of zigzags and scales, a plate with the word, a skyline | Out of the film since 2026-12-28, with everything drawn after it | **A trademark of 2K / Take-Two.** It is no longer shown |
| REF-19 | The painted surroundings of Hephaestus from the game, supplied by the owner on 2026-12-23 with a note on what the place is | Vent spires with veins of lava on boulders, copper mains with green collars, coral, amber water, dark houses with pale windows | Looked at only. Not in the repository, not read by the build | Rights holder: 2K / Take-Two. Rebuilt from code in `src/landmarks.h`, and **meant to resemble** it. Its walkways are left out |
| REF-20 | A map of seven districts with their transit lines, and its names alone, supplied by the owner on 2026-12-23 | The order of the districts, and Point Prometheus in the north | Looked at only. One position was measured, in `src/rapture.h` | Rights holder: 2K / Take-Two or the maker of the map, unknown |
| REF-21 | A written description of Rapture as a whole, supplied by the owner on 2026-12-24 | The volcanic cone and the abyss, lava under the city, the lighthouse as air intake and entrance shaft, houses up to a few yards under the surface, three by three miles, 18,000 people, domes, tubes and shafts | Read only. What became of each point is in [Where Things Are](RAPTURE_MAP.md#the-city-as-a-whole) | The source of the wording is not known, and none of it is quoted in the film |
| REF-22 | Owner-supplied Fontaine Futuristics skybox, `36649.webp`, 2026-12-25 | Bright trench backlight and vertical veils framing the skyline | Visual reference only. The image is neither bundled nor sampled at runtime. | Owner identified the scene. Redistribution rights unverified. |
| REF-23 | Owner-supplied overhead city view, `36584.jpg` and `36585.mp4`, 2026-12-25 | High-angle composition, depth and lighting at 5.7–6.4 s | Visual reference only. No frames included in the build. | Light sources and district identities unconfirmed. |
| REF-24 | Model of a Boeing 707-321B in Pan American colours by Nobilis 2 (Sketchfab, CC BY 4.0), supplied by the owner on 2026-12-28 | Sections of the hull, plan and thickness of fin, stabilizers and outer wing, place of antenna, windows and door | Measured only. The file is not in the repository and not read by the build; its mesh, textures and livery are not used | The mesh in `src/flight.h` is built from code |
| REF-25 | Picture of the Apollo Airways mark, and clips of the broken tunnel by Fleet Hall, supplied by the owner on 2026-12-28 | The parts of the mark; how the flooded tunnel looks | Looked at only. Not in the repository, not read by the build. The mark is drawn anew as geometry | Rights holder's. Same terms as the other pictures from the game |
| REF-26 | A painting of the crash with burning tail, storm waves and lighthouse, supplied by the owner on 2026-12-28 | Where tail, tower and fires stand in the opening shot, and its mood | Looked at only. Not in the repository, not read by the build | Rights holder's. Same terms as the other pictures from the game |
| PLACE-01 | Jones Beach, Long Island, New York, chosen by the owner on 2026-12-23 for the last room (40°35' N 73°30' W) | The view from the window: barrier beach, boardwalk, dunes, the brick water tower of 1930 | Out of the film since 2026-12-28, with everything drawn after it | No photograph was used |
| REF-03 | Soundscape Studio Abyssal Deco Synth webpage supplied by user | Sound-design reference only | Not an integrated dependency | Translate broad ideas (distant phonograph, hull groans, sonar/brass resonance, current/cabin hum, flooded-space drips and long atrium reverb) into deterministic original synthesis. Do not copy code or samples without license review. |

## Owner-supplied assets in the picture

| ID | Asset | Creator and rights | How it is used | Not in the repository |
|---|---|---|---|---|
| OWNER-01 | Second Sea logo, a WebGL page titled "Second Sea, ray-marched", supplied by the owner on 2026-12-22 with the request to integrate it into the render | Supplied by the project owner. Its code says the letter outlines were traced from "the original logo", an image 1,344 pixels wide. Who made that image, and how, is not stated: **unknown, owner to confirm** | `src/sign.h` carries the page's outlines, number tables and material formulas into C++. No page, script or picture is read at build time | The HTML file, 81,269 bytes, SHA-256 `059e0ac87bf206dc1ba3171aa7eb24a083e0e13740819887c55ba48ced65ddcf` |
| OWNER-02 | "Would You Kindly", red brush lettering drawn stroke by stroke, a GIF of 640 × 360 and 3 s, supplied by the owner on 2026-12-28 as their own work "in the style of the game" | Made by the project owner. The phrase itself, and the look of it, come from BioShock: the rights holder could object to that | The tagline under the title. `tagline.py` turns the GIF into `shots/tagline.bin`, which `src/tagline.h` paints | In the repository as `shots/tagline.gif`, SHA-256 `ef8ccdc5bd1ab631fc60644ab0e2cb9e1e09619db7394c4d61c3241ed8a79c9a`. Now only under the sign |
| OWNER-03 | The same words again with the brush in the picture, two lines on the left and one on the right, a GIF of 640 × 360 and 3 s, supplied by the owner on 2026-12-29 | As OWNER-02 | The opening words. `tagline.py` turns the GIF into `shots/stacked.bin`. The brush itself is left out | In the repository as `shots/stacked.gif`, SHA-256 `a480fe44b30a3480ebd6166b7940fa8aafe04b54d99cb50ef4d813bf99a4c499` |

## Bundled third-party assets

| ID | Asset | Creator and rights | How it is used | Changes |
|---|---|---|---|---|
| MODEL-01 | "BioShock statue", [cults3d.com/en/3d-model/gadget/bioshock-statue](https://cults3d.com/en/3d-model/gadget/bioshock-statue), file `LighthouseStatue.stl`, supplied by the owner on 2026-12-23 | JlJ. "CC BY - Attribution" as the owner read it on the page; taken as [version 4.0](https://creativecommons.org/licenses/by/4.0/). The page refuses automated reading, so neither the license nor how the model was made has been checked a second time. The design it shows belongs to 2K / Take-Two | The figure of the statue in the city. Its 640 points and 1,280 triangles are in `src/colossus.h`, with the credit. The credit is also in the README, in DISCLAIMER.md and in the comment field of the video file | Stood upright, points rounded, scaled, shaded smoothly, lit; plinth and fan are ours. `LighthouseStatueBase.stl` from the same archive is not used |
| FABRIC-01 | Fourteen scans of cloth and leather from [Poly Haven](https://polyhaven.com/textures/fabric): `poly_wool_herringbone`, `caban`, `terlenka`, `cotton_jersey`, `knitted_fleece`, `terry_cloth`, `stretch_poplin`, `crepe_satin`, `denim_fabric_04`, `denim_fabric_03`, `gingham_check`, `ribbed_corduroy`, `brown_leather`, `leather_white`, fetched on 2026-12-30 | Poly Haven, [CC0](https://polyhaven.com/license) | The threads of the ten outfits in `assets/cloth.bin.xz`, read by `src/scan.h`. Not in the film yet | Scaled to 1,024 texels, packed as waves by `director/fabric_scans.py`; dyed in our own colours. The scans as they came are not in the repository |

FONT-01, the typeface Federo, set the line "An unofficial fan film" and was removed with it on 2026-12-22 at the owner's request. It remains in Git history under its own license. Apart from MODEL-01, everything in the picture and the sound is generated by the source in this repository.

## Procedural production assets

| ID | Asset | Source | Constraints |
|---|---|---|---|
| PROC-01 | Lighthouse, foundation and reef | `src/model.h`, shaded in `src/solid.h`, traced by `src/trace.h` | Geometry built from code. No supplied model file is read. The tower follows the massing of the game's lighthouse (REF-07) at the owner's request |
| PROC-02 | Winged guardian | `guardian()` in `src/model.h` | Built from code after REF-07: a slim robed figure, arms raised, two tall wings closing above a ruby globe. No game model or texture is used, but it is **meant to resemble** the statue in the game |
| PROC-03 | Six-panel Fresnel optic, beam and glare | `optic()` in `src/model.h`, `shaft()` and `glare()` in `src/lighthouse.h` | A panel faces the lens exactly at each flash |
| PROC-04 | Whale and calf | `src/cetacean.h` | Swept, keyframed mesh, proportioned after REF-06. Silhouette separation is tested |
| PROC-05 | Ocean surface | `src/sea.h`, `physics.py` | Solver height field, ray-marched near the lens. Not a coupled fluid simulation |
| PROC-06 | Rain, buoy | `src/weather.h`, `buoy.py`, `physics.py` | Solver caches with fixed seeds |
| PROC-07 | Score and sound, in stereo and 5.1, and the mixes for the soundbar and the phone's speakers | `score.py`, `soundbar.py`, `phone.py` | The prepared Welcome to Rapture cue replaces the orchestra during the descent. The two mixes are made from the 5.1 one |
| PROC-08 | Dock in the lighthouse and bathysphere | `gate()`, `leaf()`, `bathysphere()` and `cradle()` in `src/model.h`, motion and searchlight in `src/dive.h` | Built from code. A round riveted ball after REF-08, with three decorative fish mouths over its door. It swims free. There is no track |
| PROC-12 | Depth plates, crabs, diver, arm, weed, neon names, stops of the second line, plinth and fan of the statue | `src/sights.h` | Original designs, built from code. The figure of the statue is MODEL-01. The second bathysphere is the same model as the first (PROC-08). The lettering is a stroke alphabet drawn for this film. The names are the owner's choice |
| PROC-09 | Drowned city | `metropolis()` in `src/model.h`, plan in `src/rapture.h`, landmarks, stops and galleries of glass in `src/landmarks.h`, light in `src/abyss.h` | Built from code. The places and their names are the game's (REF-14). What each looks like is an own design, after the kind of place it is |
| PROC-13 | Arches, round entrance, Bathysphere Station, and beside it lounge, tunnel, waiting room and Atrium | `src/entrance.h` | Built from code after REF-16, which it is meant to resemble |
| PROC-14 | The seamount: islet, slope, shelf and south face | `rock` and `land()` in `src/model.h`, `ground()` in `src/rapture.h`, `src/seamount.h` | Original design. The setting is described in [Where Things Are](RAPTURE_MAP.md) |
| PROC-11 | Bottle, stand, cork, desk, room and window | Removed on 2026-12-28 | Was an original design in the owner's proportions |
| PROC-15 | Lightning | `src/storm.h`, `src/bolt.h` | Computed channels with branches. No picture or recording of real lightning is used |
| PROC-16 | Ten people of the nineteen-fifties: outfits, shoes, hair, eyes | `director/wardrobe.py` and what it calls, `src/wardrobe.h`; packed in `assets/wardrobe.bin.xz` | Cut from code after what people wore then; no pattern, picture or model of a garment is used. Heads and hands are those of Jack's published rig, reshaped and made up. Not in the film yet |
| PROC-10 | Title sign | `src/sign.h` after OWNER-01. Lift, light and water in `src/title.h` | Reads SECOND SEA only |

## Required metadata for any new reference

Add a row with:
- Stable ID.
- Exact filename and repository-relative path (or source URL).
- Creator / rights holder if known.
- License or permission status; use **unknown** until verified.
- What it is allowed to inform (shape, motion, colour, sound, etc.).
- Whether it is directly imported, manually measured, or only visually referenced.
- Scale, axis and orientation notes.
- Any modifications or derived geometry.

## Rights and provenance guardrails

- This is an unofficial, non-profit fan work, not affiliated with or endorsed by 2K Games or Take-Two Interactive. The film no longer says so on screen, so everything around it has to: the README, the video file's own comment, the download package, the inspector, and **every page or post that publishes the film**. Use the wording in [DISCLAIMER.md](../DISCLAIMER.md).
- **Strictly non-commercial.** The owner's rule, 2026-12-23. No sales, ads, monetized uploads, paid downloads, subscriptions, sponsorship, donations, crowdfunding or merchandise. Turn monetization off wherever the film is posted.
- The disclaimer and the non-commercial rule make the position clear. They do not give permission, and they do not take away the rights holder's right to object.
- The lighthouse, its guardian and the whale are built from code but deliberately follow designs from the game. That is a likeness, not a copied file, and the rights holder could still object to it. The owner should decide knowingly before publishing.
- **No badge of the games is in the picture.** The one on the bottle went with it on 2026-12-28.
- The place names, the four inscriptions and the station also come from the games, at the owner's request.
- The names SIR PRIZE and FLEET HALL, and possibly the other two, also occur in BioShock. The owner asked for them. No sign artwork, logo or typeface from the game is copied, but the names themselves could still be objected to.
- Do not redistribute user-supplied model files unless the user confirms rights and intended distribution.
- Only publish the approved prepared assets and editable scenes. Exclude full game packages, raw source archives, reference footage and raw soundtrack recordings. The owner approved the prepared 110-second Welcome to Rapture cue for the public repo.
- The Abyssal Deco Synth page is a reference for design ideas; its source code and audio are not automatically reusable.
- Keep procedural assets original and document the code path that creates each one.

## Published inputs for the December 28 wide pass

The owner approved publication of prepared render assets and editable scenes only. This supersedes earlier private-cache notes for these packs. See [installation and file inventory](../assets/README.md).

- The Lighthouse base map supplied the exterior coast, editable static layout, neon geometry, texture atlases and 13 animation tracks. The package itself remains excluded.
- One prepared Jack rig (69 joints, SSJ5, 120 Hz): recovery, surface, travel, stand and board motion share the source mesh and weights, including the first-person hands. The older XR hand, procedural body, SSJ1 and separate SSJ2 runtimes are retired. The prepared JTX1 companion contains UVs from JackRyan.dae and RGB from the supplied MaleBodyJack_DIFF.png and MaleHeadJack_DIFF.png. Raw archives, normal maps, masks, master Blender scene and reference footage stay private. Game mesh rights remain with their respective holders.
- The projector uses eight prepared stills from the supplied gameplay. The center panel uses the supplied Mind over Matter image. The entrance uses the prepared INTO_CITY OBJ.
- The render does not load the source motion study automatically. It preserves the shared timeline. Source material retains its original ownership.
