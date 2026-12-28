# Render Review Log and Acceptance Gates

## Replacement gameplay reference, 26 December 2026

Use the full 1440p, 60 fps recording `36692.mp4` for subsequent comparisons. The earlier trimmed capture is historical. The estimated offset is 270.3 s, aligned on the opening shutter, the statue at 293 s and closing door near 341 s. The [comparison command](DIRECTOR.md#check-the-ride-against-the-capture) applies this offset to the recording only.

The gold oval reads Bella Mia’s. The new mounted sign replaces both the speculative Fort Frolic label and the duplicate fan sign. A smaller Pharaoh’s Fortune panel sits on the left of Fleet Hall. At 42 and 47 ride seconds the first support blocked part of Sir Prize. Moving the oval left and revising the bearings brought the names back into view. The left edge of the smaller panel remains hard to read. The large Collection board on the right of the capture at 315 s and the lower storefronts are still missing.

Inspect ten passenger samples from ride 26–51 s and the corresponding wide camera at 28, 33, 42 and 47 s. The camera and vehicle keys are unchanged. The smallest Fleet Hall assembly gap is 7.74 m across 1,735 samples, including the extension on the left.

## Crossing and theater framing, 26 December 2026

Compared the capture with the previous and revised passenger views at 26, 28, 31, 33, 35, 39, 42, 45, 47 and 51 seconds. Review the wide lens at 28, 33, 42 and 47 s separately. The comparison uses 480 × 204 engine frames with two samples per pixel and a 16:9 center crop. The motion check samples the 26–51 s interval at 4 fps. It cannot establish delivery-rate smoothness.

- Towers now frame the central glazed bays. The original path positions, clock and field of view are retained. Eight revised targets change the passenger aim and the direction of the searchlight. The bridge still reads darker than the footage, especially under the deck at 35 s.
- The first Fort Frolic marquee overlapped Bella Mia’s. Moving Bella Mia’s farther left separates them at 42 and 47 s. A cantilever shifts the walking figure’s supports to the right of the Fleet Hall lettering. The theater composition is still an approximation. Check the right-hand sign scale and walking figure timing in the next pass.
- Across 1,735 hull positions the smallest sampled gaps are 1.47 m to the walkway assembly and 13.44 m to the marquee envelope. These checks exclude external fittings and do not certify clearance between frames.

## City reveal and docking pass, 26 December 2026

Compared the capture with the previous and revised passenger frames at 1.8, 4.1, 10, 16, 22.7, 28, 33, 39, 42, 47, 51, 54, 57.4, 60.4, 65 and 68 seconds. The engine inspection uses a center crop of 400 × 170 previews. Compare the wide camera separately at 4.1, 33, 47 and 65 s. The first haze pass also affected that distant camera, so the upper-water scattering now tapers off beyond the descent corridor.

- The foreground rock and six additional towers delay the skyline reveal. The opening still needs the overhead structure seen in the capture.
- The glazed crossing has a taller roof and bronze knee braces. Finley moved toward the opening district. A walking figure now occupies the right of the theater view. The parapet hides part of the station until the vehicle rises. Some of the arch remains visible earlier than in the capture.
- The old horizontal plinth intersected the sloping chamber floor. Lowering it exposes the light beneath the posters. The light is a shader approximation. Check its brightness and the size of the lamp ring in motion.
- Sampled hull gaps to the new rock and theater bounds are 0.47 m and 0.66 m. These are hull-only checks at 24 fps. The path and both lenses are unchanged.

## Gameplay comparison and delivery, 26 December 2026

Reviewed the 41 passenger keys and an additional 47 s still against the local 72.283 s capture. The review uses a 16:9 center crop, reduced sampling and the local entrance mesh. The gameplay includes the port while the passenger render leaves it off. Compare the center landmarks first.

| Ride time | Remaining differences |
|---|---|
| 1.8–16 s | The rock face and near buildings should hide the city until the reveal. The current skyline is too distant and dark. |
| 22.7–35 s | The statue arrives on cue. The bridge needs a larger glazed opening and more depth behind it. |
| 39–51 s | The station appears behind the signs too soon. At 47 s Fleet Hall is near the right height but too frontal. Finley occupies the area of the walking figure. |
| 54–63 s | The letters and lamps need more contrast. Match ring diameter and speed through the threshold. |
| 65–69 s | The bright patch on the floor beneath the central advertisement is missing. |

The workflow now selects the wide trailer or the passenger interval of the same ride. Local checks covered all preset plans and the exact stereo and 5.1 sample counts for each cut. Full-length encode and playback remain open.

## Theater supports and dock sightlines, 26 December 2026

The old supports retained the leg lengths of the original skyline. Each new truss meets a stepped deck above the district foundation. The nearest of the four sign boxes is Finley, with 4.49 m of hull clearance across 1,735 samples. This uses tighter measured bounds than the previous review. The difference in reported gap does not measure a change in vehicle position.

The two [support views](../shots/mount-review.jsonl) reveal overlapping Fleet Hall and Neptune’s Bounty lettering from below and a foreground truss in front of Fleet Hall from the Finley pier. Inspect those angles again before choosing exterior shots. At 47 s the passenger can still see Fleet Hall. At 68 s both SHAKE captions clear the jambs after shifting each panel, frame and print 0.5 m outward. These are 640 × 272 previews with the local mesh. Delivery-resolution motion and the dock floor remain open.

## Passenger framing and theater district, 26 December 2026

At 47 s the full frame reveals the sides of the station. The opt-in rim preserves the center pixels and clears on the next session request. The passenger and film paths still agree at all 1,735 vehicle samples.

The first rotation hid the end of Sir Prize behind a tower. Moving the board forward exposed the last letter from the passenger and side cameras. The smallest sampled sign envelope gap is 3.67 m at Finley. Check roof mounts separately. The 640 × 272 review shows less blue on the arms at 22.7 s. At 65–68 s the cup and side prints are visible, but the uprights obscure part of each side caption on the close approach. Compare the dock floor and poster composition against the capture again before approval.

## Statue and station lighting, 26 December 2026

Compared the previous and revised passenger frames against the local capture at 22.7, 34, 47, 57 and 60.4 seconds. The earlier milky wash obscured the relief around the eyes and nose. The revised statue reads more clearly, with stronger blue highlights on the arms than in the reference. The lamp circle and lettering no longer shine through the gallery at 34 seconds or compete with the signs at 47 seconds. They return for the station approach. The geometry, camera positions and timing of the vehicle remain unchanged.

The [lighting controls](CITY_REBUILD.md#lighting-the-approach) are in the shared district JSON. A short onboard motion study samples 21–25 s and 50–58 s at 8 fps. This is a timing review. Full-resolution motion approval remains open.

## Arrival network, 26 December 2026

Reviewed seven synced pairs at 480 × 204, the 47-second wide view at 960 × 408, and freecam angles at 640 × 272. The camera and vehicle keys are unchanged. The new crossings read most clearly beside the glass gallery and between the eastern towers. The main view keeps the city above and behind the craft. At 34 seconds the entrance is still visible through the arcade earlier than in the capture. Some oblique theater views overlap the signs. These are open items in the [checklist](ACTIVE_CHECKLIST.md).

The [network test](../director/check_district.py) reached all twelve towers, with 8.23 m minimum sampled clearance to the 13 additional spans at 23.667 s on link 5–1. The primary arcade and tower groups still have 1.47 m and 0.91 m minimum clearance respectively. Use the [review commands](CITY_REBUILD.md#reproduce-the-review) for subsequent passes.

## Arrival district review, 26 December 2026

The original split-water camera remains the trailer view. Reviewed seven 480 × 204 pairs with two city samples and one reflection sample against the local capture. The [district notes](CITY_REBUILD.md) give times and reproduction commands. The added towers break up the skyline. The crossing now shows a ribbed silhouette where the old tube glowed uniformly. The station remains visible through the crossing earlier than in the reference. The statue still needs better facial definition, and the docking poster remains a placeholder.

The first diagonal brace intruded into the flight corridor. Removed center braces, adjusted the right landing and shifted the approach away from the bridge. The final onboard aim rises across the span at 33–35 s. The minimum sampled hull gaps are 1.47 m at 35.750 s for the arcade and 0.91 m at 23.208 s for the new tower bounds. Both cameras returned identical vehicle poses on all 1,735 frames. The splice and stereo checks passed before the final bridge aim adjustment. Review of the complete moving shot is open.

## One scale, a crater, and a winter sea — 25 December 2026

| Asked for by the owner | Now |
|---|---|
| "We need everything to scale and should be proportionate to each other in all scenes" | Ten units to a metre everywhere. Arches, neon signs, diver, crabs, whales and the disc in the sky were too large and are smaller. Lighthouse, sign and city keep one scale while the lens draws back |
| The city at the bottom of the bottle, smaller, with water left and right | Done, over bedrock with fire in its seams |
| Not on a mountain but inside a crater, on the *Olympian* platform, with one deep crevice | Done. `build/descent` checks floor, rim and crevice |
| A lighthouse out of open water, after that of Alexandria, on a shaft, with mirrors, air intakes and boats at its steps | Done. The shaft is shorter than 300 yards, or tower and city would not fit in one picture |
| Bleak silver-grey sky, fitful sun, wind, breakers, ice, icebergs, platform ships, sentry launches, trawlers | Done. It is day there now, and the moon is gone. One berg knocks against the tower |
| "We need the actual city reflected in the eye" | The city itself is drawn once and mirrored in the curve of her eye |
| "We can remove the logo in the bottle too to speed up the rendering" | The sign sinks before the inside of the bottle is traced |
| Pixel24 under two hours, no separate stills, better sharing out | 64 small parts in one queue, a second round for lost ones, no stills. Simulated only: no full Pixel render has been made since |

None of it has creative approval yet.

## A new order of scenes — 24 December 2026

The owner asked: "Can we change the order of the scenes. First have the whale underwater, the close up on the eye, transition the eye into the lighthouse's light, the lightning, the current first scene, then the decent. Make changes where ever needed to make it flow." **Not yet approved.** The film is still 63 seconds and 1,512 frames. From frame 504 on every scene stands where it stood, and from 528 on seven sampled frames at 480 pixels are identical to those before.

| Join | Before | Now |
|---|---|---|
| Beginning | Fades in on the storm sea | Fades in under water, on the whale |
| Whale to eye, 0:04.5 | Cut at 359/360 | The same cut, at 107/108 |
| Eye to lamp, 0:10.5 | She closed her eye, and the sea opened out of the dark | She sings, and the lamp answers. The lens goes into her iris until it is as large as the lamp's glass. The first version dissolved one into the other. The owner: "The eye and the lighthouse light need to match and pretty much morph. We could use a small flash". So the iris now turns into the glass itself, and a small flash at 247 covers what changes round it |
| Lamp to storm sea, 0:15 | The dive under water swallowed the thunder | A cut, with the thunder of the big strike rolling over it |
| Storm sea to descent, 0:21 | Two shots | One take. The storm moves off, the moon comes out, the lens drifts across and sinks |

Film frames 0–599, drawn at 1280 × 544, were searched for steps between neighbouring frames: only the two cuts and the lightning stand out. No second holds more than three flashes. The mix measures −16.0 LUFS with a peak of −1.62 dBFS.

Frame numbers in the older sections below count in the order the film had then.

## The glow of the city, her eyelid, a storm, and versions for two screens — 24 December 2026

The owner asked for three changes to the film: "Can we add the glow of the city to the whale in the first scene? Also the transition going from the eye to the next scene is kinda abrupt how can we transition that better? Also can we change the lighthouse sounds? It's not feeling right anymore, swap it out for Lightning and thunder?" Then: "I definitely want lighting bolts. Scene-specific HDR grading". And versions for their own screens: a Samsung 55" Crystal UHD with an onn 20" soundbar, and "My Pixel 10 deserves its own mastering profile as well". They approved a plan for this. After that they asked: "Can we also have a 60fps version for the Samsung?" So there is one. And about the Pixel at 60 fps: "If the full 60 fps Pixel render may take 2–5 hours, do 1.5 and i want to try and split the render work to speed things up if possible." So that version is drawn at one and a half times the size of the screen, and the large renders are split up.

**The plan is approved. No picture and no sound is.** The film is still 63 seconds, 1,512 frames, in the same six shots.

| Point | Before | Now | Decided by |
|---|---|---|---|
| Whale's first scene, 0:10.5–0:15 | Lit from above only | The city's glow reaches her: green with a little amber on her belly, growing as she rises. No buildings yet, and no drop at the cut 359/360 | The owner |
| From her eye to the sea, 0:21 | A hard cut from her eye to the surface | She closes her eye. The lid comes down at 486–498, it is almost dark until 505, and the sea opens from the horizon outwards by 526. Heartbeat, near silence, then surf | The owner chose the eyelid |
| Sounds of the lighthouse | Horns with an echo, the clockwork and motor of the optic, a music box in the bottle | Gone. The lamp flashes three times as before, silently. The horn under the whale's song is gone too, and so is the one in the music at 42 s: only she sings the three notes | The owner: thunder everywhere |
| Lightning | The sky lit up twice, at 3.65 and 9.98 s | Nine strikes, most of them drawn as real bolts ([table](../PRODUCTION.md#the-storm)). The one at 9.00 s hits the winged statue. The old one at 9.98 s is gone | The owner: real bolts |
| Thunder | Twice | After each strike, later and duller the further off it is. In the bottle one tiny roll, and otherwise almost silence | The owner |
| Light in the air | Rain took on colour only close to the lamp | They shine where the beam or a bolt meets them. The city's silhouettes step back in layers of haze | The plan |
| Sound that moves | Most sounds stood still | Sounds move with the picture, with a slight Doppler shift on the whales. Water and glass muffle more with distance. The bathysphere and the lock ring like metal | The plan |
| Size the Pixel version is drawn at | Planned at twice the screen, 4848 × 2160, for both rates | Still so at 24 fps. At 60 fps it is one and a half times, 3636 × 1620. Both are delivered at 2424 × 1080 | The owner |
| Large renders | At most 18 parts, one for each machine | Many small parts, which up to 20 machines work through. A failed one can be repeated alone | The owner asked for the split |
| HDR | None | A grade for each scene and each screen ([table](VISUAL_BIBLE.md#scene-grades)). The 720p film keeps its look | The owner |
| Screens | One film in several sizes | Versions for the TV and for the Pixel 10, each at 24 and 60 fps, with their own frame and sound, an archive master, and two test clips | The owner |

The brief had asked to keep the lighthouse's three-note call. The owner's decision is noted there beside the old line ([Creative Direction](CREATIVE_DIRECTION_V2.md)).

To be filled in when the branches are together:

- Tests: `TODO(measure)`, the run and its commit.
- The film in the `fast` size: `TODO(measure)`, frames and length after decoding, loudness and peak in stereo and in 5.1.
- Search for sudden jumps in all 1,512 frames: `TODO(measure)`, the places that stood out and why.
- Fully black frames between 486 and 526: `TODO(measure)`. At most two are allowed.
- Most flashes in any one second, with the lamp and the second flicker of each bolt counted: `TODO(measure)`. At most three are allowed. The closest places are 6.75–7.75 s and 22.50–23.50 s.
- Grade, Samsung: `TODO(measure)`, nits at 88, 180, 216, 330, 380, 610, 680, 1060 and 1340.
- Grade, Pixel: `TODO(measure)`, nits at the same frames.
- Steps left in a dark gradient after encoding, for each screen: `TODO(measure)`.
- Soundbar mix: `TODO(measure)`, loudness and peak.
- Phone mix: `TODO(measure)`, loudness, peak and what is lost in mono.
- Test clips: `TODO(measure)`, the runs, sizes, lengths and values read back, with and without HDR10+, and the clip at 60 fps.
- Time and size of the full versions: `TODO(measure)`, once they have been asked for.

Still open:

- **The owner's verdict on all of it, in motion and with sound.**
- Nobody here can see the TV or the phone, or hear their speakers. The test clips are for that. How to play them is in the [README](DELIVERY.md#versions-for-a-samsung-tv-and-a-pixel-10).
- Whether the TV plays FLAC from a file, and whether VLC on the phone keeps HDR. The clips show both.
- The full versions wait until the owner asks for them.

## One film, two sound tracks — 24 December 2026

The owner asked for both kinds of sound to be in the film, so that the person watching can decide. The separate file for Spatial Audio, one day old, is gone. Every `.mp4` has **Stereo**, which is on at first, and **5.1 Surround** beside it. The pictures and both mixes are the same as before.

- Stereo comes first, because a player without a menu for sound, like most web browsers, plays the first track.
- The names are written in the two places where players look for them, and the tracks are marked as alternatives to each other.
- `all` makes eight files again: four sizes, each as an `.mp4` with these two tracks and as an `.mkv` with Dolby Digital 5.1, DTS 5.0 and stereo. They were rehearsed at small size with test pictures.
- Rendered in GitHub Actions in the `fast` size: [run 51478010905](https://github.com/shelbeeely/Second-Sea/actions/runs/51478010905) of `72bca93`, all tests passed. The film was downloaded and decoded from end to end: 1,512 frames, 63 seconds, both tracks named and whole. Stereo −16.0 LUFS, peak −1.6 dBFS; 5.1 −16.1 LUFS, peak −4.1 dBFS.
- All 1,512 frames were drawn bit for bit as in the two runs before it ([51438680466](https://github.com/shelbeeely/Second-Sea/actions/runs/51438680466) and [51441498487](https://github.com/shelbeeely/Second-Sea/actions/runs/51441498487)). The H.264 encoder does not repeat itself so exactly: frames 41 to 359 came out slightly different each time, by 42 dB at the worst, which cannot be seen.
- Not tried yet: the menu in players on real devices, and Spatial Audio on a phone.

## The whale stays under water, Hephaestus, surround sound — 23 December 2026

The owner asked for the whale never to come out of the water, for the three flaws of the cut before to be fixed, for several sizes and kinds of sound, and for fast renders by default. During the work they sent the game's painted surroundings of Hephaestus and a second map of the districts. The film is now 63 seconds, 1,512 frames, in six shots.

| Point | Now | State |
|---|---|---|
| The leap at 0:15 | Gone, with its spray, its music and its solver. The film cuts from her rising to her eye | Done. A test keeps both whales at least 8 px under the surface |
| The tail beyond the window | Gone | Done |
| Weed over NEPTUNE'S BOUNTY | The stands by the wharf are further off and shorter | Done, tested |
| FLEET HALL lit while she hides it | She passes behind every name in neon | Done, tested |
| Dark tower across FLEET HALL as the glass closes | It stands at the far edge of the shelf now | Done, tested |
| Hephaestus | Veined vent spires on boulders, copper mains with green collars, coral, amber water, the lit rooms of Central Control. At the southern end of the city | Done, tested for its place |
| Point Prometheus | The one district of the second map that was missing. A hall with a torch, in the north. Its look is our own idea | Done, tested for its place |
| Surround | A second mix in 5.1 with its own place for every sound. Folded down it is the stereo mix within 2.5 dB in every second | Done, tested, **not yet listened to** |
| Files | `fast` is 1280 × 544 and what a push renders. `all` makes four sizes, each in stereo, for Spatial Audio and for a home cinema (since then two files a size, see above) | Done. The files were rehearsed at small size with test pictures. **No real 4K run has been made** |
| Spatial Audio | A film of its own with the 5.1 mix in AAC, for Pixel Buds 2a without head tracking and for Pixel Buds Pro and Pro 2 with it | Done, tested, **not yet tried on a phone** |

Names in lights, from the moment each is lit until the bottle is held: at least 91% of the letters of FINLEY can be seen, 97% of NEPTUNE'S BOUNTY, and all of BELLA MIA'S, SIR PRIZE and FLEET HALL.

Found on the way:

- FFmpeg's DTS encoder spoils the subwoofer channel. A tone of 40 Hz came back at less than half its strength, with false tones at 54 and 134 Hz. Its source shows why: it keeps the past of the wrong channel. The five other channels came back with errors 58 dB below the sound, against 36 dB for Dolby Digital. So the DTS track is 5.0, and the front speakers have the sound of the subwoofer.
- The check of the unbroken join failed when Hephaestus was rebuilt. The step across the join had not changed (0.00256 against 0.00254, measured at 960 pixels). At 160 pixels small lamps fall between two samples and count as movement. The check now draws the join three times finer and keeps its limits.

- Android makes a room only of sound with more than two channels, and only if the phone decodes it itself. It has to know AAC in 5.1, but not Dolby Digital or DTS, so the `.mkv` would not do for Pixel Buds. FFmpeg writes AAC with speakers at the sides in a way few decoders read. The film uses the plain layout, number 6, and a check looks for it.
- Android's player library (Media3 1.8, read in its source) takes the track with more channels while Spatial Audio is on, and otherwise the stereo one. Both tracks have the same language, or it would choose by that first.

Rendered in GitHub Actions in the `fast` size: [run 51441498487](https://github.com/shelbeeely/Second-Sea/actions/runs/51441498487) of `d89f5c2`, all tests passed. Both films were downloaded and decoded from end to end: 1,512 frames, 63 seconds, the same pictures in both.

Still open:

- **The owner's verdict on all of it, in motion and with sound.**
- The surround mix has been measured and not heard. It needs a real 5.1 system.
- All 1,512 frames were drawn at 480 pixels and searched for sudden jumps, in 128 regions of the picture. Fourteen places stood out, and none is a fault: seven flashes and turns of the lamp in "The call", the moon's path as the water line rises over it (537, 545), a depth plate (666), FINLEY (790) and BELLA MIA'S (910) as they catch, and two gold edges of the bottle that slide in from the left (1237, 1246). The film has not been watched at speed by a person.
- The walkways in the picture of Hephaestus were left out, because the owner decided against bridges.
- There is no `review/reference.frames` for this cut. The old one was taken out. A new one can go in once a `master` has been asked for.

## Rapture by the map, from the dock to the station — 23 December 2026

The owner asked for the city, the way down and the bottle to follow the lore of the games, and sent a map, a video of the descent and pictures of the arches, the station, the glass walkways, the dome, the whale and the badge. The film keeps its length, 70.5 seconds or 1,692 frames, and its seven shots.

| Point | Now | State |
|---|---|---|
| Start of the way down | The Rapture Metro dock inside the lighthouse, with its name in lit letters | Done, tested |
| Track | None. The bathysphere swims free, on a route like the video's: the rock, out over the roofs, the great statue, the arches | Done, tested |
| End of the way down | Four arches, ALL GOOD THINGS / OF THIS EARTH / FLOW / INTO THE CITY, lit one to a beat, a ring of lamps, the green hall of the Bathysphere Station. Seen from outside, as the owner decided | Done, tested |
| Behind the station | Lounge, glass tunnel, waiting room and Atrium stand beside it, small | Done |
| Bridges | Gone. Four short galleries of glass join houses of the same district | Done, tested |
| Places | Thirteen read off the map, three placed by the notes. Whatever is further west or north there is so here | Done, tested |
| Stops | Each dressed like its district. The common bathysphere is round, with three fish mouths over its door | Done |
| Lighthouse | A small bare islet with jagged rocks, the top of a volcanic seamount | Done |
| Bottle | Width to height 1:3, walls 0.015 and foot 0.06 of the height. Glass and water bend the light at their real strengths | Done, measured on the shape |
| Last move | Held close for 2.2 seconds, then the whole bottle for 1.4 before it goes dark, as the owner chose | Done, tested |
| Badge on the band | Drawn by formula after the owner's pictures. It is a mark of 2K / Take-Two | Done. **The owner should decide knowingly before publishing** |
| Sound | Rail noises out. The motor follows the speed, a bell for each arch, a hall and a berth at the end. Plates, crabs, arm and names moved to their new times | Done, tested, not yet listened to |

Found and fixed on the way:

- On its last few metres the bathysphere ran through the front of the station. The front is hollow there now, and it keeps 31 from the arches and the rim, with a hull of 24.
- With the narrow bottle the slope under the lighthouse stood through its back wall by 3 mm. The tower stands further forward.
- A line of sight that grazed the glass at a very flat angle ran out of steps and missed it. It takes longer steps after the fortieth.
- The names at the right were cut and doubled by the corner of the glass. They stand further in while the lens rests.
- The checks for the colours of the sea and of the bottle measured where other things stand now. They have been moved. The one for the bottle now also reads the blue at the foot of the mountain.

Still open:

- **The owner's verdict on all of it, in motion and with sound.**
- As the walls come in, at about frame 1415, a dark tower near the lens passes in front of FLEET HALL for a moment.
- FLEET HALL lights up while the whale is in front of it, and is first seen whole at about frame 1240.
- Strands of weed cross the letters of NEPTUNE'S BOUNTY.
- A preview of the whole film was rendered at 960 pixels: 1,692 frames, 70.5 seconds, both streams. No region of the picture jumps from one frame to the next between 684 and the end, except where a plate, a name or an arch is switched on. It has not been watched at speed by a person.
- Two facts about the real ridge could not be checked at their sources. [Where Things Are](RAPTURE_MAP.md) marks them.
- No full-size master of this cut has been rendered, so there is no `review/reference.frames` to compare against. The one of the 78-second film was dropped with that cut.

## One descent, an Art Deco bottle, Jones Beach — 23 December 2026

The owner asked for the whale scene to be merged with the descent, for a more Art Deco bottle with the whole city in it, for a round lens, and during the work for a good deal more. The film is now 70.5 seconds, 1,692 frames.

| Point | Now | State |
|---|---|---|
| Two whale passages | One, on the way down, larger and slower. The scene over the city is gone, the clock of everything else is untouched | Done |
| Lens of the lighthouse | A glass ball with rings round a bright centre, inside the ruby one. No panels, no straight edges | Done |
| City dark after the shine in her eye | It shines below the line from the first frame after the eye | Done |
| Bottle | Clear glass with a flat front, stepped shoulders, ribs on the corners, a double gold line, neck band, cork, dark cap and plinth. 12.8 inches from foot to cap | Done, tested |
| Whole city in the bottle | Four names, three bridges, the statue and the great bell stand inside, in the picture and in front of the rock. No house touches the glass | Done, tested. The bridges are gone since, see above |
| Title | Stays up once it has risen and ends inside the bottle. There is only the one | Done, tested |
| Neon signs | Four own designs of tubes over painted panels | Done |
| Statue | It had been taken for the Statue of Liberty. The figure is now "BioShock statue" by JlJ, supplied by the owner and credited (MODEL-01) | Done |
| Submarine | Replaced by a second bathysphere of the same model, on a line of its own with a stop at either end | Done, tested |
| Round opening in the water, seen from below | The surface is moving water from edge to edge. The opening was the true optical effect, and it read as a hole | Done |
| Light of the city | Pools of light between dark towers, searchlights, more and warmer windows near the bell, a glowing trench at the right edge, a hot vent, weed | Done, not yet seen by the owner in motion |
| Last room | Close to Jones Beach, New York: surf, boardwalk, dunes and the water tower of 1930 outside the window | Done |

Found and fixed on the way:

- In the bottle the lamps of the bathysphere fell below what the check asks for, because it is smaller there. They spread a little as it draws off.
- The first line of the second bathysphere crossed three signs and the statue's face. It runs lower now, in front of the bell.
- The check on the second bathysphere measured the tower close to the lens at the wrong place. It is measured where it stands.
- The sign's smallest copy of itself is one row high, and it was read one row too far. In 160-pixel pictures a few dots in the bottle came out differently from run to run. At 480, 1,920 and 2,560 pixels the frames before and after the fix are identical. A new check reads every copy to its edges, and 36 frames from all over the film were rendered with the compiler's address and arithmetic checks on.

[Run 51380019654](https://github.com/shelbeeely/Second-Sea/actions/runs/51380019654) rendered this cut in full from `81f687c`: 1,692 frames in 70.5 seconds, −16.0 LUFS, peak −1.6 dBFS. Its frame hashes are the new `review/reference.frames`. The 576 frames of the shots that did not change since the render before are identical to it.

Still open:

- **The owner's verdict on the music, the pace of the move back and this round of changes.**
- The page of the statue model refuses automated reading. Its license is recorded as the owner read it.

## A slower way back, and a lonelier score — 23 December 2026

After hearing and seeing the way down, the owner asked for less cheerful music, supplied a recording as the example for its mood, and asked for the move back to the bottle to be slower. The film is now 78 seconds, 1,872 frames. Everything before 36 s is unchanged in the picture.

| Point | Before | Now | State |
|---|---|---|---|
| Pace of the move back | 6.2 s, the distance growing by up to 93% in a second | 12.4 s, up to 30% in a second, on a clock of its own. Waves, whales and lamp keep their natural pace | Done |
| Music on the way down | A jaunty tune for brass | A steady count in the low strings under one close violin, one wave as the city lights up, then a single thin note. It never turns to D major | Written and measured. The owner has it, no verdict yet |
| Use of the recording | — | Pace, register, brightness and dynamics were measured. Its melody, chords and sound were not used, and it is not in the repository | Done |
| The lock under the tower | An old hoist stood in it, and its rails and some of the rock went through the waiting bathysphere | Hoist, stray rock and a stone lid are gone. The bathysphere waits dark against a lit arch, and the arch dims behind it | Done |
| Water in the bottle | Silt and lamps ran 21 s behind the open sea | One clock for both | Done |

Found and fixed on the way:

- In the longer ending the submersible came round to the rock inside the bottle, 10 units from it. Both it and the bathysphere now slow down there, and it keeps 349.
- With the rock out of the lock, its back wall was one of the brightest things under water for the rest of the film. Its lamp now goes down to a fifth once the bathysphere is out on the line.
- The check that the bathysphere is lit measured the brightest pixel. Far off, a lamp is smaller than a pixel and hits or misses, so it now measures all of the light together.
- The frame inspector and the table that shares the render out were still made for 51 seconds.

[Run #45](https://github.com/shelbeeely/Second-Sea/actions/runs/51274054294) rendered this cut in full from `7462caa`: 1,872 frames in 78 seconds, −16.0 LUFS, peak −1.6 dBFS. All tests passed in the same run. `review/reference.frames` now holds its frame hashes.

Still open:

- **The owner's verdict on the music, the pace of the move back and the length.**

## The way down — 23 December 2026

The owner supplied a script and a treatment of the bathysphere's descent and asked for it to be played out in the lighthouse picture of shot 07: seen from outside, with the framing it already had, in one trip, at any length it needs. Shot 07 is now 28.5 seconds long and the film 72. Everything before 36 s is unchanged.

The owner also asked for a round ball, for a track instead of a crane, for a title that sinks into the sea without a second one on the desk, and for a download that holds only the film. Those are in this version too.

| Point | Now | State |
|---|---|---|
| One bathysphere, one trip | One object on one track, from the lock into the bottle, checked in every frame for jerks | Done. The track is gone since, see above |
| Dark first, then the city | Nothing of the city shows before 50.9 s. Turquoise comes first, then the lamps, from the great bell outward | Done |
| Searchlight on the rock | On the rock in 83 of 92 frames of the pass, as near as 44 units | Done |
| Depth plates, crabs, diver, arm, bridges, statue, neon, submersible | Drawn in `src/sights.h`, larger than life where they would be lost | Done, small in the frame. The bridges are gone since, see above |
| The whale | The mother of the film, once across the frame, with her calf behind | Done |
| Music | A jaunty tune for brass and strings that turns into a slow string theme | Replaced the same day, see above |

Found and fixed on the way:

- With the longer ride the bathysphere ran on through the statue and under the floor of the city inside the bottle. It now slows down over the roofs and stays there.
- The submersible flew into the rock inside the bottle. It goes round the other side of the great bell now.
- The arm sank into the hull while it let go. It slides off.
- BELLA MIA'S was cut by the wall of the bottle, and then showed twice while one sea took over from the other. It has one place now, inside the glass.
- The whale's call was 7 dB louder than the band under it.

Still open:

- **Nobody has approved the length of this scene.**
- The bathysphere is about 27 pixels wide in this framing. Crabs, diver and arm are details for a large screen.

## The glass closes in — 23 December 2026

The owner asked for the version with the statue to be merged into `main`, for four earlier fixes to be verified, and for the white flash before the last shot to be replaced by one continuous move back in which the glass closes in.

The four fixes were **not** in the merged version. They existed only in a later commit that uses a different lighthouse. They have been brought over and compared before and after at master size.

| Point | What was wrong in the merged version | Now | State |
|---|---|---|---|
| Cork | A cap with a thin disc under it, and an empty neck | Modelled down the neck and seated on the glass | Done |
| Glass | An even grey line round the edge | The room refracts through the rim, and the foot glows | Done |
| Window | A plain ring that hung over the desk line | Rises from the line of the desk, in a bolted rim with a thick wall | Done |
| Camera | Stopped dead | A long ease, then a slow drift through the hold | Done |
| Ending | The lamp whited out the frame, and the next shot began inside that light and went out through the wall | The last shot begins on the frame before it. The walls come in from both edges and close round a sea that is still running | Done |
| Ending, sound | Surf, rain and hum switched at 43.5 s | They sink over two seconds with the picture | Done, not heard |
| `tests/lanes.cpp` | Did not compile | Compiles and passes | Done |

Found and fixed on the way:

- The tallest tower in the city broke the surface by 2 mm for a few frames as the traced inside of the bottle came up. The changeover now waits until it is under.
- The moon went grey for about eight frames as it rose through the cloud under the cork.
- The water line jumped slightly at frame 1055 as it bent to meet the glass.
- The check on the colour of the great bell sampled its bright foot instead of the gilded dome. It failed on the merged version too.

Measured: average brightness is 69 of 255 on each side of the join, and the change from 1043 to 1044 is the same size as its neighbours. No uncompressed frame from 1009 to 1222 stands out from the two beside it. `tests/bottle.cpp` checks both.

A full master was rendered from this version on the reference toolchain. It decodes as 1,224 frames over 51 seconds, six frames rendered alone match it exactly, and all five C++ checks and 19 Python tests pass. `review/reference.frames` held its hashes, in place of those of the 45-second cut, until the 78-second cut.

Still open:

- **Nobody has listened to the soundtrack or approved the ending.** Frames were read and levels were measured.
- The bathysphere fades into the murk as the glass closes. It is not modelled inside the bottle.
- For a few frames near 1083 a faint patch of the moon's path shows above the title while one sea takes over from the other.
- The left of the room is still empty.

## Status key

- **OPEN:** observed defect or required work remains.
- **IN REVIEW:** evidence exists but the stated check is incomplete.
- **PASS:** evidence recorded for the stated scope.
- **BLOCKED:** cannot verify with current artifact/tooling.

## Two-seas cut — December 2026

An AI coding agent rebuilt the picture and sound, made a full first draft, had a second agent with no prior context criticise it, then did another full pass. **No person has reviewed this cut yet.** An agent reading frames and measuring audio is not creative approval.

### Critique of the first draft and what changed

| # | Finding | Response | Status |
|---|---|---|---|
| 1 | The last third leaned on borrowed imagery | New city, built like ranks of organ pipes round a glass bell. New title reveal. The split-level frame and green water were kept because the owner asked for that look | Done |
| 2 | Flukes read as a fish tail | Horizontal swept flukes with a notch and trailing tips | Done |
| 3 | Breach had no water on or around her | Contact foam, sheeting spray, slap plume, blurred reflection | Done |
| 4 | Slap missed the beat | Lands at 19.5 s in picture and sound | Done |
| 5 | Title held too briefly | 58 frames at full strength with nothing in front. Tested | Done |
| 6 | Letters drew over the whale | Letters are drawn first. She passes in front | Done |
| 7 | Every whale in flat profile | Roll, yaw and tilt in every whale shot | Done |
| 8 | Motion was stiff | Body bend, stronger strokes, longer hang, eased dive | Partly. Still keyframed |
| 9 | Undertow was murky and unreadable | Rebuilt as a view straight up through the surface | Done |
| 10 | Fins looked cut out | Rounded roots, tapered tips, softer edge | Done |
| 11 | City had no focus and no depth in front of her | Lit bell, avenue, and a near tower she passes behind | Done |
| 12 | Rock looked like stacked blocks | Growth, softened columns, better light | Done |
| 13 | Eye looked like a sticker | Rounded opening, sealing lids, curved reflection | Done |
| 14 | Hide flashed orange with the lamp | Reduced to a fifth | Done |
| 15 | Beam was a flat bar | Falls off through broken mist. Not linked to the optic's angle | Partly |
| 16 | Storm sea was too calm | Whitecaps, foam texture, surf on the stone | Done |
| 17 | Ring round the moon, bloom cut-off | Both removed | Done |
| 18 | Guardian's collar and hands were crude | Remodelled | Done |
| 19 | Moon path fought the title, stars over cloud | Path dims before the title. Stars hidden by cloud | Done |
| 20 | Her voice sat too loud, slap too quiet | Rebalanced. Slap is now the loudest moment | Done, not heard |

### Defects found after the critique

- The final shot crashed at 480 pixels wide and below. A blur level was read past its end. Fixed, and every shot is now tested at 160 pixels.
- After the slap she sank up to 140 pixels a frame. The dive is now eased and the staging test limits it to 46.
- The calf came within 12 pixels of her fin at the cut into the last shot. Now 38.8 at the closest sampled frame, 744.
- Water beside the bell was too blue for the two-colour test. The water was changed, not the limit.
- An address and undefined-behaviour sanitizer run over all seven shots reports nothing.

### Measurements

Master rendered from source revision `d3192db` with `python3 deliver.py master` on Ubuntu 24.04, GCC 13.3, Blender 4.0.2 and FFmpeg 6.1.1.

| Check | Result |
|---|---|
| Tests | 18 Python tests and all three C++ tests pass |
| Movie | 1,080 frames, 24 fps, 1920 × 816, H.264 and AAC, both streams 45 s |
| Independent stills | Nine frames rendered alone match the movie's pre-encode hashes |
| Loudness | −16.0 LUFS integrated, 8.1 LU range, −1.5 dBTP peak, measured on the MP4 |
| Picture steps | No jump between neighbouring frames except at cuts and optic flashes |
| Frame inspector | Opened in Chromium. Seeking lands on the requested frame, no script errors |
| Render time | 5 min 46 s in GitHub Actions, see below |
| MP4 SHA-256 | `a8549ddf9264387e6cb5c55e39ca8943b56f33b4594fd95894993647d45c5f6f` |
| WAV SHA-256 | `a528426b524b3f850befd745b1c18fa25ccbc027c826c06791f9398351a9637f` |

`review/reference.frames` held the frame hashes of this master until the 51-second cut. Frames 864–1079 were replaced when the title sign was added, see below.

### Faster renderer and shared workflow

| Workflow run | What ran | Trigger to finish |
|---|---|---|
| [#25](https://github.com/shelbeeely/Second-Sea/actions/runs/51118972021) | Master, one machine, earlier renderer | 91 min 50 s |
| [#33](https://github.com/shelbeeely/Second-Sea/actions/runs/51149132340) | Master, 18 parts, new renderer, solved physics reused | 5 min 46 s |

- On the same four cores the new renderer draws 24 full-size frames in 54.7 s. The earlier one took 105.4 s.
- Runs #28, #31 and #33 split the film differently, on different processors. All 1,080 pre-encode hashes agree.
- The first version encoded each part on its own. The two frames before a join lost about 2.5 dB. Parts are now lossless and encoded together, and the frames beside the joins at 163 and 485 measure within 0.3 dB of the one-machine film.
- GitHub's newer Blender and FFmpeg give different hashes from the reference toolchain. 295 of 1,080 frames agree exactly.

The picture changed in two ways against the master of `2257a69`, made from the same bake.

- **City, shots 6 and 7.** 192 triangles in the bell-shaped crowns had coordinates that were not numbers. They are fixed, which changes 306 frames. In proof stills 744 and 980, compared between runs #25 and #28, at most 0.13% of pixels differ, by up to 22 levels of 255.
- **Lighthouse, shots 1 and 4.** One to three pixels differ in each of 54 frames, by one or two levels in 52 of them and at most six.

Shots 2, 3 and 5 are identical.

### Open

| ID | Scope | Status |
|---|---|---|
| T-01 | Listen on headphones and ordinary speakers | OPEN — nobody has listened to it |
| T-02 | Owner's approval of the picture, title and five deviations in the [Visual Bible](VISUAL_BIBLE.md) | OPEN |
| T-03 | Render and test in the GitHub workflow with its newer Blender and FFmpeg | PASS — run #33 |
| T-04 | Old and new score compared on the same ranges | OPEN |
| T-05 | Whale motion is keyframed and could carry more weight | OPEN |
| T-06 | Beam direction in wide shots is not driven by the optic | OPEN |

## Title sign — December 2026

The owner supplied a finished logo and asked for it to be integrated into the render. Its outlines, number tables and material formulas were carried into C++ and staged in the last shot. A second agent with no prior context criticised the first version from frames. A full pass followed. **No person has reviewed the result yet.**

| # | Finding | Response | Status |
|---|---|---|---|
| 1 | Lit by a lamp that is not in the scene | The moon now cools and rims it. The only warm light is the lighthouse, whose beam crosses the letters on the title chord and again at 43.5 s | Done |
| 2 | Dark halo dirtied the sky and the moon | Removed | Done |
| 3 | Drips were dotted lines | Threads that neck and break into drops, from fewer points, heavy at first and nearly over by 43 s | Done |
| 4 | Foam had straight edges | Froth follows the metal's real distance, is torn into streaks and joins between letters | Done |
| 5 | The rise had no weight | The sea heaps up first. The sign drags, surges, swings past its rest and settles. S comes up first | Done |
| 6 | Reflection was brown smudges | Rebuilt from the letters themselves, cut by the same waves as the moon's path. It shows brass clearly and verdigris only faintly | Partly |
| 7 | Barnacles smeared along the sides | Sides have their own plain corroded metal | Done |
| 8 | A faint watermark under water | A solid dark shape from frame 924, trailing silt, gaining colour as it climbs | Done |
| 9 | Small line lit in fragments, too early | One pass from left to right as the title settles, half the glow. The owner then had the line removed | Done |
| 10 | Moon collided with the second S | Moon raised clear of the letters. Tested | Done |
| 11 | Word cut in two during the breach | The part below is magnified and wavers. Moved 20 pixels left. The split is kept, as the shot is a split-level view | Partly |
| 12 | Nothing moved in the hold | A slight swell, the lamp, and one last drop. The lantern goes out last | Done |

Found afterwards: a fixed speck of froth right of the A, caused by a distance shortcut. Fixed.

`tests/sign.cpp` checks that the casting is whole, that both metals are present, that the lift is on time, and that the title hangs clear of the tower, the moon and the frame edge.

| Check | Result |
|---|---|
| Tests | 18 Python tests and all four C++ tests pass. 16 remain since the line under the title and its font, with their two tests, were removed |
| Pictures | Frames 864–1079 rendered again at master size. Ten frames from all seven shots, rendered alone, match the reference hashes |
| Motion | No jump between neighbouring frames in the shot except at the optic flash at 954 |
| Sound | −16.0 LUFS integrated, −1.5 dBTP peak, measured on the MP4. Nothing before 39 s changed audibly. Nobody has listened to it |
| GitHub master | [run #37](https://github.com/shelbeeely/Second-Sea/actions/runs/51174464290) of `10617c9`: passed in 6 min 12 s, checksums verified after download |
| Rest of the film | Against run #36, frames 864–1078 changed. The other 865 are identical |
| MP4 SHA-256 | `1e8a0e0cef325385166d52a5c085c7ea9ed273fd68e7e0a5bdd380d2c64c271c` |

## Historical Run #22 technical review (not creative sign-off)

| ID | Scope | Observation / evidence | Status |
|---|---|---|---|
| R-001 | Final reveal and title | Run #22 proof frame 0980 reviewed at 100% and 50%. The arched lock/capsule reads in the closing wide; title is in the lower-third water and clears the tower. | PASS |
| R-002 | Master delivery | Run #22 contains 1,080 verified frames, 1,080 pre-encode frame hashes, 45-second 24 fps 1920 × 816 H.264/AAC video, separate 45-second stereo 48 kHz WAV and complete checksums. Archive re-extracted; all 17 checksum entries pass. | PASS |
| R-003 | Lighthouse and environment | Contact sheet reviewed across all seven shots. Lighthouse remains isolated on a bare basalt outcrop; forest silhouettes were removed from island, offshore stacks and distant ridgelines. | PASS |
| R-004 | Audio / reveal sync | 48 kHz stereo, 45 seconds; approximately −14.1 LUFS integrated, 7.0 LU LRA, −2.2 dBFS true peak. Cue JSON contains call/reply/farewell and pressure-motor/lock events; mechanical events overlap the closing reveal. Subjective headphone/speaker listening is not certified here. | IN REVIEW |
| R-005 | Cut continuity | Adjacent frames at 143/144, 251/252, 359/360, 539/540, 683/684 and 863/864 inspected. Contact sheet covers the seven-shot progression. | PASS |

## Historical Run #22 acceptance gates

### Gate A — Build integrity
- [x] Clean dependency install and renderer build succeed.
- [x] Unit/regression tests pass.
- [x] Solver and deterministic-render tests pass on the pinned reference toolchain.
- [x] Generated delivery files remain in the Actions artifact, not mixed into tracked source.

### Gate B — Picture
- [x] Full 1,080-frame decode; 24 fps; 1920 × 816 final output.
- [x] All seven shot boundaries reviewed at adjacent frames.
- [x] Contact sheet and nine independent proof stills reviewed.
- [x] Frame-hash manifest covers every frame.
- [x] Final reveal passes the 50%-scale legibility check.
- [x] Title, island silhouette and final composition reviewed after the finishing corrections.

### Gate C — Sound
- [x] Stereo 48 kHz, 45 seconds.
- [x] Digital peak/loudness and duration checks pass.
- [x] Call/reply/farewell motifs and mechanical cue events are present in the cue manifest.
- [ ] Subjective translation check on headphones and ordinary speakers.

### Gate D — Delivery
- [x] MP4 decodes end-to-end and contains 1,080 frames.
- [x] WAV and cue JSON included.
- [x] Contact sheet, inspector, tool versions and SHA-256 checksums included.
- [x] Archive re-extracted and every checksum verified.
- [x] Final commit SHA and workflow run recorded in `PRODUCTION_STATUS.md`.

## Historical Run #22 review record

| Field | Value |
|---|---|
| Source revision | `84e9672637a8d0b795d6df1314d6850060a0545b8cb0215e9a6aff2ee1cea37f` |
| Workflow | [Run #22](https://github.com/shelbeeely/Second-Sea/actions/runs/51006160054) |
| Artifact | `second-sea-current-master-22-1` |
| Quality | Master, 1920 × 816, internal 2560 × 1088 |
| Frame range | 0–1079 |
| Video SHA-256 | `9df0b79ed4f05a600ed8d0749b876e5e6b3a6c1b81104f4c6b8ed260d21fc483` |
| WAV SHA-256 | `0cb7d828c62e6f786bd256b4242f7a12e72bddb5074750671402fadbea43e684` |
| Archive SHA-256 | `93cd67a65e3cc6e6374b63483386d8101772b14fe97e18347e9add6a0c3e45aa` |
| Picture / delivery status | PASS |
| Audio technical status | PASS |
| Subjective listening status | IN REVIEW |

### Elevated walkway approach • 36692.mp4

Compared ride seconds 26, 28, 31, 33 and 35 against capture seconds 296.3 through 305.3. The old crossing filled the frame too early and the camera looked steeply up under the deck. Moved the 54.1 m span 2.3 m farther along negative Z and 1.1 m lower, shifted the west landing tower to meet it, and increased the bay count from 17 to 28. Lowered the shared aim at 33 and 35 s while preserving vehicle positions and timestamps.

The deck sits closer to the reference at 28 s and more ribs remain visible at 35 s. The glass still needs a brighter background and the sign cluster still sits too low. The sampled arcade clearance is 0.85 m at 36.583 s across 1,735 poses. This check covers the spherical hull at output frames. Review fittings and motion between frames before locking the approach.

### Gallery backlight • 36692.mp4

The first glass intersection cut off the light shaft even where the city was visible through both panes. The shaft now uses the distance to the next obstruction after transmission. The original first hit still controls surface attenuation and foreground masks. Shaft depth is averaged over pixel samples, so thin edges remain an approximation.

Compared passenger previews at 26, 28, 31, 33 and 35 seconds with the previous build and the capture at ride time plus 270.3 seconds. At 33–35 seconds the arches now silhouette against brighter water. The central marquee is still too low and warm windows are sparse. Camera and vehicle keys are unchanged.

### Hotel frontage • 36692.mp4

At capture 301.3 s the vertical HOTEL lettering rises above the oval amid narrow warm windows. Added a projecting sign on two brackets, 36 paired window bays on the east abutment and a warmer mix of lit rooms on upper theater towers. Occupancy uses a fixed seed so the same windows remain lit across both views. Only the clearly legible HOTEL portion is modeled.

Compared 28, 31, 33, 35, 39, 42, 45 and 47 ride seconds. The first trial stacked the oval directly above Sir Prize. Moved the mast farther left to separate them. The amber windows now show through the crossing, but the oval remains outside the early passenger framing. Revisit the street alignment and turn together before locking the shot. The gameplay footage also shows a large red and blue sign where the walking figure currently dominates.

### Theater storefronts • 36692.mp4

The gameplay shows a storefront through the bridge, then a separate view of a hotel sign during the turn. The production uses two placements of the same oval design. Matching the sign from both angles is no longer a requirement. No vehicle or camera keys changed.

The first Collection panel covered the walking figure. The second pass scales the panel to 82% of that trial and turns it on steel brackets. The figure is 72% of its former scale. Fleet Hall rises 1.7 m with the new tobacconist and lounge below it. Reduced gallery light from 4.5 to 3.3 and softened its short-distance contribution.

Checked the 1,735 output poses against the added geometry. Minimum sampled hull gaps were 1.66 m at the approach sign and 0.57 m at the art dealer. The Fleet Hall assembly test includes the new shop panels at both foundation depths.

Compared passenger frames at 28, 31, 33, 35, 39, 42, 45 and 47 seconds with the new capture and the hotel pass. Checked the station approach at 51, 54 and 57 seconds and the wide film camera at 31, 39, 47 and 54 seconds. The revised turn shows more of the lower shops and less blue wash. Collection remains more frontal than the reference. Small lettering needs a full-resolution review.

### Collection lettering and bearing • 36692.mp4

Compared the old and revised passenger views at ride seconds 39, 42, 45, 47, 51 and 54 against the full capture with a 270.3 s offset. Also checked exterior views at 42 and 47. Changed the sign from a nearly frontal view to an oblique view with a rising baseline. Blue lettering uses thinner tubes and wider spacing. The board occupies less of the left edge on the station approach. The reference sweeps past the sign earlier and shows more of the walking figure at 47 seconds.

A single box covering all possible panel orientations overlapped the sampled hull. The clearance test now projects the panel bounds at the configured yaw and checks the steel supports separately. At −20° the minimum sampled gap is 0.37 m at 56.833 s. This is a frame sample of a spherical hull. The director rejected a 61° test setting.

At 1920 × 816 both Collection lines are legible at 42 seconds. The top trim clips the frame and foreground supports cross the end of Fleet Hall and part of the smaller lettering. The single-frame proof used two city samples and zero reflection samples. Master supersampling and motion remain unverified.

### Fleet Hall and the turn • 36692.mp4

Moved the frontage clear of the walking figure’s supports and the Sir Prize piers. The first placement made Fleet Hall too large. The theater variant now uses scale 0.44 instead of 0.72 and a 54° bearing. Foundation heights still use the configured world elevation. The sign mesh test checks the reduced envelope at two elevations. The district check reports 13.01 m minimum sampled hull clearance for this assembly.

Narrowed the passenger field of view at 45 and 48 seconds and lowered the aim through 51 seconds. At 47 seconds the Collection lettering has left the top of the frame and the figure’s legs remain visible. Compared with the previous pass, all 1,735 positions and source frames are identical. The revised passenger and wide cuts share all 1,735 vehicle poses.

Reviewed passenger frames at 39, 42, 45, 47, 51 and 54 seconds and wide views at 42 and 47 seconds. The station already fills the center at 54 seconds, while the capture at 324.3 seconds still shows open water with the entrance in the distance. The low inspection view of Neptune’s Bounty remains a separate check.

The 1920 × 816 passenger proof at 42 seconds shows unobstructed lettering for Fleet Hall, Pharaoh’s Fortune, Robertson’s Tobaccoria and Cocktail Lounge. A diagonal brace clips an outer stripe. Reviewed a 10-second comparison from 42–52 seconds sampled at 4 fps. The capture passes closer to Collection at 45 seconds. These reduced-sample checks do not verify master motion or reflections.

### Render workflow #117 • extended fast

All 18 render jobs succeeded. Four failures in the test job blocked packaging. The queue simulation and coverage checks compared the 2,671-frame extended schedule with the 1,512-frame original cost table. The audio tests redirected film.BUILD after deliver.AUDIO had already been bound, so FFmpeg looked for a conformed mix instead of the temporary fixture.

The planner and tests now share one cost per output frame. The two codec tests redirect deliver.AUDIO to their own fixtures. Compared partition lists before and after for all quality presets across both named cuts and the original timeline. All lists were identical. The four failing tests passed locally with SECOND_SEA_CUT=extended and QUALITY=fast. Recheck both named cuts with `python3 director/trailer.py && python3 -m director.check_delivery`.

### Native Pixel60

Replaced motion interpolation with a 60 Hz director clock. Sampled five consecutive distinct pictures at ticks 120, 1000, 4050 and 6240, including the passenger view at 4050. Re-rendering the final three pictures independently matched each sequence byte for byte. Checked the ride splices at 1530 and 5868 and the last two pictures. The final ride key is rounded to microseconds, so the director holds its pose for the fraction of the final tick up to the splice.

Tested two independently rendered ranges spanning 13 edit frames, using a 160-pixel internal width for speed and the full 2424 × 1080 output path. The joined reference, HDR10 encode and decoded file retained all 33 pictures and three audio tracks. Removing the shortest-stream cutoff fixed the missing last frame. This tests timing and packaging. The full-resolution extended run and device playback remain open.

### PixelVFR cadence checks

Verified the 6,667 presentation times and durations of the extended schedule using a small synthetic MP4. A two-part production test used a 160-pixel internal render and 2424 × 1080 output. The 31-picture sequence switched from 24 to 60 to 120 and back to 24 fps. The joined reference and HDR10 encode retained every timestamp, with two stereo FLAC tracks and 5.1 AAC. The passenger camera produced five distinct native pictures for ticks 8100–8104 at the start of the 42-second turn. Full production rendering and hardware playback remain unverified.

### PixelVFR single-track delivery

A two-part bathysphere smoke test at 320 pixels internal width delivered 31 pictures at 2424 × 1080. RGB hashes matched across the join. Packet timing passed through 24, 60, 120 and 24 fps. The decoded MP4 passed HDR10 PQ, BT.2020, 2,000-nit mastering and single default 24-bit 48 kHz stereo FLAC checks. The test used a short excerpt of the score. The 2560 × 1088 production setting cuts internal pixel count by 50.5% from 3640 × 1547. End-to-end speed and full-size edge quality remain unmeasured.

### Regression scheduling

The reusable test workflow shares the render bake. Local checks covered both manual choices and eight file categories for both push and pull request events. Both cut plans passed. A dry run of Make confirmed that the regression job skips the bake prerequisite. Confirm both package gates on hosted runners.

### Station framing and director previews

Compared the passenger camera at 51, 54, 55.8, 56 and 57.4 ride seconds with 36692.mp4 at +270.3 seconds. Also checked a 26-frame 4 fps comparison and six wide frames from 53.5 to 56 s. The new 54 s target and 99° vertical lens put the first inscription right of center and leave more room for Fleet Hall. The arch still spans too much of the image. Collection and the walker linger on the left, a dark foreground block occludes the approach around 52 s, and the rendered water has less depth separation than the capture. Review the wide lens distortion in a full-size pass. Vehicle position, source clock and wide lens are unchanged. The vehicle turns with the new passenger aim. District clearance results were identical over 1,735 samples. This pass used procedural assets.

Measured eight warm session frames from just after 54 s with seven OpenMP threads. Geometry averaged 15.3 fps visible and 16.3 fps hidden after bypassing the unused caustics map. Two warm draft frames with signs hidden averaged 3.1 fps. Startup took about 3 s for geometry and 10.5 s for draft. These short headless measurements exclude GUI costs. The preview smoke test confirmed sign visibility changes and identical raw frame 1908 with and without preview variables.

### Entrance scale and inscription sequence

Compared eight passenger keys from 51 to 60.4 s against 36692.mp4 at +270.3 s and six wide frames at 320 × 136. The first arch projected span at 54 s fell from about 134 to 67 pixels in the 242-pixel center crop (ring centerline projection). It still looks slightly larger than the reference. Kept the original path to avoid a reversal, lowered the aim near 56 s and widened the next approach. The four phrases now hand off on the ride clock. The left Collection sign and the blue cast of the final dock remain visible differences.

The procedural station triangle check measured 0.455 m minimum clearance at 65.15 s over 2,554 positions at 120 Hz. The district and legacy entrance tests passed. The external lettering, hull fittings and full-resolution delivery still need review.

### Collar crossing and storefront clearance

Compared passenger keys across 39–55.8 and 60.4–68 s with 36692.mp4 at +270.3 s. Checked the 61–68 s interval at 4 fps and nine wide frames at 320 × 136. Moving Collection off the approach increased the estimated minimum sign gap from 0.37 to 0.88 m. Its bearing at 45 s still differs from the reference.

The first delayed path left only 0.205 m of hull clearance. Centering the approach on the lock axis increased it to 0.918 m over 2,554 samples. The collar crossing is at 65.342 s. The green bevel and warm lamps now frame the approach at 64 s. In the capture, the bright door occupies more of the bore at 65 s and the center poster rises above it. The procedural version still has a static panel. The district, legacy entrance, station clearance and lighting checks passed during this pass. Full-resolution footage and imported lettering remain unverified.

### Backlit door and moving advertisement

Compared the previous revision (3134877) and the revised passenger shot against 36692.mp4 at 335.3–339.3 s. Used five 640 × 272 previews with two city samples, one reflection sample and extra façade geometry off. The comparisons crop both renders to 484 × 272 without adding a viewport mask. Checked a 4 fps motion comparison from 63 to 70 s and wide frames at 64–69 s. The wide camera retains its title sequence.

The backlit glass, fan-shaped bronze rails and moving advertisement replace the static center print. The 1.5 m lift over 64.6–67.5 s is an artistic interpretation of the reveal. The lens narrows at 65 and 66 s without moving the vehicle. The final poster still crops differently from the reference. The door also needs more weathering, bubble detail and localized glare. No local OBJ was used.

The legacy entrance test passed. The 120 Hz approach check retained 0.918 m minimum station clearance and at least 1.069 m to the moving panel along the lock axis. The collar crossing remained at 65.342 s.

### 2026-12-27 · Bathysphere arrival artwork

Compared ride 65–69 s to gameplay 335.3–339.3 s with a center crop of 640×272 director previews, two city samples and one reflection sample. The local Telekinesis print replaces the raised coffee illustration. Warm uplight catches the lower edge and brass surround. Reduced the bubble brightness to 0.38 after the first pass obscured the side signs. The streams use scene depth. The ride path and optional viewport mask are unchanged.

Station checks sampled 2,554 positions with 0.918 m minimum clearance and 1.080 m minimum axial gap to the panel. The dock test covers local and missing prints, malformed input and deterministic bubble timing. The gameplay has a darker outer collar, stronger glare below the print and more weathered side panels. Check those differences and the final crop at delivery resolution.

### 2026-12-27 · Boarding through the end of the ride

The previous passenger export began at capture 270.3 s. Start at 199.3 s, approaching the threshold, and stop at the dark lock before the loading card. The added 1,704 frames precede the existing 1,735 exterior frames. Passenger playback now lasts 143.291667 s at 24 fps. The extended cut stays at 2,671 frames.

Compared the full timing study against the supplied capture. The opening uses a procedural cabin and shaft with eight privately extracted projector stills. The review video samples the opening at 24 fps and the exterior at 2 fps, holding each exterior image for 12 frames. At passenger 75 s the capture already shows towers while the engine still shows rock and open water. Keep the projector splice at 71 s and refine the sightline out of the shaft. The cabin turn, lever interaction, depth markers, slide transitions and sound remain approximate. The preview uses the filtered opening score and existing city mix.

Both conformed mixes contain 6,878,000 samples per channel at 48 kHz. Verified the native 60 fps boarding segments across independent jobs, the VFR splice and the 24 fps delivery plan. The city opens on a brief dark hold.

### PixelVFR · extended run 123

[Packaging](https://github.com/shelbeeely/Second-Sea/actions/runs/52059400429/job/161085316923) finished encoding 6,667 pictures and failed the combined sequence and duplicate check. Render retries recovered the missing parts. The original 60-minute render window now matches the 75-minute retry window for PixelVFR.

Reproduced with the extended schedule and 96 synthetic Ut Video parts. Matroska millisecond rounding accumulated over the concat boundaries. Indexing frame hashes by those timestamps yielded 6,522 indices. Assigning consecutive 120 Hz transport ticks before the hash and HDR split yielded 6,667. The MP4 still uses the scheduled presentation timestamps and durations. Keep the RGB hash comparison, duplicate limit and packet checks. The partition cap is independent of cadence and is not a codec requirement.

### 2026-12-27 · One journey, two cameras

Both named cuts start on boarding, use frame 1704 for the projector blackout and stop at the same dark lock before loading. The wide camera stays on the lighthouse and waterline as the hull leaves the cradle. The separate bottle epilogue remains available in the original film. The shared launch curve and projector clock live in arrival.json. Both cuts use the journey schedule in pixelvfr.json.

Compared eight paired frames from 0 to 143 s. The two directors reported identical vehicle poses and source clocks at all 3,439 edit frames. The stereo and 5.1 outputs matched byte for byte. Both delivery plans have 8,598 native 60 fps pictures or 7,381 PixelVFR pictures with identical presentation ticks. The wide lighthouse framing initially hides the hull below the surface. The interpolated launch path still needs a clearance review. These timing checks do not establish final visual fidelity.

### 2026-12-27 · Welcome Center ascent

Appended capture 355–369 s as a timing reference after the dark lock. The passenger insert is procedural. No loading card or gameplay pixels are in this insert. A comparison showed the lamps passing late, so the rise now begins at 2.4 s and settles at 13.2 s. The exterior camera cuts to the illuminated station collar and moves closer as the sphere rises inside. The 3.5 m rise is an estimate. The platform still needs more detailed railings, darker materials and stronger lamp glare.

Both views run 3,775 edit frames, including 336 new frames. The 120 Hz station sweep covered 4,235 poses with 0.918 m minimum hull clearance. The moving poster gap remained at least 1.080 m. Stereo and surround each run 7,550,000 samples per channel at 48 kHz.

## One film, one length, 28 December 2026

The owner asked for the seamless lamp shot in the delivered film, and for one version and one length. Asked how it should end and how long it should wait at the lighthouse, they answered: "Remove the bottle concept completely" and "Full, 71 seconds". The film is now 504 frames of the story, 1,704 of the wait, 1,735 of the ride and 336 of the lift: 4,279 frames, 178.29 s.

The bottle, its room, its badge and its sounds are gone from code, tests and documents. Earlier entries in this log still speak of them.

- **Time.** The ride shows the story at a third of its pace and the wait at a sixteenth. Until now the waves slowed down with it. `Cut::now` keeps sea, sky, rain, ice and lightning at their own pace. The baked sea goes round after 44 seconds. The change from frame to frame there and at the joins at 503/504 and 2207/2208 stays within 1.35 of the median, checked in `tests/test_joins.py`.
- **The lens** used to brake at once at 0:21. It now comes to rest over a few seconds.
- **Sound.** The wait is in the score and not a loop laid under it. As it goes out: −16.0 LUFS and −3.0 dBFS at the peak in stereo, −16.0 and −3.0 in 5.1. Drawing out the loud way down had raised the whole to −14.4, so `conform` now brings it back.
- **The end** goes to black with the last chord.

Looked at 36 stills across the whole film at 320 and 480 pixels. The film has not been watched in motion yet.

## The ride in real time, 28 December 2026

The owner watched a fast render: "The last successful render is in like slow motion? Also the bathysphere light isn't facing the direction of its movements." Both were right.

- **Slow motion.** 24 seconds of the story fill 72 of the film. Sea and sky already went by real time. Whales, snow, fish, the second bathysphere and the title did not, and the sound was stretched threefold. All of it goes by real time now, and the score is composed at its real length.
- **The bathysphere.** The film showed the route made for the passenger's view. Seen from outside it stalled, backed up, looked aside and went through three towers. The film has its own route: 2.7 m/s throughout, bow within 15 degrees of the way, 3.8 m of water from its middle to the nearest wall. The passenger's view is unchanged.
- **The flipper** on the whale's far side was loose at 0:04. It is attached.
- **"Would you kindly"** stands under the title, from the owner's own animation. "Don't write the letters until everything's already out of the water": the sign now rises at 2:36.5, is out and still by 2:40, and the brush begins at 2:40.6. "Move it up to where would you kindly be out of the water too": the sign goes 13 m higher, and the words stand side by side between it and the waves, for there is more width than height.
- **A slab of rock** made for the passenger's view floated in the film's city with a torn underside. The film leaves it out.

Looked at in stills at 320 to 960 pixels. Sound: −16.0 LUFS, −1.6 dBFS at the peak, the same in 5.1.

### Passenger delivery restored

The Render film workflow selects one view per run. Both start on the whale at raw frame −1596. The cabin clock uses the boarding boundary at −1092 so the 504 opening frames do not advance the projector. Both views reach the city at delivery frame 2208 and use the same score, Pixel cadence and final fade. They keep their separate authored routes.

Both camera choices passed delivery planning for all presets. Checked passenger stills at frames 504, 1500, 3000 and 4240. Local tests covered the boarding clock, projector, city splice and native sampling. Full passenger delivery on Actions remains open.

### The bathysphere view after the gameplay video

The owner sent 36692.mp4 again: "This is what we are trying to replicate in the bathysphere." Side by side, the first 71 seconds were furthest off. The cabin, shaft and landing were flat stripes, and the ride showed the whole city without a window.

They are rooms now, built in metres and lit by their own lamps, on the same cues as the video. The hatch stays round the picture for the whole ride, as in the game. The slides are our own drawings on the same subjects. No footage or game file is used. Black no longer closes over the picture at the end of the ride: the craft climbs between the lamps until they are lost in the dark.

[check_port.py](../director/check_port.py) used to demand the very same pixels in the middle with and without the mask. The picture is graded with the cabin now, so it asks that the view behind the glass still agrees with the bare one (correlation above 0.97).

Still different: the lettering on the entrance rim, the rock and crabs after the slides, the contrast of the statue's metal, FINLEY near the start, weed, and some signs.

The first look at the city was one flat blue sheet, for the water hid all beyond a few hundred units. The passenger now sees the near towers dark, row behind row, before pale mist above the roofs and a green glow in the streets. The wide view keeps its own water, the same to the byte in the frames compared.

## 2026-12-28 — Underwater reveal and wide storm

The owner supplied a 4K view of the swimmer and the city beneath the wreck, then removed the opening whale shots and beacon close-up while retaining the whales in the city. This supersedes earlier eye-to-lamp directions.

The six seconds from 108 through 251 now belong entirely to the submerged wreck, swimmer and city. The new pass reduces orange spill, holds the opening dark, adds a moving shoal and uses roof depth to shape green haze and amber street light. The city remains visible after the swimmer leaves frame. Compare reference times 0.6, 2.6, 5.4 and 7.6 seconds with film frames 118, 157, 188 and 222. These are visual comparisons at corresponding actions. The final location in the reference is outside this shot.

The wide storm starts at frame 252. Removed the iris transition, centered flash and optical pullback. Reframed the third lightning channel to reach the guardian at the new scale. No changes to the three camera lengths, audio events or lift timing. The former match preset uses the crash renderer until the storm camera takes over.

Reviewed a silent 480 × 204 render of frames 108–331 at 24 fps with private coast and hand geometry. The city reveal, storm cut, crown visibility, lightning reflection and path tests passed. The comparison still shows a smoother body silhouette and more regularly spaced roofs than the footage. Review full-resolution motion before approving the final grade.
