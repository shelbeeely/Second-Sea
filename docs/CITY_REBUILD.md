# Rapture reconstruction

The original trailer camera looks across the waterline. The bathysphere is a moving scale reference within that view. Keep the camera and the 4.8 m hull diameter fixed while comparing buildings. The [active checklist](ACTIVE_CHECKLIST.md) tracks work and review separately.

## Arrival district

The shot uses ten units per metre, Y up. Dimensions are art direction estimates from the supplied footage. They are not surveyed game coordinates. Edit [arrival.json](../shots/arrival.json) and regenerate the observer configuration with `python3 director/trailer.py`. Both lenses use the same geometry and vehicle clock.

| Setting | Meaning |
|---|---|
| `production.ride.walkway` | Two level endpoints. The 54.1 m crossing has 17 bays, a barrel roof, reflective glazing, bronze rails, deck lights and an open central flight corridor. |
| `production.ride.port` | Optional passenger rim, off by default. See [preview overrides](DIRECTOR.md#passenger-viewport). |
| `production.ride.signBaseY` | Shared foundation elevation in city units. At −70 the four trusses sit on bronze-trimmed concrete piers. Omit to retain the legacy legs. |
| `production.ride.signYaw` | Four angles from −180 to 180 degrees in sign order. Positive yaw turns the face from +Z toward +X. Rails and legs rotate with it. Defaults to zero. |
| `production.ride.theater` | With mounted signs, replace the fan at slot two with the Bella Mia’s oval and attach the Pharaoh’s Fortune panel to Fleet Hall. Both share the host’s position and bearing. |
| `production.ride.signs` | City-space origins in Finley, Bella Mia’s, Sir Prize, Fleet Hall order. Lettering still comes from the procedural signs. |
| `production.ride.district.towers` | Each entry gives the base, half-width and body height in film units. Twenty-one stepped towers frame the crossing, signs and distant skyline. Crowns project above the body. |
| `district.reveal` | Adds the opening rock, raises the glazed roof by one metre, builds the theater parapet and walking figure, and supplies the dressed station when the OBJ is absent. |
| `district.dockBubbles` | Bubble brightness from 0 to 3. Arrival uses 0.38. Streams fade in from 62 to 65 s. |
| `district.posterStart`, `district.posterEnd` | Ride seconds for the 1.5 m rise of the framed coffee advertisement. Defaults are 64.6 and 67.5. The end must follow the start. |
| `district.dockLight` | Pool of light below the posters, 0–20. This approximates reflected illumination using position in the lock and a tile pattern. |
| `district.depth` | Extra extinction and blue-green scattered light beyond the foreground. Range 0–3. Zero leaves the original water model in place. |
| `district.archCues` | Four increasing ride times in seconds for ALL GOOD THINGS, OF THIS EARTH, FLOW and INTO THE CITY. Each handoff takes 0.4 s centered on its cue. Space cues more than 0.4 s apart. Omit to keep distance-based lighting alone. |
| `district.stationStart`, `district.stationFull` | Ride seconds for the smooth increase in station emission. Default 51–55 s. The second time must be later. |
| `district.statueLight` | Cool side-light strength, 0–8. Set to zero to restore the original bronze lighting and disable close-range metering. |
| `district.beamPower` | Multiplier for searchlight illumination, lens and visible cone from 0–4. The original cabin lamps retain their own output. |

[District geometry](../director/district.hpp) is built once into the ride mesh. Both cameras add it to the skyline. The two layers of glazing use angle-dependent reflection and tinted transmission. This is an exterior approximation with no air simulation. Removing the district object restores the simple transit span and default lighting. The wider city still uses the older tubes.

The [station](../src/entrance.h) adds three recessed seals, clamp heads, fluted jambs and a poster surround with either the local OBJ or the procedural ride fallback. The side panels use procedural shaker illustrations. See [asset setup](DIRECTOR.md#lighthouse-entrance).

### Center advertisement

Run from the repository root. The arrival shot resolves `production.dockPoster` from that directory even for generated shot files. Extract the private asset archive here or prepare the supplied print with FFmpeg.

```sh
mkdir -p local-assets
ffmpeg -v error -i 37170.webp -vf scale=768:1024:flags=lanczos -pix_fmt rgb24 -f rawvideo local-assets/center.rgb
python3 director/check_dock.py
```

The loader expects exactly 2,359,296 bytes of packed sRGB RGB24 and filters the print in linear light. The print moves with the frame. Missing artwork selects the procedural coffee illustration, including in clean CI builds. A malformed file fails validation. Director reports `dockPoster` as `local` or `procedural`. Keep artwork, meshes and gameplay captures out of Git.

## Lighting the approach

The arrival mesh has a continuous green light guide on the inner bevel, warm perimeter lamps and dimmer seals inside the bore. The outer inscription hoop shares a material with the seals, so the shader uses depth along the station axis to limit the green spill. The light under the posters uses `dockLight` at 2.4 to preserve the artwork.

Use the same time in both lenses. The station lighting multiplier follows the ride clock before the original per-arch and lamp cues are applied to the image. The transition begins at frame 2340 of the film and finishes at 2436. Geometry stays in the scene, so external lights can still reveal silhouettes. The timing applies to both local and fallback ARCH materials.

The statue has two cool directional accents weighted by surface orientation and height. Searchlight power falls by up to 85 percent as the beam centers on the face at close range. The halo pass reduces scattering when the camera is near the statue. This affects nearby background highlights as well. The onboard exposure at 22.7 s is 0.26. Camera positions and the vehicle route are independent of these settings.

Run `python3 director/check_lighting.py` with the same dependencies as the district test. It uses reference renders with station power forced on and off to check the 51–55 s timing at 34, 53 and 60.4 s. It also checks that changing the statue illumination affects the 22.7 s frame. It does not determine visual fidelity.

## Walkway and theater sightlines

Two flanking towers break up the long glazed span. Curved iron girders run from 5.2 m to 14 m on either side of the midpoint. Bronze strips follow the outside edges. The clearance check bounds each curve in 20 segments. A third stepped tower fills in the far skyline. The oval Bella Mia’s sign uses a bronze housing, a backlit face, raised dark letters and a center post. The new full capture supersedes the previous Fort Frolic label. Its size and location are estimates.

The look targets between 26 and 45 seconds steer the shared vehicle and its beam. The overhead film camera retains its own view. A blue-green light shaft behind the walkway uses the nearest visible depth to limit scattering. Review at 28 and 33 s for the glass and at 42 and 47 s for the theater signs. Compare the sloping deck edge with the footage before adjusting any path positions.

## District connections

The 21 tower centers form a connected exterior network. The main 54.1 m walkway remains separately keyed to preserve the crossing in the capture. The 22 additional links span 792.0 m in plan between tower centers, including the portions inside tower shells. Fifteen have glazed roofs and seven are dim service tubes. These distances describe the model. The footage does not establish exact tunnel lengths.

Each entry in `district.links` uses zero-based `from` and `to` indices into `district.towers`. Keep the indices current if reordering towers. The common Y coordinate is `elevation` in film units. Both landings must be inside the stepped tower bodies. An optional `service: true` switches the crossing to a sagging utility tube. Leave it false for a level arcade. These spans end inside the shells. No traversable interior, pedestrian routing or air boundary is simulated.

Ten towers use `liftPair: true` to add paired shafts with bronze collars to the upper setbacks. Near the district walls, the same distance thresholds as the original towers control recessed windows, trim, ribs, services and shop signs. Both camera modes use the same list of wall surfaces.

Run `python3 director/check_district.py` after changing the layout. It checks the network for disconnected towers and duplicate edges. For each vehicle sample it rotates the hull center into each link’s local axes, then measures distance to a box including the braces or service tube sag. The result covers the hull against these spans only. Crossings between spans and possible intersections with existing buildings still require a separate review.

## Reproduce the review

From the repository root with the [director dependencies](DIRECTOR.md) installed, run

```sh
make director bake
python3 director/trailer.py
python3 director/check_district.py
python3 director/check_arrival.py
build/director shots/arrival.json session < shots/district-review.jsonl
for time in 5 22.7 34 47 57 60.4 65; do
  build/director build/trailer.json preview build/wide-$time.ppm $time
  build/director shots/arrival.json preview build/port-$time.ppm $time
done
```

Inspect the skyline at 5 s, statue at 22.7, crossing at 34, theater signs at 47, approach at 57, lettering at 60.4 and lock at 65. Compare the center 16:9 area of the onboard image with the [full capture at its ride offset](DIRECTOR.md#check-the-ride-against-the-capture). Use the whole cinema frame for the wide view.

The clearance test samples each output frame, using a 2.4 m radius sphere and conservative axis-aligned bounds for the added towers, arcade and braces. The rock and theater checks use world-space boxes enclosing their procedural geometry. The primary arcade check assumes the checked-in east-west crossing. Additional links can run in any horizontal direction. The sign check transforms each hull center into the local frame of each sign and tests a rounded bounding box around each board, rail and foundation. Run `make check-mounts` to verify that the generated meshes fit those bounds at two elevations. Inspect the supports with `build/director shots/arrival.json session < shots/mount-review.jsonl`. It does not certify continuous clearance between frames, fittings outside the hull, legacy geometry, exact sign meshes or station rings. A collision near 53.4 s in the first layout prompted moving the approach behind the bridge. The second pass keeps the shot times and changes the spatial keys at 54, 55.8 and 56 s.

Keep the entrance legible in the passenger view. In the wide view, check that the moving light can be followed without washing out the windows or competing with the lighthouse. Review these judgments in motion before final approval.

### Gallery backlight

Adjust `production.ride.district.galleryLight` in `shots/arrival.json` to scale the vertical shaft behind the walkway. The range is 0–8, with 1 as the fallback and 3.3 in the current shot. Zero disables this shaft. The district depth setting also scales scattering. Check the glass and ribs at 33 and 35 seconds with the same exposure before adjusting the wider city.

### Theater turn

Bella Mia’s has two physical signs. The smaller wall sign faces the crossing and uses the same lettering and oval as the hotel mast. Either can pass out of frame. Both stay in the scene for the passenger and exterior cameras. The Collection sign projects from the walking figure’s frame. The two lower storefronts move with Fleet Hall via the fourth entry in `ride.signs`.

The gallery shaft fades in over 8.5–23.5 m of viewing distance. This limits the bright veil when the sphere passes close to the shaft. Tune `galleryLight` against both the walkway at 31 seconds and the storefronts at 42 seconds.

Set `production.ride.district.collectionYaw` in `shots/arrival.json` to rotate the Collection sign in degrees around its vertical axis. The accepted range is −40° to 60°. The current shot uses 32° at the revised mounting point (−315, 360, −283). Omitting the key gives 48°, close to the previous bearing. The lettering and frame tilt together, and the steel stays keep their anchors on the backing. After changing the angle, run `python3 director/check_district.py` and preview 39, 42, 45, 47 and 54 seconds. The 54-second view checks the left edge of the station approach.


### Station approach check

The director uses radii of 6.5, 6.1 and 5.8 m on the three approach arches. The 6.5 m final ring retains the original imported letter scale. Both ride views share this mesh. The story renderer (`build/renderer`) keeps its own optical sizing.

After `make director` and `make check-descent`, run `python3 director/check_station.py`. This passes the sampled city-space path to the descent test at 120 Hz from 51 s through the last key. It checks the shortest distance from the 2.4 m spherical hull envelope to the procedural station triangles. It also checks that depth decreases from 60 through 68 s and the vehicle crosses the collar plane between 64 and 66 s. It bounds the moving poster by its frontmost surface along the lock axis. This remains conservative throughout the lift because the panel travels parallel to the door. It excludes the external OBJ and protruding hull fittings.

Compare the lettering and apparent ring widths using `python3 director/compare_arrival.py /path/to/36692.mp4 --range 51 60.4 --width 320`. Use `--motion` to review the handoffs.
