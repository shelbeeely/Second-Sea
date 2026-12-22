# Asset and Reference Register

**Purpose:** Keep source references, procedural approximations and generated build artifacts distinguishable.  
**Rule:** Never mark an asset as integrated merely because it was inspected or discussed.

## Reference assets

| ID | Asset / source | Intended use | Integration status | Notes |
|---|---|---|---|---|
| REF-01 | User-supplied lighthouse model/FBX (tower, base and statue components referenced in source comments) | Silhouette, proportions, object separation and ornament reference | Reference-led; confirm exact filename/path before claiming direct runtime import | `src/architecture.h` describes a procedural plate approximation. `src/architecture.h` and `crown()` comments identify distinct tower/base/statue layers and a narrow vertical winged figure. |
| REF-02 | User-supplied whale/cetacean model references | Body proportions, pectoral/fluke anatomy and eye close-up | Reference-led; confirm exact filename/path | Runtime whale is swept procedural geometry in `src/cetacean.h`, not an imported mesh unless separately documented. |
| REF-03 | Soundscape Studio Abyssal Deco Synth webpage supplied by user | Sound-design reference only | Not an integrated dependency | Translate broad ideas (distant phonograph, hull groans, sonar/brass resonance, current/cabin hum, flooded-space drips and long atrium reverb) into deterministic original synthesis. Do not copy code or samples without license review. |

## V2 typography candidates

No font is currently approved or integrated. The BioShock fan-wiki page is a research lead only. Each candidate requires verified file availability, license terms, redistribution rights, glyph coverage and visual-fit review. Record exact font/foundry/version/source/license/file path/SHA-256 before use. Do not infer redistribution rights from a fan-wiki mention. See docs/CREATIVE_DIRECTION_V2.md.

## Procedural production assets

| ID | Asset | Source | Output | Determinism / constraints |
|---|---|---|---|---|
| PROC-01 | Lighthouse / Art Deco tower plate | `src/architecture.h` | Runtime geometry and materials | Analytic shapes and seeded field functions; approximation, not full FBX render |
| PROC-02 | Winged guardian | `src/architecture.h` crown pass | Runtime plate geometry | Narrow vertical silhouette with pointed wings framing optic |
| PROC-03 | Fresnel lantern and beam | `src/beacon.h` and optics pipeline | Runtime light/beam | Must remain attached to lantern; preserve lens detail |
| PROC-04 | Whale and calf | `src/cetacean.h` | Swept mesh / rasterized surfaces | Keyframed spine and fin motion; validate silhouette separation |
| PROC-05 | Ocean / waves | `src/sea.h`, `physics.py` | Screen-space reflections and solver caches | Not a fully coupled fluid simulation |
| PROC-06 | Rain / splash / buoy | `src/weather.h`, `splash.py`, `buoy.py`, `physics.py` | Procedural layers and caches | Deterministic seeds and solver outputs |
| PROC-07 | Original score and Foley | `score.py` | Stereo 48 kHz WAV and event JSON | Procedural synthesis only; no sampled source audio |
| PROC-08 | Final bathysphere lock | `src/architecture.h` | Pressure-lock, split doors, guides, capsule, lamps and cable plate | Code exists; visual readability must be verified in final shot |

## Required metadata for any new reference

Add a row with:
- Stable ID.
- Exact filename and repository-relative path (or source URL).
- Creator / rights holder if known.
- License or permission status; use **unknown** until verified.
- What it is allowed to inform (shape, motion, colour, sound, etc.).
- Whether it is directly imported, manually measured, or only visually referenced.
- Scale, axis and orientation notes.
- Any modifications or derived geometry.

## Rights and provenance guardrails

- This is an unofficial fan project. Do not imply endorsement by 2K, Irrational Games or Take-Two.
- Do not redistribute user-supplied model files unless the user confirms rights and intended distribution.
- Do not add ripped game assets, copyrighted soundtrack recordings, film footage, commercial fonts or unlicensed samples.
- The Abyssal Deco Synth page is a reference for design ideas; its source code and audio are not automatically reusable.
- Keep procedural assets original and document the code path that creates each one.
