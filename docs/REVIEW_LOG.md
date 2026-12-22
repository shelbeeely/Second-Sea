# Render Review Log and Acceptance Gates

## Status key

- **OPEN:** observed defect or required work remains.
- **IN REVIEW:** a new render exists and is being inspected.
- **PASS:** evidence recorded for the stated scope only.
- **BLOCKED:** cannot verify with current artifact/tooling.

## Current known review state

| ID | Scope | Observation | Status | Required evidence |
|---|---|---|---|---|
| R-001 | Proof package / final wide | The inspected proof still shows lighthouse and whales, but the pressure-lock/bathysphere entrance is not clearly readable. Closing-shot lighthouse scale and position have since been increased in source; no new rendered evidence is available yet. | OPEN | New final-shot contact sheet and 50%-scale stills showing door separation, capsule and cable. |
| R-002 | Delivery | Previously inspected artifact was a nine-still proof package, with `frames_verified: 0`; it is not evidence of a completed master. | OPEN | 1,080-frame master, decode report, frame-hash manifest and matching independent stills. |
| R-003 | Lighthouse | Procedural tower has stepped tiers and a narrow winged guardian, but its monumentality/readability in the final composition needs review. | OPEN | Establishing, lantern close and final-wide comparison at delivery size. |
| R-004 | Audio / reveal sync | Procedural pressure motor and lock/cable cues exist in `score.py`; synchronization to visible door and cable motion is not yet independently signed off. | OPEN | Cue-to-frame sync sheet and full stereo playback review. |
| R-005 | Consistency documentation | Storyboard, visual bible and asset provenance register added and linked from README. | IN REVIEW | Compare every shot and asset against these documents during the next full render. |

## Required render acceptance gates

### Gate A — Build integrity
- [ ] Clean build succeeds from documented dependencies.
- [ ] Unit/regression tests pass.
- [ ] Solver caches are deterministic on the pinned reference toolchain.
- [ ] No untracked generated outputs are mistaken for source assets.

### Gate B — Picture
- [ ] Full 1,080-frame decode; 24 fps; 1920 × 816 final output.
- [ ] All seven shot boundaries reviewed at adjacent frames.
- [ ] All storyboard review frames rendered independently.
- [ ] Frame-hash manifest covers every frame.
- [ ] No geometry intersections, visible seams, clipping, exposure jumps or horizon discontinuities.
- [ ] Final reveal passes the 50%-scale legibility gate.

### Gate C — Sound
- [ ] Stereo 48 kHz, 45 seconds.
- [ ] No clipping, clicks, abrupt cutoffs or unexplained silence.
- [ ] Call/reply/farewell motifs align to picture.
- [ ] Mechanical Foley aligns to visible pressure-lock/cable action.
- [ ] Check translation on headphones and ordinary speakers.

### Gate D — Delivery
- [ ] MP4 decodes end-to-end and contains 1,080 frames.
- [ ] WAV and cue JSON included.
- [ ] Contact sheet, inspector, tool versions and SHA-256 checksums included.
- [ ] Archive re-extracted and checksum-verified.
- [ ] Final commit SHA and workflow run linked in release notes.

## Review entry template

| Field | Value |
|---|---|
| Review ID | R-### |
| Commit / render ID | |
| Quality / dimensions | |
| Frame range | |
| Observation | |
| Severity | Critical / Major / Minor |
| Source file(s) | |
| Fix made | |
| Re-rendered frames | |
| Evidence / artifact | |
| Status | OPEN / IN REVIEW / PASS / BLOCKED |
