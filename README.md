# The Second Sea

A lighthouse calls into an Atlantic storm. An answer comes from above the water. In the final shot, the beacon reveals its hidden purpose: the bathysphere entrance to Rapture.

**45 seconds · 1,080 frames · 1920 × 816 · 24 fps · stereo 48 kHz**

The picture, lettering, music and sound effects are all authored in code. This is an unofficial, original-story BioShock-universe fan-film concept; the lighthouse, mother whale and calf remain the emotional centre, while the final shot reveals the concealed Rapture transit lock. A language model helped write the source. The build uses no image, video, speech or music generation model. It uses supplied models as visual references where available; the runtime picture remains procedurally authored. It reads no reference footage, external textures, font files, sample library or recorded sound. After dependencies are installed, rendering works offline on a CPU.

## Production design documents

- [Active Production Checklist](docs/ACTIVE_CHECKLIST.md) — live task-by-task checklist on `main`; update it as work is completed.
- [Creative Direction V2](docs/CREATIVE_DIRECTION_V2.md) — active creative authority for Rapture aesthetic, real licensed typography, new score, picture quality and creative acceptance.
- [Production Status](docs/PRODUCTION_STATUS.md) — concise current state, blockers and release readiness.

The following documents are the continuity and approval authority for this cut:

- [Visual Design Bible](docs/VISUAL_BIBLE.md) — lighthouse silhouette, guardian, materials, palette, cetacean design, camera grammar, lighting and sound identity.
- [Storyboard and Shot Specification](docs/STORYBOARD.md) — seven timed shots, frame ranges, dramatic purpose, camera/action/sound notes and required review frames.
- [Asset and Reference Register](docs/ASSET_REGISTER.md) — provenance and distinction between supplied references and procedural runtime assets.
- [Review Log and Acceptance Gates](docs/REVIEW_LOG.md) — observed defects, required evidence and delivery sign-off.

Creative Direction V2 is the active authority for creative decisions. Revision-1 documents remain continuity references where they do not conflict. When code and documentation disagree, update documents and code together. Do not mark a feature complete based on source code alone; verify it in a rendered frame range at delivery size.

## Render in GitHub Actions

Open [Render film](https://github.com/shelbeeely/Second-Sea/actions/workflows/render.yml), select **Run workflow** on `main`, pick the cut and choose a quality. After the job passes, download its artifact from the run summary and extract the ZIP. Every push to `main` that changes more than Markdown requests a full master. Pull requests run tests and build stills. The workflow has read-only repository access and needs no custom secrets.

| Quality | Output | Internal render |
|---|---|---|
| `proofs` | Nine PNGs, source inspector and score | 1280 × 544 |
| `preview` | Full 45-second film at 960 × 408 | 960 × 408 |
| `master` | Full 45-second film at 1920 × 816 | 2560 × 1088 |
| `uhd` | Full 45-second film at 3840 × 1632 | 3840 × 1632 |

Choose `current` to render the selected branch, or `original` to render the [original cut](https://github.com/shelbeeely/Second-Sea/tree/original-cut) with the current packaging tools. Movie packages include the video, a contact sheet, a pre-encode hash for every frame, the source inspector, nine separately rendered PNGs, stereo WAV, cue list, tool versions and checksums. Each movie must decode, contain all 1,080 frames, pass timing checks and match the independent stills before upload. Artifacts expire after 30 days. Save a copy to keep a particular render.

For a matching local package run `make test && python3 deliver.py master`. Substitute any quality from the table. Each success replaces the previous `build/delivery/` package. To check a download, run `sha256sum -c SHA256SUMS` inside its extracted folder.

## Watch and inspect

The release pairs `The-Second-Sea.mp4` with `Frame-Inspector.html`. Put the two files together, open the HTML in a browser and use **Open local MP4** if automatic loading fails. The inspector also works as a source reader without video. It includes every shot state, the timed score events, the film source and the reference frame fingerprints. The HTML snapshot is for reading. Edit the files in the project to change the film.

Try frame **475** for the breach, **595** for the eye's answer or **744** for the calf. The numbered buttons jump between shots. The arrow keys step frames with the page focused, Shift moves a second, and Space plays or pauses. For pixel comparisons use the lossless PNG command below. Browsers seek in the compressed preview and can round presentation timestamps.

## Build on Linux or WSL2

The reference render used Debian 13 on x86-64, GCC 14.2, Blender 4.3.2 with Bullet, Ocean and the legacy particle emitter enabled, FFmpeg 7.1.6 with libx264, Python 3.12.16, NumPy 2.3.5 and SciPy 1.17.0. The first bake needs about 0.8 GiB of cache. Allow 2 GiB of free disk and several GiB of RAM. The reference machine rendered the finished pass in about five minutes after the bake. Times vary with the CPU.

A distribution-package build uses these commands.

```sh
sudo apt-get update
sudo apt-get install build-essential blender ffmpeg python3 python3-numpy python3-scipy
make test
make movie
make inspector
```

To match the Python packages on an existing Python 3.12 installation, activate a virtual environment and run `python3 -m pip install -r requirements.txt`. Blender uses its own Python environment. To select an installed Blender binary or limit concurrency, run `BLENDER=/path/to/blender JOBS=3 make movie`. The project uses relative paths from its own root.

## Work on a shot

```sh
python3 film.py inspect 475
python3 film.py frame 475
python3 film.py movie --start 360 --end 540 -o build/breach.mp4
make preview
python3 review.py sheet
```

The frame command writes `build/frame-0475.png`. Frame indices start at zero. The end of a clip is exclusive. Frame 475 covers samples 950000 through 951999 in each audio channel. The state command prints the active cue list after the score has been built. It can also print the camera, whale pose and lighting state before a bake.

`make preview` produces a 960 × 408 review movie. `make movie` renders at 2560 × 1088 internally and downsamples to 1920 × 816 with Lanczos filtering. Use `--width 3840 --internal 3840` for a larger 3840 × 1632 render. The cloud field and physics grids have fixed resolution. Master and preview renders can differ in fine grain, bloom and subpixel coverage.

## Read the film

| Frames | Shot | Start here |
|---|---|---|
| 0–143 | Headland | [Buoy pivots and clapper](buoy.py), [coastal stacks](src/rocks.h) |
| 144–251 | The call | [Fresnel lens](src/beacon.h), [wet glass](src/weather.h) |
| 252–359 | Undertow | [Ocean reflection](src/sea.h), [wave and rain caches](physics.py) |
| 360–539 | Breach | [Whale mesh](src/cetacean.h), [water particles](splash.py) |
| 540–683 | Iris | [Eye and skin shader](src/cetacean.h), [reply motif](score.py) |
| 684–863 | Transit | [Camera and animal paths](src/cut.h), [separation test](tests/blocking.cpp) |
| 864–1079 | The second sea | [Moon and clouds](src/sky.h), [drawn lettering](src/type.h) |

The render order is in [main.cpp](src/main.cpp). [Production notes](PRODUCTION.md) document the physics, artistic approximations, soundtrack and review pass.

## Review a change

```sh
make test
make verify
python3 review.py verify 475 595 744
python3 review.py diff build/The-Second-Sea.frames
git diff -- src/cut.h src/cetacean.h score.py
```

Each master render writes a text manifest beside the MP4. It records a SHA-256 digest for each uncompressed 1920 × 816 RGB frame before YUV conversion. The review command reports changed ranges and exits 1 on a difference. Compare full-length renders at the same resolution. Clip manifests count from zero within the clip. An audio-only edit can leave every picture hash unchanged. Use the WAV and cue list to review sound.

The strict check targets the reference toolchain. Floating point, solver implementations, resampling and codecs can change between builds. The portable tests check motion, timing, repeatability, sound and muxing without assuming cross-platform byte equality. The [render workflow](.github/workflows/render.yml) runs the portable tests before every render.

## Version control

Keep the source and reference manifest in Git. The ignored `build/` directory holds generated caches, binaries and exports. Attach the movie to a release for convenient playback. If the distribution includes `The-Second-Sea.bundle`, restore its history with `git clone The-Second-Sea.bundle the-second-sea`. The separate source directory contains the same tracked files.

Local builds stay on disk. Actions uploads the requested package as a run artifact. Generated media and simulation caches stay out of Git.
