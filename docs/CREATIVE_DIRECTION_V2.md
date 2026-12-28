# The Second Sea — Creative Direction V2

**Status:** active development brief; supersedes conflicting creative restrictions in revision-1 documents.  
**Branch:** `creative-direction-v2`  
**Target cut:** 178.29 s / 4,279 frames / 24 fps, and only this one. On 2026-12-28 the owner asked for one version and one length: the opening with the lamp shot, the full wait of 71 seconds at the lighthouse, the ride and the lift, and no bottle any more. What follows in this paragraph is how it came to that. The first three beats keep the timing of the 45-second cut. The whale's leap after them is gone: on 2026-12-23 the owner asked for her never to come out of the water. The fifth beat lasts as long as the bathysphere's way down needs. The sixth, the bottle, was asked for on 2026-12-22 and slowed down on 2026-12-23, when the owner also asked for the whale scene over the city to be merged with the descent. On 2026-12-24 the owner asked for the glow of the city on the whale, a softer way from her eye to the next scene, lightning and thunder in place of the lighthouse's sounds, for a city rebuilt to their description of Rapture, for a bottle without moon and whales in which almost only the lamp moves, and versions in HDR for a Samsung TV and a Pixel 10.

## 1. Creative mandate

The current master is a technical baseline, not an approved creative final. The next pass must make the film feel like a short, authored piece of BioShock-era cinema rather than a procedural graphics demo. Do not call a render final because it compiles, decodes, or passes checksum validation. Creative acceptance requires side-by-side visual and audio review against this brief.

**North star:** a lonely, monumental Art Deco beacon calls across a violent Atlantic; a mother whale answers with her calf; the lighthouse is revealed as a concealed, functioning threshold into Rapture. The emotional exchange remains the heart of the film. The reveal should feel inevitable, mysterious and physically credible—not like a game HUD or action-trailer sting.

## 2. Franchise language and boundary

- Primary reference is **BioShock 1 / BioShock 2 Rapture**, not Columbia.
- Draw from 1930s–1950s Art Deco, Streamline Moderne, underwater industrial engineering, period maritime hardware, aged brass, oxidized bronze, dark iron, smoked glass, limestone and warm incandescent light.
- Use the BioShock fonts reference as a research index, not as proof that any one typeface is the official game logo font. Typography should evoke the era without copying the BioShock wordmark, logos, UI, exact signage or protected game artwork. The owner chose the four names on the neon signs in shot 04. They are lettered from scratch and must not be made to look like the game's own signs.
- No recognizable game characters, plot exposition, logos or game UI without separate approval.
- This remains an unofficial, non-profit fan work. Do not imply endorsement by 2K Games, Irrational Games or Take-Two Interactive. Do not sell or monetize it in any form. The wording to use is in [DISCLAIMER.md](../DISCLAIMER.md).

## 3. Typography system — replace the hand-drawn alphabet

**Implemented, awaiting approval.** The custom alphabet has been removed. The title is now the owner's own logo, a cast brass and verdigris sign (`src/sign.h`). It replaces the typeset title that the direction below asked for, at the owner's request. The owner later asked for the line under it, "An unofficial fan film", to be removed. No typeface is on screen now, so the font and its reader are gone from the build. The direction below applies if type returns, for example in credits.

### Direction
- Title: bespoke typesetting using a real, licensed Art Deco display typeface. Explore Plaza/Broadway-like geometric display styles and a restrained tall Deco alternative; do not assume a typeface is licensed or available merely because it appears in a fan wiki.
- Supporting text / credits: highly legible period-appropriate serif or humanist sans, never another novelty display face.
- Title colour: warm ivory / aged champagne brass, not pure white or saturated gold.
- Treatment: careful tracking, optical kerning, restrained extrusion/engraving or fine inline detail only where it survives final resolution. No bevel-heavy gaming effects, neon, HUD frames or gratuitous ornaments.
- Composition: preserve the final architecture, guardian, whale eye and bathysphere lock. The title must not cover story-critical silhouettes. Test the title at native 1920x816 and 50% scale.

### Implementation and rights
- Use a real font engine (prefer FreeType) in the C++ renderer, or a deterministic offline rasterization stage with pinned versions. Do not rely on fonts installed on the runner.
- Vendor only font files whose license explicitly permits the intended redistribution/use. Store the font, license text, source URL, version and SHA-256 in `assets/fonts/README.md` and `docs/ASSET_REGISTER.md`.
- If a desired commercial font cannot be licensed, choose a genuinely licensed alternative with similar geometry. Do not silently substitute a system font.
- Add glyph coverage tests for every character used in title/credits and deterministic render tests. The old vector alphabet may remain only as a temporary fallback and must be removed from the final render path.

## 4. Soundtrack — new composition, not another mix

**Implemented, not yet approved by ear.** `score.py` is now a new composition, described in the [score map](SCORE_MAP_V2.md). On 2026-12-23 its cheerful passage for the way down was replaced at the owner's request, and on 2026-12-24 the sounds of the lighthouse. The note below refers to the score it replaced.

The earlier `score.py` was a procedural sketch. Its bowed-harmonic chord bed, felt-key/piano synthesis, melody and current chord progression are not protected creative decisions. They must not simply be normalized, re-EQ'd, or given more Foley and called a new score.

### Musical identity
Create a new, original score with a clear dramatic arc and a distinct Rapture-era palette:
- **Surface world:** sparse, intimate, fragile. Wind, low ocean pressure and a distant maritime signal leave real negative space. (Since 2026-12-24 there is no maritime signal to hear. Thunder has its place.)
- **The call:** the lighthouse's three-note identity is clear, deliberate and acoustically distant. Preserve its recognizable contour (A4–D5–E5) unless a later motif study documents a better reason to change it.
  - **Owner's decision, 2026-12-24:** the lighthouse has no sound any more. The owner asked: "can we change the lighthouse sounds? It's not feeling right anymore, swap it out for Lightning and thunder?" The horns with their echo, the clockwork and motor of the optic and the music box are gone, and thunder follows real bolts. The lamp still flashes three times, silently. The contour itself is kept: now only the whale sings it, an octave lower (next point).
- **The answer:** the whale answers the same contour in a lower register (A3–D4–E4), but with a breath-like, vocal and non-mechanical timbre.
- **Recognition** (there was a breach here; see the target cut above): the score grows through orchestration and harmony, not simply increased volume. The whale should remain emotionally legible; avoid horror stingers.
- **Mother and calf:** reduce density and allow the two voices to have distinct registers and phrases. The calf is not a duplicate of the mother.
- **Rapture reveal:** introduce a new harmonic world and unmistakable musical transformation. Use original synthesized/algorithmic timbres suggesting bowed metal, muted brass, low strings, mechanical resonance, distant phonograph coloration and submerged room acoustics. The reveal must feel awe-filled, mournful and slightly uncanny—not a generic bass drop or action hit.
- **Farewell:** bring back the lighthouse/whale motif with changed harmony and orchestration so the ending resolves emotionally while leaving the hidden city mysterious. (Since 2026-12-24 it comes back as light only: three silent flashes at the farewell, with far bolts and their thunder.)

### Composition requirements
- Write a new section map, harmonic plan, motif variations, instrumentation plan and cue sheet before implementing the new renderer.
- Recompose the chord progression, supporting melody, voicings, rhythmic density and instrument synthesis. Keep the call/answer motif as a story device, not as an excuse to preserve the old arrangement.
- Replace or substantially redesign the current bowed/piano patch families. Build distinct original patches (e.g. muted brass/reed, bowed metal, low string ensemble, breath/vocal whale formants, pressure resonance and mechanical percussion).
- Foley must be synchronized to visible action. Environmental beds must have depth, movement and perspective rather than constant broadband noise.
- Use only original deterministic synthesis and procedural sound design unless separately licensed recordings are explicitly approved. No copyrighted BioShock score samples, ripped game audio or AI-generated audio assets.
- Keep a stereo 48 kHz master, headroom, documented loudness/true-peak targets and a separate unprocessed mix for review. Do not optimize loudness before the composition works.

### Audio acceptance
A new score is not accepted because its waveform/hash differs. Provide:
1. Old/new A/B excerpts for the same time ranges.
2. A cue sheet linked to exact frame/time ranges.
3. Instrument/patch and motif documentation.
4. Technical checks (duration, sample rate, channels, clipping, loudness, true peak).
5. Human listening review on headphones and ordinary speakers.
6. Explicit confirmation that the new arrangement is perceptibly distinct from the old score.

## 5. Picture and art direction

Retain the story and shot grammar while raising the authored quality:
- Lighthouse must read as a monumental, multi-storey Art Deco structure, not a generic cylindrical lighthouse. Preserve the winged guardian, stepped tiers, Fresnel lens and coherent scale.
- Materials need deliberate hierarchy: damp limestone, aged brass, oxidized bronze, blackened iron, smoked glass and weathered surfaces. Avoid uniform procedural noise that makes every surface look alike.
- The Atlantic should have layered depth, directional weather, readable wave scale, restrained specular response and motivated reflections.
- Whale anatomy and motion must prioritize silhouette, mass, momentum and believable mother/calf relationship. Avoid visible mesh seams, intersections and robotic synchrony.
- Rapture entrance needs physically readable door thickness, the round volume of the bathysphere, porthole and lamps. It swims free, without a track, at the owner's request of 2026-12-23. It should be discovered through lighting and movement, not merely exposed as a flat graphic.
- Use restrained cinematic contrast, controlled warm/cool separation, consistent grain and highlight roll-off. No overdone bloom or teal/orange cliché.
- Lightning is drawn as real bolts, at the owner's request of 2026-12-24 ("I definitely want lighting bolts"). They light everything around them, and no more than three flashes may fall in any one second.
- The versions in HDR are graded scene by scene, for each screen on its own, at the same request. The [Visual Bible](VISUAL_BIBLE.md#scene-grades) has the targets. Peak brightness is kept for bolts and small highlights.
- Camera movement should feel intentional and continuous; no camera movement exists only to show off procedural detail.

## 6. Story and runtime

Since 2026-12-24 the film begins with the whale, in an order the owner asked for:
1. Undertow (0–107)
2. Iris (108–251), whose end becomes the lamp
3. The call (252–359)
4. The second sea (360–1187), one take from the storm sea, formerly the opening shot Open water, to the bathysphere's whole way from the dock in the lighthouse to the arches of the station, and the whales on it
5. The lift to the Welcome Center (3943–4278)

Do not change timings just to fit the old score. If the new composition needs a different phrase length, propose a timing adjustment with an animatic and update every frame-based cue, physics bake range, storyboard and test together.

## 7. Production workflow and review gates

1. **Research / rights:** choose typefaces and verify licenses; inventory supplied reference assets and provenance.
2. **Creative preproduction:** typography specimen, score section map and motif sketches, revised storyboard notes, final-shot composition study.
3. **Proof pass:** render representative stills and short audio excerpts; compare old/new. No full master yet.
4. **Implementation:** integrate typography and new score, update code and tests, keep all renders deterministic.
5. **Shot review:** review all five shots at delivery resolution; specifically inspect established regression frames and every cut boundary.
6. **Audio review:** review isolated score, Foley, ambience and final mix on headphones and speakers.
7. **Master:** only after creative gates pass, run full render, decode, frame hashes, checksum package and human sign-off.

## 8. Definition of done

A new master is approved only when all are true:
- [x] Any font on screen is real, licensed and pinned. There is none at present: the title is the owner's logo.
- [ ] Title/credits have been reviewed at 100% and 50% scale.
- [ ] The score is a substantially new composition and timbral design, not a re-export or mix revision.
- [ ] Old/new audio A/B evidence and a cue sheet are included.
- [ ] The lighthouse, guardian, whale/calf and Rapture lock satisfy the Visual Bible.
- [ ] All five shots and cut transitions receive human visual review.
- [ ] Audio receives human listening review on two playback contexts.
- [ ] Tests, deterministic render checks, decode, timing and hashes pass.
- [x] Asset and font provenance/licensing is documented.
- [x] Production status distinguishes technical pass from creative approval.

## 9. Explicit non-goals

Do not add more effects merely to make the film busier. Do not add a logo beyond the title the owner asked for, game HUD, subtitles, extra exposition, recognizable characters, copied game assets, or copyrighted soundtrack material. Do not claim creative completion from technical checks alone.
