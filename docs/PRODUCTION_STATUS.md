# Production Status

**Status:** The current cut is 63 seconds long, 1,512 frames. It has no creative approval, and no final master is approved.  
**Branch:** `main`  
**Live checklist:** [Active Production Checklist](ACTIVE_CHECKLIST.md)  
**Creative authority:** [Creative Direction V2](CREATIVE_DIRECTION_V2.md)  
**Evidence and open items:** [Review Log](REVIEW_LOG.md)

| Workstream | Technical | Creative approval |
|---|---|---|
| Typeface | None on screen | — |
| Title | PASS — the owner's logo, cast and hauled up in shot 05, and still up inside the bottle in shot 06, tested | OPEN |
| Score and sound | PASS — duration, loudness, peak, cue times, in stereo and in 5.1 | OPEN — rewritten on 2026-12-23 at the owner's request, and mixed for 5.1. On 2026-12-24 the lighthouse's sounds made way for thunder. No listening is recorded |
| Glow of the city on the whale, her eye that becomes the lamp, the storm with its bolts, light in rain and spray, haze in the city | `TODO(measure)` — result of the tests and of the search for jumps in all 1,512 frames | OPEN — asked for by the owner on 2026-12-24 |
| HDR grade of every scene, for the TV and for the Pixel 10 | `TODO(measure)` — every target within 15% ([table](VISUAL_BIBLE.md#scene-grades)) | OPEN |
| Pixel 10 cinematic versions | Implementation present: native 2424 × 1080 framing, 24/60 presets, HEVC Main 10 HDR10/PQ and three audio tracks. Full Actions renders and encoded-stream validation pending | OPEN — not yet tried on the physical Pixel 10 |
| Samsung TV versions and archive master | `TODO(measure)` — presets and validation are not yet implemented in the workflow | OPEN — not yet tried on the TV |
| Mixes for the soundbar and for the phone's speakers | Pixel phone-speaker compensation and headphone mix implemented; soundbar mix still pending | OPEN — neither mix has been heard on the physical device |
| Stereo and 5.1 in one file, for the viewer to choose, and for Spatial Audio on Pixel phones | PASS — stereo is on at first, 5.1 is AAC in the layout every phone decodes, both have names, tested | OPEN — not yet tried on a phone, with Pixel Buds 2a, Pro or Pro 2 |
| Surround files | PASS — Dolby Digital 5.1 and DTS 5.0, decoded and held against the source. The free DTS encoder spoils the subwoofer channel, so its sound is in front there | OPEN — not yet heard on a real system |
| Picture, all six shots | PASS — staging, exposure, determinism | OPEN |
| City after the owner's map and description, dock, arches and station | PASS — order of the places, legibility of the names, timing of the inscriptions, clearances, tested ([plan](RAPTURE_MAP.md)) | OPEN |
| Bottle in the owner's proportions | PASS — 1:3, walls 0.015 and foot 0.06 of the height, measured on the shape | OPEN |
| Deviations from the Visual Bible | Recorded in its section 0 | OPEN |
| Unbroken last shot | PASS — no cut or flash across 1187/1188, and no isolated step until the glass has closed | OPEN |
| Disclaimer and non-commercial rule | PASS — README, video file, package and inspector, tested | Set by the owner, 2026-12-23 |
| BIOSHOCK badge on the bottle | Drawn anew by formula at the owner's request. A trademark of 2K / Take-Two, no permission recorded | OPEN — the owner should decide knowingly before publishing |
| Likeness to the game's lighthouse, statue, whale, bathysphere and station | Built from code, no game files. The figure of the statue in the city is a model by JlJ (CC BY), whose design is the game's. The disclaimer does not remove this risk | OPEN — the owner should decide knowingly before publishing |
| Logo | Supplied by the owner and built into the film. Origin of the traced image is unconfirmed | OPEN |
| Key art | Not started | OPEN |
| Render in GitHub Actions | `TODO(measure)` — run, commit, tests, frames, loudness and peak of the cut with the storm. The cut before: PASS — [run 51478010905](https://github.com/shelbeeely/Second-Sea/actions/runs/51478010905) of `72bca93`, 24 December 2026: all tests, and the `fast` film with stereo and 5.1 to choose from. 1,512 frames, 63 s, 1,280 × 544. Stereo −16.0 LUFS, peak −1.6 dBFS; 5.1 −16.1 LUFS, peak −4.1 dBFS. No larger render of that cut has been made. A push renders the `fast` film; everything larger, and every version for one screen, only on request. An earlier cut: PASS — [run 51380019654](https://github.com/shelbeeely/Second-Sea/actions/runs/51380019654) of `81f687c`, 23 December 2026: all tests, and a master. 1,692 frames, 70.5 s, 1,920 × 816, −16.0 LUFS, peak −1.6 dBFS. Disclaimer and statue credit are in the file. The film is the only download |

Technical checks show that the film builds and repeats. They do not show that it is good. Approval needs a person to watch all of it and to listen on headphones and ordinary speakers.

Run #22 was an earlier cut of 45 seconds. Its record is kept in the review log for comparison.
