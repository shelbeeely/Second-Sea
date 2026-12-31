# The wardrobe

Ten people of the nineteen-fifties on the one rig the film has (owner, 2026-12-30): "10 1950's outfits, 5 of each gender that fit our human character model" with hairstyles, "cloth sim and photo real textures", one of them in corduroy, "subsurface scattering", "light reactive pupils and more expressive eyes". In the film they are the [passengers of DF-0301](#the-passengers-of-df-0301) (2026-12-31).

| Name | Wears | Hair |
|---|---|---|
| `suit` | Grey herringbone suit, two buttons, white shirt, striped tie, brown shoes | Side part with cream |
| `dinner` | Ivory dinner jacket with a black shawl collar, bow tie, cummerbund | Slicked back |
| `rocker` | Black leather jacket, white tee, turned-up jeans, boots | Pompadour with a duck tail |
| `sport` | Two-tone panel shirt and pleated slacks in brown **corduroy** | Crew cut |
| `worker` | Denim overalls with rolled sleeves, neckerchief, work boots | Red curls |
| `shirtwaist` | Red dress with white dots, full skirt over a petticoat | Page boy |
| `gown` | Green satin evening gown, off the shoulder, long gloves, pearls | French twist |
| `costume` | Pale blue tweed costume with a pencil skirt, gloves, brooch | Italian cut |
| `bobbysoxer` | Yellow sweater, teal circle skirt with a whale on it, saddle shoes | Ponytail with a fringe |
| `capri` | Red gingham shirt tied at the waist, black capri trousers, flats | Bumper roll under a scarf |

## See them

```sh
python3 assets/unpack.py --wardrobe        # the people come with the film; this adds what they can put on
make fitting
build/fitting out.ppm 960 1200 gown pose=travel:7.4 view=.05,.9,8.6,20
build/fitting out.ppm 960 700 capri view=.02,-.05,15.1,.95 light=0:1,1:.02,3:4 film=5     # her pupils as the lamps go down and up
build/fitting out.ppm 800 800 suit view=hand      # or lefthand
make check-wardrobe                        # a minute
```

All the choices are at the top of `src/fitting.cpp`.

## How they are made

- **Cut.** `director/wardrobe.py` cuts each garment as a sheet of cloth on the body (`garments.py`, `tailor.py`), drapes it once and gives it the weights of the bones (`fit.py`). Hair is combed lock by lock in `heads.py`. A woman is the same rig at 93 % with narrower shoulders (`own` in `src/wardrobe.h`).
- **Hands.** "Rigged hand" by Elena FF, CC BY-SA 4.0 (MODEL-02), 28,994 triangles, for him as for her. `director/hands.py` puts it on the bones of the rig: slim for her, for him longer, broader and with thicker fingers. The fingers bend at joints of their own. Of the skin only its light and dark, its blood and the place of the nails are kept, so each of the ten has a hand in the colour of the face; those who paint their lips do their nails to match. The film does not draw these hands: Jack has his own, and the passengers have his, made slimmer.
- **Cloth.** `src/cloth.h` lets what hangs loose fall, swing and lie on the body, twenty steps a picture. It holds on to the body where it is sewn or belted. The same motion always gives the same folds, so parts of a film can be drawn apart, if each begins early enough: a second and a half ahead is what the fitting room takes.
- **Fabrics.** Scans of real cloth and leather from Poly Haven, CC0 (FABRIC-01 in the [register](ASSET_REGISTER.md)), dyed in our colours: `director/fabric_scans.py`, `src/scan.h`, `src/fabric.h`. Thin cloth lets light through.
- **Skin.** Light goes in, wanders and comes out somewhere else, red farther than blue, with the distances measured by Jensen (2001).
- **Eyes.** A white with veins, an iris three millimetres behind a cornea that bends the light, a film of tears, a wet edge to the lid, and lashes. What they mirror is the room itself.
- **Pupils.** From the light that really falls on the face: 7.5 mm in the dark, 2 in the sun (Moon and Spencer 1944). They close in well under a second and take seconds to open, both alike, and the iris folds up as they do. A lamp that flares up makes them squint.
- **Looks.** `mood` gives each of the ten brows, lids and a smile of their own. They look at you, let their eyes wander for a moment, and blink.

## The passengers of DF-0301

"Swap the plane passengers for these" (owner, 2026-12-31): all ten, in clean clothes, for none of them has seen Rapture.
`director/passengers.py` says who sits where and in what pose, `src/passengers.h` does the rest.

- **Clothes.** They are dressed in the air, sit down on their skirts, the belt is drawn tight and the water takes the cloth.
  That is worked out once, for both ends of the sway, in under a minute on four cores: `build/cache/passengers.bin`, made by the bake and
  made again when the poses, the cut or the code change.
- **Hair** has no weight in water. It spreads from the head in strands and goes where the water goes (`Sea` in `src/wardrobe.h`).
- **Eyes.** Each of them has a point of view ("I want to be able to select every individual characters pov", 2026-12-31), so their
  eyes are open now and look where their lens looks. [How the director chooses](DIRECTOR.md#anybodys-eyes-at-any-moment). They
  see of themselves all but the head. They sink with the cabin to the sand before Rapture and stay there to the end of the film.
- **Hands** are those of Jack's rig, slimmer. The finer ones are under a share-alike licence that a strictly non-commercial
  film cannot simply take on, and in that light, from a metre away, the difference is not seen (MODEL-02 in the [register](ASSET_REGISTER.md)).
- **Threads and locks.** Every second one is drawn; nobody comes nearer than a metre. The ten are 1.4 million triangles.

## The splicer's version of each outfit

Every outfit is there twice: `suit` and `suit_splicer`, and so on. **Only the clothes differ** (owner, 2026-12-30: "just the
outfits to have splicer versions, not the actual character model"): face, eyes, hair, hands, skin and stance are those of the
clean one. The second is worked out from the first when the wardrobe is loaded (`src/splicer.h`), so a change of a cut changes
both. Cloth is torn along a line through its triangles and frays into threads. Dirt and blood are in bits 16 to 23 of each
triangle's number. No tear shows the chest or the hips.

## What they put on

Masks, hats, wigs, glasses, a flower, a belt of dynamite and what lies about: 35 things, 48 with their colours, after the
owner's archive of splicer accessories (REF-28). The archive was looked at and measured. Every piece is worked out anew by
`director/masks.py`, `hats.py` and `props.py`, with the tools of `sculpt.py`; `director/accessories.py` holds the list with
all colours and packs them, `src/things.h` puts them on people.

| On | Names for `wear=` |
|---|---|
| The face | `rabbit_black` `rabbit_white`, `bird_white` `bird_cyan` `bird_pink`, `cat_white` `cat_black`, `butterfly_white` `butterfly_orange`, `spider_black` `spider_white`, `owl_white` `owl_brown`, `fish`, `welding`, `sack` |
| The head | `cap_grey` `cap_tan`, `fedora`, `trilby`, `nurse_white` `nurse_stained`, `veil`, `party`; wigs `bob`, `updo_blonde` `updo_red` `updo_grey` |
| The eyes | `glasses`, `goggles`, `lamp`, `lens`, which enlarges the eye behind it |
| The body | `flower`, `dynamite` |
| Nobody, drawn by itself | `party_flat`, `shoes`, `dress`, `jacket`, `shirt`, `trousers`, `handcuffs` `handcuffs_hung`, `suitcase_yellow` `suitcase_grey`, `suitcase_open_yellow` `suitcase_open_grey`, `mannequin`, `dummy` |

```sh
build/fitting out.ppm 900 900 suit_splicer,gown wear=rabbit_black,bird_pink view=head
build/fitting out.ppm 900 900 worker wear=goggles+dynamite
build/fitting out.ppm 900 900 suitcase_open_yellow view=.4,.5,1.8,8.5
```

Anybody can wear any of them. Hair lies flat under a hat or a mask, or goes for a wig. The belt and the flower come in small
pieces, each of which looks for the outermost cloth where it is and lies on that, so they fit every outfit.

## What they cannot do

- Cloth does not strike itself: a deep fold may go through its own back.
- What sits tight, as a shirt or a bodice, goes with the bones and does not move by itself.
- The licence of the hands asks that Elena FF is named wherever they are seen, and that a changed hand is passed on under the same licence.
- Only a studio draws them so far. The film has its own way to trace, so to put them in it takes that work, and time to draw them.

## Outfits and handheld items

These clothes, accessories and handheld items (`kit=`) come from the models of the game, but for the hook. What they put
on above (`wear=`) is our own work. Both can be on one person.

Run `python3 assets/unpack.py --wardrobe`, then `make fitting`. The first name
selects the wearer. An outfit takes the place of
all that person's clothes and shoes and keeps the native head, hands, exposed
skin and hair, so `suit` and `suit_splicer` look the same in one. Choosing a wig hides the original hair.

| Group | Wearers | Outfits |
|---|---|---|
| Men | suit, dinner, rocker, sport, worker | breadwinner, grossman, toasty, cohen |
| Women | shirtwaist, gown, costume, bobbysoxer, capri | jane, lady, rosebud |

```sh
build/fitting --outfits
build/fitting hooks.ppm 720 1080 suit_splicer kit=outfit:toasty+RabbitMask+left:hook+right:hook
build/fitting nurse.ppm 720 1080 costume kit=outfit:lady+LS_NurseHat+right:scalpel
build/fitting red.ppm 720 1080 gown kit=outfit:lady@Characters-LS_Red_Body_DIFF
build/fitting lamp.ppm 720 1080 worker kit=left:flashlight
g++ -std=c++17 -O2 -Isrc tests/collection.cpp -o build/check-kit && build/check-kit
```

Use `local-assets/splicers/wardrobe.json` for outfit and accessory keys.
A kit applies to every wearer in a row. Each hand accepts one of hook,
machete, pipe, wrench, pistol, smg, scalpel, bottle or flashlight.
The hook is an original curved replacement. The maps only reference the
external WP_AI_CChook mesh. Pistol, SMG and wrench use a generated metal
finish. Props follow the palm with a fixed finger curl. They have no gameplay
or animated effects.

The wardrobe installer verifies both archives and preserves existing files.
Older installations may still have the old catalog and body files on disk.
The loader rejects full-body replacements. The importer strips head, hand
and bare leg islands from the source collection before packing the clothes.
The handheld archive is installed separately. Keep raw maps outside Git.

### Fitted cloth and surface detail

The fitting room runs cloth by default. Use `cloth=0` for a skinning-only comparison.
For example, these commands show a turning dress and a close view of a jacket.

```sh
build/fitting turn- 360 640 gown kit=outfit:lady pose=twirl film=4 every=6 rays=8
build/fitting jacket.ppm 720 720 suit kit=outfit:breadwinner view=0,0,12,6
```

Each fitted outfit replaces the stock sheets for that wearer. The same
`Cloth` solver advances twenty substeps per frame. It welds coincident UV
seams for motion, constrains triangle edges and resists bending across shared
edges. The render mesh retains its UVs and recomputes normals after motion.
Height-based pins hold shoulders, waist and shoes. Dresses and the doctor's
apron have more freedom below the waist. Accessories and hand props stay rigid.

Each selected outfit uses a 1024 × 1024 RGB dye atlas with eleven mip levels.
An artist can supply a matching 1K color map. Otherwise the renderer
reconstructs the supplied 64 × 64 dye at load time with a bounded cubic
filter and adds two scales of photographed fabric grain. This retains the
source palette but cannot recover missing fine artwork. Elbow and knee
creases respond to measured triangle compression through normal shading.
They do not change the silhouette.

Export all seven current color maps with matching UV guides from the repo root.

```sh
g++ -std=c++17 -O2 -Isrc director/dye.cpp -o build/dye
build/dye dye-export
```

Paint over the PPM using the SVG as a hidden-on-export guide. Save a
1024 × 1024 PNG and use ImageMagick to install it as packed RGB8.

```sh
convert outfit-breadwinner.png -alpha off -colorspace sRGB -depth 8 RGB:local-assets/splicers/outfit-breadwinner.1024.rgb
```

The file must be 3,145,728 bytes with the top row first. For a named color
override use the name after `@` instead of `outfit-breadwinner`. Move the
file aside to regenerate the atlas. The normal and specular source maps
remain at their original resolution.

Normal and specular maps add relief and vary the finish.
Grossman uses the Doc02 normal map. Alternate colors keep the base outfit's
surface maps. The same filtered Poly Haven scans used by the native wardrobe
add small-scale detail. Material choices are artistic approximations.

Detail is attached to the undeformed triangle using the middle 16 bits of
the garment hit ID. Barycentric interpolation carries the pattern through
skinning, cloth motion and BVH sorting. Milled wool has a diagonal twill.
Cuff stitching, the Breadwinner placket and satin panel seams use filtered
relief at 3.5 mm stitch spacing. Breadwinner's six buttons have a recessed
ring and a brass finish. Each button follows a point on the simulated front
panel while retaining its skinned shape. The shoe region uses calf leather. These are
shader details and do not change the silhouette or recover missing dye artwork.

To inspect the double-breasted coat under the fitting room lights, run
`build/fitting coat.ppm 720 720 suit kit=outfit:breadwinner view=0,0,12,6 rays=16`.

| Outfit | Fabric scan |
|---|---|
| Breadwinner | Herringbone |
| Cohen and Toasty | Gabardine |
| Grossman | Poplin |
| Jane and Lady Smith | Crepe |
| Rosebud | Denim |

The imported mesh is a single layer per outfit, including footwear.
Check cuffs, collars, hems and intersections in extreme poses before close
shots. The fitting room does not add characters to the film.
