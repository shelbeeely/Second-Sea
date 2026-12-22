# Production Status

**Status:** final master rendered and technically verified  
**Branch:** `main`  
**Source revision:** `84e9672637a8d0b795d6df1314d6850060a0545b8cb0215e9a6aff2ee1cea37f`  
**Master workflow:** [Run #22](https://github.com/shelbeeely/Second-Sea/actions/runs/51006160054)  
**Artifact:** `second-sea-current-master-22-1` (artifact ID `17525851386`; expires 2027-01-21)

## Accepted master

- 45 seconds, 1,080 frames, 24 fps, 1920 × 816 H.264 with stereo AAC.
- Rendered internally at 2560 × 1088 with Blender 4.3.2 and FFmpeg 7.1.6.
- `Render.json` reports `frames_verified: 1080`; the pre-encode SHA-256 manifest contains all 1,080 frames.
- The full workflow passed: clean dependency install, `make test`, render, full decode/verification, artifact packaging and upload.
- Separate original stereo WAV: 48 kHz, 16-bit PCM, two channels, 45 seconds.
- The score measures approximately −14.1 LUFS integrated, 7.0 LU loudness range and −2.2 dBFS true peak.
- The final title sits in the lower-third water area and no longer crosses the lighthouse.
- The island and distant ridgelines use bare basalt silhouettes rather than forest/tree silhouettes.
- The final bathysphere lock is visible in the closing wide at 50% viewing scale.
- The seven-shot contact sheet and adjacent-frame cut checks were reviewed.

## Delivery contents

The master artifact contains 17 files: the MP4, separate WAV, cue JSON, contact sheet, HTML frame inspector, 1,080-frame hash manifest, render/tool manifest, nine independently rendered PNG proofs and SHA-256 checksums.

The downloaded archive was re-extracted locally and every entry in `SHA256SUMS` passed verification.

| File | SHA-256 |
|---|---|
| `The-Second-Sea.mp4` | `9df0b79ed4f05a600ed8d0749b876e5e6b3a6c1b81104f4c6b8ed260d21fc483` |
| `score.wav` | `0cb7d828c62e6f786bd256b4242f7a12e72bddb5074750671402fadbea43e684` |
| Master ZIP | `93cd67a65e3cc6e6374b63483386d8101772b14fe97e18347e9add6a0c3e45aa` |

## Final human QC note

Automated audio integrity, duration, loudness and peak checks pass. A subjective listening pass on headphones and ordinary speakers is still recommended before public distribution; that cannot be certified by the automated render pipeline.

## Definition of done

The production render, picture verification, technical audio checks, frame manifest, final-reveal legibility review and checksum-verified delivery package are complete. The accepted source revision and workflow run are recorded above.
