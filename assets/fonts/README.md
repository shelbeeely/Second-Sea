# Title typeface

The line under the title, `AN UNOFFICIAL FAN FILM`, is set in **Federo Regular**. The title itself is the owner's logo, built in `src/sign.h`, and uses no font.

| Field | Record |
|---|---|
| Family and style | Federo Regular |
| Designer / foundry | Olexa M. Volochay for Cyreal, after Jakob Erbar's *Feder Grotesk* (1909) |
| Version | 1.000 |
| License | SIL Open Font License 1.1, with Reserved Font Name "Federo". Full text in [OFL.txt](OFL.txt) |
| Source | [google/fonts, `ofl/federo`](https://github.com/google/fonts/tree/main/ofl/federo) |
| Upstream commit | `79d2ed54e783fb0b116aabdb6c9b0318393cd3c8` |
| Retrieved | 2026-12-22 |
| File | `assets/fonts/Federo-Regular.ttf`, unmodified |
| SHA-256 | `5284628c38309ec5046a6bf231e038eaf84c46df03602690607af56cac2b9bc7` |

The OFL allows bundling and redistribution with software, and use in artwork such as this film. The font file may not be sold on its own, and a modified version may not keep the name Federo.

## How it is used

`src/type.h` reads the outlines, advance widths and kerning pairs directly from the TrueType file and fills them with exact horizontal coverage and eight vertical sub-scanlines. There is no hinting, no system font lookup and no font library to version. The only words it sets on screen are `AN UNOFFICIAL FAN FILM`.

There is no fallback. If the file is missing, or a glyph is missing from it, the renderer prints an error and exits.

## What the tests hold

- `tests/test_film.py` checks the SHA-256 against this record, checks that the license text is present, and checks that the renderer fails when the font cannot be found.
- `tests/lighthouse.cpp` checks that every character in the line has a glyph, that a character outside the font is reported as missing, and that a line of text is centred and filled.

## What it does not use

Neither the sign nor this line uses the BioShock wordmark, the game's logo lettering, or the plaque, tagline or lettering of any reference poster. Choosing this face is a proposal. Final creative approval belongs to the project owner.
