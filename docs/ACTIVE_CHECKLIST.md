# Active Production Checklist

**Branch:** `main`  
**Project state:** There is one film, 178.29 seconds long, in city reconstruction. No final master is approved.

**Rule:** Keep this checklist current in the same commit as meaningful production changes. A checked item needs a verifiable artifact or human approval; code existing by itself is not proof.

This is the live execution checklist. [Creative Direction V2](CREATIVE_DIRECTION_V2.md) defines the target for the existing trailer. [Logo Inspiration](LOGO_INSPIRATION.md) records the poster reference and design guardrails; [Production Status](PRODUCTION_STATUS.md) is the concise status summary; [Review Log](REVIEW_LOG.md) records evidence and decisions. What the renderer is to learn next is in the [Roadmap](ROADMAP.md), not here.

## 0. What is being worked on now

- [x] Support editable 1024 × 1024 dye maps on all seven fitted outfits. [Export UV guides](../director/dye.cpp) and [check mip levels](../tests/collection.cpp).

- [x] Add [close-up wardrobe shading](WARDROBE.md#fitted-cloth-and-surface-detail) for woven cloth, seams, shoes and the six Breadwinner buttons. See [material tests](../tests/collection.cpp).

- [x] Keep the ten existing people and their spliced versions. Fit seven garment sets, 48 accessories and prop variants, and nine handheld items in the [fitting room](WARDROBE.md#outfits-and-handheld-items). [Coverage](../tests/collection.cpp) checks 70 valid pairings and both hands. The hook is a replacement. The owner approved publishing the fitted assets on 2026-12-30. These come from the models of the game (`kit=`); the ones of our own making are below (`wear=`).
- [x] Run the seven fitted outfits through the [cloth solver and fabric shaders](WARDROBE.md#fitted-cloth-and-surface-detail). The [collection test](../tests/collection.cpp) exercises moving cloth and checks stationary anchors for each cut.

- Jack uses the supplied head and body diffuse maps on the shared rig. The converter checks the 12,576 source faces. `make check-jack` checks UVs across views. The maps are averaged at a distance, and cloth, skin and leather are wet (`Jack::Rig::dress`). Looked at in the film's own light: Jack's film, 200, 410, 500 and 800, and the follow film, 30, 210, 480 and 4240.

- [x] Sample shared source positions, obstruction and reflected paths from the native director. [Three-cut regression](../director/check_acoustics.py) passed at the station, including an unobstructed path and three metal intersections at comparable distance. [DSP checks](../tests/test_acoustics.py) cover propagation, motion, materials and direction.
- [ ] Review [location-based audio](ACOUSTICS.md) in all delivery formats. Extend coverage to the opening, cabin geometry and mixed air and water paths.

**[One Rapture](ONE_RAPTURE.md) applies to all work below.** The split-level city, the bathysphere route and the districts entered on foot occupy the same world.

- [~] **Ten people of the fifties with clothes and hair** (owner, 2026-12-30: "10 1950's outfits, 5 of each gender", "cloth sim and photo real textures", "one outfit corduroy", "light reactive pupils and more expressive eyes"). [The wardrobe](WARDROBE.md). Not in the film.
  - [x] Five men and five women on Jack's rig, each with an outfit and a head of hair. Looked at in stills from all sides and in the clips `travel` and `board`.
  - [x] `make check-wardrobe`: in a kick, a stride and up a step cloth is pulled to 2.4 of its length at the most (bones alone: 5.4), what is sewn on stays within 1 cm, and nothing pokes through but where a skirt rides up. Pupils close and open in the time that people's do.
  - [x] Hands of their own, his and hers, equally fine ("Can the men have a hand with just as many?", 2026-12-30), from the model the owner supplied: `director/hands.py`, MODEL-02. Looked at close up on all ten.
  - [x] Every outfit a second time, as a splicer wears it: `src/splicer.h`, `build/fitting OUT W H suit_splicer`. Only the clothes, the people stay as they are (2026-12-30: "I wanted just the outfits to have splicer versions, not the actual character model"; the growths, bald heads and claws of the first try are gone). All ten looked at beside their clean ones, six of them also in motion, turning and in `travel`.
  - [x] Masks, hats, wigs, glasses and props after the owner's archive of splicer accessories ("I want to adapt all these accessories too", 2026-12-30): 35 things, made anew by our own code, for either head and over any outfit. `wear=` in the fitting room; `director/accessories.py`, `src/things.h`. None of these uses a point or a map of the archive (REF-28). All looked at in rough stills, and `make check-wardrobe` tries each on both heads and the belt on every outfit.
  - [ ] The owner's word on them, and on whether they come into the film, and where.

- [x] **Jack is under water before he is up** ("His hand is above the water after he's under it. It's when he has surfaced", 2026-12-29). The first two shots have changed places: 0–143 over the city, 144–251 up by the wreck, hand out of the water, where the words are written. `EDIT` in `src/core.h`, `film.py` and `score.py`. The sound was under water at the wreck and is above it now, and he is heard coming up. Stills of all three cameras looked at. This moves the title from 0:00.7 to 0:06.7.
  - [x] A bolt was remembered by its seed, and two in the film have the same one: which shape it had depended on what had been drawn before, so on how the film was cut into parts. It is remembered by itself now. `test_out_of_order_and_thread_count` found it.
- [~] **The sound is heard from where the POV is, in every film** ("The sound should come to wherever the POV is", "the storm sounds should be heard within the world you just would only hear them depending on location", 2026-12-30). On top of Codex's [location-based sound](ACOUSTICS.md): `score.py`, `acoustics.py`.
  - [x] Air, water, tower, cabin and tunnel by the lens of the film. Until now all three used the water line of the wide one, so Jack heard the rain while he sat in the cabin. Over 2 kHz his film now has 6 to 12 dB less from 0:21 to 0:56 and the wide one has the rain there. From 0:00 the wide one hears both sides of the water line.
  - [x] The storm goes on in the world to the end. It had faded out at 0:37 for everybody; now only the place decides what is left of it.
  - [x] Craft, whales, bell, ice, crabs and fires are heard from where they are: `director/check_acoustics.py`, one place each in all three films. Only Jack hears his heart.
  - [ ] The owner's word on it.
- [~] **The sea after a real one** ("Now can we do the same for the water?", 2026-12-30). Held beside films of a storm at night under one searchlight and of a heavy sea by day (REF-29).
  - [x] A wind sea of its own over the swell, for every camera: waves from 10 m to 3 cm, each at its own pace, with sharp crests ([chop.h](../src/chop.h)). The baked sea had a slope of 0.1 where a gale has 0.2 to 0.3, and its small waves were large ones made smaller, so they moved too slowly.
  - [x] The path of the lamp and of the moon is made of glints, one for each small wave that faces the light. It had been a soft band with blotches. In motion they go with the waves: from one picture to the next the path is alike by 0.80 to 0.88.
  - [x] Foam is lace with holes and streaks along the wind, and comes where the waves fold. The water between is nearly black; the turquoise veil is only where air has been beaten into it, by the rock and the breakers. Spray flies with the wind, as the flames do.
  - [x] The whole suite on `632cc18`: 17 compiled checks, 95 tests in Python, 9 checks of the director. Stills of the follow film, 240 and 330, of Jack's, 300, and of the wide film, 165, 270, 330, 420 and 480; 160 to 183 of the wide film and 326 to 349 of the follow film in motion.
  - [x] The owner's word: "Push to main" (2026-12-31), with the refraction and the rain below.
- [~] **The water bends what is in it, and the rain strikes it** ("The water should have refraction and also be effected by the rain drops", "Also fix Jack at the water line", 2026-12-30).
  - [x] What lies under the surface is seen through it, bent by each wave as by the law of Snell, darker and greener the deeper it is ([dip.h](../src/dip.h)): Jack's body, his hands before his own eyes, the steps and the rock, the ice, the tail and what floats. Before, all of it ended at the water.
  - [x] The rain: 244 drops to a square metre each second, each with its place in the world, so all cameras see the same ones ([patter.h](../src/patter.h)). Their rings tilt the water, and so the glints, the reflections and what is seen through it. From afar they make it duller, in gusts. The splashes stand on the waves; before, flat rings hung at one height under the lens.
  - [x] Jack at the water line. By the wreck he floated up to a metre over the sea that was drawn, cut off by a line of its own. Now a swell that is in the sea for every camera carries him. In the swim the cut was straight, with a painted white patch round it. Now the water laps at him, foam hangs on him and lies in his wake, and his clothes are dark and shiny where it has just run off.
  - [x] In Jack's film the sea was drawn from half a metre before his eyes on. Nearer than that it was smeared into upright stripes, and sunken stone was drawn over it.
  - [x] `make check-water`: the drops due strike, their rings lose nothing from afar, a look goes into the water where the water is, and at twelve moments he has his chest in the sea and his head out of it, with nothing before him.
  - [x] The whole suite on `e373b83`: 86 jobs, all passed. The rings of the rain tilt the water by 0.1; at half of that they could hardly be seen.
  - [x] Looked at: stills of the follow film, 165, 230, 300 and 310, of Jack's, 285 to 390, and of the wide film, 165, 200, 330 and 430; 156 to 229 and 290 to 329 of the follow film, 318 to 361 of Jack's and 156 to 199 of the wide one in motion.
  - [x] The owner's word: "Push to main" (2026-12-31), after six seconds in motion (follow 156 to 215 and 292 to 321, Jack 276 to 295 and 330 to 361) and four stills beside the old ones. The whole film has not been drawn with it.
- [x] **Banner and wallpapers** ("render the frame that shows the lighthouse with the words completely written from Jack pov and use it as a banner in the readme", "a wonderful dektop and mobile wallpaper so render it at 4k", 2026-12-31): frame 222. `make pictures` draws them. The taller shapes show more above and below, and what both show stands in the same place (`test_a_taller_picture_is_the_same_picture`): before, `--shape pixel` had tower, sea and wreck 20 units too high. On `main` since `bfcbffa` ("Immediately push that to main when finished"), ahead of the clouds that are in them.
- [~] **Clouds, lighting and smoke the same way** ("the next few things i want to apply these techniques to are the clouds, lighting, and smoke", 2026-12-31): each held beside real pictures and worked out as what it is. Clouds first.
  - [x] Clouds: they were one painted view, in layers, and every lens looked at that. Now the storm is one body of air over the lighthouse (`src/volume.h`), in metres, after the owner's painting and two photographs of the US Navy (REF-31): a closed, torn deck, scraps under it, rain, and to the north the pale heads of far clouds. It drifts with the wind.
  - [x] A bolt lights the cloud it leaves from where it is, and the cloud hides where it begins. The moon has one place for all cameras, is as small and as white as a real one (it was four times too big) and shows when the cloud tears before it.
  - [x] `make check-clouds`: closed overhead, pale behind the tower, two lenses see the same gaps, the same air goes by with the wind, a bolt lights what is near it, the moon comes and goes.
  - [x] Looked at: stills of the wide film, 165, 270, 330, 480, 900, 1656, 1840, 1960, 2064 and 2880, of the follow film, 200 and 420, of Jack's, 200 and 285; 200 to 223 of the follow film and 336 to 359 of the wide one in motion.
  - [x] They were a little grey: `test_split_level` found it. Now they are as teal as the painting. A bolt dissolves into the cloud at its top, where it had a blunt end.
  - [x] The whole suite with the new clouds, on `fd87b62`: 87 jobs, 86 passed. The one that did not asked for the moon at two moments counted from the wrong start; with the right two, 2010 and 1560, and the same limits it passes (`d384714`).
  - [x] Lighting: the fires lit things as if from one lamp each, through everything, and the beams turned with the lens. Now light comes from the flames themselves, with soft shadows, falls off as from a wall of fire, glows in the wet air round them and shines on wet metal, stone and skin. The two beams stand in the world, sweep through the rain and end at what is solid (`src/air.h`; REF-32). The aeroplane has one paint in both of its painters.
  - [x] `make check-light`: the air loses no light, no lamp jumps from one frame to the next, and the beams point the same way for every lens.
  - [x] Looked at beside the old ones: stills of the wide film, 50, 110, 165, 270, 330, 480, 560, 1348, 2010 and 2700, of the follow film, 200, 235 and 420, of Jack's, 222, 246 and 285; 200 to 223 of the follow film in motion.
  - [x] The first run of the suite found three faults, all put right with the limits as they are. The light went into the water where the flames blow to, and not where the fuel burns on it, and the largest fire no longer came first, so the city was less green; the sky by the tower was too warm; and rain before a far fire glinted like a bolt.
  - [x] Smoke: it ended 20 m up, where the box of the flames ends. Now it has a box of its own, 170 m long and 70 m high (`ALOFT` in `src/fuel.h`; REF-33). It leaves the flames, rises to 24, 38 and 47 m on its way down wind, spreads and thins out. The fires light it from below through itself, the sky from above, and lightning from its side. The one wind takes the smoke of all fires, the waves and the clouds the same way.
  - [x] The solver made soot out of nothing on the way, up to 2.6 times as much. It is counted now: 401, 366 and 293 go by at 30, 50 and 70 m. `make check-fuel` holds that, and the wind.
  - [x] It stands in heads like a cauliflower, round where they swell and sharp in the creases, as the photographs show it. Their tops have the light of the sky, their undersides that of the fire. The first try was blurred and flat inside.
  - [x] Looked at beside the old one: stills of the follow film, 200, 235 and 330, of Jack's, 200 to 250, and of the wide film, 254 to 360, 560, 1348, 1500 and 2010.
  - [x] The first run of the whole suite on `616cf46` found five faults of ours, 80 of 88 jobs passed. Put right, with the limits as they are: the clouds go with the wind since the smoke, and other air had come before the moon, which showed for 14 seconds of 135; they are under way 280 seconds longer now, and it is 51 again. The flash of 0:24.7 stood behind the new smoke and lights the open cloud beside it. The engine roared at the pitch of the whale's last note and covered it; the roar is lower. `--inspect` did not know that the wide lens begins turned; the turn is in `src/cut.h` now. `make check-lanes` did not compile.
  - [x] Three tests looked in the wrong place, and look elsewhere with the same limits: the box of the big bolt goes with the tower, the opening's brass is read beside the lit fin of the tail, and the fire behind Jack at frame 60, before the engine comes between. One limit is new, in two tests: at 0:10.5 the tower stands in the middle (800 to 1500 across, it was over 1200 and 1152), because the lens is turned to the tail. And one is stricter: under the three strokes the lens itself may not move 1 cm from frame to frame; before, its distance from the tower was asked for.
  - [x] Looked at again: the wide film, 252, 296, 318, 324, 330, 442, 448, 480, 534, 540, 588 to 596, 1002 and 1008, Jack's 222, the follow film, 48 to 92 and 222.
  - [x] The flank of the smoke was as straight as a board where one looks along it, at 0:11.9 in the wide film. It sways in eddies of some metres now, which the cells of the simulation are too large for.
  - [x] Looked at with both: the wide film, 244 to 387 in motion and 560 and 1008, the follow film, 235.
  - [x] The whole suite with all of it, on `36e14ac`: 88 jobs, all passed.
  - [x] On `main` at `dee41bc`, on the owner's yes of 2027-01-01.
- [~] **The lighthouse stood too far out of the water** ("I feel like the lighthouse is taking too much out of the water. Some of the stairs should be covered in water and underneath it", 2026-12-31).
  - [x] The rollers fell up to 3.4 m under the mean sea at the steps and bared the whole flight and its rock. Now the storm piles the water up 0.8 m round the island and the bottom flattens the rollers there, as on a real shore (`Ocean::shoal`), for every camera. The sea stands 0.1 to 1.2 m over its mean at the foot of the map's steps, and on average a quarter of the flight is under it, at most nearly half.
  - [x] Jack climbs out where the sea now ends, ten steps higher, and his motion is packed again. `make check-blocking`: the lowest steps are covered from 252 to 503, nine boots within 0.4 cm of theirs, palms within 0.5 cm, and he keeps 0.8 m from the rock.
  - [x] White water comes down the wall in threads and no longer in patches like paint, and there is a thin white seam where steps, ice and wreck come out of the sea.
  - [x] Looked at: the follow film, 200, 330, 384, 400 and 430, the wide one, 300, 336, 360, 430, 560, 1348 and 2010, Jack's, 366 to 400 and 450.
  - [x] On `main` at `dee41bc`, on the owner's yes of 2027-01-01.
- [~] **Wreckage of a whole 707, with the passengers' things** ("We need to make sure an appropriate area is covered in wreckage for a 707", "all of the items passengers would have like the ones in the footage", "A Pearl necklace that is losing it's pearls like in the video and the engine cutting thru the water", 2026-12-31; clip 37243, REF-34).
  - [x] On the water there had been 72 pieces, 3 to 16 m before one lens, and they were gone at the cut to the storm. Now 2,931 lie along the way she came in ([flotsam.h](../src/flotsam.h)), half of them within 54 m and nearly all within 150: sheets of the skin, floor, lining, seats, cushions, vests, cases, bags, hats, shoes, books, papers, bottles. They drift with the slick past the lighthouse, strike one another, the rock and the ice, and make way for Jack. What sinks, such as pearls, cutlery and the camera, is only under water.
  - [x] In the cabin a pipe, a hat, a camera, a yellow case and a life vest came to the bags, shoes and flask, as in the clip.
  - [x] The necklace is a thread with 36 pearls that slide on it and slip off its torn ends ([necklace.h](../src/necklace.h)). Set by the owner's table of the tracks in the clip (2026-12-31): it hangs before Jack as an open loop, as large as there, for two seconds, and 14 pearls have gone after a second and a half, where it had been 23 (there 4 to 5 a second). By the same table our cases and bags drift at the pace of theirs (half of them slower than 0.2 of the width of the picture a second in both).
  - [x] An engine hangs on a piece of the wing that burns over him. As in the clip he sees it from the front: the swell carries the wing towards him, the front mount gives way at 0:02.0, the nose drops, and at 0:02.6 it tears off, comes at him and goes down past his right side at up to 6.5 m/s with its air behind it, while he turns from the fire to the city ([engine.h](../src/engine.h)). Until then it had passed him tail first, as a dark tube. In the score it groans, tears and roars by on that side. The clip has one with a propeller.
  - [x] It is a Pratt & Whitney JT3D ("low-bypass turbine, consistent with a JT3C", 2026-12-31), to the measures of REF-35: a bare lip, still vanes with the bullet, two stages of the fan, the short cowl with the step where the air of the fan comes out, and the slim JT3C behind. Its fan had been 20 cm too small, with one stage and no vanes. The number of its vanes, 23, has no source yet, and that of its blades none that was checked. Bare metal shows the fire and the city.
  - [x] A piece may cover a quarter of what Jack sees; the largest covers 12%. The engine has a rule of its own, because the clip wants it so: two fifths of the picture there, 41% here, only after its mount has gone (0:02.0), and by before the city is under him (0:04.05).
  - [x] (The turn described here is gone since the evening of 2026-12-31, see below; the tail stays in the picture.) The wide film shows the tail again at 0:10.5: it had stood just outside the picture, and only its fire was seen. The lens begins turned 14 degrees to it and turns to the tower from the cut on, evenly, by 3.8 degrees a second, until 0:14.7. (At first it turned by up to 13 degrees a second under the third stroke, and `make check-blocking`, which wants it calm there, could not see it.)
  - [x] `make check-debris`: nothing goes into anything, on the water from the crash to 115 s; the field keeps its size and stays with the slick; the pearls come off one or two at a time; he sees the engine for 27 frames.
  - [x] Looked at: Jack's film, 4 to 98 and 270 to 310, the follow film, 16 to 98, 235, 262, 270 and 285, the wide one, 70, 80, 90, 200 and 254 to 350.
  - [x] The whole suite, on `36e14ac`: 88 jobs, all passed.
  - [ ] In the clip what is fast is smeared by the shutter; here every picture is sharp. That is the shutter of the [roadmap](ROADMAP.md), for the whole film.
  - [x] On `main` at `dee41bc`, on the owner's yes of 2027-01-01.
- [~] **No pan by the lighthouse, and the whole city at once** ("After the first shot it does a weird pan to the left of the lighthouse that isn't needed", "it doesn't show the full city under the water immediately cut out the dead space", 2026-12-31). In the wide film.
  - [x] It had begun turned to the tail and swung to the tower, swung again on its way back from the steps, drew back for 15 seconds, and the line then rose until 1:04. Now three pictures that hold still ([cut.h](../src/cut.h)): tower and burning tail from 0:10.5, the steps from 0:14.3, the whole city from 0:21. The film keeps its length, because Jack and the follow camera are in the cabin and the shaft in that time.
  - [x] So one sees the dock open at 0:26 and the bathysphere go down, and Jack swim in to the steps.
  - [x] The cut showed that the swell was held down near a low lens, so that the water under Jack stood 30 cm lower in one picture than in the next, and up to 25 cm lower in his own films. By the island the rollers are low as it is, so nothing is held down there any more: one sea for all three cameras, checked in `tests/blocking.cpp`.
  - [x] On `main` at `dee41bc`, on the owner's yes of 2027-01-01.
- [~] **Fish and other sea life** ("We need fish and other sea life as well", 2026-12-31). [The kinds](../src/fauna.h), [how they swim](../src/shoal.h), [how they stand in the city](../src/life.h).
  - [x] There had been 54 tubes with a tail in the opening and strokes of a brush over the wide shot, each for one lens only. Now 6,462 animals of the North Atlantic live in the city, the same for all three cameras: four schools of herring, saithe that hunt the largest and a troop of them in the streets, cod, redfish, a basking shark of 7 m, 11 lion's manes and 100 moon jellies.
  - [x] They are to scale and swim in real time. Each fish keeps its distance from those next to it, goes the way they go, turns only so fast, and shies at what hunts it, at the shark and at what stings. Its tail beats as fast as its way through the water asks for.
  - [x] `make check-shoal`: none goes through a wall of the city, through the shark or into the threads of a lion's mane; none is out of the water; no jumps; the same in every process. The buildings that the director adds were checked by hand with rays from every fish, every two seconds.
  - [x] Light: a fish has the light of the water round it, a silver side mirrors what is there and flashes in the lamp of the bathysphere, and the bell of a jellyfish lets light through.
  - [x] Looked at: Jack's film, 0:04.6 to 0:05.6 and 1:39 to 2:09; the follow film, 0:52 to 2:22; the wide one, 0:50 to 1:44.
  - [ ] The herring at the window of the shaft (`director/boarding.hpp`) are still the drawn ones.
  - [x] On `main` at `dee41bc`, on the owner's yes of 2027-01-01.
  - [ ] The owner sees the fish in motion, in the next preview of the whole film.
  - [x] The whole suite passed on `dee41bc`, with the fish and the cuts of 2026-12-31: 89 of 89 parts.
- [~] **Light that stands in the water, and bounces** ("Vulumetric lighting and ray tracing", 2026-12-31). [aura.h](../src/aura.h), [searchlight.h](../src/searchlight.h).
  - [x] The glow in the water was five painted pools. Now every lamp, sign and window lights the water round it, houses throw shadows into it, and walls take light from what is round them. The trench keeps its blue, which is no lamp's.
  - [x] Searchlights shone through houses; 5 of 12 stood inside one and 4 of 5 "on the roofs" hung in open water. 23 now stand on roofs and at the feet of towers, and what is in a beam cuts it. `make check-beams`.
  - [x] Looked at before and after: the wide film at 0:23, 0:42 and 1:03, the follow film at seven places from 1:36 to 2:36.
  - [x] `test_split_level` found the low water 1.48 times as green as red where it asks for 1.5: the beams kept their red however far they went. Now the water takes red out five times as fast as green, as the sea does; it is 1.9 there, and the limit is as it was. The 52 parts that draw the city passed again on `e0cd1da`, so every part of the suite has passed.
  - [ ] Real reflections. The owner's word on it in motion.
- [~] **Real cameras, if one asks for them** ("Can our POV optionally simulate actual cameras?", "Actual lens and such", "Depth of field", 2026-12-31). [glass.h](../src/glass.h), [camera.h](../src/camera.h); how to ask: [Delivery](DELIVERY.md).
  - [x] The film camera on 65 mm of 1960, with three published lenses. `make check-lens` holds focal length, stop, colour and blur beside the books. Without it six frames were the same byte for byte as before.
  - [x] Looked at with and without: Jack's film at 0:12, 0:23, 2:13 and 2:55, the follow film at 0:09, 0:14 and 2:01. His view is so wide that it takes the fisheye.
  - [x] The film in it, 2027-01-02: a negative and the print made of it, by Kodak's curves, in place of our own tone curve and grain. Grey stays grey; a chart of eighteen colours set how much the layers hold each other back. Looked at before and after at ten places in all three films.
  - [x] The slides and the shaft in the follow film go through lens and film too. They had been left out.
  - [x] Cameras of today ("Simulate some more modern cameras too", 2027-01-01): `alexa65`, `alexa35` and `action`, with nine lenses of published patents ([modern.h](../src/modern.h)) and a sensor that counts light ([sensor.h](../src/sensor.h)). `make check-sensor`: a grey card is the 40.1 % that ARRI gives, and the noise is as large as the signal where its white paper has it. Looked at: the wide film at 210 and 4100, Jack's at 560 and 1400.
  - [ ] Shutter; the time that a sensor takes from its first line to its last.
- [~] **The film on 16 mm Kodachrome, if one asks for it** ("a physically inspired vintage camera profile directly into the renderer", "emulate the actual film itself", "With everything around the picture?", 2027-01-01). [bolex.h](../src/bolex.h), [kodachrome.h](../src/kodachrome.h), [strip.h](../src/strip.h), [reel.py](../reel.py); how to ask: [Delivery](DELIVERY.md#the-film-on-16-mm-kodachrome).
  - [x] The Bolex H16 of 1951-52: three lenses as they were published in those years, a spring that runs for 720 pictures, a governor that hunts, a claw without a pin, a hand without a stand, iris and focus by hand. `make check-bolex`.
  - [x] Kodachrome from Kodak's own curves: grain that depends on the light and is new in each picture, edges, colours, a faint red halo round lamps. No scratches, no sepia.
  - [x] The whole piece of film: gate, frame line, perforations, edge print of 1951, and our score as a track of light, sizes from the standards. `tests/test_reel.py` writes three tones on the film and reads them back.
  - [x] Metered and aimed shot by shot in all three films, in small pictures of some fifty places.
  - [x] Ryan's film in the cabin is a reel too ("This film", with the capture 37368, 2027-01-02): eight pictures, the white between them, his voice beside them on the track ([feature.hpp](../director/feature.hpp)). The projector of the film shows it, with the times of the capture: four of the eight pictures had come up to 1.2 s late. The glow that faded after each change is gone. Read back, the sound is alike by .98 between 200 and 800 Hz.
  - [x] Pieces of it in motion, shown to the owner: Ryan's film, the cabin, the storm with a cut, the city.
  - [ ] A render of a whole film.
  - [ ] The whole piece of film for a 35 or 70 mm print too, with its own track. A leader with all its numbers, cue marks.
- [x] **Every film can be made on GitHub** ("Make sure I can produce these films with the GitHub action", 2027-01-02).
  - [x] The machines that draw have no NumPy, and `deliver.py` had asked for it since the Bolex: no render could have begun. `test_a_machine_that_draws_needs_no_numpy`.
  - [x] The film was divided by times measured on 2026-12-28, before the sea, the clouds and the smoke: in run 52835005785 six parts ran out of time, one of them twice. Now the bake times every 40th frame with the camera that was asked for and divides by that (`measure` in `deliver.py`).
  - [x] `reel` in the workflow makes Ryan's film alone, `camera` has the cameras of today, and the package has room for 16 mm film in its large size.
  - [x] `draft`: the whole film soon, 640 × 272 ("Can we do a lower quality render job to get a full video?", 2027-01-02).
  - [x] Most of a picture keeps only one processor busy, so four directors now take turns on a machine (`drawn`). Compared for every camera: the same pictures to the byte. `test_directors_take_turns`.
  - [x] Ryan's film came out of run 53234345306 whole, in 21 minutes with the bake.
  - [x] A whole plain film out of run 53235760448: 4,279 pictures, 178.29 s, stereo and surround, looked at from end to end in stills.
  - [x] One on 16 mm out of run 53241775841, as projected and as the piece of film with its track, 71 minutes with the bake.
  - [x] Stills from `main` with Jack's eyes, the ALEXA 65 and the action camera: runs 53243298756, 53243300349, 53243302154. 65 mm and the ALEXA 35 go the same way and were drawn here only.
  - [x] The whole suite on be4d78b less its last line of text: 104 of 104 parts. Six had to run again because my fresh copy lacked `score.json` and the wardrobe pack.
- [~] **Jack sees with real eyes, if one asks for it** ("For jack's pov can we emulate real human vision?", 2027-01-01). [eye.h](../src/eye.h); how to ask: [Delivery](DELIVERY.md).
  - [x] Light strays in the eye as it was measured in people: fine rays and a faint ring of colour, blue inside and red outside, round the lamp of the lighthouse, which has its real strength for him. The streak of a film lens is gone there. A pupil of 5 to 7 mm, by how bright the night is; his hand before his face is soft. Dark things lose some of their colour and the fires keep theirs. No dark corners, hardly any grain.
  - [x] "Would you kindly" is painted over it and stays as it was. `make check-eye` holds the numbers beside the papers. The first try put dark seams into the flames, darkened the edges of the picture and was far too soft beside the gaze; all three are gone.
  - [x] Looked at with and without at 0:02, 0:06, 0:09, 0:12, 0:13, 0:17, 0:23, 0:45, 2:13 and 2:55. Without the option twelve frames of all three films are the same to the byte.
  - [x] The whole suite on `034ebe6`: 92 of 93 parts. `test_scatter` measured the skin of a whale at 0:04, where there has been none since the cuts of 2026-12-31, and so measured leaves and waves, 5.0 where less than 5 is asked. It now measures the whale at 0:37, where the change is 0; the limits are as they were.
  - [x] In motion the glare of the lamp went out in one frame at 0:10, where the smoke of the near fire comes before it: a lamp half hidden counted as there or as gone. Now the smoke takes as much of the glare as of the lamp. Past the edge of the picture the glare fades too, and beside it no longer counts twice. `make check-eye` holds all three.
  - [x] The whole suite passed on `8c889b8`: 94 of 94 parts. The two commits after it touch only what is drawn with the option; four frames without it are the same to the byte, and `make check-eye` passes.
  - [ ] The owner's word on it. Then the trace that a bolt leaves in the eye, eyes that get used to the light, water in them as he comes up. Under water a real eye sees only a blur, and we keep it clear.
- [~] **Detail that holds when one goes close** ("I want to be able to zoom in and keep it detailed", 2027-01-01). Looked at in the desktop wallpaper, eight times enlarged: the stone, the rings of the rain and the waves hold; what does not is below.
  - [x] The renderer draws a part of a picture as closely as one likes: `--part X:Y:N`, N times as close round that place, in units of 1920 by 816. The whole is drawn first, small, for the light and the mirrors outside the part. Without it every picture is the same to the byte; a test holds a part beside the whole (`test_a_part_is_cut_from_the_whole`). Not with a real lens, the sign or the phone's shape.
  - [x] Grain that only shows from near: clouds get four times the looks there, and soft shadows on stone and ice sixteen. A part stays within the picture, with no black beyond its edge.
  - [x] The same under water and in the ride (2027-01-01): the opening, the wait at the lighthouse, and the whole ride from outside and from behind, where `build/director ... raw FIRST END WIDTH X:Y:N` does it. Looked at from 4 and 16 times as close: the mother whale with the grooves of her throat and the city in her eye, Fontaine's, Adonis, the words over the Welcome Center, the walls by the tunnel. Held beside the whole by `test_a_part_is_cut_from_the_whole` and `director/check_part.py`.
  - [x] The glow round the lamps of the city was as wide as so many pixels, and so wider in a small picture. It is now as wide as at 1920 in every size. At 1920 nothing changed, to the byte.
  - [ ] The same for a real lens, for Jack's swim (0:10.5 to 0:21), and for the cabin and the lift.
  - [x] The box he was given to carry, by the lens at 0:09: creased paper with a torn rim, a board under it, tissue inside, a flat ribbon of satin, the card on its string.
  - [x] The rest of the wreckage near the lens. One paint for near and far, for every camera (`src/patina.h`): within 40 m the seams, rivets and soot had been missing. From near, leather has its grain, cloth its weave, paint its scratches. Cases have two halves with a metal lip, caps, locks, hinges, a handle, a tag and the paper of hotels; torn skin is ragged and bent, and floor and lining are a comb between two skins (`src/flotsam.h`). Follow 200, wide 330 and Jack 222 and 400 beside the picture before: nothing else changed, and a frame takes no longer.
  - [x] The drops that run off his hand were flat discs. Each falls while the shutter is open.
  - [x] The bolt was a row of round pieces, each with a light of its own, and looked like beads. It is one line of light now, with finer kinks from near. The streaks of rain begin and end softly and quiver, as a falling drop does.
  - [x] Stone in layers, each four times as fine as the one before ("Maybe we just need more lod", 2027-01-01): broken edges, then cracks, pits and the marks of the chisel, then crystals, then the grain in those (`src/stone.h`). On the tower, the steps, the columns of the islet, the ice, the near walls of the city and the front of the Welcome Center; old bronze and iron over the water have a crust in the same layers. What decides is how much a pixel covers and no longer how far off the stone is, so it comes when one zooms in too. It stays as bright as before within one part in a hundred, and nothing comes in at once (`layers` in `tests/lighthouse.cpp`).
  - [x] The whole suite on `11736f7`, with the zoom, the wreckage and the stone: 92 of 92 parts.
  - [x] The same layers on bronze, brass and iron in the city, and on the sea bed: ripples of sand, small stones, grains.
  - [ ] The glass of the city and growth on it, from near.
  - [ ] Then the banner and the wallpapers again, larger.
- [~] **Better level of detail** ("Better lod?", 2026-12-31). Far things are clean: no dark blocks on the waves, torn streaks on the crests or glitter of snow.
  - [x] The blocks were ice floes, drawn with too few faces and lit as the tower is, black against the sky. Now they have broken sides, drifts and a foot under water (`winter` in [model.h](../src/model.h)), and what floats has the light of its place (`Plate::pale`).
  - [x] The streaks were steps along the look that were longer than the waves. [sea.h](../src/sea.h) takes shorter ones before a low lens, asks where a look only grazes a crest, and finds the place of the hit more closely.
  - [x] Fine patterns fade by the real size of a pixel (`Rig::pixelAngle`), and a pixel gets as many looks as it needs: more for small things (`Plate::looks`) and where the first ones do not agree (`Plate::skyline`). Looked at before and after; a frame takes 4 to 11 per cent longer.
  - [x] The whole suite ran on it together with the light and the camera: 90 of 91 parts passed on `330b68f`. The one that did not is under the light in the water.
  - [ ] Signs and house fronts have their real detail only near by (`director/facades.hpp`).
- [~] **Debris with real collision, under water too** (owner's clip 5feaa0e6, "We need to make sure debris actually has collision. We need all this debris underwater too", 2026-12-30). [debris.h](../src/debris.h), on the solver of the tunnel, now shared ([bodies.h](../src/bodies.h); the tunnel moves bit for bit as before).
  - [x] Over the city: 130 pieces that sink, turn and strike. Before, 85 chips followed a formula and went through him and the cabin. `make check-debris`: nothing goes into him in any of the three films, at most 9 cm into another piece; 13 meet the cabin section, 15 meet him.
  - [x] The wide film shows them too, from the water line, with the cabin section. It had shown Jack alone. Stills 15 to 140 of all three.
  - [x] On the swell: 72 things that run up against one another, him, the wing and his box, 23 times in 4.5 s, and never overlap.
  - [x] What knocks is heard when it knocks (`KNOCKS` in `score.py`, compared by the test).
  - [x] One pose for him in all three films, with the new beginning below.
  - [ ] What lies on the ground and still sinks when the bathysphere comes by, a minute later.
  - [ ] The owner's word on it in motion.
- [~] **The beginning after the trailer of the rebuilt BioShock** ("The beginning scene", https://www.youtube.com/watch?v=pu-ofqVOFwU, its first 40 s in the owner's clip 37243, "Jack is also in the cabin of the plane. Match the trailer", 2026-12-30). [plunge.h](../src/plunge.h), [fuselage.h](../src/fuselage.h), [luggage.h](../src/luggage.h), [under.h](../src/under.h).
  - [x] He is in the flooded cabin with its seats, the passengers' things drift by, the fuel burns on the water past the torn end; he turns over before it, it gets dark, then the city with its shoal to frame 143. The burning water is the simulated slick itself, seen from below. Stills 7 to 130 of all three films beside the trailer.
  - [x] One place, one pose, one cabin and the same pieces for all three films. Before, he hung upright in his own and lay on his side in the other two.
  - [x] `make check-debris`: nothing goes 3 cm into him, the walls or another piece, and one thing 3 cm into a seat; he is at most 12 cm in a seat back with his knee; the lens behind him touches nothing and never loses him.
  - [x] The passengers ("Yes", 2026-12-30): eight, strapped into their seats, the one rigged body in eight poses with coats, hair and hats of their own; the water moves them a little ([passengers.h](../src/passengers.h)). The same in all three films. Pieces strike them and go through none (`make check-debris`, 0 of 5 million deeper than 3 cm). Nothing covers more than 21% of what Jack sees; for an hour a cap and a sheet of paper had filled it. Stills 4 to 76.
  - [ ] At 0:06 he comes up by the wreck, nearer to the lighthouse than where he went down. The cut hides it. One place for both is still to be found.
  - [ ] The owner's word on it in motion.
- [~] **The fires are the plane's fuel** ("it's a liquid burning on the surface / mixed into the water. Like real liquid simulation and fire", 2026-12-30). Before, a flat slice of gas over fixed pools.
  - [x] The liquid ([fuel.h](../src/fuel.h)): a film some millimetres thick that runs apart under its own weight, goes with wind, swell and eddies, is beaten into the water where a crest breaks and rises again. It burns away, and goes out under a millimetre. `make check-fuel`: 100 litres run from 13 to 62 m² in ten seconds, half of them in the water, and 3% are lost.
  - [x] The fire, in three dimensions, comes off the film where it burns, with its smoke, and leans with the wind. The same test: it stands on the fuel or down wind of it.
  - [x] Again, because the first "looks fake as fuck" (2026-12-30). It had cells of 60 cm, twelve pictures a second, one orange and no smoke. Now vapour has to find air to burn, in cells of 30 cm and 48 steps a second, with 24 pictures kept; it makes soot, whose glow is that of a black body at its heat, and which is the black smoke after. Real kerosene: 2.9 mm a minute, flames to 14 m over 60 to 120 m². From below, small waves break it into glints as in the trailer. Stills 12 to 1700 of all three films, at full size beside the trailer.
  - [x] On the water: it calms the small waves, shows bands of colour where it is thinnest, and the flames are mirrored in the swell. Not where a crest stands between.
  - [x] One slick and one tail for all cameras. In the wide film they stood 120 m from where Jack had seen them four seconds before. Now they drift there. Its lens goes round them on the west, 10 m from the fire at the nearest (`check-fuel`). For some hours on 2026-12-30 it turned four times faster than `check-blocking` allows; it starts farther west now and turns slowly. Stills 146 to 2000 before and after.
  - [x] Their light on what stands round them: one light from all four places, for every camera (`Fires`), on the tail, the wing, the tower, the ice and Jack in the swim. The tail had a made-up lamp and stayed blue beside the flames. Stills of the follow film, 165, 300 and 420, and of the wide film, 330.
  - [x] After real burning jet fuel ("Can we improve our fire with photoscans?", "That looks much better", 2026-12-30). A flame cannot be scanned, so it was held beside a film of one (REF-27). The heart burns out, the cooler edges are red-orange, billows tear at the edge where streaks were combed, and smoke has edges and is lit from inside: its hue is 10 degrees, the real one's 12. From under water it is as bright as it was. Stills of the follow film, 40, 66, 165 and 420, of Jack's, 200, and of the wide film, 330 and 460; 150 to 221 of the follow film in motion, where the only jumps are the bolts.
  - [x] The flames at less than half the brightness of the first try (`Blaze::LENS` is 110; the first try was 260, the old fire 44). At 260 they burnt out to flat white and their glow took the green from the city under them.
  - [x] The glow of the lens at sizes between the usual ones (320, 640, 800): it went by whole steps of two and was too wide and too weak there. The brighter fire showed it. A picture 320 wide is now within 1 of 255 of a large one at frame 250, where it was 3.5 off before the new fire; at 480 and 960 not a bit has changed.
  - [x] The whole suite on `d11744a`: 15 compiled checks, 95 tests in Python, 9 checks of the director. With the new lightning of `7b20df1` merged in, the 60 of these jobs that either change touches again. The city keeps its green by a hair: 15.1, and `test_joins` wants 15. Brighter flames need less glow in that shot first.
  - [x] The owner's word: "That looks much better" of the first still, and "Push to main" after twelve seconds in motion (wide 144 to 329, follow 144 to 251). The whole film has not been drawn with it.
- [~] **A stylised photoreal throughout** ("I want everything in second sea to look like a stylized photoreal", 2026-12-30). It is the first of the owner's rules in [AGENTS.md](../AGENTS.md).
  - [x] The fire, above. Its heart is burnt out almost to white now, as before a lens at night. `test_glow` had asked for that and was right.
  - [x] Jack: a white plaster figure without hair in the water, and brickwork in the tunnel. Now hair, skin, wet grey wool, trousers and boots, by one table for every shot (`Jack::Rig::paint`). Stills 22, 204, 410, 540 and 4180.
  - [x] The icebergs: bare pyramids of seventeen sides. Now ledges, flutes, a notch at the water line, snow above and blue below. Stills of the wide film, 170 and 320.
  - [x] The bubbles in the shaft: rows of grey scales. Now a mist of small ones and few large, one sees through them, and none stand in rows. Stills of Jack's film, 690 and 740.
  - [x] The cabin: leather, brass and wood were one orange paint. The metal shows the room now, the boards are varnished mahogany, the benches are sewn in rolls (`Room::make`, `Room::relief`). Stills of Jack's film, 508 to 640.
  - [x] The dock from behind him: there was grey nothing round the craft. It hangs in a bronze portal in a tiled wall now, the same for all cameras (`Room::dock`). Stills of the follow film, 506 to 640.
  - [x] The bathysphere from outside, 70 seconds of the follow film: a glossy ball with bands on it, and flat blades that flickered. Riveted plates of old bronze now, by one table in the shaft and before the city (`src/hull.h`), and real screws. Stills of the follow film, 700, 2300, 3000 and 3700.
  - [x] The landing room as Jack comes in: grey boxes. A vaulted hall with pilasters, sconces and a stepped portal now (`Room::landing`). Stills of Jack's film, 3985, 4015, 4050 and 4066.
  - [x] The glass tunnel: flat glowing panes on one side and none on the other, and a floor of brown noise. Glass all round now that one looks through, with algae at the frames and what it gives back, round ribs with their bolts, and a laid, wet floor (`Landmarks::gallery`, `inside`). Light goes through the panes (`Mesh::clear`). Stills of Jack's film, 4084 and 4240, and of the follow film, 4110 and 4240.
  - [x] The lens that follows stood 14 cm outside the glass at the end, for `back` left out the step aside. It is in the tunnel with him now (`shots/arrival.json`, `back` -511). Stills of the follow film, 4180 and 4240.
  - [x] The city close to the lens, in all three films: walls of one tone and windows like stickers. Blocks, run-off, moss, and rooms with a lamp and curtains (`Shader::aged`), a garden behind the windows of Arcadia (`Shader::fronds`), dressed stone on the Welcome Center, and panels, rivets and dirt on the tail. Stills of the wide film, 4100 and 4220, and of Jack's, 2900, 3300 and 3600.
  - [x] Jack close by, where every film shows him: a glove for a hand, felt for a sweater. The owner's maps now, which Codex packed, wet and filtered.
  - [x] The way up to the door: the lamps were white cut-outs, foot and all, the door one tone of ochre, the steps sand. Opal glass in bronze, gilt that has gone brown and green, wet stone, and all of it gives back the four lamps (`Shader::lamps`). Stills of Jack's film, 440, 470 and 500, and of the wide film, 380 and 480.
  - [x] The sea right before the eyes: smooth, milky blue. Dark now, with ripples, a ring for every drop of rain and the lamps in it, and the swell throws up plumes at the wall (`Plate::spray`). Stills of Jack's film, 290, 320 and 350, and of the wide film, 280 and 380.
  - [x] The 40 seconds of slides: a bright card on flat brown. A canvas now, with folds, weave and a seam, that bends and shades the picture, takes its glow, and has the beam with dust over it (`Room::cloth`). Stills of Jack's film, 1150, 1250, 1750 and 2190.
  - [x] The shaft from Jack's seat: white cut-outs for fish, a mannequin for a statue, a black mask round the torch. Herring with silver sides that flash, a bronze woman with a face and hands, gone green, and a torch whose light spreads, so that he sees the wall which the follow film shows. Stills of Jack's film, 890, 930, 1000 and 1016, and of the follow film, 700, 905 and 1010; `check-cabin` passes.
  - [x] The lock: even rows of beads for bubbles, flat discs for lamps on green bars. Plumes from seven vents a side, glass bulbs in brass sockets on columns of rusting paint that they light. Stills of Jack's film, 3800, 3840, 3890 and 3930.
  - [x] The squid by the glass: pentagons for suckers, one flat red, and a pattern that slid over it. Cups with a toothed ring, four rows on the clubs, wet skin whose spots open and close and go with it. Stills of Jack's film, 2520, 2550 and 2562, and of the follow film, 2560.
  - [x] The canvas over the window was too bright at the cut to the city, which `check_arrival.py` found after it had landed. It is darker now, and the check passes.
  - [x] Jack in the tunnel, from behind: a black cut-out, because the glow of the city fell on stone and glass but not on him. It does now. Stills of the follow film, 4060 and 4240.
  - [x] The wide film under the water (2400, 2700, 3300, 3600) and the follow film from 560 to 4150 looked at again: nothing in them stands out as unreal.
  - [x] The swim and the steps (252 to 503, all three films) and the tunnel (4044 to 4278, Jack's and the follow film) drawn at 640 px. Measured over every frame: the largest jumps are the strikes at 270, 288 and 324 and the cut at 4071, and the joins of the parts do not show. Looked at: contact sheets of all five, and frames side by side at four places of the swim and the steps, where nothing pops or crawls. Nobody has watched them through at full speed yet.
  - [x] Jack's whole film drawn at 480 px, 4,279 frames with its sound. Measured over every frame: the largest jumps are strikes, cuts and slide changes. Looked at: every 90th frame, and four frames in a row in the shaft (895, 1004), at the slides (1300), the squid (2550), the dock (3812) and the lock (3886).
  - [x] The suite on `fefbfc3`, 2026-12-30: `make` checks, all of `tests/`, and the director checks pass, none skipped. Not run: `check_shared_view`, `check_lighthouse` and `check_continuous`, which need a browser module, the raw map and exported models.
  - [x] The farther view of the surfacing in the outside film, chosen by the owner from a comparison ("Farther"). Stills wide 145, 170, 200, 250. The other two films at 150, 200 and 250, and the wide one at 143, 252 and 330, are the same to the bit as before. `check_world`, `check_one_world`, `check_film`, `check_native`, fuel, debris, `test_glow`, `test_joins`, `test_bolts` and the 32 of `test_film` pass; `test_glow` has a limit of its own for the fire seen from there, and `check_native` wants three different pictures at frame 194 where two films shared one.
  - [x] The follow film drawn whole at 480 px too, with its sound. Measured over every frame: the largest jumps are strikes, cuts and his turn to the door (485 to 500), which is even. Looked at: every 90th frame, and frames in a row at 446, 495, 700, 2560, 3300 and 3760.
  - [x] The outside film drawn whole at 480 px, with the farther view and its sound. Looked at: every 90th frame, and frames in a row at 160, 235, 400, 900, 2560 and 3700. One fault, mended: at 19 strikes the low mist went white from end to end and hid the lighthouse, for it took its light from the very place where the bolt comes down. Now a bolt lights the mist round its foot (`Plate::tempest`, `mist`). One still of each of the 19 was looked at; only the 18 frames of a strike change. The picture tests and the checks of the world pass on it.
  - [ ] The owner has yet to watch them at full speed.
  - [ ] Stills of all three films from end to end, ranked by how real they look; the least real first. Not the island, which is Codex's.
- [x] **Codex and Claude Code side by side** (owner, 2026-12-30). `agents.py` and the rules in [AGENTS.md](../AGENTS.md). `tests/test_agents.py`, in a repository of its own: two change one file and both stay, two land at the same moment, 25 times out of 25, and nothing is lost, a collision is announced beforehand and pushes nothing, halves that do not compile stay out, and `main` cannot be forced. Codex 0.180.0 was seen to run the hook and to take its report into the session.
- [x] **His whole hand over the swell** (found in the clip of the opening, 2026-12-30). In Jack's film nothing of his hand was drawn above line 250 of the picture, a limit from an older lens, so his fingers ended in a straight cut from about 0:07.5 to 0:09. Stills 168, 182, 196, 210, 224 and 238 before and after.
- [~] **The island of the lighthouse. Codex has this one** ("Codex will take over on that task", 2026-12-30). First "There is an empty void below the steps", then "The island is supposed to be below the stairs?", then the owner's description of a tower on a small, rocky island. [Measures, limits and checks](LIGHTHOUSE.md#the-island).
  - [x] The map's flights end 7 cm under the mean sea, and as Jack comes to them the water is up to 2 m lower: one saw their open foot and nothing under it. Now twelve more steps go down, and basalt columns carry both flights and fill the gap to the wall. `make check-blocking`: from the sea there is stone at 902 places out of 902 below the stairs, no rock comes through a step, and Jack keeps 1.8 m from it. The old stairs fail the first of these. Stills 372, 384, 436, 448 (Jack), 384, 430 (Follow), 270, 400, 560 (Wide).
  - [ ] Rock round the whole tower. At 360 and 700 of Wide its foot is still bare. Not begun. The sea stands 0.8 m higher there now (2026-12-31, below), so rock that is to be seen has to reach over -358.
  - [ ] Surf, spray and the berg meet the shore of the island and not the old terrace.
  - [ ] The owner's word on it.
- [~] **Jack's own eyes, with his own body under them** ("attaches the first-person camera to your character's head bone", "looking down shows nothing—you have no body, legs, or feet", "look down and see your actual shadows", 2026-12-29).
  - [x] The lens sits on the bone of his head in all his shots. The whole rig is drawn but for the head: chest, legs and boots over the city, his strokes in the swim, hands and boots on the steps, his arm before his face as the tail strikes. `make check-jack`: of ten moments his face hides nothing from both eyes, and at most 3 of some 3,500 pixels see a face of the cloth from within.
  - [x] New motion for swim, steps, door and tunnel (`director/act_jack.py`). `make check-blocking`: nine boots within 0.4 cm of their steps, his palms within 0.5 cm, his hand at the door within 1.4 cm. Before, his boots sank up to 18 cm into the stone.
  - [x] He throws shadows on steps, wall and landing, by the storm and by the four lamps, in all three films. The storm's light no longer turns with the camera.
  - [x] In the cabin too, in Jack's film and in Follow, where a figure of rods had gone in for him. New motion `board`: over the gangway, bowed under the lintel, a boot on the sill, his hand on the lever, about, and down on one knee, for `EYE` at 1.15 m is a kneeling man's eye. He sees his boots, his arm, his shadow on the planks (0:26), and his hands and knees in the shaft (0:30 to 0:34). `make check-cabin`: at most 2.8 cm of him in anything, always a boot on the ground, one that bears him does not slide, the hand round the knob, and his eyes at rest to the millimetre where the ride is seen from. The picture at the window is as it was from 0:28.6.
  - [x] The whole suite once more with it, 2026-12-29: as below, with the same two failures and the same three checks not run.
  - [x] The picture no longer jumps where the room gives way to the frame drawn once. At frame 687 it got 15% darker from one frame to the next, on `main` before too; now its mean goes from 10.6 to 10.3 (`director/boarding.hpp`). The same at the ends of his glance, 734 and 821.
  - [x] His trousers and sleeves are cloth on the steps too (`Plate::him`). The warm light of the lamp had come back from them in the colour of skin, so his leg looked bare at 0:16 to 0:18, and in Follow and Wide a little as well. Stills 402, 412, 482 before and after.
  - [ ] The owner's word on it in motion.
  - [ ] Render the film with it. Run 52624528151 did not start: GitHub names the account's payments or its spending limit. Nothing is wrong with the workflow.
- [~] **Three simulations** ("build the tunnel strike, bubbles, and Jack's clothes", 2026-12-29). Each is worked out once, from the story's clock, and is the same for every camera.
  - [x] The bay the tail breaks ([breach.h](../src/breach.h)): 267 bodies, of glass, iron and concrete, with their weight in water, its drag, and blows between them, the moving hull, the deck, the arches and the ground. Before, 90 blocks followed a formula and went through everything. The tail, the time of the strike and its resting place are as they were. `make check-breach`: two runs agree to the last bit; 99 of 100 points that touch the hull or the deck are less than 4 cm in it, 12 cm for the silt; nothing goes faster than 7.2 m/s, and what has come to rest does not tremble. The score has seven knocks of iron and stone at the times the pieces strike.
  - [x] One law for all bubbles ([bubble.h](../src/bubble.h)): the opening, shaft and cabin, the wake, the dock, the tunnel. `make check-bubble`: within 5% of Mendelson's law from 3 to 80 mm. Those in the shaft had risen at 1 m/s whatever the craft did; now they pass as fast as it sinks. The air of the tunnel goes up in six gulps that slow down and spread.
  - [x] Jack's pullover and trousers are cloth on the one rig ([LIGHTHOUSE.md](LIGHTHOUSE.md#underwater-recovery-v4)). `make check-jack`: 1.1 to 1.4 cm off the skin, at most 7.5; fewer than 4 points in a thousand go in; the seams stay closed.
  - [x] Stills before and after of the strike in all three films (4094–4160), the shaft (760, 850), the ride and Jack over the city (125–225).
  - [x] The whole suite, 2026-12-29: every group passes but the two below. `check_shared_view`, `check_lighthouse` and `check_continuous` were not run: they need a browser module or the raw map.
  - [x] Both found, 2026-12-29: the light of the streets had been too blue and is greener now, and the test of the light in his hand looked at the water, for the hand has moved. Before that: `test_split_level` (green 97.1, wants 1.2 × blue = 100.3) and `test_fire_and_lightning_shine_through` fail. They fail on `main` at 9052005 too, before any of this. The limits stand.
  - [ ] The owner's word on them in motion.
- [~] Verify the shared production world. [Evidence required](ONE_RAPTURE.md#evidence-required-for-production). Keep browser evidence distinct. Checked on 2026-12-29 in the C++ film renderer:
  - [x] One craft. Jack's film flew it on another route than the other two, up to 47 m away. All three now have the same place, bow and clock at 628 times from the shaft to the end ([check_world.py](../director/check_world.py)).
  - [x] A Free camera in ten places, from -62 s to 85 s of the ride, sees the same picture to the last bit in all three films. To get there: one time and place for the squid, the same water and the same light on statue and gate (they had been lit by who looked), signs and arches lit for the craft and not for the lens, its beam and wake in every outside view, no rock that only the passenger saw, Jack in the tunnel for a free lens too.
  - [x] Matched stills of Wide, Jack and Follow: frames 120, 180, 248, 256 of the opening, 2551, 2808, 3576 of the ride, 4101 of the strike.
  - [x] The full suite passes, 33 groups. No jumps in Jack's film from 2208 to 3500 and in `follow` from 2208 to 2800.
  - [ ] New renders. The three of 2026-12-29 (runs 52469311623, 52469309813, 52469312413) did not finish: GitHub started no more machines because of the account's payments or spending limit. They would have shown Jack's old route.
  - [ ] The owner's word on Jack's new route in motion.
- [x] Compare Wide, Jack, Follow and Free in the native director. [State regression](../director/check_one_world.py) passed at 3,783 times. Reviewed 320 × 136 native stills at film frames 156 (split and underwater), 2688 (three ride cameras) and 3744 (port).
- [x] Check the [port and room shells](../director/check_berth.py) at 24 Hz. The minimum distance from the hull centre was 5.36 m to the façade and 3.20 m to Welcome. Follow kept 1.2 m of lens clearance and sight of the craft in the sampled interval.
- [x] Rebuild the [joined study](LEVELS.md) from the three local maps. Five approach chords and three passage lines passed. Repacking reproduced the production room asset byte for byte.
- [ ] Resolve the dedicated boarding and landing renders, verify shell coverage from inside and outside and trace the foot route into Medical. [Current limits](ONE_RAPTURE.md#open-work).

- [x] [Welcome to Rapture](DELIVERY.md#welcome-to-rapture) is the shared default cue. Verified the 58.122375 s start and 168.122375 s end in score.json. Stereo and surround tests passed. Cross-correlation with the source over four seconds around 1:32 peaked at zero lag in the stereo and Pixel speaker masters.
- [ ] Confirm the cue in the next Actions movie after muxing.

- [x] [Split-level recovery](LIGHTHOUSE.md#split-level-recovery) in extended. Reviewed frames 116, 155, 180, 204, 222 and 251. Director and film matched at 155 at 640×272. The tower, waterline, Jack and city share the frame.
- [ ] Check the handoff from the staged rise at 251 to the swim at 252 against the gameplay. Review the timing of the storm and light on Jack before final grading.

- [~] **The city from above looks like the owner's clip** ("How do we get the city to look like this from above?", 2026-12-29, sheet 36641 and a clip of 12 s; neither is in Git). `city()` in [crash.h](../src/crash.h), for `jack` and `follow`, 108–251.
  - [x] It is drawn with the lamps, windows, names and water of the city, no longer in colours of its own, and from under the surface: the old lens hung ten metres over it. It looks at a slant, with the fire of Hephaestus among the towers.
  - [x] Lit streets and 689 small houses in the shared city, for all three films ("Yes", 2026-12-29): `infill()` in `src/model.h`, the ground in `src/solid.h`, light and beams in the water in `src/abyss.h`. No older house, name or gallery moves. No street runs over the rocks where the tail rests.
  - [x] The lens is now some 30 m from where Jack floats in the wide view. It was 120 m off.
  - [x] Looked at 108–251 of `follow` in motion at 480 pixels, no jumps, and at stills of the ride, the port and the end. This line said that every test had passed. `test_split_level` had not: the new light made the city too blue under the blue night. It is greener since, and that test passes; after the last touch to the ground `test_glow`, `check_world`, `check_one_world`, `check_film` and `check_lighting` again. `test_glow` looked for green water where the fire now burns, and checks both sides of him, by the same margins. A frame of the ride takes as long as before.
  - [ ] Dark rocks at the edge of the picture, as in the clip. Nothing in the world stands there, so they need a place in it first.
  - [ ] The owner's word on it.

Kept current with every push. `[x]` is done and tested, `[~]` is begun, `[ ]` is not begun. The work goes on in a cloud session, so every change is pushed at once, to the working branch first.

- [~] **The title rises almost immediately** ("The title should raise almost immediately", 2026-12-28). It left the end of the ride for the first shot, so every film has it: out of the water from 0:00.5, still at 0:02.4, the words done at 0:03.9.
  - [x] A switch for it ("Have a toggle to have only 'would you kindly' shown and make it the default", 2026-12-29): `SECOND_SEA_TITLE` or **title** in the render workflow, `words` or `sign`. Without the sign its sounds are gone too.
  - [x] The words stacked as in the owner's new GIF, with the lighthouse in the gap ("Can we stack the words like this gif i made?", "place the lighthouse in the empty space", 2026-12-29). `shots/stacked.gif`, `Opening` in `src/title.h`. The brush sounds follow the new strokes. A test wants red on both sides of the tower and none on it.
  - [x] Full suite run on 2026-12-29. Limits that spoke of the old orchestra or of the green view under water at 0:04.5 now describe the Welcome to Rapture recording and the split view. The render plan knows the split view costs as much as the city.
  - [x] The sign hangs between the tail and the tower, behind Jack and the swell. Its sounds moved with it.
  - [ ] The owner's word on it in motion.
- [~] **One point of view in each film, and the swim to the lighthouse in all three** ("I want the swim to the lighthouse and jack underwater in all. They all need a single pov", 2026-12-28). Looked at in stills over the whole length of every new stretch and measured for jumps at 256 pixels: only bolts, cuts and the failing lamps of the tunnel stand out.
  - [x] One path in [swim.h](../src/swim.h): three bolts, the swim, the western flight of steps, the door. Pace, water line and end are checked in [blocking.cpp](../tests/blocking.cpp).
  - [x] `extended`: the whole tower under the bolts, then in to the steps and back out into the wait.
  - [x] `jack`: his own arms, the lamps, his hand on the door. At the end he sees the wreck through the glass of the next tunnel, the same night.
  - [x] `follow`: behind Jack to the door and into the craft, behind the craft down the shaft, outside the ring as it goes in, behind Jack in both tunnels. [check_follow.py](../director/check_follow.py) asserts that the wide view never comes in.
  - [x] The full suite passes, with the tower of the film; CI now tests with that tower too. The fourth bolt (0:18.7) moved from behind the tower to the open sea beside the steps, and the tests of framing and bolts look where things stand now.
  - [x] `extended` (run 52438410393) and `jack` (run 52434726561) rendered in full with the words as title and sent on 2026-12-29: 4,279 frames, −16.0 LUFS, at most two flashes in a second, no jump but bolts, cuts, slides and failing lamps.
  - [x] `follow` (run 52434728966) rendered in full and sent on 2026-12-29: 4,279 frames, −16.0 LUFS, at most two flashes in a second.
  - [ ] In it the open water between the far roofs was black from about 1:50 to 2:01 and looked like towers upside down. It is now as pale as the last towers (`mist` in `src/abyss.h`, the water Jack sees). Sampled frames of Jack's film and the wide one are the same to the byte. A new `follow` has to be looked at in motion.
  - [x] Same night for all three (owner, 2026-12-29): once Jack has gone by, the tail slides off the tunnel and comes to rest on the rocks by Adonis, with its sound and silt. One pose for one moment in every camera (`Flight::sliding`). The tunnel he watches from is now there for all of them. Checked: stills of all three, 4060–4278 for jumps, `check_arrival.py`, `check_follow.py`.
  - [ ] All three rendered with it, looked at and sent.
- [x] A push starts nothing, neither a render nor the tests (owner, 2026-12-29): `render.yml` starts only by hand, and `release.yml` starts all three cameras, with the full tests, when a release is published. The release has not been tried yet.
  - [ ] The owner's word on all three in motion.
  - [x] The title stood only in the wide film. It now opens all three, see below.
  - [ ] The imported tower has no "WELCOME TO RAPTURE" and no statues. The gilded doors are the film's own model.
- [x] The render run of `8301cfd` on `main` failed because [check_delivery.py](../director/check_delivery.py) still counted 12 sample stills after a 13th, frame 155, had been added.

- [x] Verified 67 joints and all eight added skin weights in the GLB. Reworked the underwater motion and separated the lighthouse wide from the first-person hand. Checked surface frames 20, 44, 73 and 101.
- [~] **One Jack rig (69 joints)** (owner: no fallback): replace both body caches and procedural arm/hand variants with one mandatory SSJ3 packet and one native evaluator.
  - [x] Native mesh-level test: 7,116 vertices, 12,576 faces, 769 samples at 120 Hz; fractional positions and first-person arm intersections tested. Five native/Blender mesh comparisons were within 0.149 mm, RMS 0.067 mm. `make check-jack` exercises the production sampler.
  - [x] Unified rig test: recovery, travel, surface, fractional samples, identical arm-subset vertices, and missing cache failure (renderer exits 3 with zero frame bytes). Recovery data reproduces the original compressed SSJ2 checksum.
  - [ ] Review the consolidated surface reach, swim, stairs, door and tunnel from all cameras; mesh-level verification is not film approval.
  - [ ] Review the opening composite from Wide, Follow and Jack. Camera staging and duration unchanged; eye alignment to the shared city and the water/surface handoff remain open. No full production render or final approval.
- [ ] Review shoulder immersion and the staggered underwater reach in motion before approving the opening.
- [x] Wide Jack uses the rigged Burial at Sea body and an adjustable portrait sculpt. Reviewed frames 108–251 at 640×272. Frame 155 matched Director byte for byte and the city contrast test passed. See [swimmer notes](LIGHTHOUSE.md#wide-swimmer).
- [ ] Review the likeness against a side reference before approving close-ups.
- [x] Prepared inputs and editable studies verified against 593 unpacked files. The wide swimmer clears the city before the surface cut. Confirmed frame 155 is identical in extended and follow and distinct in jack. Added that frame to the proof set. See [setup](../assets/README.md).

- [~] [XR hand](LIGHTHOUSE.md#optional-hand-geometry) tested at 44, 73 and 155. Review the first-person wrist join. The wide shot now uses the body rig’s own hands.

- [x] [Surface lighthouse import](LIGHTHOUSE.md#surface-lighthouse-in-the-film). Verified 65 source placements, 87,256 triangles after removing the solid globe and working lens timing in both modes. Compared frames 324, 420 and 456.
- [ ] Review stair orientation, reconstructed wall backing and beacon scale against the surface gameplay before approving the imported tower.

- [x] [Private Lighthouse layout](LIGHTHOUSE.md). Package check passed. Native director inspected the 780-triangle final sign and rendered both ends of the approach with 909 placed instances in the scene.
- [x] Recovered 106 BatPath guide centers and excluded the opaque guide and 14 light volumes from layout draws. Reviewed 120 frames of the approach with all four arches visible.
- [x] Lighthouse diffuse mip check passed for 160 material references. Compared basic and detailed shading at layout second 3 and production entrance lighting at ride second 54.5. Station clearance 0.918 m over 4,235 samples.
- [x] [Source motion study](LIGHTHOUSE.md#source-motion-study) decoded 13 clips and 13,149 samples twice. Reviewed the entrance at 124, 126 and 132 seconds.
- [~] Private neon geometry and masked emission reviewed in arrival.json at 54 seconds. Verify sign brightness, mount alignment and reflected lettering in motion.
- [~] Compared storm frames 19, 44 and 73 against the waterline painting. Verify tower scale and foreground wave height with the imported coast.
- [ ] Calibrate units, lens, source yaw and event timing. Translate normal, specular and additive light materials before replacing the production layout.


- [x] **The owner's slides are back** ("I never asked you to replace that", 2026-12-28). The skyline graphics stand where the private stills are missing, as before.
- [x] **The neon signs in Jack's view**. The hatch I had drawn round the ride hid them. The owner's choice: keep the cabin window, but wider. It is 0.6 m wider (`WIDER` in `director/cabin.hpp`); stills at 1:46, 2:07, 2:15 and 2:25 show the signs.
- [x] **Subsurface scattering in the film** (the owner, 2026-12-28), on for every camera: fire, lamp and bolts through the waves, red light through Jack's fingers (`Scatter::flesh`), whale skin, foam, weed. `tests.test_scatter` passes; `--plain scatter` compares. Not yet: the whales of the ride, which `director/animals.hpp` draws by its own way.
- [x] **Opening and wide shot are one storm** ("Why do the two shots look different?"): tower against the light, white lamp, driven rain (`Plate::driven`), high sea, low haze and 18 bolts are now set in one place for both.
- [x] **Clouds cooled to the measured colours of the painting; all tests pass** (30 groups, `test_thunder` with them). The run of `f701071` was blocked by eight old tests and made no film. `master` and `uhd` now fit their time limits by the measured times; neither has been rendered since.
- [x] **Three films with the look of the painting.** `extended` is done (run 52316880219: 178.29 s, -16.0 LUFS, only cuts and bolts jump) and with the owner. `jack` (52331368095) and `follow` (52331371757) each had one frame with a black square, at 1:43.75 and 1:57.4: the squid's skin took a power of a negative rounding error. Mended, `check_follow.py` keeps both frames, and both films were drawn again (runs 52366998817 and 52367002794): 178.29 s, -16.0 LUFS, no dark block in any frame. All three are with the owner. The follow camera is now planned by its own times.
- [~] **The storm of the owner's painting** (37192), in the opening of all three cameras and over the wide shot to its end: clouds (`src/volume.h`, `src/sky.h`), dark teal, pale vapour behind a black tower, violet bolts (`FORKS`, `WILD`) with thunder, rain, high swell, the burning tail, Jack's hand. Stills compared, `tests.test_bolts` passes, at most one flash a second in the opening. Open: the whole film looked at in motion.
- [~] **Three cameras** ("we need a Jack POV … and also a POV from a 3rd person of the bathysphere following it", 2026-12-28). `jack` replaces `bathysphere`: his own arms after the crash, the cabin, and the tail striking the tunnel he stands in. `follow` is new: behind the craft from the lock to the ring of the port. [check_follow.py](../director/check_follow.py) passed, and the ride was looked at in stills and in motion. To do: the owner's word, and the full films.
- [~] [Underwater reveal and wide storm](LIGHTHOUSE.md#underwater-reveal-and-wide-storm). Reviewed the new city pass against the supplied 4K footage. Check swimmer anatomy, street depth and the storm cut in the final grade.

- [~] **[Flight DF-0301](RAPTURE_MAP.md#flight-df-0301), from the surface to its last place, in both cameras.** A 707 to scale in blue and yellow with the airline's mark. It burns by the lighthouse, sinks, falls past the city, strikes the glass tunnel by the Welcome Center and lies against rocks before Adonis. Looked at in stills at frames 45, 400, 1000, 2700, 3240, 3400, 4076, 4100 and 4236. To do: the owner's word on it in motion. Passenger cries and floating victims remain unstaged.
- [~] **A rough sea, haze and the lighthouse in the opening shot**, after the owner's painting and notes. Storm rollers, haze banks, moon, thicker smoke, the gift and the pistol. Looked at in stills at frames 45, 50, 75, 150, 400, 900 and 1500. To do: the owner's word on it in motion.
- [x] **The lamp's two broad fans by night, and the entrance in the opening** ("I feel like you reverted the lighthouse"). The model was unchanged; the fans hung on daylight and the opening showed the back. Looked at in stills at frames 40, 80, 420 and 470.
- [x] **Steeper waves, and the lift's sounds at its new landing** (5.2 s). All 28 checks passed before the sound was changed, the eight sound and delivery tests again after it. The impact (4040 to 4180) was looked at in motion in both cameras, the resting place (4176 to 4278) in the wide one: no jump but the cuts.
- [x] **One night.** The sea round the lighthouse was a grey day while the crash is at night. It is night there now, with moon, fires, smoke and the sinking tail. Looked at in stills at frames 345 to 3560.

### What the owner asked for last

On `main` and on the working branch `claude/dreamy-mccarthy-1pmfss`.

- [x] **Two camera options, one timeline** (three since, see above). Restore `bathysphere` alongside the default `extended` in Render film. Both delivery plans cover 4,279 frames with boarding at frame 504 and the city at 2,208. The 63-second version and bottle remain retired.
- [~] **The bathysphere view after the owner's gameplay video** ("This is what we are trying to replicate in the bathysphere", 2026-12-28). Done and compared with the video at 40 times: a modelled cabin with dome, benches, lever and hatch, the dock sinking away, the shaft with its bubbles, the marks 10 and 18, the statue and the fish, the projector, the hatch round the whole ride, greener water, the lamps of the lock, and the rise to the landing. The entrance is a pale stone rim with a light guide in dark surroundings, and the statue is darker. The wide view is the same to the byte at the two frames compared. To do, in this order: the lettering on that rim, which cannot be read yet, the rock with crabs just after the slides, more contrast on the statue, the FINLEY sign at 5 to 15 s (the dark towers before pale mist and green streets are there now), weed, and the place of the signs at 42 to 50 s
- [ ] Review the first full passenger export from Actions, including the cabin transition and platform fade.
- [x] The full tower is visible at 252, 270, 288 and 324. The tower remains wide through the old join at 360. The city-to-storm test and lightning path checks passed.
- [x] **A giant squid in place of the loose tentacle.** It comes up out of the dark, takes hold of the bathysphere, lets go and swirls away downward. Looked at in stills. [descent.cpp](../tests/descent.cpp) checks that it never goes through the hull, never jumps, and is far off in the haze when it is last drawn
- [x] **Whales after the owner's three pictures.** She glides large over the lit city, 450 pixels long instead of 206, close to the lens and so still true to scale, with a pale grooved belly, light flippers and light on the edge. Looked at in stills. Size and speed are checked in [blocking.cpp](../tests/blocking.cpp)
- [~] **`pixel24` and `pixel60` fail.** Cause found in the logs: every frame was drawn, then the last check refused the file because it looked for the names of the sound tracks in the wrong field. Put right on `main` and confirmed on a small MP4. The longer film would have failed anew, with parts of over two hours against a limit of 45 and 60 minutes. The work is now shared by measured times in 250 parts, the longest 45 and 64 minutes of 90. To do: a full run, when the owner asks. By the same measurements the one film takes about 171 machine-hours (`pixel24`) and 241 (`pixel60`), so 9.5 and 13.5 hours on 18 machines
- [~] **`pixelvfr` fails.** 15 of 96 parts ran into the 60-minute limit and were drawn on the second try. Then the joined sequence failed its check, which was put right on `main`. Now 187 parts, the longest 32 minutes of 90, about 93 machine-hours. To do: a full run, when the owner asks
- [x] **Bring this branch and `main` together.** All conflicts settled with `main` at `014ab41`. All 94 tests and checks pass on the result, run one by one on 2026-12-28. Four needed work: a black square over the lamp at frame 296, an old fault that is on `main` too, is gone; a time limit; and two tests that looked where things no longer are
- [x] Clips of the lamp shot, the squid and the whale with sound, sent to the owner on 2026-12-28
- [x] The fast render shares its work evenly: about 40 minutes a part, by the times of [run 52205861770](https://github.com/shelbeeely/Second-Sea/actions/runs/52205861770). There 17 of 18 parts and all tests passed, and the first part, with the lamp shot, ran out of time because it had been reckoned too cheap. Earlier, parts took 6 to 60 minutes and the one with the ascent ran out of time
- [~] **The ride no longer looks and sounds like slow motion.** The story's clock creeps during the ride, and whales, snow, the second bathysphere and the sign went by it. They now go by the time that passes. The bathysphere has a route of its own at an even 2.7 m/s, and hull and light point where it goes, within 15 degrees. The old one stalled and went through three towers. The score is composed at its real length instead of being stretched threefold. [check_arrival.py](../director/check_arrival.py) and the sound tests check it. To do: the owner's word on the film
- [x] The whale's far flipper hung loose under her belly at 0:04. It is attached now, looked at in stills
- [~] **"Would you kindly" under the title**, from the owner's own animation. It begins when the sign is wholly out of the water and still, and stands above the waves with it. To do: the owner's word on it in motion
- [x] [AGENTS.md](../AGENTS.md) and `.claude/CLAUDE.md`: one set of rules for all coding agents
- [x] A complete fast run on `main` with all of this: [run 52225934171](https://github.com/shelbeeely/Second-Sea/actions/runs/52225934171) of `38aaee2`, all 36 parts and all tests, 56 minutes. 4,279 frames, stereo and 5.1, −16.0 LUFS, peak −1.5 dBFS. No jump between frames but the two cuts, the flash from eye to lamp and the lightning. Sent to the owner

### City reconstruction

- [x] Reproduce run #117’s delivery test failures and verify the four corrected tests with the extended fast settings. See [review log](REVIEW_LOG.md).

**Gameplay review for every visual pass** — Run `python3 director/compare_arrival.py /path/to/36692.mp4 --width 320` with the local assets. Inspect the affected timestamps against the capture, log remaining differences and review the corresponding wide shot. Use `--motion` for timing changes. Keep the footage and comparison images local.

See the [district settings, assumptions and repeatable review](CITY_REBUILD.md).

- [x] Append the 14-second Welcome Center ascent to both views and skip the loading card. Check the lamp timing, terminal pose and hull clearance.
- [ ] Refine the platform railings, wet wall texture, lamp glare and final light change against 5:55–6:09 in the capture.
- [x] Synchronize the wide and passenger views across boarding, projection, city and docking. Share audio and PixelVFR cues.
- [ ] Review the wide launch path for clearance, readability and pacing at full resolution.
- [x] Restore the 71-second passenger lead-in and preserve exterior timing. See [passenger timing](DELIVERY.md#passenger-timing).
- [x] Refine the cabin, lever, shaft numbers and projector transitions against the capture.
- [ ] Review the passenger's motion at full rate and its sound through docking.
- [x] Compare 41 passenger keys with the supplied gameplay and log differences in [Review Log](REVIEW_LOG.md).
- [x] Review the rock reveal, taller glazed bridge, theater parapet, walking figure and dock lighting against 16 footage timestamps and four wide views.
- [~] Match the opening silhouette, theater lettering and lock framing. Check path continuity at the rock and parapet in motion, including hull fittings.
- [ ] Watch the complete Actions movie and check the sound against the ride.
- [x] Build the first stepped tower group and glazed crossing along the shared route.
- [x] Check the 1,735 sampled hull positions against the new arcade and towers with [check_district.py](../director/check_district.py).
- [x] Frame the ride with the cabin's hatch, and check the bare view for comparison with [check_port.py](../director/check_port.py).
- [x] Review sign bearings at 42 and 47 s and test all four sign envelopes against the ride.
- [x] Seat four sign trusses on independent piers and verify their bounds at two elevations with [mounts.cpp](../tests/mounts.cpp).
- [x] Clear both side captions at 68 s with the local entrance mesh.
- [x] Frame the walkway with towers, add curved supports and check the Bella Mia’s marquee against the hull path.
- [x] Compare five approach frames from 36692.mp4 with the revised 28-bay walkway and check hull clearance.
- [x] Trace gallery backlight through the glazing and compare the approach at 26, 28, 31, 33 and 35 s.
- [x] Add individually lit theater windows and a vertical HOTEL blade above Bella Mia’s.
- [x] Give the walkway a smaller Bella Mia’s wall sign independent of the hotel mast.
- [x] Reduce the walking figure, add Collection, Fine Art and two lower storefronts, and reduce short-range haze.
- [x] Refine Collection yaw and inspect its lettering at 1920 × 816 at 42 seconds.
- [x] Check the turn timing at 45–47 s and clear supports from Fleet Hall and smaller storefront lettering at 42 s.
- [x] Check the revised 51–56 s passenger aim and lens against five gameplay keys and inspect the wide camera at six times.
- [~] Match the station reveal at 54 s. The approach rings have been resized. The first still reads slightly large at 54 s. Collection clears the approach but sits too far left at 45 s. Check against local sign assets when available.
- [x] Benchmark the [geometry and draft previews](DIRECTOR.md#fast-city-previews) and inspect the ride with the district signs hidden.
- [x] Keep the illuminated collar visible at 64 s and verify the crossing time and hull gap at 120 Hz.
- [x] Build the illuminated double door, sliding coffee advertisement and stepped brass trim. Compare five passenger frames from 65–69 s, the motion and six wide frames.
- [x] Fit the supplied Telekinesis artwork to the moving panel, check the procedural fallback and compare the lit approach at 65–69 s with depth-tested bubbles.
- [ ] Compare dock surface wear, bubbles, lettering and lamp glare at delivery resolution. Refine the last poster crop.
- [~] Refine the entrance. Check collar depth, the illuminated inscription and docking artwork with and without local assets.
- [~] Tune distance haze and searchlight output. Check the light in motion at delivery resolution.
- [x] Delay station illumination until the approach. Verify the off, ramp and full states in [check_lighting.py](../director/check_lighting.py).
- [~] Refine the statue lighting at 22.7 s. Side lighting and beam metering are in place. Check the narrower fill on the arms and compare the face with the reference at delivery resolution.
- [x] Connect 21 arrival towers with 22 additional spans. Check connectivity and hull bounds in `director/check_district.py`.
- [x] Review the crossing, eastern towers and theater from [four repeatable freecam views](../shots/district-review.jsonl).
- [~] Map the legacy tube network and tower footprints outside the arrival district.
- [ ] Check span-to-span and span-to-building intersections and inspect the ends of each crossing. Check pier intersections with the streets and resolve the Fleet Hall and Neptune’s Bounty overlap from the low inspection view.
- [x] Check 120 Hz hull clearance against the procedural station mesh and rings with [check_station.py](../director/check_station.py).
- [ ] Extend clearance checks to exact sign support meshes, legacy streets, imported letters and hull fittings.
- [ ] Review a continuous full-resolution pass for window shimmer, beam clipping, depth separation and the apparent size of the craft.

**City director**

- [x] Fit the local [Lighthouse entrance lettering](DIRECTOR.md#lighthouse-entrance) to the final ring and exercise its procedural fallback in `make test-director-film`.

- [x] Add the [long ride](DIRECTOR.md#the-films-own-ride) and check frame boundaries in [check_arrival.py](../director/check_arrival.py).
- [ ] Review the film at delivery resolution and retime individual sound cues of the ride.

- [x] Add [distance-based exterior detail](DIRECTOR.md#exterior-detail) to procedural stepped towers and exercise the [HOTEL approach](../shots/facade.json) in the production tests.
- [x] Match paired window proportions to the hotel pass and expose floor pitch in [the director shot](../shots/facade.json).
- [ ] Verify absolute floor, walkway and utility dimensions against a known-size reference.

- [x] Exercise the [bathysphere mount](../shots/bathysphere.json), track and follow overrides, scene reflections, whale picks and the [eye-to-lamp match](../shots/match.json) in [the production tests](../director/check_film.py).

- [x] Use the production renderer for director shots. Compare neutral framing to all five trailer shots and exercise both 3D city views with `make test-director-film`.
- [ ] Review the city camera against authored foreground layers over the full descent. Check alignment of the whales, lock and bathysphere.

- [x] Native CLI, JSON shots, procedural exterior layout, shared meshes, hierarchical LOD, occlusion and streaming verified by `make test-director`. See the [director guide](DIRECTOR.md).
- [ ] Check interactive navigation on a desktop display and review LOD switches on a representative flight.
- [ ] Verify scale and orientation with local BioShock building exports. The automated fixture uses generated geometry.

**Film**

- [x] Keep the opening on the wreck and city through frame 251. The later city whales retain their routes.
- [x] One scale for everything, ten units to a metre: arches, signs, whales, diver, crabs
- [x] The city inside the crater: rim all round, one crevice, the Olympian platform
- [x] The lighthouse straight out of open water on its shaft: square terrace, landing steps, air intakes (the mirrors came off again on the owner's word)
- [x] The foot of the lighthouse as the owner described it: steps out of the sea, copper door, two chromium men who carry the lintel, WELCOME TO RAPTURE in metal, launches tied up behind. On `main` since `d61df8f`
- [x] The lighthouse after the owner's ink drawing, entrance pictures and poster: harder taper, stone ribs, bronze lattice, gilded doors, two broad beams. Mirrors removed. On `main` since `d61df8f`, fast film drawn ([run 51729876519](https://github.com/shelbeeely/Second-Sea/actions/runs/51729876519))
- [x] The North Atlantic in winter (by night again since 2026-12-28): spray, breakers, ice, icebergs (one knocks against the tower) (ships removed for the crash opening)
- [x] All checks run on the new geometry, and a fast film drawn with them: [run 51703823953](https://github.com/shelbeeely/Second-Sea/actions/runs/51703823953) of `9d3827a`, 1,512 frames, −16.0 LUFS, peak −1.6 dBFS
- [x] The other documents brought up to date with all of this
- [x] The owner has seen all of that in a fast film and said yes: reviewed revision `88640cd` on 2026-12-25

**Samsung 55" Crystal UHD and the soundbar: not finished**

- [x] Glow of the city, lightning bolts, thunder (units 1, 3, 5). On `main`
- [x] Sound mix for the soundbar (unit 10): merged on the working branch, tested, not yet heard on the soundbar
- [~] Brightness and colour scene by scene in HDR (unit 7): built, to be finished on the new order
- [~] Air and haze, motion (units 4, 6): built, tests to come
- [~] Native 60 fps director sampling and Pixel60. Validate the complete render on hardware.
- [~] The files for the USB stick, 24 and 60 fps (unit 12): begun
- [ ] Short test clip for the television, seen by the owner
- [ ] Full 24 and 60 fps versions, when the owner asks for them

**Pixel 10**

- [x] Encoding, black picture and missing frames at the end put right, tested on a clip. On `main`
- [~] `pixel24` in under two hours: small parts from a queue, no separate stills, a second try for parts that land on a slow machine. Built and simulated; a full run is to show it
- [~] Phone picture and phone sound (units 9, 11): built, to be joined with what is on `main`
- [ ] True 60 fps and brightness scene by scene in place of the present shortcuts
- [ ] `pixel60` through the same small parts and queue, tested on a clip
- [ ] A full `pixel24` render that passes. None of the three Pixel versions has ever finished a run

## 1. Creative and production foundation

- [x] Establish Rapture-era creative direction and acceptance criteria for the trailer.
- [x] Align the trailer production documents with the V2 direction.
- [x] Preserve the previous master as a comparison baseline.
- [ ] Complete a fresh end-to-end repository audit against the V2 brief.
- [ ] Resolve every documentation/code mismatch found in that audit.

## 2. Trailer logo and key art

- [x] Choose the logo. The owner supplied it on 2026-12-22 ([OWNER-01](ASSET_REGISTER.md)).
- [x] Build it into shot 04 from its own outlines and formulas (`src/sign.h`, `src/title.h`, `tests/sign.cpp`).
- [ ] Owner confirms where the image that the outlines were traced from came from.
- [ ] Owner approves how the sign is staged.
- [ ] Develop poster/key-art composition centred on the lighthouse and mother/calf.
- [ ] Approve scalable logo variants (transparent, one-colour, stacked and small-size).

## 3. Trailer typography

No typeface is on screen now: the title is the owner's logo, and the line under it was removed at the owner's request. The finished items below describe the font it used.

- [x] Research candidate Art Deco / Streamline Moderne typefaces.
- [x] Verify the exact font license permits the intended use and redistribution.
- [x] Select and pin the font file, source, version, license text and SHA-256.
- [x] Add deterministic font rendering. Removed again with the line it set.
- [x] Replace the legacy stroke/Bezier title in the production render path.
- [ ] Produce title proofs at delivery size and review spacing, hierarchy, legibility and safe areas.
- [x] Verify required glyph coverage and that no system-font fallback occurs.

## 4. Trailer score and sound design

- [x] Replace the legacy harmonic progression with the V2 composition prototype.
- [x] Introduce the first muted-brass / tuned-metal and low-string / bowed-brass patches.
- [x] Build distinct mother-whale and calf vocal timbres and envelopes.
- [x] Design environmental ocean, storm, lighthouse mechanism and Rapture transit-lock sound with spatial perspective and motion.
- [x] Cue and orchestrate the full score against all eight shots.
- [x] Render stereo WAV and machine-readable cue/event data.
- [x] Replace the cheerful tune of the way down, at the owner's request of 2026-12-23 ([score map](SCORE_MAP_V2.md)).
- [ ] Replace the lighthouse's sounds with thunder that follows real bolts, at the owner's request of 2026-12-24. Tick it with the run that passes.
- [ ] Let sounds move with the picture, and let the bathysphere and the lock ring like metal. Tick it with the run that passes.
- [ ] Owner hears the storm and the whale singing alone, and decides.
- [ ] Compare old and new score on identical picture ranges.
- [ ] Inspect waveform, spectrum, clipping, loudness and transitions.
- [ ] Listen on headphones and ordinary speakers; record review notes and revisions.
- [ ] Approve the final mix only after the listening review.

## 5. Trailer picture and sequence

- [ ] Build the [Persephone cavern](RAPTURE_MAP.md#persephone-and-the-luminescent-biomass) beneath Fontaine Futuristics. Check in section that the prison hangs over open water with bedrock above it.
- [ ] Compare the prison, headquarters and approach views. Check full cavern illumination at Persephone. At Fontaine Futuristics, match [REF-22](ASSET_REGISTER.md) with bright cyan flanks, pale vertical folds and a readable dark skyline. Keep the source itself hidden on approach.
- [ ] Review the high-angle city reveal against [REF-23](ASSET_REGISTER.md) at 5.7–6.4 s. At thumbnail size, check for separate dark foreground silhouettes, luminous gaps between towers and a warm focal point.


- [x] Render representative proof frames for all eight shots at delivery aspect ratio.
- [ ] Review lighthouse silhouette, Fresnel lens, materials, weather and lighting.
- [ ] Review whale anatomy, motion, water interaction and mother/calf readability.
- [ ] Review camera continuity, shot transitions, scale and visual hierarchy.
- [ ] Review the bathysphere / Rapture transit entrance reveal for physical readability.
- [ ] Correct defects and regenerate the affected proofs.
- [x] Rebuild the tower, guardian and globe after the owner's pictures of the game's lighthouse.
- [x] Rebuild the whale to the species of the owner's reference model.
- [x] Take the bottle out again, with its room, its badge and its sound (owner's request of 2026-12-28).
- [x] Play out the bathysphere's way down in shot 04, from outside. It swims free: the track and the bridges are gone, at the owner's request.
- [x] Lay the city out after the owner's map, on a volcanic seamount ([plan](RAPTURE_MAP.md)).
- [x] Begin the way down at the dock in the lighthouse and end it at the arches of the Bathysphere Station.
- [ ] Owner approves the way down, its length and its music.
- [ ] Review rain, spray, tower silhouette and the wide lightning strikes.
- [x] Rebuild the city to the owner's description of 2026-12-24: volcano, abyss, lava, three miles to a side, houses up to just under the surface, the lighthouse as its air intake ([plan](RAPTURE_MAP.md#the-city-as-a-whole)).
- [ ] Review the city-to-storm cut at 24 and 60 fps.
- [ ] Owner decides about the glow, the storm and the new city.
- [ ] Owner approves the tower, the whale and the ending.
- [ ] Complete a full-sequence human review; record findings in the Review Log.

## 6. Pixel 10 cinematic delivery

- [x] Add a native 2424 × 1080 renderer canvas that expands vertical field rather than stretching or cropping.
- [x] Add Pixel-specific 24 fps and 60 fps delivery presets and distributed render parts.
- [x] Add dedicated phone-speaker compensation and a separate headphone stereo track.
- [x] Add HEVC Main 10 / HDR10 PQ encoding with BT.2020 signalling and mastering-display metadata.
- [x] Separate regressions from movie validation and check automatic and manual test selection locally.
- [ ] Confirm packaging with **Run full tests** off and on in Actions.
- [x] Add native PixelVFR cadence schedules and verify 24/60/120 fps timestamps in a short HDR encode.
- [x] Verify direct lossless-to-HDR10 delivery with one compensated FLAC track on a short two-part passenger clip.
- [ ] Inspect fine edges and lettering at the reduced PixelVFR render width.
- [ ] Verify full PixelVFR delivery, 120 fps playback and power use on Pixel 10.
- [ ] Pass the complete GitHub Actions Pixel 24 fps render, encode and validation.
- [ ] Pass the complete GitHub Actions native Pixel60 render and HDR validation.
- [ ] Inspect actual encoded luminance, colour metadata, frame count, audio layout and synchronization.
- [ ] Play both files on the physical Pixel 10 in VLC and verify HDR presentation.
- [ ] Listen to the phone-speaker mix and the headphone mix on the Pixel 10.
- [ ] Test the AAC 5.1 track with Pixel Buds Spatial Audio and head tracking.
- [ ] Decide whether HDR10+ dynamic metadata is worth adding after HDR10 playback is confirmed.
- [ ] Render and review the separate 120 fps water experiment.

## 7. Trailer technical verification and delivery

- [ ] Run the complete automated test suite on the cut with the storm: `TODO(measure)`, the run. The cut before passed in [run 51478010905](https://github.com/shelbeeely/Second-Sea/actions/runs/51478010905).
- [ ] Generate a fresh proof package and inspect its images, audio and cue data.
- [ ] Confirm a movie of this cut decodes to exactly 4,279 frames at 24 fps ([Review Log](REVIEW_LOG.md)).
- [x] Mix for 5.1 and build the files for a home cinema, tested.
- [ ] Hear the surround files on a real 5.1 system.
- [x] Put stereo and 5.1 into every film, for the viewer to choose, tested.
- [ ] Hear it on a Pixel phone with Pixel Buds 2a, and with Pro or Pro 2 and head tracking.
- [ ] Render `all`, the eight files, when the owner asks for it.
- [ ] Render the test clips, `tv-test` and `pixel-test`, and check every value in them ([presets](DELIVERY.md#versions-for-a-samsung-tv-and-a-pixel-10)).
- [ ] Owner plays the TV clip on the Samsung with the soundbar: which tracks can be heard, at 24 and at 60 fps, and whether HDR10+ makes a difference.
- [ ] Owner plays the Pixel clip in VLC: whether HDR stays HDR, the passage with and without speaker compensation, and the water at 120 fps.
- [ ] Render `tv24`, `tv60` and `archive`, each only when the owner asks for it.
- [ ] Pixel `pixel24` and `pixel60` are implemented; run and device approval are tracked in section 8.
- [ ] Download the archive master before GitHub deletes it after 30 days.
- [x] Confirm 1920 × 816 delivery dimensions and stereo 48 kHz audio.
- [ ] Verify frame hashes, audio/video synchronization, archive contents and checksums.
- [ ] Render a new full master only after creative proof gates pass.
- [ ] Watch and listen to the complete master; document final approval.
- [ ] Archive the approved trailer, review materials, tool versions and checksums.

## 8. Release gate

- [x] The disclaimer is in the README, the video file, the download package and the inspector, and a test checks the wording.
- [ ] Every page that shows the film carries the disclaimer, and monetization is off on each platform.
- [ ] Typography is licensed, integrated, deterministic and approved.
- [ ] All shots pass human visual review.
- [ ] Score and sound design pass A/B and listening review.
- [ ] Automated technical verification passes on the exact release commit.
- [ ] Final trailer master and delivery package are independently inspected.
- [ ] Review Log records creative and technical release approval.

**Do not call the trailer complete until every release-gate item above is checked.** A successful CI run or render is technical evidence, not creative approval.
