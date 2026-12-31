# One Rapture

**Owner decision · applies to every shot, camera, renderer and preview.**

There is one Rapture. The city seen beneath the lighthouse is the city the bathysphere travels through. The entrance seen from the water leads into the room Jack arrives in. A camera going back outside should find the same windows, doors and tunnels in the same places.

## Listen from the camera

Environmental emitters belong to the same scene as the picture. Preserve their positions and emission times across cuts. The camera changes where the listener hears them. See [location-based sound](ACOUSTICS.md) for coverage and remaining work.

## Follow the geography

From the ocean surface, follow the lighthouse into its shaft, descend along the bathysphere route, enter the Welcome Center through the port and continue through the transfer room to Medical Pavilion. All of this occupies one world coordinate system. Air and water change how light travels. Crossing the waterline or a doorway preserves the position of the observer and the surrounding architecture.

The [Rapture map](RAPTURE_MAP.md) describes the geography. Register extracted levels, reconstructed shells and procedural buildings against it using shared landmarks. Record the scale, orientation and translation of each imported level. Where two maps include the same room, resolve the overlap once. A later change to the room or its exterior must reach every view.

## What each camera sees

| Camera | Relationship to the world |
| --- | --- |
| Wide / extended | The split-level view shows the surface and the actual city below. The Welcome Center occupies its real location even when haze or distance obscures it. |
| Jack | His eyes move through that world. Through the cabin window he sees the same port that the outside cameras see. |
| Follow | The camera follows Jack or the same moving bathysphere from behind. Its offset never changes the vehicle path. |
| Each of the ten passengers | Their eyes, from their seats in the cabin of DF-0301: under the burning water, down to Rapture with it, and on the sand before the city to the end. They see one another, Jack while he is near, and the bathysphere go by. |
| Free / director | Inspect the same geometry and events from any position, including the reverse side of the station. |

At a fixed story instant, changing POV preserves the world state. This includes the craft’s transform, doors, lights, wildlife, debris and DF-0301. A deliberate time jump, such as a later view of the wreck, advances the shared history. Camera selection alone cannot advance it.

**Things go on off camera** ("Things can happen off camera So the tail would rest at its final point if we ever decide to extend the length of the render", owner, 2026-12-31). Nothing waits for a shot and nothing goes back when one is over. The tail slides off the tunnel between two shots, and after the last of them it stays on the rocks by Adonis, with the broken bay where it fell. `director/check_arrival.py` makes the film 46 seconds longer and looks.

**The director may change the eyes at any moment** ("the director should be able to change the POV at any point and all its doing is changing the POV it's still the same rendered world so characters could see other characters", owner, 2026-12-31). [How](DIRECTOR.md#anybodys-eyes-at-any-moment). For that, everybody has to be somewhere all the time. The cabin and its passengers used to end with the opening. Now they glide down from it (`section` in [plunge.h](../src/plunge.h)), reach the sand at 0:52 and lie there for every camera ([castaways.h](../src/castaways.h)), with what sank round them. [check_pov.py](../director/check_pov.py) goes through all thirteen pairs of eyes and compares the world after each.

## How to handle a bad shot

- **The building disappears in the split view.** Check framing, occlusion, water attenuation, streaming and distant geometry. Any simplified silhouette must come from the same building at the same coordinates. Never insert a second skyline for the surface shot.
- **A rock crosses the ride.** Correct the shared placement or route and inspect every camera. A visibility switch tied to one POV leaves the conflict unresolved.
- **The façade hides a room or a gap shows from behind.** Repair the shell and match its openings to the interior. Keep the result when looking out through the glass.

Lens, exposure, framing, resolution and rendering cost can vary. Mesh detail, culling and streaming may vary with distance and visibility. Separate asset files, cached representations and render passes must agree on identity, placement and time.

## Evidence required for production

1. Record the scene revision, world transforms and simulation time for matching frames from Wide, Jack and Follow. Verify that the craft and nearby landmarks agree. Switch to Free at the same instant without resetting the clock.
2. Trace the lighthouse shaft, port and station from the split-level shot to the close approach. Compare shared coordinates even where the distant building is too small to identify by eye.
3. Inspect both sides of the arrival opening, a station window and the Medical transfer. Check the route for discontinuities, collisions, duplicated rooms and exposed backs.
4. Record the renderer and frames used in the [active checklist](ACTIVE_CHECKLIST.md). A browser camera-switch test proves only the viewer behavior it exercises. Keep production integration open until the C++ film output passes these checks.

## Native registration

The C++ director resolves the vehicle pose once per story time. Passenger, Wide, Follow and an explicit camera use that pose. The native opening, including its nested split lens and Jack’s underwater city rays, receives the station and district through the same scene setup as the ride. The squid uses the film event time. The reduced station façade leaves the shaft side clear of the descending craft.

The film uses ten units per metre. The port generator in `director/exterior.py` builds the browser façade and the C++ include. Its collar centre maps to `Entrance::RIM + Dive::CITY` at (-178, 287, -643). Its axes point inward, up along the pitched collar, and across the entrance.

The prepared room packet preserves the relative placement of Welcome and Medical. The raised cabin anchors the rooms at the final ride key plus ascent height. Local Y stays vertical, Z points along the entrance side and X points horizontally inward. The film lock occupies a cut through the imported Welcome partitions. Regenerate the packet after changing the [joined scene](LEVELS.md#continuous-world-study). The packet holds structural triangles only. Materials, furnishings and animated doors still require work.

### Reproduce the checks

With production assets unpacked, the native director built and the visual bake available, run these from the root. The berth check also needs SciPy and trimesh.

```sh
export SECOND_SEA_LIGHTHOUSE=local-assets/coast.tri
python3 -m director.trailer
python3 director/check_one_world.py
python3 director/check_pov.py
python3 director/check_berth.py
python3 director/check_arrival.py
python3 director/check_follow.py
python3 director/check_district.py
```

The state test compares vehicle transforms, source frames, landmark and geometry metadata and squid timing at every ride frame plus eight fractional times. It requires both prepared districts. The berth test checks the centre of the hull against oriented port boxes and room triangles at 24 Hz. It cannot certify continuous swept clearance or the foot route.

### Open work

Jack’s boarding and ascent still use dedicated cabin and landing renderers. The man in the cabin is the one rig, in Jack’s view and in Follow alike. The browser uses a 95-second inspection route and the film uses its production clock. The film has no verified continuous walk from the lift through Medical. Check the reverse faces, windows, surface transition and transfer in production before approving continuity. A shared pose alone cannot prove that every rendered ray sees the same world.
