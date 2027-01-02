# Trailer delivery

[Back to the project](../README.md) · [Render film](https://github.com/shelbeeely/Second-Sea/actions/workflows/render.yml) · [Workflow source](../.github/workflows/render.yml)

## Choose a render

There is one film, 178.29 s or 4,279 frames at 24 fps. Choose a camera under **cut**, then a quality preset. A manual run renders just the selected camera, `extended` unless you choose another. A release renders all three. [`Cut`](../director/delivery.py) says what it is made of:

| Frames | Time | Part |
|---|---|---|
| 0–503 | 0:00–0:21 | The story up to the open sea: crash, submerged city and wide storm |
| 504–2207 | 0:21–1:32 | The wait at the lighthouse. The bathysphere goes down the shaft |
| 2208–3942 | 1:32–2:44.3 | The ride through the city |
| 3943–4278 | 2:44.3–2:58.3 | The lift to the platform |

The second to fourth part follow [the arrival route](../shots/arrival.json). Each camera keeps one point of view all through. The default `extended` camera stays outside. The `jack` camera sees only with Jack's eyes: his own body over the city at 0:01 and his hand over the water at 0:06, the swim to the lighthouse at 0:10, the [cabin and its hatch](DIRECTOR.md#passenger-viewport) from 0:21, and the tail breaking into the tunnel at 2:50. The `follow` camera is behind Jack until he is aboard, behind the bathysphere until it goes into the port, and behind Jack again in the tunnel. SECOND SEA and its tagline rise from the sea in the `extended` view alone. The cameras retain their own authored paths and share the same edit, soundtrack and presentation timestamps. CI uses the procedural entrance when the private OBJ is absent.

A push starts nothing, neither a film nor the tests. Start a film by hand under **Actions**, **Render film**, **Run workflow**, or publish a GitHub release: that starts all three cameras as `fast` at the tag of the release, each as a run of its own, and the films are under **Artifacts** of those runs. A second render of the same camera, title and preset on the same branch waits for the first.

**Title** defaults to `words`: “Would you kindly” alone, from 0:06.8 to 0:08.7. `sign` raises SECOND SEA out of the sea and writes the words under it. On your own machine set `SECOND_SEA_TITLE=sign` for `film.py bake`, which makes the matching sound, and for every render after it.

**Camera** defaults to `none`, which sees everything sharp. `65mm` takes the film with a camera of 1960 on 65 mm film and published lenses: lines bend a little, the corners are darker, and what is near or far of the subject is soft. The picture is then developed as a negative and printed, by Kodak's sheets for 5219 and 2383, with their grain and the red halo of a strong lamp; for the film of 1960 no such sheet is known. `eye` is for the `jack` cut alone and shows what his own eyes would: fine rays and a faint ring of colour round the lamp, paler colours in the dark, soft things before his face, no dark corners and no grain. `bolex` is a Paillard-Bolex H16 of 1951-52 with its three lenses, loaded with 16 mm Kodachrome; see below. `alexa65`, `alexa35` and `action` are cameras of today. On your own machine set `SECOND_SEA_CAMERA` to one of these for every render.

| Cameras of today | Sensor | Lenses |
|---|---|---|
| `alexa65`, large digital cinema | 54.12 mm wide, photosites of 8.25 µm | 150 mm f/3.2, 80 mm f/2.8, 50 and 35 mm f/3.5, 14 mm f/4, at f/2.8 or as far as they open |
| `alexa35`, Super 35 digital cinema | 27.99 mm wide, 6.075 µm | 100 and 50 mm T1.3, 35 mm T1.3, 14 mm f/4, at f/2 |
| `action`, small and worn on a helmet | 6.27 mm wide, 1.12 µm | One of 2.7 mm f/2.7, which stands still: what a longer lens would show is a part of its picture |

They count light: the noise of a picture is that of the electrons it frees and of the reading, by ARRI's own figures for its two sensors, and lamps are only white where the sensor is full. The two ARRI cameras end in the curve that they send to a monitor. The action camera smooths and sharpens by itself. All of a picture is taken at once: the 6 to 8 ms from the first line to the last of a real sensor, which lean what goes by quickly, are not in it yet.

### The film on 16 mm Kodachrome

With `SECOND_SEA_CAMERA=bolex` the picture is 4:3: 2048 × 1536 with `master`, 1024 × 768 with `fast`. The same 4,279 frames, the same events and the same place for each lens. What is different is the one behind the camera and what is in it:

| | |
|---|---|
| Lenses | 16 mm f/2.8, 25 mm f/1.4 at f/2, 75 mm f/2.8. They see less than our usual picture, the widest about half of its width, so each take has a place to aim at (`takes` in [bolex.h](../src/bolex.h)) |
| Motor | A spring that runs for 720 pictures at most. The long shots are wound up again in between and the pieces cemented together, and no time is lost. The governor hunts a little, and the first picture of a take is lighter |
| Rolls | Two, of 4,000 pictures each at most. The second begins at 3,943 |
| Focus, iris | By hand: now and then one of them is wrong and is put right while the camera runs (`turns`) |
| Film | Developed as it was exposed, each picture with its own grain, and no negative. Edges, colours and grain are those of Kodachrome 25 |
| Exposure | 180 degrees of the shutter (the real one has 190), with three places of the hand in it. `build/renderer ... --shutter N`, or `SECOND_SEA_MOMENTS=N` for `build/director`, draws N moments of the world for each picture and takes N times as long |

With `SECOND_SEA_STRIP=1` the programs hand over the whole piece of film and not only what a projector shows of it: 15.95 by 7.62 mm with the edge of the gate, the perforations, what the maker printed along the edge, and the sound of the film as a track of light. `deliver.py` then makes two movies of one render. `The-Second-Sea.mp4` is the projected picture with the score in stereo. `The-Second-Sea-on-film.mp4` is the film itself, and its sound is read off the track, picture for picture, as a projector does ([reel.py](../reel.py)). The workflow does this by itself. A Bolex H16 records no sound: the track is what a laboratory puts on the finished reel.

```
SECOND_SEA_CAMERA=bolex SECOND_SEA_STRIP=1 python3 deliver.py master
python3 reel.py lay build/delivery/The-Second-Sea-on-film.mp4 strips.png --first 240 --count 12 --strips 3
```

**Run full tests** defaults to off for manual renders. Enable it to require the [regression workflow](../.github/workflows/test.yml) before packaging. A release runs them once, with the `extended` film.

In a render the suite runs once alongside the frame workers and reuses their bake. It covers the delivery plans, C++ and Python checks, and native 60 fps motion. A failed requested suite blocks packaging. Every movie still goes through frame, timing, stream and duration checks, plus HDR metadata and variable timestamp checks where applicable.

| Quality | Output | Internal render |
|---|---|---|
| `proofs` | Thirteen PNGs, and no film | 1280 × 544 |
| `draft` | The whole film at 640 × 272, to see it soon. 16 mm: 512 × 384 | 640 × 272 |
| `fast` | The whole film at 1280 × 544. The usual choice | 1280 × 544 |
| `master` | The whole film at 1920 × 816 | 2560 × 1088 |
| `uhd` | The whole film at 3840 × 1632 | 3840 × 1632 |
| `all` | Eight files: the whole film in four sizes, each as an `.mp4` and for a home cinema | 3840 × 1632 |
| `pixel24` | Pixel 10 HDR at 2424 × 1080, 24 fps | 4848 × 2060 |
| `pixel60` | Pixel 10 HDR at 2424 × 1080, native 60 fps | 3640 × 1547 |
| `pixelvfr` | Native variable 24/60/120 fps HDR | 2560 × 1088 |
| `reel` | Ryan's film alone, as it hangs in the projector of the bathysphere, on 16 mm with its track | 1692 × 808 |

### Passenger timing

For local delivery run `SECOND_SEA_CUT=jack python3 deliver.py fast`. Keep the same environment variable for every stage of a distributed render. Use a clean parts directory when switching cameras. The soundtrack is included in delivery. `build/director shots/arrival.json preview` and `raw` draw it, without sound. It begins on the approach to the open cabin in 36692.mp4, omits the loading screen and ends after the station lift. On this clock zero is 0:21 of the film. Cue times below are estimates from sampled gameplay. The interior is modelled after the capture.

| Passenger clock | Capture | Event |
|---|---|---|
| 0:00 | 3:19.3 | Enter the cabin. The lever at 0:03, on one knee by 0:06 |
| 0:05 | 3:24.3 | Gate and departure |
| 0:06.7 | 3:26 | Bubbles and descending shaft |
| 0:23.5 | 3:42.8 | Projector covers the window |
| 0:24.9 | 3:44.2 | First of eight slides |
| 1:11 | 4:30.3 | Resume the exterior shot at its original time zero |
| 2:23.29 | 5:42.59 → 5:55 | Dark lock, skip the loading screen |
| 2:26.09 | 5:57.8 | Begin the rise |
| 2:31.29 | 6:03 | Pass the twin lamps |
| 2:36.69 | 6:08.4 | Settle at the platform |
| 2:37.29 | 6:09 | End |

Edit `production.ride.ascent` in arrival.json. The lift occupies `seconds` whole seconds. `rise` and `settle` are seconds after the dark lock. The estimated `height` of 35 city units is 3.5 m, for the craft as the wide view sees it. The passenger's room rises by `climb` metres. The exterior camera travels between `wideFrom` and `wideTo` looking at `wideAim`. The passenger view rises past marble and twin lamps to a modelled landing, seen through the hatch.

Run `python3 director/import_projector.py /path/to/37368.mp4` to take Ryan's film out of the owner's capture: its eight pictures, straightened and without the glow of the projector, and its sound, both under ignored `local-assets/projector/`. `assets/unpack.py` installs the same pictures. Without them the director uses the eight older stills, and without those it generates skyline graphics. The sound goes on the track of the reel below and nowhere else: it is not in the score. Edit the cues in `production.ride.boarding` in arrival.json.

What hangs in the projector is a film ([feature.hpp](../director/feature.hpp)): 1,101 pictures, 24 a second, with five empty ones before each of the eight, as in the capture. To have the film itself, with its perforations and its sound:

```
python3 reel.py ryan Ryans-Film.mp4
```

The workflow makes it with **Quality** `reel`. The eight pictures are in the asset pack, the voice of the capture is not. Where that is missing, as in the workflow, the track holds what our own score plays during those 46 seconds.

 Duration is in whole seconds. If changing it, shift the exterior PixelVFR cues by the same amount. The director session clock uses −71 through 0 for boarding and projection. The wide camera samples the lighthouse shot from `wideStart` to frame 612. The vehicle leaves the lock at `shaft` and curves toward the first city position with the Z offset controlled by `arc` in city units. Raw delivery starts at frame −1596: 504 of the story, then −1092 for the wait, which ends at frame 612. For example, `build/director build/trailer.json raw -1092 612 480` streams the 71 seconds of the wait in RGB24 at 480×204.

### PixelVFR

Choose `pixelvfr` in Render film. The output is `The-Second-Sea-Pixel-VFR.mp4`, a 2424 × 1080 HEVC Main 10 HDR10 movie with one compensated phone-speaker track (24-bit stereo FLAC at 48 kHz).

Edit [pixelvfr.json](../shots/pixelvfr.json) without recompiling. It is one list of up to 64 cues. Start times are seconds from the beginning of the film. Start at zero and switch on a whole frame of the preceding cadence. Use 24, 60 or 120 fps. The final cue must fill the remaining duration exactly.

The schedule renders 8,221 pictures, with 24 fps in the opening, 60 fps during launch, 24 fps through the rest of the wait and 60 or 120 fps through the main city movement before the 24 fps dock approach. The director samples the scene at every presentation tick and scales rain streak exposure with frame duration. Physics still uses the existing bake. There is no optical flow or automatic motion analysis.

The lossless parts carry pictures in sequence. PixelVFR converts their full-range RGB directly to HDR10 PQ, checks decoded RGB hashes during encoding and verifies every final packet timestamp and duration on a 120 Hz clock. It skips the intermediate H.264/AAC movie, contact sheet and extra audio exports. The shared bake still produces surround for tests. Render workers skip the baked audio download. The smaller internal image reduces supersampling, so inspect fine lettering and railings for shimmer. The audio timeline stays continuous. Rebuild all parts after editing cues. Test sustained 120 fps decoding, frame pacing and power use on the target phone before treating this as a delivery master.

```sh
python3 deliver.py pixelvfr --plan
python3 deliver.py pixelvfr
```

### Native Pixel60

The edit and audio cues remain on the 24 fps authoring timeline. For each half-open job interval, convert both endpoints to 60 Hz ticks with ceiling division. Adjacent jobs share the same boundary. The film has 10,698 pictures at 60 fps. The last one extends 1/120 second beyond the soundtrack, because the film has an odd number of 24 fps ticks.

The director renders each tick directly. Its camera, lighting and procedural animation use fractional time. The existing ocean and buoy bakes supply adjacent physics states, with rain advanced using its velocity. The solver still runs at the original cadence. The HDR encoder rejects a 24 fps input for Pixel60. Render artifacts from older interpolated runs cannot be mixed with these jobs.

`all` draws every frame once, in 4K, and makes the other sizes from that:

| Size | `.mp4`, plays everywhere | `.mkv`, for a home cinema |
|---|---|---|
| 4K · 3840 × 1632 | Stereo and 5.1, to be chosen in the player | Dolby Digital 5.1, DTS 5.0 and stereo, to be chosen in the player |
| 1440p · 2560 × 1088 | The same two | The same three |
| 1080p · 1920 × 816 | The same two | The same three |
| 720p · 1280 × 544 | The same two | The same three |

The two files of a size show the very same pictures. The 5.1 mix is a mix of its own, not stereo spread out: the sea is all round the listener. DTS is in 5.0 because the free encoder spoils the subwoofer channel. The front speakers have that sound instead, and a receiver sends it on to the subwoofer. `theatre()` in [deliver.py](../deliver.py) has the details. DTS-HD, DTS:X and Dolby Atmos cannot be made with free tools.

## Choosing the sound

Each standard MP4 has two sound tracks, and whoever is watching picks one in the player's menu for audio:

| Track | For |
|---|---|
| **Stereo** | Any speakers and headphones. It is the one that is on at first |
| **5.1 Surround** | Spatial Audio on a phone, or six speakers |

In VLC the menu is **Audio → Audio track**. A player without such a menu, like most web browsers, plays the stereo track. A website that takes an upload may keep only one of the two.

## Spatial Audio on a Pixel phone

The phone turns the 5.1 track into a room round the listener.

| Earbuds | What the phone does with it |
|---|---|
| Pixel Buds 2a | Spatial Audio without head tracking, which Google calls stereo Spatial Audio |
| Pixel Buds Pro, Pixel Buds Pro 2 | Spatial Audio, and with head tracking the sound stays with the screen when the head turns |

Both need a Pixel 6, Pixel 6 Pro or newer. Switch it on under **Settings → Connected devices →** the earbuds **→ Spatial Audio**. **Head tracking** is a switch of its own there, and is off at first. [Google's page](https://support.google.com/googlepixelbuds/answer/12921041) has the details.

Then choose **5.1 Surround** in the player. Apps built on Android's own player take that track by themselves while Spatial Audio is on. The app has to pass 5.1 on to the phone. Google names streaming apps such as YouTube for this and says nothing about files of one's own, so not every player may do it. None of this has been tried on a phone yet.

## Versions for a Samsung TV and a Pixel 10

Of these two device targets, Actions currently supports only the Pixel 10. They use static HDR10 metadata. Full-length validation and physical playback checks remain open. The table describes delivery targets. Native 60 fps rendering is still planned.

| | Samsung TV | Pixel 10 |
|---|---|---|
| Picture | 3840 × 2160, of which the film fills 3840 × 1608 | 2424 × 1080. Drawn larger and scaled down: at 24 fps from 4848 × 2060, at 60 fps from 3640 × 1547 |
| Shape | 2.39:1, 12 lines trimmed at the top and at the bottom | 2.2444:1. The director frame is center-cropped horizontally before resizing |
| Frame rate | 24 and 60, 180° shutter | Native 24, 60 or variable 24/60/120 fps |
| Video | HEVC Main 10, HDR10, CRF 14–16, peak 50 Mbps | HEVC Main 10, HDR10, CRF 14–16, peak 45 Mbps |
| Colour | P3 within BT.2020, PQ, 300 nits | P3 within BT.2020, PQ, 2,000 nits |
| Sound tracks | Soundbar in FLAC 24/48, the same in AAC, Stereo, 5.1 in Dolby Digital | Compensated phone speakers in FLAC 24/48, headphones in FLAC 24/48, 5.1 AAC-LC 48 kHz for Android Spatial Audio |
| File | `.mkv` | `.mp4` |

The planned presets are `tv24`, `tv60`, `archive` (12-bit 4:4:4 PQ), `tv-test` and `pixel-test`. Use the playback notes below when testing on hardware.

### Playing the TV file

1. Copy the `.mkv` to a USB stick formatted as exFAT or NTFS, and put it into the TV.
2. On the TV, choose the picture mode **Filmmaker** or **Movie**.
3. Switch motion smoothing off, for 24 and for 60 fps. Samsung calls it **Auto Motion Plus** or **Picture Clarity**. Otherwise the TV invents pictures of its own, and the difference between the two rates is lost.
4. Set the digital sound output to **PCM** for the Soundbar track, and switch off any 3D or surround mode on the bar. That track already holds its own.
5. Pick the sound track in the player's menu. If the FLAC track is silent, take the AAC one.

### Playing the Pixel file

1. Open the `.mp4` in VLC, and hold the phone sideways, full screen.
2. Switch **Smooth Display** on. For the brightest highlights switch adaptive brightness off and turn the brightness up.
3. PixelVFR uses the phone speakers mix. For Pixel24 and Pixel60 choose among **Phone speakers**, **Headphones**, or **5.1** with Pixel Buds and [Spatial Audio](#spatial-audio-on-a-pixel-phone).
4. If the picture looks flat and grey, the player has turned HDR into ordinary video. Try another player.

These are settings to try. Nobody here has tested them on the devices. The names in the menus differ between Samsung's model years.

## Local packages and checksums

The workflow keeps movie artifacts or a proof ZIP for 30 days. For local director movies, follow [the director commands](DIRECTOR.md). The source inspector (`make inspector`) and the cue list go by the clock of the story and are not in the packages.

For a local package run `make test && python3 deliver.py fast`. Package contents vary by preset. It writes the video, the disclaimer, a contact sheet, a pre-encode hash for every frame, the WAVs in stereo and 5.1, tool versions and checksums to `build/delivery/`. With `proofs` there are twelve PNGs instead of the video, contact sheet and list of hashes. Each success replaces the previous package. To spread a render over your own machines, see the notes at the top of [deliver.py](../deliver.py).

To check a download, compare its `sha256sum` with the one in the run summary. To check a local package, run `sha256sum -c SHA256SUMS` inside `build/delivery/`.

## Welcome to Rapture

All three cameras use the prepared 110-second cue in `assets/welcome.opus`.
Local and Actions bakes require FFmpeg. A missing recording stops the bake.
PixelVFR derives its single speaker track from the same stereo master.
The six-second split-level preview precedes the music cue.

To audition a private 1:53 recording locally, set `SECOND_SEA_WELCOME` to
its absolute path. Unset it to return to the packaged cue on the next bake.

```sh
export SECOND_SEA_WELCOME="$HOME/Music/Welcome to Rapture.mp3"
python3 film.py bake
```

The main musical passage in the gameplay reference aligns with the album
track at an offset of 236.422375 seconds. The reference reaches the city at
270.300 seconds, which maps to 92 seconds in all three cuts. The recording therefore
starts at 58.122375 seconds, at its original speed. The mix fades in over
three seconds and returns to the original score from 160.122 to 168.122
seconds during arrival. The stereo recording feeds the front pair in 5.1.
The sound effects and the final ascent stay on the shared film clock.
