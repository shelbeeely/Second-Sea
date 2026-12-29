# One Rapture

**Owner decision · applies to every shot, camera, renderer and preview.**

There is one Rapture. The city seen beneath the lighthouse is the city the bathysphere travels through. The entrance seen from the water leads into the room Jack arrives in. A camera going back outside should find the same windows, doors and tunnels in the same places.

## Follow the geography

From the ocean surface, follow the lighthouse into its shaft, descend along the bathysphere route, enter the Welcome Center through the port and continue through the transfer room to Medical Pavilion. All of this occupies one world coordinate system. Air and water change how light travels. Crossing the waterline or a doorway preserves the position of the observer and the surrounding architecture.

The [Rapture map](RAPTURE_MAP.md) describes the geography. Register extracted levels, reconstructed shells and procedural buildings against it using shared landmarks. Record the scale, orientation and translation of each imported level. Where two maps include the same room, resolve the overlap once. A later change to the room or its exterior must reach every view.

## What each camera sees

| Camera | Relationship to the world |
| --- | --- |
| Wide / extended | The split-level view shows the surface and the actual city below. The Welcome Center occupies its real location even when haze or distance obscures it. |
| Jack | His eyes move through that world. Through the cabin window he sees the same port that the outside cameras see. |
| Follow | The camera follows Jack or the same moving bathysphere from behind. Its offset never changes the vehicle path. |
| Free / director | Inspect the same geometry and events from any position, including the reverse side of the station. |

At a fixed story instant, changing POV preserves the world state. This includes the craft’s transform, doors, lights, wildlife, debris and DF-0301. A deliberate time jump, such as a later view of the wreck, advances the shared history. Camera selection alone cannot advance it.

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

## Current scope

The shared browser study demonstrates camera switching in the joined scene. Its inspection clock is provisional. The production film still needs verification and integration against the same geometry and simulation. Any remaining divergence is unfinished work.
