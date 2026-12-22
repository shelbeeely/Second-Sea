# V2 Score Map — First Composition Pass

**Status:** implemented prototype in score.py; not approved mix.  
**Creative authority:** docs/CREATIVE_DIRECTION_V2.md

## Dramatic / harmonic map

| Time | Picture beat | Harmonic and orchestration intent |
|---|---|---|
| 0–6 s | Headland | Open fifths, low bowed-string air, widely spaced notes; avoid a full chord bed. |
| 6–10.5 s | Lighthouse call | Three-note A4–D5–E5 signal in a distinct beacon-brass patch. |
| 10.5–15 s | Undertow | Suspended minor colour, slow harmonic motion, growing low pressure. |
| 15–22.5 s | Breach | Richer low strings and controlled brass resonance; lift through register and counterline, not just gain. |
| 22.5–28.5 s | Iris / answer | Whale answers A3–D4–E4 in a breath/formant voice; reduce orchestral density. |
| 28.5–36 s | Mother and calf | Two distinct vocal registers and a sparse counterline; emotional space. |
| 36–45 s | Rapture reveal / farewell | Chromatic submerged-city turn, bowed metal/brass resonance and pressure mechanics; return motif with changed harmony and a quieter resolution. |

## First implementation changes

- Replaced the legacy chord progression with a new open-fifth / suspended-colour / chromatic reveal arc.
- Replaced the legacy felt-piano partial model with a struck muted-brass / tuned-metal resonator patch.
- Replaced the previous simple detuned bowed harmonics with a three-voice low-string / bowed-brass ensemble model and bow-friction noise.
- Rewrote the supporting melody as fewer, longer phrases in a lower, more elegiac register.
- Preserved the lighthouse and whale three-note contour so picture/sound narrative identity remains testable.

## Still required

- Design a genuinely distinct whale voice patch (mother and calf need different timbral envelopes, not only different pitch curves).
- Improve environmental sound perspective and motion; the current filtered noise beds are still a procedural placeholder.
- Re-time and orchestrate all cues against the seven-shot animatic.
- Render WAV and event JSON, compare old/new A/B on identical ranges, inspect waveform/spectrum and loudness, then human-listen on headphones and speakers.
- Adjust levels after arrangement review; do not treat normalization as composition.
