# Font research and licensing record

No font binary is approved or bundled yet. The BioShock fan-wiki font page is a lead for visual research, not a license grant. The V2 title must use a real font file pinned into the repository with its license.

## Candidate evaluation

| Candidate direction | Visual use | Availability / license | Decision |
|---|---|---|---|
| Plaza-like geometric Art Deco display | Primary title | Exact distributable font file and license not yet verified | Research |
| Broadway-like high-contrast Deco display | Alternate title specimen | Commercial font; do not redistribute without permission | Reference only |
| Licensed open-font Deco/Didone alternative | Primary title fallback | Must verify exact family, OFL/license and glyph coverage | Research |

## Required record before integration

- Family and exact style/weight.
- Designer/foundry and version.
- Official source URL and retrieval date.
- Complete license text and redistribution/embedding permission.
- Font file path and SHA-256.
- Required glyph coverage and shaping/kerning behaviour.
- Render specimen at 1920x816 and 50% scale.
- Approved fallback behavior; never silently substitute a system font.

## Runtime requirements

Pin the font file in the repository and use a deterministic renderer. The current renderer is a custom C++ rasterizer; V2 implementation is expected to use FreeType or a deterministic offline rasterization stage with pinned versions. CI must fail if the font or license file is missing.
