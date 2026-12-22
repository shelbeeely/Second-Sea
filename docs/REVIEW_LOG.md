# Render Review Log and Acceptance Gates

## Status key

- **OPEN:** observed defect or required work remains.
- **IN REVIEW:** evidence exists but the stated check is incomplete.
- **PASS:** evidence recorded for the stated scope.
- **BLOCKED:** cannot verify with current artifact/tooling.

## V2 redevelopment review

Run #22 is a historical technical baseline only, not creative approval for typography, score or final film.

| ID | Scope | Required evidence | Status |
|---|---|---|---|
| V2-001 | Creative authority | V2 brief committed and linked from README | PASS |
| V2-002 | Font selection/licensing | Specimens, license files, source/version/hash and glyph coverage | OPEN |
| V2-003 | Font renderer | Deterministic render path and native/50% title proof | OPEN |
| V2-004 | New score | New composition map, new patch families, cue sheet and old/new A/B | OPEN |
| V2-005 | Picture review | Seven-shot native-resolution review against V2 | OPEN |
| V2-006 | Audio review | Headphone and speaker listening review | OPEN |
| V2-007 | New master | All V2 creative gates approved before technical master | BLOCKED |

## Historical Run #22 technical review (not creative sign-off)

| ID | Scope | Observation / evidence | Status |
|---|---|---|---|
| R-001 | Final reveal and title | Run #22 proof frame 0980 reviewed at 100% and 50%. The arched lock/capsule reads in the closing wide; title is in the lower-third water and clears the tower. | PASS |
| R-002 | Master delivery | Run #22 contains 1,080 verified frames, 1,080 pre-encode frame hashes, 45-second 24 fps 1920 × 816 H.264/AAC video, separate 45-second stereo 48 kHz WAV and complete checksums. Archive re-extracted; all 17 checksum entries pass. | PASS |
| R-003 | Lighthouse and environment | Contact sheet reviewed across all seven shots. Lighthouse remains isolated on a bare basalt outcrop; forest silhouettes were removed from island, offshore stacks and distant ridgelines. | PASS |
| R-004 | Audio / reveal sync | 48 kHz stereo, 45 seconds; approximately −14.1 LUFS integrated, 7.0 LU LRA, −2.2 dBFS true peak. Cue JSON contains call/reply/farewell and pressure-motor/lock events; mechanical events overlap the closing reveal. Subjective headphone/speaker listening is not certified here. | IN REVIEW |
| R-005 | Cut continuity | Adjacent frames at 143/144, 251/252, 359/360, 539/540, 683/684 and 863/864 inspected. Contact sheet covers the seven-shot progression. | PASS |

## Acceptance gates

### Gate A — Build integrity
- [x] Clean dependency install and renderer build succeed.
- [x] Unit/regression tests pass.
- [x] Solver and deterministic-render tests pass on the pinned reference toolchain.
- [x] Generated delivery files remain in the Actions artifact, not mixed into tracked source.

### Gate B — Picture
- [x] Full 1,080-frame decode; 24 fps; 1920 × 816 final output.
- [x] All seven shot boundaries reviewed at adjacent frames.
- [x] Contact sheet and nine independent proof stills reviewed.
- [x] Frame-hash manifest covers every frame.
- [x] Final reveal passes the 50%-scale legibility check.
- [x] Title, island silhouette and final composition reviewed after the finishing corrections.

### Gate C — Sound
- [x] Stereo 48 kHz, 45 seconds.
- [x] Digital peak/loudness and duration checks pass.
- [x] Call/reply/farewell motifs and mechanical cue events are present in the cue manifest.
- [ ] Subjective translation check on headphones and ordinary speakers.

### Gate D — Delivery
- [x] MP4 decodes end-to-end and contains 1,080 frames.
- [x] WAV and cue JSON included.
- [x] Contact sheet, inspector, tool versions and SHA-256 checksums included.
- [x] Archive re-extracted and every checksum verified.
- [x] Final commit SHA and workflow run recorded in `PRODUCTION_STATUS.md`.

## Final review record

| Field | Value |
|---|---|
| Source revision | `84e9672637a8d0b795d6df1314d6850060a0545b8cb0215e9a6aff2ee1cea37f` |
| Workflow | [Run #22](https://github.com/shelbeeely/Second-Sea/actions/runs/51006160054) |
| Artifact | `second-sea-current-master-22-1` |
| Quality | Master, 1920 × 816, internal 2560 × 1088 |
| Frame range | 0–1079 |
| Video SHA-256 | `9df0b79ed4f05a600ed8d0749b876e5e6b3a6c1b81104f4c6b8ed260d21fc483` |
| WAV SHA-256 | `0cb7d828c62e6f786bd256b4242f7a12e72bddb5074750671402fadbea43e684` |
| Archive SHA-256 | `93cd67a65e3cc6e6374b63483386d8101772b14fe97e18347e9add6a0c3e45aa` |
| Picture / delivery status | PASS |
| Audio technical status | PASS |
| Subjective listening status | IN REVIEW |
