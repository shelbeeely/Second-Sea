# Rules for coding agents

The Second Sea is a trailer drawn by its own C++ ray tracer, with a score written in NumPy. Read this first. It
says what is current and what the owner has settled. If a document says otherwise, this file and the code are right:
correct the document in the same commit.

## One Rapture

**Every POV observes the same physical world.** Read [One Rapture](docs/ONE_RAPTURE.md) before changing geometry, cameras, timing or rendering. This is an owner decision and applies even where the current code falls short.

- The split-level shot looks down at the very city the bathysphere enters. The lighthouse, shaft, route, Welcome Center exterior and rooms, and Medical Pavilion share one placement and scale.
- At a given story instant, switching Wide, Jack, Follow or Free changes the camera only. Keep the same buildings, vehicle, events and simulation state. Never build a second skyline or move a landmark for a shot.
- Fix conflicts in the shared world. Preserve landmark positions and connections at every level of detail. Report preview and production evidence separately.

## The film

There is **one film with one length: 4,279 frames, 178.29 s, 24 fps.** Three cameras share this timeline. No shorter edit or bottle.

| Camera | What it is |
|---|---|
| `extended` | Always from outside. We watch Jack in the water and on the steps, then the bathysphere from afar. The default |
| `jack` | Only his own eyes, on the bone of his head, with his own body under them and its shadows (owner, 2026-12-29): in the water, the swim and the steps, over the sill into the cabin at 0:21 (made after the owner's gameplay video 36692.mp4), the lever, and on one knee at its wide low window, then the tail breaking into the tunnel he stands in, and at rest through the glass of the next one. Until 2026-12-28 it was called `bathysphere` |
| `follow` | Always from behind: Jack in the water, on the steps and at the door of the craft, then the bathysphere from the shaft to the ring of the port, where the lens stays outside, then Jack in the tunnel |

| Frames | Time | What |
|---|---|---|
| 0–143 | 0:00 | Out of the dark: Jack in the flooded, torn cabin of DF-0301 before the burning water, after the trailer of the rebuilt BioShock (owner, 2026-12-30). It slides away from round him, he turns over, and by 0:04 the city is under him. He rises |
| 144–251 | 0:06 | He is up, his hand out of the water: the burning wreck in the storm, the lighthouse behind it. "Would you kindly" is written over it at once, the same in all three films. With `SECOND_SEA_TITLE=sign` SECOND SEA rises out of the swell first |
| 252–503 | 0:10.5 | Three lightning strikes over the lighthouse. Jack swims to it, climbs the steps and stands at the door |
| 504–2207 | 0:21 | 71 seconds: the wait at the lighthouse, or the cabin and the shaft with those who go along |
| 2208–3942 | 1:32 | The ride. |
| 3943–4278 | 2:44 | The lift to the Welcome Center. The tail of DF-0301 strikes the glass tunnel beside it (2:50.6), and once Jack has gone by it slides off and comes to rest on the rocks by Adonis, the same night for all three cameras (owner, 2026-12-29). Black |

A movie of 63 or 143 seconds, or one that opens on the lighthouse, is an old render. Do not judge the film by it.

## Settled by the owner. Do not undo

- **Everything in the film looks like a stylised photoreal** (owner, 2026-12-30: "I want everything in second sea to look like a stylized photoreal", "close to photo real"). Light, water, fire, stone, skin and cloth behave as they do before a real lens; the style is in colour, light and framing. What looks painted on, flat, made of plastic or drawn with a formula is a fault. Hold a still beside a photograph or the trailer of the rebuilt BioShock before you call it done.
- One timeline, three selectable cameras, the full wait. What we see from inside the bathysphere is Jack's view.
- Each film keeps **one point of view from the first frame to the last** (2026-12-28). Jack: only his eyes. Follow: always from behind. Wide: always outside. No borrowed shots.
  All three show Jack under water and his swim to the lighthouse.
- Jack has one required 69-joint rig throughout the film. Motion clips may differ, but every POV uses its mesh and skin sampler. No fallback body or hand implementation, no missing-asset bypass.
- Jack's own lens is on the bone of his head, not on a stand (2026-12-29). He sees of himself what a man sees with his own eyes: all but his head. When he looks down there are his chest, legs and boots, and the shadows he throws, which every camera sees.
- Everything to scale and in proportion: 10 units are 1 metre.
- No bottle, no mirrors on the lighthouse, no track or bridges, no whale out of the water, no small print on the picture.
- The lighthouse stands on a small, rocky island, tower and stairs both, and the stairs go on down into the water (2026-12-30). The lowest steps and the rock under them are always covered: it had stood too far out of the sea (2026-12-31; `Ocean::shoal`). No land besides. So far only the stairs have their rock: [the rest](docs/LIGHTHOUSE.md#the-island) is Codex's to build.
- It is night, moonlit, with a rough sea, burning fuel, smoke, ice, and haze round the tower.
- The surface looks like the owner's painting 37192 in every shot of it: dark teal storm clouds, pale vapour behind a black tower,
  violet bolts, rain. The storm stays over the wide shot. The moon only comes through the cloud.
- The lamp throws two broad fans, by night too, and its entrance is the one of the owner’s pictures.
- What is heard is heard from where the POV is (2026-12-30). The storm goes on in the world from the first frame to the last; how much of it is heard depends on the place: all of it in the open, little in the tower, next to nothing in the cabin.
- Debris is made of bodies. It strikes Jack, the wreck and other debris and goes through nothing, and it is under water too, as in the owner's clip 5feaa0e6 (2026-12-30): torn sheets of the hull, a panel, ribs, an engine, seats, cases. All three films show the same pieces. The sea is covered as a 707 would cover it, with everything the passengers had, as in the clip 37243; a necklace loses its pearls, and an engine cuts down through the water (2026-12-31).
- The fires are the fuel of the plane: a liquid that lies on the water, is mixed into it and burns where it is thick enough, worked out as a liquid and as fire (2026-12-30). It is kerosene, Jet A-1, of which the 707 carries 71,200 litres: a pool burns down 3 mm a minute, with flames as high as the pool is wide and much black smoke. Its colour is that of hot soot, not a painted orange, and it is held beside real burning jet fuel (REF-27 in the [register](docs/ASSET_REGISTER.md)). The slick has one place for all cameras, and the current takes it and the tail past the lighthouse.
- One night and one world: each cut is another point of view in it. The wreck of DF-0301 burns by the lighthouse, and its tail goes from the surface past the city to the tunnel and to the rocks. Every camera shows it.
- DF-0301 is a Boeing 707 to scale, in the blue and yellow of Apollo Airways.
- Hold Rapture through frame 143, the wreck through 251. Cut to the wide storm at 252. From outside each picture then holds still (2026-12-31: the pan by the lighthouse "isn't needed", "cut out the dead space"): tower and burning tail together, at 344 a cut to the steps, at 504 a cut to the whole city under the water line, there at once. No whale or beacon close-up in the opening. Keep the mother and calf in the city.
- The squid is a whole giant squid that swirls away. It does not pop in or out.
- The bathysphere and its light point where it is going. Whatever swims, swims in real time.
- The slides of the projector are the owner's: the private stills where they are at hand, the skyline graphics where not. Do not draw others.
- The film begins in the cabin of the plane, as that trailer does ("Jack is also in the cabin of the plane. Match the trailer", 2026-12-30): seats with the passengers still strapped into them, what they had with them, the burning surface past the torn end, Jack dark before it, then the city. He, the cabin and the pieces are in one place for all three films.
- Jack is under water first and then comes up, never the other way round (2026-12-29: "His hand is above the water after he's under it. It's when he has surfaced").
- From outside he is seen coming up from farther back: 5 m behind the lens of the other two and half a metre higher, so that the tail stands whole in its fire and he is small before it ("Farther", 2026-12-30; `Storm::BACK` and `UP` in `src/crash.h`). With the sign it stays where it was.
- The title comes as soon as he is up, at 0:06.8, in all three films, and nowhere else. By default it is "Would you kindly" alone. SECOND SEA over it is a choice, `SECOND_SEA_TITLE=sign` or `title` in the render workflow (2026-12-29).
- The words are the owner's own animation, `shots/stacked.gif`: “Would” over “you”, then “kindly”, and the lighthouse stands in the gap (2026-12-29). Under the sign it is `shots/tagline.gif`, side by side. That starts when the sign is out of the water and still, and is itself clear of the waves.
- No GPU for now. No render and no tests on a push, only for a release or by hand. Fast renders by default. `tv*`, `pixel*`, `archive` and `all` only when the owner asks for them.

## Two clocks: the usual way to break it

- **The clock of the story** (`Cut::t`, `sourceFrame`) decides what the scene shows. During the ride it creeps, at 0.06
  to 0.5 of real speed. `EDIT` in `src/core.h`, `film.py` and `score.py` and the keys in `shots/arrival.json` place it.
- **The time that passes**: `Cut::now` and `Cut::ride`, the seconds since the ride began. Anything that moves by itself
  (animals, water, other craft, drips) takes this one, or it runs in slow motion.
- The director's time is 0 at frame 2208, and the raw frames of `build/director` begin at -1596.
- `score.py` composes in the film's own time, with `film_time`, `on_clock` and `aboard`. Nothing is stretched afterwards.

## Where things are

| What | Where |
|---|---|
| Times, lens and light of each shot | `src/cut.h` |
| Whales, city, lighthouse with its islet (`World::isle`), title, tagline | `src/cetacean.h`, `src/rapture.h` and `src/sights.h`, `src/model.h`, `src/title.h`, `src/tagline.h` |
| Flight DF-0301: tail, fall, tunnel, resting place; the bay it breaks, as bodies that fall and strike; its fires by the lighthouse; the opening | `src/flight.h`, `src/breach.h`, `src/wreck.h`, `src/crash.h`; times and views under `production.ride.flight` in `shots/arrival.json` |
| Jack's swim and the steps, one path for three cameras, and what he sees of it himself (`Swim::Own`); the wide lens for it is in `src/cut.h` | `src/swim.h` |
| The sea: the short waves of the wind and where they break, worked out from the time alone (`Chop`); the swell under them (`Ocean`), which is lower and stands higher round the island (`shoal`, `PILE`); how it all looks (`Plate::water`) | `src/chop.h`, `src/plate.h`, `src/sea.h` |
| The storm clouds, as one body of air in metres round the lighthouse, and what light does in them (`Cloud`); how a lens sees them, and the bolts that light them (`Plate::sky`, `strikes`); where the moon stands (`moonwards`) | `src/volume.h`, `src/sky.h`, `src/storm.h`; `tests/clouds.cpp` |
| What the lamp and the fires do in the wet air: the two beams, which stand in the world and end at what is solid, and the glow round the flames (`Wet`, `Plate::shaft`, `Plate::aglow`) | `src/air.h`; `tests/light.cpp` |
| The rain on the sea: each drop with its place and moment in the world, its ring in the waves (`Patter`) and its splash (`Plate::patter`) | `src/patter.h`, `src/weather.h`; `tests/water.cpp` |
| What is under water, seen through the waves and bent by them: Jack, the steps, ice, wreck (`Plate::dip`, `sunk`), and the white seam where they come out of it (`seam`); the water round him, its foam, his wake and the small waves he stirs up (`Skirt`, `Ocean::Lap`); the swell that carries him by the wreck (`Ocean::Heave`) | `src/dip.h`, `src/plate.h` |
| The fuel on the water as a liquid, and its flames and smoke in three dimensions, the smoke in a box of its own 170 m long (`ALOFT`), worked out once into `build/cache/fuel.bin` by the bake (four minutes, 377 MB) | `src/fuel.h`; `tests/fuel.cpp` |
| Where the slick and the tail lie and how they drift (`Slick::PLACES`, `drift`), how they are drawn for every camera (`Plate::burn`, `Plate::wreck`), and their light on all that is solid (`Fires`) | `src/slick.h`, `src/wreck.h` |
| The beginning: where he, the cabin and the lenses are, and his one pose (`src/plunge.h`); the cabin with its seats, the passengers in them and their things; how it all looks under the burning water, from inside and from the water line | `src/plunge.h`, `src/fuselage.h`, `src/passengers.h` (poses: `python3 -m director.passengers`, a second), `src/luggage.h`, `src/under.h` |
| The light in the water of the city, from its own lamps, signs and windows, asked once into `build/cache/aura.bin` by the bake (`Aura`; 20 seconds, 18 MB; count `MADE` up when you change how bright the city is), and the searchlights, which stand on roofs and at the feet of towers and throw shadows (`Searchlights`) | `src/aura.h`, `src/lamplight.h`, `src/searchlight.h`, used by `Murk` in `src/abyss.h`; `tests/beams.cpp` |
| The camera that may take the picture (owner, 2026-12-31: "Can our POV optionally simulate actual cameras?", "Actual lens and such", "Depth of field"): off unless `SECOND_SEA_CAMERA=65mm`, for each of the three films. It changes how the picture is taken, never the world, and off it changes no byte. The film in it is a negative and a print | `src/glass.h` (the lenses), `src/camera.h`, `src/film.h` (`develop`), `Plate::take`, `Room::take`; `tests/lens.cpp` |
| Cameras of today (owner, 2027-01-01: "Simulate some more modern cameras too"): off unless `SECOND_SEA_CAMERA=alexa65`, `alexa35` or `action`, for each of the three films. Lenses of published patents, a sensor that counts light, the maker's curve | `src/modern.h` (the lenses), `src/sensor.h` (`develop`), `src/camera.h` (`Cine`); `tests/sensor.cpp` |
| A Bolex H16 of 1951-52 with Kodachrome, 4:3 (owner, 2027-01-01: "a physically inspired vintage camera profile", "actual film frames", "with everything around the picture"; no excessive scratches, sepia or artificial ageing): off unless `SECOND_SEA_CAMERA=bolex`, for each of the three films. Where each take aims, how far it is focused and when iris and focus are put right: `takes` and `turns`. `SECOND_SEA_STRIP=1` hands over the whole piece of film with its sound on it, and `reel.py` reads that back | `src/bolex.h` (camera, `Gate`), `src/kodachrome.h` and `src/film.h` (what the film makes of light), `src/strip.h` (the piece of film); [how to ask](docs/DELIVERY.md#the-film-on-16-mm-kodachrome); `tests/bolex.cpp`, `tests/test_reel.py` |
| Jack's own eyes instead of a lens (owner: "For jack's pov can we emulate real human vision?"): off unless `SECOND_SEA_CAMERA=eye`, and only in his film. Light strays in the eye, the pupil opens in the dark, rods take colour away. The words are painted over it and stay as they are | `src/eye.h`, `Plate::take`, `Plate::glare`, `Room::take`; `tests/eye.cpp` |
| What goes down round Jack at the beginning, as bodies that strike him, the cabin section and one another | `src/debris.h`, on the solver that the tunnel uses too, `src/bodies.h`; `tests/debris.cpp` |
| The engine that tears off a piece of the wing over him and cuts down past him, with its air (`Below::milk`, `air`), and the necklace that loses its pearls | `src/engine.h`, `src/necklace.h`, `src/under.h`; when it tears: `Debris::SWINGS`, `TEARS`, and `ENGINE` in `score.py` |
| The wreckage on the water: 2,931 pieces in one place for all cameras, with what the passengers had, drifting with the slick from the crash until long after; what it is made of, near and far | `src/flotsam.h`, `src/patina.h`; Jack's way through it: `src/way.h` |
| Fish, the basking shark and jellyfish: how each kind is made and moves (`src/fauna.h`), where the schools go and how each fish steers by its neighbours, the walls and those that hunt it, worked out once into `build/cache/shoal.bin` by the bake (half a minute, 60 MB; count `MADE` up when you change it), where the jellyfish drift (`src/shoal.h`), and how they stand before a lens and make way for the bathyspheres and whales (`src/life.h`) | drawn in the city by `Plate::addSkyline`; `tests/shoal.cpp` |
| How stone, and old metal over the water, look from nearer and nearer: four layers, each finer, by what a pixel covers | `src/stone.h`; `tests/lighthouse.cpp` |
| Bubbles: how fast air rises, everywhere in the film | `src/bubble.h` |
| What he is made of, in every shot: the owner's two maps (`Jack::Rig::Diffuse`), and how wet and how shiny (`Jack::Rig::dress`) | `src/jack.h`; packed with `director/jack_texture.py` |
| The skin of the bathysphere, for every camera: plates, rivets, verdigris | `src/hull.h` |
| Ten more people on Jack's rig, five men and five women of the fifties with their hair, cloth that moves and eyes that see. **Not in the film yet** | [docs/WARDROBE.md](docs/WARDROBE.md); `director/wardrobe.py`, `director/hands.py` (their hands, CC BY-SA 4.0), `src/wardrobe.h`, `src/cloth.h`, `src/fabric.h`; each outfit a second time, torn and bloody as splicers wear it, on the same unchanged people: `src/splicer.h`; 35 masks, hats, wigs and props that any of them can wear: `director/accessories.py`, `src/things.h`; to look at them, `make fitting`; `make check-wardrobe` |
| What his body does there, in the cabin (`board`) and in the tunnel, hands and boots on the stone, and his clothes as cloth on that body; packed with `python3 -m director.dress_jack` (three minutes) | `director/act_jack.py`, `director/dress_jack.py`; sampled by `src/jack.h` |
| Ride: the one route of the craft (`film`), its keys at the lock and the station, squid | `shots/arrival.json`, under `production.ride` |
| The passenger's cabin with Jack in it (`Room::jack`, `Room::eyes`), shaft, projector and landing; the shaft from behind the craft (`Boarding::follow`) | `director/cabin.hpp`, `boarding.hpp`, `ascent.hpp` |
| Ryan's film in the projector of the cabin, as a film on 16 mm after the owner's capture 37368 ("This film", "Have a reel"): its pictures, the empty ones between them, dust, and the piece of film itself with its sound (`build/director shots/arrival.json reel FIRST END WIDTH`) | `director/feature.hpp`, `director/import_projector.py`; `tests/test_reel.py` |
| Camera and craft of the ride | `director/main.cpp`, `director/production.hpp`. The lens that follows: `production.ride.follow` in `shots/arrival.json` |
| Sound, and from where each film hears it (`Ear`) | `score.py`, `acoustics.py`, `director/acoustics.hpp`; [how](docs/ACOUSTICS.md) |
| Several agents at once: who is at work, the way to `main` | `agents.py`, `.claude/settings.json`, `.codex/config.toml`, `.githooks/pre-push`; `tests/test_agents.py` |
| Render parts, formats, checks of a movie | `deliver.py`, `.github/workflows/render.yml` |
| Why it is as it is | `docs/STORYBOARD.md`, `docs/VISUAL_BIBLE.md`, `docs/RAPTURE_MAP.md`, `docs/REVIEW_LOG.md` (history, not rules) |
| What is being worked on | `docs/ACTIVE_CHECKLIST.md`, section 0 |

## Build and check

```
pip install -r requirements.txt
python3 assets/unpack.py      # then the three exports in assets/README.md: this is what the film looks like
make bake director            # caches, score, build/renderer, build/director
python3 -m director.trailer   # again after every change of shots/arrival.json, or the old route is drawn
make -j4 test                 # everything in tests/
make test-director-film       # and director/check_world.py, check_one_world.py, check_berth.py, check_arrival.py, check_follow.py, check_district.py, check_station.py, check_part.py
build/director build/trailer.json raw FIRST END WIDTH > frames.rgb      # X:Y:N after WIDTH: as --part below
build/renderer build/cache WIDTH --crash-pov jack --part X:Y:N FRAME > part.rgb    # only what lies round that place, N times as close
```

- Run the tests with `SECOND_SEA_LIGHTHOUSE` set and `SECOND_SEA_NEON` unset, as CI does. Without the imported tower Jack climbs steps that are not there.
- Do not bake or build while something renders from the same `build/`.
- Look at stills before and after a change of the picture. A test that passes does not show that it looks right.
- Do not loosen the limit of a test to make it pass. Say so in the commit if a limit was wrong.
- A changed route needs `director/check_arrival.py`: calm pace, bow along the way, clear of every tower. It needs `check_follow.py` too: the lens behind it touches nothing and never loses it.
- Nothing in the world may ask which camera looks. `director/check_world.py` puts one free lens in all three films and compares every value.

## Git, and several agents at once

Codex and Claude Code work here at the same time (owner, 2026-12-30). Both read this file. `python3 agents.py` says who changes what and where it would collide; both tools run it by themselves when a session starts.

- `main` is what counts. **One agent, one branch, one folder**: `claude/...` or `codex/...`. Two in one folder share `build/` and spoil each other's renders. On one computer `python3 agents.py start NAME --agent codex` makes a folder beside this one.
- Run `python3 agents.py` before you begin and before you change a file that others may have open. Push your branch with the first change and after every one: only so do the others see it, and cloud sessions vanish.
- **Land with `python3 agents.py land`**, small and often. It merges the newest `main` into your branch, sees that it compiles and pushes both. If somebody was quicker it does so again. Never force, and never push to `main` past work you have not merged.
- If it collides, run `git merge origin/main` and keep what both wanted. Of two words of the owner the later counts. Do not throw out what another did to make yours fit. Look at stills afterwards: a clean merge can still be a wrong picture.
- What a program makes cannot be merged: `assets/*.xz`, `assets/SHA256SUMS`, `shots/*.bin`. See that nobody else has it open, and after a collision take the one on `main` and make yours again.
- Leave the branches, folders and running programs of others alone. If you can only open a pull request, merge `main` into your branch first.
- **A push starts nothing**, neither a render nor the tests (owner, 2026-12-29). Films are drawn when a release is published (`release.yml`: all three cameras, with the full tests) or by hand (`render.yml`), when the owner wants to see one. So run the tests that a change touches here, before the push, and the whole suite before a release.
- **If GitHub's billing or spending limit stops the tests, skip testing** (owner, 2026-12-30). Do not wait, try again or hold back a push for it. Say in the commit that it was not tested, and go on.
- Update section 0 of the checklist in the same commit. `[x]` needs evidence. A merge keeps the lines of both sides there, so look for a line that stands twice.
- Branches from 22 to 24 December are old: `screens-*`, `original-cut`, `creative-direction-v2` and the rest. Do not build on them or merge them.
- Only prepared render assets and editable scenes are approved for publication under `assets/`. Keep raw maps, original archives, reference footage, build outputs and unpacked local-assets out of Git.

## House style

Short code and plain English. A comment says why. Keep the notice in `DISCLAIMER.md` with every copy of the film; the
project is unofficial and strictly non-commercial.
