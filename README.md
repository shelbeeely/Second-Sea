# The Second Sea

[![Jack's view of the burning wreck, a lighthouse in a storm and a bolt of lightning, with the words Would You Kindly in red across the sky](docs/pictures/banner.jpg)](docs/pictures/banner.jpg)

> **The Second Sea is an unofficial, non-profit fan work. It is not affiliated with or endorsed by 2K Games or Take-Two Interactive.**
>
> It is free and strictly non-commercial: never sold, never monetized, no ads, no donations, no merchandise. If you share it, keep it that way and keep this notice with it. The full wording is in [DISCLAIMER.md](DISCLAIMER.md).

The picture as a wallpaper: [desktop, 3840 × 2160](docs/pictures/desktop.jpg) and [phone, 2160 × 4848](docs/pictures/phone.jpg).

Jack sinks through the wreckage above Rapture. A whale sings three notes. A lighthouse answers with three flashes. A bathysphere descends beneath the tower to Rapture.

**[One Rapture](docs/ONE_RAPTURE.md)** is the project’s continuity rule. The city beneath the lighthouse in the split-level shot is the city the bathysphere enters. Every camera observes that same world.

There is one film: 2:58.29 at 24 fps (4,279 frames), in one take from the lamp to the station. `make trailer` draws all of it to `build/The-Second-Sea.mp4`, and `make trailer TRAILER_WIDTH=640` a small one. The [storyboard](docs/STORYBOARD.md) goes through it, and [arrival.json](shots/arrival.json) holds the way down. Install the [director dependencies](docs/DIRECTOR.md) first.

## Explore the underwater city

The [AI director](docs/DIRECTOR.md) calls the film renderer directly. Build with `make director bake`, then try `python3 film.py frame 924 --shot shots/rapture.json --width 640`. Edit [film framing](shots/film.json) or [the city camera](shots/rapture.json) without rebuilding. [Layout mode](shots/descent.json) is a separate fast proxy for scouting.

Run `python3 assets/unpack.py` for the prepared render inputs. Add `--studies` for the editable Lighthouse scenes, motion tracks and neon kit. See [asset setup](assets/README.md) for the render settings.

Ride with the [bathysphere](shots/bathysphere.json), [watch the whales](shots/whales.json) or direct the [wide storm camera](shots/match.json). See [camera locks and reflections](docs/DIRECTOR.md#camera-locks) for local mounts and JSON session overrides.

## Render the trailer

Open [Render film](https://github.com/shelbeeely/Second-Sea/actions/workflows/render.yml), choose **Run workflow** on `main`, and choose a camera: `extended` for the wide view, `jack` for the story through Jack's eyes, or `follow` to go behind Jack and then behind the bathysphere. Keep `fast` for a 720p MP4. All three tell the same story, run 2:58.29 and use the same soundtrack. Each run renders only the selected view. Download the film from the run summary. Choose `proofs` for stills only. **Opening title** is `words` by default, “Would you kindly” alone. `sign` adds SECOND SEA rising out of the sea above it.

See the [delivery guide](docs/DELIVERY.md) for other resolutions, Pixel 10 HDR, audio tracks and checksums. For local builds, [start here](#build-on-linux-or-wsl2).

## Project guide

| Task | Start here |
|---|---|
| Work here as a coding agent | [AGENTS.md](AGENTS.md) |
| Check release readiness | [Production status](docs/PRODUCTION_STATUS.md) · [Active checklist](docs/ACTIVE_CHECKLIST.md) · [Review log](docs/REVIEW_LOG.md) |
| Plan a shot | [Creative direction](docs/CREATIVE_DIRECTION_V2.md) · [Storyboard](docs/STORYBOARD.md) · [Visual bible](docs/VISUAL_BIBLE.md) · [Score map](docs/SCORE_MAP_V2.md) |
| Work on the renderer | [Shot sources](#read-the-trailer) · [Production notes](PRODUCTION.md) · [Roadmap](docs/ROADMAP.md) |
| Explore the setting | [Rapture map](docs/RAPTURE_MAP.md) |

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

## Watch and inspect the trailer

Open `build/Frame-Inspector.html` and select **Open local MP4** to load `build/The-Second-Sea.mp4`. The inspector also shows shot state, score events and source without a video.

Use the arrow keys to step through frames, Shift with an arrow to move one second, and Space to toggle playback. Try **90** for the whale’s last note, **251–252** for the cut to open water, **324** for the lightning strike and **1187–1188** for the start of the pullback. Use PNGs for exact comparisons because browser seeking can round timestamps.

## Work on a trailer shot

```sh
python3 film.py inspect 198
python3 film.py frame 198
python3 film.py movie --start 0 --end 144 -o build/city-below.mp4
make preview
python3 review.py sheet
```

The frame command writes `build/frame-0198.png`. Frame indices start at zero. The end of a clip is exclusive. Frame 198 covers samples 396000 through 397999 in each audio channel. The inspect command prints the camera, whale pose and lighting state, and needs no bake for that. Once the score has been built it adds the active cue list.

`make preview` produces a 960 × 408 review movie. `make movie` renders at 2560 × 1088 internally and downsamples to 1920 × 816 with Lanczos filtering. Use `--width 3840 --internal 3840` for a larger 3840 × 1632 render, and the [options of the renderer](#options-of-the-renderer) for anything beyond the everyday picture. The cloud field and physics grids have fixed resolution. Renders of different sizes can differ in fine grain, bloom and subpixel coverage.

### Options of the renderer

`film.py` and `deliver.py` start `build/renderer`, which writes raw pictures to its output. It can also be called by hand:

```sh
build/renderer build/cache WIDTH [OPTIONS] FRAME [FRAME ...]
```

| Option | What it does |
|---|---|
| `--plain scatter` | Without the light that goes into skin, waves and leaves and comes out elsewhere, to compare: see the [roadmap](docs/ROADMAP.md) |
| `--shape pixel` | The frame of the Pixel 10, 2.2444:1. The view opens by about 2.4% at the top and at the bottom, round the same centre |

The [renderer](src/main.cpp) accepts 24 fps and one shutter sample. Higher rates, multiple shutter samples, `--grade` and `--light` are reserved and currently return an error. Pixel60 and [PixelVFR](docs/DELIVERY.md#pixelvfr) use the [director](director/main.cpp) to render native 60 fps or scheduled 24/60/120 fps pictures. [Pixel encoding](pixel.py) converts them to HDR10 at the supplied frame rate.

## Read the trailer

| Frames | Shot | Start here |
|---|---|---|
| 0–143 | City below | [Jack in the sinking cabin, then over Rapture](src/under.h), [three notes off screen](score.py) |
| 144–251 | Undertow | [Broken tail and burning fuel](src/crash.h), [the words](src/title.h), [cut to the wide storm](src/pipeline.h) |
| 252–359 | The call | [Full tower and guardian](src/model.h), [ray tracer](src/trace.h), [rain](src/weather.h), [thunder](score.py) |
| 360–3942 | The second sea | [The storm sea](src/sea.h), [the bolts](src/bolt.h) and [when they strike](src/storm.h), [buoy and clapper](buoy.py), [Camera and staging](src/cut.h), [split water line](src/abyss.h) and [what is under it](src/descent.h), [the wait and the ride](director/main.cpp), [the bathysphere and its searchlight](src/dive.h), [what it passes on the way down](src/sights.h), [the plan of the city](src/rapture.h), [its landmarks](src/landmarks.h), [the arches and the station](src/entrance.h), [what must hold on that way](tests/descent.cpp), [the sign](src/sign.h), [its rise and the water coming off it](src/title.h) |
| 3943–4278 | The lift | [The station](src/entrance.h), [the way up](director/ascent.hpp) |

What belongs to no single shot:

| File | What it holds |
|---|---|
| [src/storm.h](src/storm.h) | The eight strikes: when, and how bright. `STRIKES` in [score.py](score.py) has the same ones with their thunder, and a test compares the two |
| [src/bolt.h](src/bolt.h) | How a bolt grows, branches, flashes and fades |
| [src/options.h](src/options.h) | The renderer's options |
| [soundbar.py](soundbar.py), [phone.py](phone.py) | The mixes for the soundbar and for the speakers of the Pixel, both made from the 5.1 mix |
| [deliver.py](deliver.py) | Every quality and preset, and the checks of the finished files |
| [tests/](tests) | Checks of the picture in C++, one program for each subject, and of film, sound and files in Python |

The render order is in [main.cpp](src/main.cpp).

## Review a change

Run `make test` for portable checks. For frame comparisons, save a known-good master manifest as `review/reference.frames` before running the following commands. The repository does not ship a baseline.

```sh
make verify
python3 review.py verify 415 564 1210
python3 review.py diff build/The-Second-Sea.frames
git diff -- src/cut.h src/cetacean.h score.py
```

Each master render writes a text manifest beside the MP4. It records a SHA-256 digest for each uncompressed 1920 × 816 RGB frame before YUV conversion. The review command reports changed ranges and exits 1 on a difference. The `package` job of the workflow prints the same manifest to its log, between two marker lines. GitHub puts the time before every line of a log. Take it off before you compare. Compare full-length renders at the same resolution. Clip manifests count from zero within the clip. An audio-only edit can leave every picture hash unchanged. Use the WAV and cue list to review sound.

The strict check targets the reference toolchain, which is the workflow's own. On another machine the last bit can differ, and `make verify` or `review.py verify` then reports frames that look the same. Floating point, solver implementations, resampling and codecs can change between builds. The portable tests check motion, timing, repeatability, sound and muxing without assuming cross-platform byte equality. Blender's ocean solver differs in the last bit from one bake to the next, which can move a pixel by one level, so compare renders that share a bake. The [render workflow](.github/workflows/render.yml) validates each movie and requires the portable tests when selected. See [delivery](docs/DELIVERY.md) for automatic triggers and the manual **Run full tests** option.

Keep generated media, binaries and simulation caches in the ignored `build/` directory.

## How the film is made and credited

Every frame of the trailer is computed by the source in this repository. A small C++ program on the CPU ray traces the lighthouse and the city, rasterises the whales, marches the sea and the murk, and writes raw pixels to FFmpeg. NumPy and SciPy synthesise the music and sound. Blender supplies simulation data only: waves, rain and a buoy. It never renders a picture.

A language model helped write the source. The build uses no image, video, speech or music generation model, and reads no footage. The title is the project owner's own logo, drawn by the renderer from its outlines and formulas. What it reads of others, such as Jack's figure and the approved cue of music, is in the [asset register](docs/ASSET_REGISTER.md). After dependencies are installed, rendering works offline.

The figure of the statue in the city is the 3D model ["BioShock statue"](https://cults3d.com/en/3d-model/gadget/bioshock-statue) by JlJ, used under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). It was stood upright, scaled, shaded smoothly and lit, and given a plinth and a fan of light of our own.

The passengers of the plane wear scans of cloth and leather by [Poly Haven](https://polyhaven.com/textures/fabric), [CC0](https://creativecommons.org/publicdomain/zero/1.0/), dyed in our colours.

The film is set in the BioShock universe. The [asset register](docs/ASSET_REGISTER.md) describes the prepared game-derived and user-supplied assets. The original game packages and reference recordings remain outside the repository.
