# Lighthouse makeover implementation plan

> **Historical.** This plan describes an earlier pass that drew the tower in `src/beacon.h`. That file is gone. The lighthouse is now traced geometry in `src/model.h`, and the film does show a city under the water. See the [review log](../docs/REVIEW_LOG.md).

## Renderer constraints
The renderer uses a 1920x816 design canvas, linear RGB accumulation, analytic line/poly/disc/bezier/box primitives, deterministic noise fields and fixed-frame shot state. All lighthouse work is in `src/beacon.h`; world placement is derived from `Cut::lamp` and `Cut::size`. `Plate::draw` currently draws the beacon before island/water passes. Keep painter order in mind: structural silhouettes should be drawn before fine ornaments, and the lantern/guardian should be drawn after the main tower.

## Proposed decomposition for src/beacon.h
Refactor lighthouse drawing into explicit private/member helpers:
- `towerSilhouette()`: stepped/octagonal projected tower body, setback tiers, base plinth and cap.
- `towerRelief()`: vertical flutes, geometric stepped motifs, cornices, recessed panels and window bays.
- `guardian()`: original central figure, shoulders/torso and symmetric rising wings, drawn from deterministic Bézier paths and layered feather plates.
- `emitter()`: red circular housing, existing Fresnel facets and turning mechanics.
- `weathering()`: seeded rain streaks, salt bloom, dark seams and wet edge highlights, clipped to structural masks where practical.

Use scale-relative coordinates in the existing lamp-local coordinate system, matching the current `L(x,y)` helper convention. Avoid new external assets or fonts.

## Camera/shot fit
- Wide/headland (frames 0–143): prioritize overall stepped silhouette and wing outline.
- The call (144–251): detail view must show the emitter, guardian and bronze frame; avoid crop through the guardian's head.
- Undertow (252–359): preserve silhouette reflection and prevent new structure from leaking into the water's reflection model.
- Breach/transit/final wide: lighthouse remains the fixed visual anchor without competing with whales.

Before implementation, inspect every draw call in beacon.h and the tower scale ranges in Cut. The original tower uses local y coordinates approximately -80 to 266 and a scale from 0.584 to 15.01 depending on shot, so high-detail marks need scale-aware minimum widths and must not overdraw at wide distance.

## Validation frames
> **Historical.** These numbers belong to the 45-second cut. For the present film use the review frames in the [storyboard](../docs/STORYBOARD.md).

Render at least frames 41, 183, 265, 475, 595, 744 and 980, plus both sides of each shot cut where the lighthouse is visible. Compare the original baseline from `original-cut` or the existing review manifest where available.

## Acceptance criteria
- Silhouette reads as a stepped Art Deco tower with guardian at 25% scale.
- Guardian's wing tips and emitter remain wholly in-frame in lighthouse detail shot.
- Warm windows are sparse and architectural, not cottage-like.
- Bronze/oxidized-copper accents remain distinct from dark stone at delivery grade.
- Red emitter retains Fresnel structure under bloom.
- No changes to Cut timing, whales, ocean solver data, sound cues, inspector frame-state schema or original cut.
