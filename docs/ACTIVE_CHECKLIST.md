# Active Production Checklist

**Branch:** `main`  
**Project state:** V2 creative redevelopment; a new full cut awaits review. No final master is approved.  
**Rule:** Keep this checklist current in the same commit as meaningful production changes. A checked item needs a verifiable artifact or human approval; code existing by itself is not proof.

This is the live execution checklist. The [Creative Direction V2](CREATIVE_DIRECTION_V2.md) defines the target; [Logo Inspiration](LOGO_INSPIRATION.md) records the poster reference and design guardrails; the [Production Status](PRODUCTION_STATUS.md) is the concise status summary; the [Review Log](REVIEW_LOG.md) records evidence and decisions.

## 1. Creative and production foundation

- [x] Establish the creative direction of the drowned city and acceptance criteria.
- [x] Align the production documents with the V2 direction.
- [x] Preserve the previous master as a comparison baseline.
- [ ] Complete a fresh end-to-end repository audit against the V2 brief.
- [ ] Resolve every documentation/code mismatch found in that audit.

## 2. Logo and key art

- [x] Choose the logo. The owner supplied it on 2026-12-22 ([OWNER-01](ASSET_REGISTER.md)).
- [x] Build it into the last shot from its own outlines and formulas (`src/sign.h`, `src/title.h`, `tests/sign.cpp`).
- [ ] Owner confirms where the image that the outlines were traced from came from.
- [ ] Owner approves how the sign is staged.
- [ ] Develop poster/key-art composition centred on the lighthouse and mother/calf.
- [ ] Approve scalable logo variants (transparent, one-colour, stacked and small-size).

## 3. Typography

No typeface is on screen now: the title is the owner's logo, and the line under it was removed at the owner's request. The finished items below describe the font it used.

- [x] Research candidate Art Deco / Streamline Moderne typefaces.
- [x] Verify the exact font license permits the intended use and redistribution.
- [x] Select and pin the font file, source, version, license text and SHA-256.
- [x] Add deterministic font rendering. Removed again with the line it set.
- [x] Replace the legacy stroke/Bezier title in the production render path.
- [ ] Produce title proofs at delivery size and review spacing, hierarchy, legibility and safe areas.
- [x] Verify required glyph coverage and that no system-font fallback occurs.

## 4. Score and sound design

- [x] Replace the legacy harmonic progression with the V2 composition prototype.
- [x] Introduce the first muted-brass / tuned-metal and low-string / bowed-brass patches.
- [x] Build distinct mother-whale and calf vocal timbres and envelopes.
- [x] Design environmental ocean, storm, lighthouse mechanism and transit-lock sound with spatial perspective and motion.
- [x] Cue and orchestrate the full score against all eight shots.
- [x] Render stereo WAV and machine-readable cue/event data.
- [ ] Compare old and new score on identical picture ranges.
- [ ] Inspect waveform, spectrum, clipping, loudness and transitions.
- [ ] Listen on headphones and ordinary speakers; record review notes and revisions.
- [ ] Approve the final mix only after the listening review.

## 5. Picture and sequence

- [x] Render representative proof frames for all eight shots at delivery aspect ratio.
- [ ] Review lighthouse silhouette, Fresnel lens, materials, weather and lighting.
- [ ] Review whale anatomy, motion, water interaction and mother/calf readability.
- [ ] Review camera continuity, shot transitions, scale and visual hierarchy.
- [ ] Review the bathysphere and transit entrance reveal for physical readability.
- [ ] Correct defects and regenerate the affected proofs.
- [x] Replace the lighthouse with an original design: round tower, winding tile band, amber lantern, whale-tail finial.
- [ ] Owner's approval of the new lighthouse.
- [x] Rebuild the whale to the species of the owner's reference model.
- [x] End the film on the ocean, the lighthouse and the city in an upright bottle.
- [ ] Owner approves the tower, the whale and the ending.
- [ ] Complete a full-sequence human review; record findings in the Review Log.

## 6. Technical verification and delivery

- [ ] Run the complete automated test suite on the current `main`.
- [ ] Generate a fresh proof package and inspect its images, audio and cue data.
- [x] Confirm the movie decodes to exactly 1,224 frames at 24 fps.
- [x] Confirm 1920 × 816 delivery dimensions and stereo 48 kHz audio.
- [ ] Verify frame hashes, audio/video synchronization, archive contents and checksums.
- [ ] Render a new full master only after creative proof gates pass.
- [ ] Watch and listen to the complete master; document final approval.
- [ ] Archive the approved master, review materials, tool versions and checksums.

## 7. Release gate

- [ ] Typography is licensed, integrated, deterministic and approved.
- [ ] All eight shots pass human visual review.
- [ ] Score and sound design pass A/B and listening review.
- [ ] Automated technical verification passes on the exact release commit.
- [ ] Final master and delivery package are independently inspected.
- [ ] Review Log records who/what approved the creative and technical release gates.

**Do not call the project complete until every release-gate item above is checked.** A successful CI run or render is technical evidence, not creative approval.
