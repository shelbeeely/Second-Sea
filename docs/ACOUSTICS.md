# Location-based sound

[One Rapture](ONE_RAPTURE.md) gives the film one set of sources. The listener follows the camera in each cut. Changing the cut invalidates the audio bake. The composed score stays at the listener, so a cut outside the bathysphere does not mute the orchestra.

## Listen and render

From the repository root with the normal film dependencies installed, unpack the prepared assets and select the same cut for baking and delivery.

```sh
python3 assets/unpack.py
export SECOND_SEA_CUT=jack
python3 film.py bake
```

Choose `extended`, `jack`, `follow`, one of the ten passengers, or a [cut with several of them](DIRECTOR.md#anybodys-eyes-at-any-moment): the listener changes places with the eyes. The bake writes 48 kHz stereo and 5.1 to `build/score.wav` and `build/surround.wav`. Existing delivery tools consume these files. Each spatial event in `build/score.json` has a `sound` field. Event times mark emission. The listener receives the sound later.

## Where the lens is

"The sound should come to wherever the POV is" and "the storm sounds should be heard within the world, you just would only hear them depending on location" (owner, 2026-12-30). `Ear` in `score.py` says for every second of a film how much of its lens is in the water, how much is shut out by the tower, the cabin or the tunnel, and how deep it is.

| Film | Under water | Shut in |
|---|---|---|
| `extended` | the line divides the picture to 0:06 and again from 1:03 on, and it hears both sides, at last mostly the lower | never |
| `jack` | to 0:06, and with the craft from 0:27 | the tower from 0:21, the cabin from 0:24, the glass tunnel from 2:48 |
| `follow` | to 0:06, and behind the craft from 0:27 | the tower from 0:21, half of it in the shaft, the tunnel from 2:48 |
| a passenger | always, down to the sand before the city | a little, by the torn cabin |

Rain, wind, surf and thunder never stop. They are the same storm from the first frame to the last, and the lens decides what is left of them: all of it on the swim, its dull part through the door of the tower, hardly anything 45 metres down. In exchange there is the water, and within walls some air. Only Jack hears his own heart. The composed score is the same in all three films.

## Which sounds move

| Sound | Anchor |
|---|---|
| Pressure motor, lift, ride bubbles, hydraulics, lock and cradle, sill, depth plates | 2.2 m behind the craft centre |
| Fires of the wreck, from 0:15 | Beside the tail, 4 m up, and it drifts with it |
| Bell of the buoy | On the buoy at its mooring |
| Ice | Where the berg knocks against the terrace |
| Crabs | Their place on the lighthouse rock |
| Mother and calf | The animal itself, from 0:21 |
| Arm on glass | 2.4 m forward along the bow |
| Second bathysphere | The position of the vehicle drawn by Sights |
| Neon | Four sign positions from the ride configuration |
| Entrance chimes | Upper edge of each arch |
| Station machinery | Centre of the entrance rim |
| Wreck impact and landing | Flight impact and resting landmarks |

The score creates each dry effect once. During a bake, `acoustics.py` batches and shares repeated requests for the same anchor and time. The native director samples the actual camera and vehicle at 12 Hz, from the first frame on: before the bathysphere it gives the lens of the opening and the swim. A Free camera can submit its own pose. For example, after building the director, send this line to `build/director shots/arrival.json session`.

```json
{"op":"sample","time":63,"camera":{"position":[-98,287,-615],"target":[-178,287,-643],"fov":55},"sound":{"anchor":"station"}}
```

Time is in seconds from the city reveal. Use `{"anchor":"point","position":[-178,287,-643]}` to probe any city position in decimetres. The response includes the source position, materials crossed, an approximate edge detour and reflected paths in metres. Each echo records the ray index, first surface distance, total path length, surface class and visibility of the source. The optional probe does not require rendering pixels.

## Model and limits

- The ray tracer uses the skyline, district, station, loaded room shells, signs, passing vessels and wreck geometry. Dedicated boarding and landing inserts use their sampled camera poses. Small props, the cabin interior, characters, sea surface and every moving door are not all represented in the acoustic scene.
- The direct path tests up to eight intersections. Each material has estimated low and high amplitude transmission and diffuse reflectivity. The split is 850 Hz. A clear path around an obstruction adds a quieter, bass-heavy delayed component. This is an approximation of diffraction.
- Thirty-two fixed rays sample the surrounding geometry. Visible single bounces form two groups of early reflections. The density, distance and reflectivity of nearby surfaces drive a deterministic late reverb. This is a sparse acoustic model with estimated coefficients, without measured room responses or full wave propagation.
- The distance gain is 16 divided by the square root of 256 plus distance squared, in metres. Changing arrival delay produces Doppler shift. Interpolation bounds abrupt changes across cuts. The water preset uses 1,480 m/s. Passenger motor and contact cues use a structural approximation of 4,800 m/s. The 343 m/s air preset is available for explicit dry-room renders. Mixed air, glass and water paths still need individual travel times.
- What sounds in the air crosses the surface badly: a quarter of its low part and a fiftieth of the rest just under it, less with every metre. In the air it goes over what floats between and takes 343 m/s. A whale's song has waves as long as a house is wide, so three tenths of its low part come round the houses.
- `CLOSE` in `acoustics.py` says how much louder a sound is at its source than its author wrote it, for the distance of the wide lens.
- By the wreck (0:00 to 0:10.5) all three lenses are within metres of Jack, so fuel, hull and water keep their authored mix there. Distributed ambience and cinematic music have no place either. Free-camera probes work offline. Live playback and head tracking are outside this bake.

## Checks

Run `python3 -m unittest discover -s tests -p test_acoustics.py` for propagation, direction, transmission, the surface, walls, delay, echoes and motion, and for what each film hears of the storm. Run `python3 director/check_acoustics.py` after unpacking assets and building the director. It compares two listeners about 8.5 m from the rim, one behind metal. It also checks that all three cuts return identical paths for an identical Free camera and agree on where the passing craft, the bell, the fires, the ice, the crabs and the whales are.
