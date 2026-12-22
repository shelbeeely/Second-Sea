# Production Status

**Status:** V2 creative redevelopment in progress — no creatively approved final master.  
**Active branch:** `main`  
**Baseline:** previous 45-second / 1,080-frame master retained for comparison only.  
**Live checklist:** [Active Production Checklist](ACTIVE_CHECKLIST.md)  
**Creative authority:** [Creative Direction V2](CREATIVE_DIRECTION_V2.md)

## Technical baseline versus creative approval

The previous master passed automated build, render, decode, timing, frame-hash and archive-integrity checks. Those checks establish technical reproducibility only. They do not establish that the soundtrack, typography, visual language or film meets the creative goal. The previous score and custom drawn lettering are legacy placeholders under V2 and are not approved final work.

## Implementation baseline

- C++ procedural plate renderer and deterministic frame-based cut logic.
- Blender-based simulation/cache generation and FFmpeg delivery pipeline.
- Python procedural stereo score generator in `score.py`.
- Custom stroke/Bezier title alphabet in `src/type.h` (legacy; replace in production path).
- Seven-shot storyboard and regression frame suite.
- V2 score prototype committed; not yet rendered, auditioned or approved.

## Current workstream status

| Workstream | Required outcome | Status |
|---|---|---|
| Creative brief | One authoritative Rapture-era direction | PASS — committed |
| Documentation alignment | Production docs agree with V2 direction | PASS — first alignment pass |
| Active checklist | One live, maintained checklist on main | PASS — committed |
| Font selection/licensing | Real font, verified license, pinned binary and hash | OPEN |
| Font implementation | Deterministic font renderer and title proof | OPEN |
| New score composition | New harmonic plan, section map, motif development and orchestration | PROTOTYPE — review required |
| New score implementation | Distinct whale voices, ambience, Foley and cue sheet | IN PROGRESS |
| Proof review | Title specimens, representative frames and old/new audio A/B | OPEN |
| New master | Full render and human sign-off after creative gates | BLOCKED |

## Historical Run #22

Run #22 is a historical technical baseline. Its checksums, metadata and artifact remain useful for regression comparisons, but its title and score are not accepted as the V2 creative result. Do not mark V2 complete based on another successful automated render.

## Definition of done

Follow [ACTIVE_CHECKLIST.md](ACTIVE_CHECKLIST.md) for the live execution and release checklist. [Creative Direction V2](CREATIVE_DIRECTION_V2.md) defines the target. Creative acceptance requires human review of typography, all seven shots, score A/B excerpts and final mix on headphones and ordinary speakers. Keep technical and creative status separate.
