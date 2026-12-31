# Where Things Are

[One Rapture](ONE_RAPTURE.md) governs every placement on this map. Reference maps and imported levels describe parts of one city. The split-level view, ride and station interiors must agree on their coordinates.

The city of the film follows the owner's map of Rapture and the notes that came with it (REF-14 in the [asset register](ASSET_REGISTER.md)). A second map, of seven districts, came later (REF-20). The six the film had already stand on it in the same order, and the seventh, Point Prometheus, was added. On 2026-12-24 the owner described the city as a whole: its rock, its fire, its size and how close to the surface it comes. It was rebuilt to that. This page says what stands where, and why. The same table is in [src/rapture.h](../src/rapture.h), which places the houses.

## The rock

The lighthouse is an artificial tower on a **small, rocky island**, at about 63° N, 32° W, with no other land in sight (owner, 2026-12-30). Under it a **vertical shaft** goes down into the city. What the owner says of it:

- It is a monolith of more than five storeys, with setbacks and geometric reliefs, like an Art Deco skyscraper. A winged statue at the top holds the lamp. That figure is a sign of Rapture and comes back all over the city.
- It is no help to ships. It hides the one way into Rapture without a submarine, a single bathysphere to the metro station of the Welcome Center, and is all that marks the place from above.
- Something in it seems to keep ships and planes away. So many have been lost near it that these waters are called the Frozen Triangle.

This takes the place of the description of 2026-12-24, a tower straight out of open water without any rock. Setbacks, reliefs, statue and shaft are in the film. Of the island only the part under the stairs is: [what is built and what is left](LIGHTHOUSE.md#the-island). The city lies **inside the crater** of an old volcano, on the floor of it. The crater wall stands all round as a rampart, broken on one side by one deep crevice. The middle of the city rests on the *Olympian*, the great sinker platform that was lowered to the sea bed. The film takes the volcano for one on the **Reykjanes Ridge**, the part of the Mid-Atlantic Ridge that runs south-west from Iceland. That is a reading of the games, not something they state. In the film the shaft is shorter than the 300 yards of the description, or lighthouse and streets would not fit in one picture.

What the real place offers for it:

- It is, in the words of [a study of 2017](https://nora.nerc.ac.uk/id/eprint/519299/), "an abnormally shallow ridge with thick crust", with "only one high-temperature vent known over 900 km axial length". So there is hot water, and a city that lives off the heat of the rock can stand on a shelf, and need not lie on the floor of the deep sea.
- Search results also said that the island of Eldey and three skerries near it are the dry tips of a volcano that is otherwise under water, and that the known vents, Steinahóll, lie 150 to 350 m down. The pages behind that refuse automated reading, so neither has been checked at the source.

## The city as a whole

What the owner's description says, and where it is in the film:

| The description | In the film |
|---|---|
| Solid rock, in and round the remains of an ancient volcanic cone | A crater with its rim all round, and the houses on the floor of it, on the platform *Olympian* |
| Next to a deep abyss | The eastern crevice opens onto a deep ocean trench. The cavern conceals the source of its glow |
| On channels of volcanic heat and lava, which drive the turbines | Fire in the cracks under the lighthouse, and channels of lava from the old crater to Hephaestus, over both brinks and to the north. The table `CHANNEL` in `src/rapture.h` says where they run, and nobody builds on them |
| A lone lighthouse, which is also the city's air intake | Four great cowls on the terrace and bronze louvres under the crown. The air mains go down the shaft |
| It holds the entrance shaft and the bathyspheres | The lock and the dock under the tower, as before |
| The highest houses, the "air scrapers", end a few yards under the surface | Nine of them (`SCRAPER`), in steps, with fins and a lit crown, just under the water line as the lens sees it. |
| Three miles to a side, nine square miles | The plan is a square of three by three miles, 2,690 of its own units. What stands on it is drawn larger than life, or no house could be made out |
| Built densely, on many levels | Some 360 houses and, since 2026-12-29, 689 small ones in the gaps between them (`infill()` in `src/model.h`), close together, with lamps along the streets: Art Deco towers with setbacks, ranks of pipes, ribbed halls and glass domes, on the ground and up the flank |
| Large glass domes | Arcadia, four great ones behind it, and many small ones |
| Complexes under the ground | Not in the picture. They were in the bedrock under the city, which only the bottle at the end showed, and that is gone since 2026-12-28 |
| Transit tubes and bathysphere shafts | About a hundred glass tubes from house to house, a shaft of glass beside each air scraper |
| More than 18,000 people | Nobody is seen but the diver. The lit windows stand for them |

A test, `build/descent named`, sees to it that no house stands in front of a name.

## The places

The lens looks north, so west is on the left and what is south is near. Every place is read off the map by two rules, one for west to east and one for north to south. Both only ever rise, so whatever is further west or further north on the map is so in the picture. The districts lie close together from north to south, or half of them would lie under the frame. Behind them the houses go on to Point Prometheus at the northern end. `build/descent mapped` checks this.

| Place | Where, and what shows it |
|---|---|
| Hephaestus | The power house of the city, at its southern end, in the west. It stands on a young cone among open vents, as in the owner's picture of the place (REF-19): spires of rock with veins of fire, on rounded boulders; copper mains with green collars; coral; amber water. Chimneys, a furnace door, and under the dome the lit rooms of Central Control, where the power is watched and shared out. The walkways in that picture are left out, as there are no bridges in the film |
| Arcadia | In the middle: the great glass bell, thick with weed |
| Farmer's Market, Firing Range | Beside Arcadia, in the same weed. The range is not on the map and stands by the market |
| Neptune's Bounty | West of Arcadia, by a wharf |
| Smuggler's Hideout | Between those two, a hole in the rock. In the game it joins them, though the map has them further apart |
| Welcome Center | North of the middle, well away from Neptune's Bounty. The arches lead into its station |
| Medical Pavilion | Next to the Welcome Center, a stop with a green cross |
| Atlantic Express | At the far west edge |
| Fontaine Futuristics | Headquarters on the eastern rim, above Persephone. Bright curtains rise behind the skyline while the source stays below the cliff |
| Persephone | [Prison suspended inside the cliff](#persephone-and-the-luminescent-biomass), below headquarters and over the trench |
| Fontaine's Department Store | In the south-west, on the brink of the drop it was sunk into |
| Minerva's Den | In the south-west, set apart |
| Point Prometheus | The northern end: a hall in steps, with a torch on it. No picture of the place was at hand. The torch is our own idea, for the one who stole the fire |
| Olympus Heights, Adonis | In the north. The notes put Adonis near both Olympus Heights and the Welcome Center |
| Flight DF-0301 | Strikes the glass tunnel by the Atrium of the Welcome Center. Comes to rest against rocks before Adonis |

Three things depart from the maps. Fontaine's **Department Store** stands on the southern brink as well, a little west of Hephaestus, though the vents reach further south. The **lighthouse** stands in the north-west, on the rim of the old crater, because the picture needs it behind the roofs. The **four names** in neon stand where they can be read: FINLEY in the west, BELLA MIA'S, SIR PRIZE and FLEET HALL in the east. No source was found for the districts of all four.

## Flight DF-0301

In the supplied story notes, Apollo Airways Flight DF-0301 crashes in the North Atlantic in 1960. Jack is the sole survivor among 89 passengers and six crew. The notes give the intended crash site as 63°02′ N, 29°55′ W. The suggested San Francisco to London route is unconfirmed. These coordinates describe the crash target, not the position of the lighthouse, which is [given above](#the-rock) and lies some 105 km further west.

The gameplay reference shows the burning wing around 1:26 and the sinking tail near 2:03. The camera can see **DF-0301** on the taper of the rear fuselage. In the [opening](../src/plunge.h), Jack floats in a torn-off piece of the cabin, and it sinks away from round him first. The illuminated tail stays afloat longer. Luggage, papers and panels drift on the surface.

The aeroplane is a Boeing 707 to scale: the round of the hull, the swept fin with its fillet, the antenna that points forward from its top, the stabilizers, and the windows 51 cm apart follow measurements of the owner's reference model (REF-24). The livery is the blue and yellow of Apollo Airways, with its mark on the fin: an A on a pale disc and one sweeping wing (REF-25). The same mesh is used everywhere.

It is one night and one place, seen from several points of view:

| Film time | Where | Seen from |
|---|---|---|
| 0:06–0:10.5 | He comes up 73 m south of the tower; the outside film watches from 78 m. The tail stands in the burning slick between him and it, and there are two slicks farther off | the water |
| 0:10.5–1:58 | The current takes the slick and the tail past the lighthouse on its east side, 120 m to the north-east ([slick.h](../src/slick.h)). At first they lie in front of it, at 0:28 the lens goes round them, and at the end they are to the right of it. The fuel burns down, and the tail is under at 26 s of the ride | the second sea. Until 2026-12-30 it stood behind the tower as soon as the picture cut |
| 2:14–2:44 | It falls past the towers east of the Welcome Center | the second sea. Sometimes the bathysphere |
| 2:49–2:54.2 | The bathysphere is at the Welcome Center since 2:48.5. The tail glides in and strikes the glass tunnel at 2:51.3. The bay breaks where the hull touches it: panes, ribs, rails and slabs of the deck fall, strike one another and the rocks, and lie there ([breach.h](../src/breach.h)). Its air goes up in gulps, the lamps of the flooded end fail | outside the tunnel, and from inside it with Jack |
| 2:54.2–2:58 | Jack has gone by. It has slid off the tunnel, off camera. Its torn end digs into the rocks before Adonis at 2:56.4, the fin comes down behind it and silt rises. There it stays, however long the film is | the next tunnel, where Jack stands. The wide view is outside that tunnel, above him |

The rear door on the port side is open once it has struck: that is Jack's way out. In `follow` he stands in the tunnel, and in `jack` we look through his eyes: from there, and then from the next tunnel as it comes to rest. The wide view stays outside and has him in the picture. All three see the same fall at the same moment. Times and views are under `production.ride.flight` in [arrival.json](../shots/arrival.json).

The owner's notes tell why it crashed: Jack, under Frank Fontaine's control, read “Would you kindly” on a note with the gift he carried. In the box were a pistol and orders to bring the aeroplane down at 63°02′ N, 29°55′ W. The film only hints at it, without a word: the opened box, its ribbon and a card drift past in the opening shot, and the pistol sinks past Jack in the next. The phrase itself comes at the end, under the title.

## Persephone and the Luminescent Biomass

With the platform known as *The Sinker* moored on the seabed, workers laying Rapture’s foundations uncovered an immense cavern in the bedrock. Augustus Sinclair bought the rights to the space. Further exploration revealed a passage through the cliff face overlooking a deep ocean trench on the outskirts of Rapture.

Sinclair used that cavern to hide the **Persephone Penal Colony**. Its Correctional Facility hangs over the trench beneath Fontaine Futuristics Headquarters, close to Sinclair Solutions’ largest client. From the city, the cliff conceals the prison.

Deep in the trench lies the **Luminescent Biomass**, the mysterious source of ADAM. Through Persephone’s windows, Subject Delta can see bands of light like the northern lights wrapping around the building. The glow illuminates the entire cavern. From Fontaine Futuristics Headquarters, only part of the display is visible, yet its light dominates the horizon on both sides of the towers ([skybox reference REF-22](ASSET_REGISTER.md)). Most Rapture residents never learn what lies below.

### Placement in the film

The lore above follows the supplied BioShock 2 notes. Placing the trench at the eastern break in the crater is a staging choice for this film. Keep the headquarters on the upper shelf and the prison below the rock ceiling, with open water beneath the cell blocks. The cliff opening faces the trench.

The current [map coordinates](../src/rapture.h) and [landmark meshes](../src/landmarks.h) still place the two buildings side by side. The [production checklist](ACTIVE_CHECKLIST.md) tracks the change to a suspended prison and the lighting pass.

## How people get about

**By bathysphere.** The Rapture Metro begins at the dock inside the lighthouse. Its bathyspheres swim free: the owner's reference video shows no track, and there is none in the film. There are no bridges either. Straight up and down they go in shafts of glass, ringed with lamps.

Every stop is dressed like the district it serves: riveted iron and furnace light at Hephaestus, bronze stems and leaves at Arcadia, a striped awning at the market, old timber and a net at the wharf, gilt steps and a sunburst at Olympus Heights, pale tile and a green cross at the Medical Pavilion, and swept fins at Fontaine Futuristics. The common bathysphere is round, with three decorative fish mouths over its door.

**On foot,** through glass: four galleries near the front, and the transit tubes that join tall neighbours all over the city. None of them crosses the avenue to Arcadia or a lane of the bathyspheres.

## Where the way down ends

The bathysphere goes in under four arches, ALL GOOD THINGS / OF THIS EARTH / FLOW / INTO THE CITY, through a round opening ringed with lamps. Behind it is the **Bathysphere Station** of the Welcome Pavilion, where people from the surface arrive. From there the way goes on foot:

1. the **Lounge**, beside the station;
2. a **glass tunnel**;
3. a small **waiting room**;
4. the **Atrium**, one of the tallest rooms in Rapture, with lifts to the rest of the building.

The film stays outside. Through the opening one sees the green hall of the station, and beside it, small, the lit tunnel, the waiting room and the tall glass front of the Atrium with its lifts.
