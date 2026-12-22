# Production Status

**Branch:** `art-deco-lighthouse`  
**Cut target:** 45 seconds / 1,080 frames / 24 fps / 1920 × 816  
**Last known inspected artifact:** proof workflow run 50985949406

## What exists in source

- Seven-shot cut and deterministic frame state.
- Procedural Art Deco lighthouse architecture and a reference-led narrow winged guardian.
- Fresnel beacon, storm, ocean, buoy, mother whale and calf.
- Procedural stereo score with lighthouse call, whale reply, farewell motif and bathysphere pressure-motor / lock Foley.
- Code for an arched pressure lock, retracting split doors, guide rails, porthole-fronted capsule, warning lamps and descending cable.
- Closing-shot camera state revised to enlarge and reposition the lighthouse/gateway for a more legible final composition; this revision still requires rendered validation.
- Tests covering shot timing, repeatability, solver outputs, score structure and clip encoding.
- Production notes in `PRODUCTION.md`.

## What is not yet accepted as complete

The previously inspected proof artifact was a proof package, not a master delivery. Its render manifest reported nine sampled stills and `frames_verified: 0`. The final wide sample did not make the bathysphere entrance visually legible. Therefore the film must not be described as finished or approved on the basis of that artifact.

The source implementation of a mechanism is not proof that it reads on screen. The final reveal remains an open picture task until a full shot render and 50%-scale composition review pass.

## Remaining production sequence

1. Compare the exact supplied lighthouse and cetacean reference assets with the procedural runtime approximations; record filenames and proportion notes in `ASSET_REGISTER.md`.
2. Render and inspect the revised closing-shot composition; adjust architecture scale, contrast and timing until tower, guardian, lock doors, bathysphere and cable all read in one wide shot.
3. Render the final shot as a frame-range proof; inspect the entire shot, not only its endpoint.
4. Synchronize pressure motor, door impacts and cable ratchet to visible motion; review the full stereo mix.
5. Run the clean full-resolution master render.
6. Inspect all seven shots, cut transitions, selected 100% details and the 50%-scale final reveal.
7. Fix issues and rerender affected ranges; then regenerate and verify the final package.
8. Publish the MP4, WAV, cue JSON, contact sheet, inspector, frame hashes, tool versions and checksums. Record exact commit and workflow run here.

## Definition of done

A completed film requires a verified 1,080-frame master, full-length audio, successful decode/timing checks, a complete frame-hash manifest, a reproducible source build, storyboard/visual-bible review, a passing final-reveal legibility check and a checksum-verified delivery package. A proof render, source-code feature or successful compile alone does not satisfy this definition.
