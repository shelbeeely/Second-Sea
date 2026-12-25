# The Second Sea

> **The Second Sea is an unofficial, non-profit fan work. It is not affiliated with or endorsed by 2K Games or Take-Two Interactive.**
>
> It is free and strictly non-commercial: never sold, never monetized, no ads, no donations, no merchandise. If you share it, keep it that way and keep this notice with it. The full wording is in [DISCLAIMER.md](DISCLAIMER.md).

It begins under water. A whale rises towards a light, and the glow of a city lies on her belly. The camera comes close to her eye, where the lights of that city show. She sings three notes, her iris lights up, and it becomes the lamp of a lighthouse. The lamp answers with three flashes into an Atlantic storm, and lightning strikes the winged statue that carries it. She is never seen above the water. Out on the open sea the storm moves off and the moon comes out while the lens sinks. Then both seas share one frame, the light above the water line and the dark below it. A lock opens in the rock, and a bathysphere swims out of it and down: past the depth plates, past crabs in its searchlight, past the whale and her calf and out over the drowned city, until it goes in under four lit arches, ALL GOOD THINGS / OF THIS EARTH / FLOW / INTO THE CITY. A sign rises out of the sea: SECOND SEA. Then, without a cut, the camera draws back, and walls of glass close in around that frame from its edges. The ocean, the tower, the sign, the whole city and the mountain it stands on are in an Art Deco bottle, in a room by the window, close to Jones Beach, New York.

**Trailer: 63 seconds · 1,512 frames · 24 fps · from 1280 × 544 to 3840 × 1632 · stereo or 5.1 surround, as the viewer chooses · on request in HDR [for a Samsung TV and a Pixel 10](#versions-for-a-samsung-tv-and-a-pixel-10)**

This repository contains the source and production pipeline for the trailer, which also serves as a visual prologue. A separate **narrative short of about five minutes**, set in the same *Second Sea* world, is in development. The trailer is not the five-minute film and should remain a distinct deliverable.

Every frame of the trailer is computed by the source in this repository. A small C++ program on the CPU ray traces the lighthouse, the city and the bottle, rasterises the whales, marches the sea and the murk, and writes raw pixels to FFmpeg. NumPy and SciPy synthesise the music and sound. Blender supplies simulation data only: waves, rain and a buoy. It never renders a picture.

A language model helped write the source. The build uses no image, video, speech or music generation model, and reads no footage, textures, samples or recordings. The title is the project owner's own logo, drawn by the renderer from its outlines and formulas. The badge on the neck of the bottle is the BIOSHOCK badge, drawn by formula after pictures the owner supplied ([record](docs/ASSET_REGISTER.md)). The build bundles one third-party asset, the figure of the statue in the city, credited below. After dependencies are installed, rendering works offline.

The figure of the statue in the city is the 3D model ["BioShock statue"](https://cults3d.com/en/3d-model/gadget/bioshock-statue) by JlJ, used under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). It was stood upright, scaled, shaded smoothly and lit, and given a plinth and a fan of light of our own.

The film is set in the BioShock universe. It contains no file from the games: no artwork, model, texture, music or sound. It does show the name and badge of the games on the bottle, at the owner's request, and place names and inscriptions from them. The lighthouse, its statue, the whale, the bathysphere and the station are built from code but deliberately resemble designs from the games, as the [asset register](docs/ASSET_REGISTER.md) explains.

## Story and world documents

- [Five-Minute Short Film Brief](docs/SHORT_FILM_BRIEF.md) — separates the planned five-minute narrative short from the existing 63-second trailer and proposes a focused story structure.
- [Robotics Bible](docs/ROBOTICS_BIBLE.md) — McClendon's robotics program, MAIA consciousness, complete model catalog, manufacturing history and the siphonophore-inspired biomechanical Big Daddy program.
- [Active Production Checklist](docs/ACTIVE_CHECKLIST.md) — live task-by-task checklist on `main`; update it as work is completed.

## Trailer production documents

- [Creative Direction V2](docs/CREATIVE_DIRECTION_V2.md) — active creative authority for the existing trailer's Rapture aesthetic, typography, new score, picture quality and creative acceptance.
- [Roadmap](docs/ROADMAP.md) — where the renderer goes next: light transport, bounced light, volumes, a finer sea, antialiasing and motion blur.
- [Production Status](docs/PRODUCTION_STATUS.md) — concise current state, blockers and release readiness.
- [Visual Design Bible](docs/VISUAL_BIBLE.md) — lighthouse silhouette, guardian, materials, palette, the HDR grade of every scene, cetacean design, camera grammar, lighting and sound identity.
- [Storyboard and Shot Specification](docs/STORYBOARD.md) — six timed shots, frame ranges, dramatic purpose, camera/action/sound notes and required review frames.
- [Where Things Are](docs/RAPTURE_MAP.md) — which place of Rapture stands where in the city, and why; the rock under it; how people get about.
- [Asset and Reference Register](docs/ASSET_REGISTER.md) — provenance and distinction between supplied references and procedural runtime assets.
- [Review Log and Acceptance Gates](docs/REVIEW_LOG.md) — observed defects, required evidence and delivery sign-off.

**Continuity rule:** Creative Direction V2 and the six-shot storyboard govern the 63-second trailer. The Robotics Bible and Five-Minute Short Film Brief govern development of the wider world and planned narrative short. Do not overwrite one deliverable's runtime or story with the other's.

## Render the trailer in GitHub Actions

Open [Render film](https://github.com/shelbeeely/Second-Sea/actions/workflows/render.yml), select **Run workflow** on `main`, pick the cut and choose a quality. After the run passes, follow **Download it** in its summary. The download is `The-Second-Sea.mp4` itself, not a ZIP, with [stereo and 5.1 to choose from](#choosing-the-sound). Every push to `main` that changes more than Markdown requests the `fast` film. Anything larger, and every version for one screen, is rendered only when someone picks it here. Pull requests that change more than Markdown run the tests and draw the stills. The workflow can read the repository but not write to it, and needs no custom secrets.

The work is spread over several machines. One job bakes the physics, clouds and score. Up to eighteen jobs then render a part of the film each, and another runs the tests. The 4K and Pixel sizes go out as 64 small parts in one queue, and the next free machine takes the next part. What a slow or broken machine did not finish is drawn again by others. Stills are drawn only for `proofs`. The `package` job starts when every part is there and the tests have passed. It encodes the parts as one film, checks the result, prints the fingerprint of every frame to its log and uploads the film. Solved physics is kept between runs until a solver script changes. Expect about ten minutes for `fast`, about twenty for `master` and about forty-five for `all`. These are estimates from earlier runs. `pixel24` and `pixel60` are planned to take under two hours, which no full run has shown yet. Artifacts named `work-film` and `part-` only pass files between the jobs. The last job removes them. After a failure they expire in a day.

| Quality | Output | Internal render |
|---|---|---|
| `proofs` | Twelve PNGs, and no film | 1280 × 544 |
| `fast` | The whole film at 1280 × 544. The usual choice | 1280 × 544 |
| `master` | The whole film at 1920 × 816 | 2560 × 1088 |
| `uhd` | The whole film at 3840 × 1632 | 3840 × 1632 |
| `all` | Eight files: the whole film in four sizes, each as an `.mp4` and for a home cinema | 3840 × 1632 |

`all` draws every frame once, in 4K, and makes the other sizes from that:

| Size | `.mp4`, plays everywhere | `.mkv`, for a home cinema |
|---|---|---|
| 4K · 3840 × 1632 | Stereo and 5.1, to be chosen in the player | Dolby Digital 5.1, DTS 5.0 and stereo, to be chosen in the player |
| 1440p · 2560 × 1088 | The same two | The same three |
| 1080p · 1920 × 816 | The same two | The same three |
| 720p · 1280 × 544 | The same two | The same three |

The two files of a size show the very same pictures. The 5.1 mix is a mix of its own, not stereo spread out: the sea is all round the listener until the bottle closes over it. DTS is in 5.0 because the free encoder spoils the subwoofer channel. The front speakers have that sound instead, and a receiver sends it on to the subwoofer. `theatre()` in [deliver.py](deliver.py) has the details. DTS-HD, DTS:X and Dolby Atmos cannot be made with free tools.

#### Choosing the sound

Every `.mp4` has two sound tracks, and whoever is watching picks one in the player's menu for audio:

| Track | For |
|---|---|
| **Stereo** | Any speakers and headphones. It is the one that is on at first |
| **5.1 Surround** | Spatial Audio on a phone, or six speakers |

In VLC the menu is **Audio → Audio track**. A player without such a menu, like most web browsers, plays the stereo track. A website that takes an upload may keep only one of the two.

#### Spatial Audio on a Pixel phone

The phone turns the 5.1 track into a room round the listener.

| Earbuds | What the phone does with it |
|---|---|
| Pixel Buds 2a | Spatial Audio without head tracking, which Google calls stereo Spatial Audio |
| Pixel Buds Pro, Pixel Buds Pro 2 | Spatial Audio, and with head tracking the sound stays with the screen when the head turns |

Both need a Pixel 6, Pixel 6 Pro or newer. Switch it on under **Settings → Connected devices →** the earbuds **→ Spatial Audio**. **Head tracking** is a switch of its own there, and is off at first. [Google's page](https://support.google.com/googlepixelbuds/answer/12921041) has the details.

Then choose **5.1 Surround** in the player. Apps built on Android's own player take that track by themselves while Spatial Audio is on. The app has to pass 5.1 on to the phone. Google names streaming apps such as YouTube for this and says nothing about files of one's own, so not every player may do it. None of this has been tried on a phone yet.

### Versions for a Samsung TV and a Pixel 10

> **Pixel 10 delivery implementation in progress:** native framing, dedicated phone mixes and the HDR10 encoder are integrated in source. The presets are not considered ready until a complete GitHub Actions render and stream validation pass. HDR10+ dynamic metadata and the 120 fps water experiment remain separate follow-up work.

Two versions are made for the owner's own screens: a Samsung 55" Crystal UHD with an onn 20" soundbar on the optical cable, and a Pixel 10. Each has its own frame, its own [HDR grade for every scene](docs/VISUAL_BIBLE.md#scene-grades) and its own sound. [PRODUCTION.md](PRODUCTION.md#two-screens) says how they are made, and why some numbers are not the ones first asked for.

| | Samsung TV | Pixel 10 |
|---|---|---|
| Picture | 3840 × 2160, of which the film fills 3840 × 1608 | 2424 × 1080. Drawn larger and scaled down: at 24 fps from 4848 × 2160, at 60 fps from 3636 × 1620 |
| Shape | 2.39:1, 12 lines trimmed at the top and at the bottom | 2.2444:1. The camera sees a little more above and below, and nothing is cropped |
| Frame rate | 24 and 60, 180° shutter | 24 and 60, 180° shutter. The owner prefers 60 |
| Video | HEVC Main 10, HDR10, CRF 14–16, peak 50 Mbps | HEVC Main 10, HDR10, CRF 14–16, peak 45 Mbps |
| Colour | P3 within BT.2020, PQ, 300 nits | P3 within BT.2020, PQ, 2,000 nits |
| Sound tracks | Soundbar in FLAC 24/48, the same in AAC, Stereo, 5.1 in Dolby Digital | Compensated phone speakers in FLAC 24/48, headphones in FLAC 24/48, 5.1 AAC-LC 48 kHz for Android Spatial Audio |
| File | `.mkv` | `.mp4` |

Use **Run workflow** and choose `pixel24` or `pixel60`. A push whose commit subject starts with `[pixel24]` or `[pixel60]` also selects that preset; ordinary pushes render `fast`. The Pixel presets currently target static-metadata HDR10; they do not claim HDR10+ dynamic metadata. The Samsung presets, archive master and device test clips are not yet exposed by the workflow.

| Preset | What it makes |
|---|---|
| `tv24` | The whole film for the TV at 24 fps |
| `tv60` | The same at 60 fps. Everything else is as in `tv24` |
| `pixel24` | Native 2424 × 1080 Pixel frame, supersampled from 4848 × 2160 at 24 fps; HEVC Main 10, HDR10/PQ, 2,000-nit mastering metadata |
| `pixel60` | Native Pixel frame, supersampled from 3640 × 1623; motion-compensated 24-to-60 fps interpolation, HEVC Main 10 HDR10. This is interpolated output, not 60 independently rendered temporal samples |
| `archive` | The archive master: 3840 × 1632, 24 fps, 12 bits, 4:4:4, PQ, highlights up to 4,000 nits, near lossless |
| `tv-test` | Not yet implemented; reserved for the Samsung HDR and soundbar playback checks |
| `pixel-test` | Not yet implemented. Planned: brightness patches, all audio tracks, HDR playback check and a short 120 fps water experiment |

Start with the test clip. It shows in 20 seconds whether a player keeps the HDR and plays every track. A TV or Pixel film is at most about 400 MB. The large presets are split into many small parts, which up to 20 machines work through. If a part fails, it can be repeated alone. How long each preset takes: `TODO(measure)`. The files expire after 30 days like all others, so download the archive master in time.

#### Playing the TV file

1. Copy the `.mkv` to a USB stick formatted as exFAT or NTFS, and put it into the TV.
2. On the TV, choose the picture mode **Filmmaker** or **Movie**.
3. Switch motion smoothing off, for 24 and for 60 fps. Samsung calls it **Auto Motion Plus** or **Picture Clarity**. Otherwise the TV invents pictures of its own, and the difference between the two rates is lost.
4. Set the digital sound output to **PCM** for the Soundbar track, and switch off any 3D or surround mode on the bar. That track already holds its own.
5. Pick the sound track in the player's menu. If the FLAC track is silent, take the AAC one.

#### Playing the Pixel file

1. Open the `.mp4` in VLC, and hold the phone sideways, full screen.
2. Switch **Smooth Display** on. For the brightest highlights switch adaptive brightness off and turn the brightness up.
3. Pick the sound track: **Phone speakers**, **Headphones**, or **5.1** with Pixel Buds and [Spatial Audio](#spatial-audio-on-a-pixel-phone).
4. If the picture looks flat and grey, the player has turned HDR into ordinary video. Try another player.

These are settings to try. Nobody here has tested them on the devices. The names in the menus differ between Samsung's model years.

### The original cut, local packages and checksums

Choose `current` to render the selected branch, or `original` to render the [original cut](https://github.com/shelbeeely/Second-Sea/tree/original-cut) with the current packaging tools. The original is 45 seconds long, or 1,080 frames, and eight of the stills fall inside it. It has stereo sound only. Each movie must decode, contain every frame, pass timing checks and match the independent stills before upload. A run leaves one download, the film. `all` leaves its eight files, and `proofs` a ZIP of the stills. They expire after 30 days. Save a copy to keep a particular render.

For a local package run `make test && python3 deliver.py fast`. Substitute any quality from the table. It writes the video, the disclaimer, a contact sheet, a pre-encode hash for every frame, the source inspector, twelve separately rendered PNGs, the WAVs in stereo and 5.1, cue list, tool versions and checksums to `build/delivery/`. With `proofs` there is no video, contact sheet or list of hashes. Each success replaces the previous package. The presets for the two screens are started the same way, for example with `python3 deliver.py tv-test`. To spread a render over your own machines, see the notes at the top of [deliver.py](deliver.py).

To check a download, compare its `sha256sum` with the one in the run summary. To check a local package, run `sha256sum -c SHA256SUMS` inside `build/delivery/`.

## Watch and inspect the trailer

`make movie` and `make inspector` put `The-Second-Sea.mp4` and `Frame-Inspector.html` side by side in `build/`. A local package holds both too. The workflow leaves only the MP4. Open the HTML in a browser and use **Open local MP4** if automatic loading fails. The inspector also works as a source reader without video. It includes every shot state, the timed score events, the film source and the frame fingerprints. The HTML snapshot is for reading. Edit the files in the project to change the film.

Try frame **162** for the call, **216** for the great bolt, **300** for her rise, **415** for the eye's answer, **498** for the closed lid, **924** for the city, **1030** for the arches, **1232** for the glass closing in, **1340** for the city in the bottle or **1478** for the whole of it. The numbered buttons jump between shots. The arrow keys step frames with the page focused, Shift moves a second, and Space plays or pauses. For pixel comparisons use the lossless PNG command below. Browsers seek in the compressed preview and can round presentation timestamps.

## Build on Linux or WSL2

The render workflow is the reference for frame hashes. A list of them can be kept in `review/reference.frames`; there is none for this cut until a `master` of it has been asked for. The workflow uses Debian 13 on x86-64 with GCC 14.2, Blender 4.3.2, FFmpeg 7.1.6, Python 3.13.5, NumPy 2.2.4 and SciPy 1.15.3. On another machine the last bit can differ, so expect some hashes to differ while the picture looks the same. The first bake needs about 1.2 GiB of cache. Allow 2 GiB of free disk and several GiB of RAM. The renderer uses every core and, where the processor has it, AVX2. The pixels are the same without.

A distribution-package build uses these commands.

```sh
sudo apt-get update
sudo apt-get install build-essential blender ffmpeg python3 python3-numpy python3-scipy
make test
make movie
make inspector
```

To use NumPy 2.3.5 and SciPy 1.17.0 on an existing Python 3.12 installation, activate a virtual environment and run `python3 -m pip install -r requirements.txt`. Blender uses its own Python environment. To select an installed Blender binary or use fewer cores, run `BLENDER=/path/to/blender JOBS=3 make movie`. `make -j4 test` runs the test programs side by side. After copying `build/` to a machine with an older processor, rebuild with `make -B ARCH= build/renderer`. The project uses relative paths from its own root.

## Work on a trailer shot

```sh
python3 film.py inspect 415
python3 film.py frame 415
python3 film.py movie --start 360 --end 504 -o build/iris.mp4
make preview
python3 review.py sheet
```

The frame command writes `build/frame-0415.png`. Frame indices start at zero. The end of a clip is exclusive. Frame 415 covers samples 830000 through 831999 in each audio channel. The inspect command prints the camera, whale pose and lighting state, and needs no bake for that. Once the score has been built it adds the active cue list.

`make preview` produces a 960 × 408 review movie. `make movie` renders at 2560 × 1088 internally and downsamples to 1920 × 816 with Lanczos filtering. Use `--width 3840 --internal 3840` for a larger 3840 × 1632 render, and the [options of the renderer](#options-of-the-renderer) for anything beyond the everyday picture. The cloud field and physics grids have fixed resolution. Renders of different sizes can differ in fine grain, bloom and subpixel coverage.

### Options of the renderer

`film.py` and `deliver.py` start `build/renderer`, which writes raw pictures to its output. It can also be called by hand:

```sh
build/renderer build/cache WIDTH [OPTIONS] FRAME [FRAME ...]
```

| Option | What it does |
|---|---|
| `--new scatter` | Light that goes into skin, waves and leaves and comes out elsewhere. Being tried out: see the [roadmap](docs/ROADMAP.md#8-subsurface-scattering) |
| `--shape pixel` | The frame of the Pixel 10, 2.2444:1. The view opens by about 2.4% at the top and at the bottom, round the same centre |
| `--rate 24`, `60` or `120` | Pictures a second. Frames are then counted at this rate, so frame 216 at 24 is frame 540 at 60 |
| `--shutter N` | Averages N moments over the open 180° shutter, never across a cut |
| `--grade tv`, `pixel` or `archive` | The [grade of every scene](docs/VISUAL_BIBLE.md#scene-grades) for that screen, as 16-bit RGB in BT.2020 and PQ. Without it a picture has eight bits a colour |
| `--light FILE` | With `--grade`: writes one line of JSON for each frame with its brightness in nits. HDR10+ is made from that |

Without any of them every picture is drawn as it is for the 720p film. [options.h](src/options.h) reads them.

## Read the trailer

| Frames | Shot | Start here |
|---|---|---|
| 0–107 | Undertow | [Looking up through the surface](src/abyss.h), [whale](src/cetacean.h), [the glow of the city on her](src/cut.h) |
| 108–251 | Iris | [Eye and hide](src/cetacean.h), [her three notes](score.py), [how it becomes the lamp](src/main.cpp) |
| 252–359 | The call | [Fresnel optic and guardian](src/model.h), [ray tracer](src/trace.h), [rain](src/weather.h), [thunder](score.py) |
| 360–1187 | The second sea | [The storm sea](src/sea.h), [the bolts](src/bolt.h) and [when they strike](src/storm.h), [buoy and clapper](buoy.py), [Camera and staging](src/cut.h), [split water line](src/abyss.h), [the bathysphere and its searchlight](src/dive.h), [what it passes on the way down](src/sights.h), [the plan of the city](src/rapture.h), [its landmarks](src/landmarks.h), [the arches and the station](src/entrance.h), [what must hold on that way](tests/descent.cpp), [the sign](src/sign.h), [its rise and the water coming off it](src/title.h) |
| 1188–1511 | The bottle | [Glass, water, room and desk](src/bottle.h), [the shape of the glass](src/flask.h), [the mountain](src/seamount.h), [the move](src/cut.h), [what must fit inside](tests/bottle.cpp) |

What belongs to no single shot:

| File | What it holds |
|---|---|
| [src/storm.h](src/storm.h) | The eight strikes: when, and how bright. `STRIKES` in [score.py](score.py) has the same ones with their thunder, and a test compares the two |
| [src/bolt.h](src/bolt.h) | How a bolt grows, branches, flashes and fades |
| [src/grade.h](src/grade.h) | The HDR grade: exposure, black, contrast, highlights and colour of every scene for each screen |
| [src/options.h](src/options.h) | The renderer's options |
| [soundbar.py](soundbar.py), [phone.py](phone.py) | The mixes for the soundbar and for the speakers of the Pixel, both made from the 5.1 mix |
| [deliver.py](deliver.py) | Every quality and preset, and the checks of the finished files |
| [tests/](tests) | Checks of the picture in C++, one program for each subject, and of film, sound and files in Python |

The render order is in [main.cpp](src/main.cpp). [Production notes](PRODUCTION.md) document the physics, the artistic approximations and the checks. The [score map](docs/SCORE_MAP_V2.md) describes the music.

## Review a change

```sh
make test
make verify
python3 review.py verify 415 564 1210
python3 review.py diff build/The-Second-Sea.frames
git diff -- src/cut.h src/cetacean.h score.py
```

Each master render writes a text manifest beside the MP4. It records a SHA-256 digest for each uncompressed 1920 × 816 RGB frame before YUV conversion. The review command reports changed ranges and exits 1 on a difference. The `package` job of the workflow prints the same manifest to its log, between two marker lines. GitHub puts the time before every line of a log. Take it off before you compare. Compare full-length renders at the same resolution. Clip manifests count from zero within the clip. An audio-only edit can leave every picture hash unchanged. Use the WAV and cue list to review sound.

The strict check targets the reference toolchain, which is the workflow's own. On another machine the last bit can differ, and `make verify` or `review.py verify` then reports frames that look the same. Floating point, solver implementations, resampling and codecs can change between builds. The portable tests check motion, timing, repeatability, sound and muxing without assuming cross-platform byte equality. Blender's ocean solver differs in the last bit from one bake to the next, which can move a pixel by one level, so compare renders that share a bake. The [render workflow](.github/workflows/render.yml) publishes a render only if the portable tests pass.

## Version control

Keep the source and reference manifest in Git. The ignored `build/` directory holds generated caches, binaries and exports. Attach the trailer to a release for convenient playback. If the distribution includes `The-Second-Sea.bundle`, restore its history with `git clone The-Second-Sea.bundle the-second-sea`. The separate source directory contains the same tracked files.

Local builds stay on disk. Actions uploads the films as run artifacts, or the stills for `proofs`. Generated media and simulation caches stay out of Git.
