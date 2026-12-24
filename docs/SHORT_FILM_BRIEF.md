# Second Sea — Five-Minute Short Film Brief

**Status:** Development brief; story not yet locked  
**Target runtime:** Approximately 5:00  
**Existing repository film:** 63-second trailer / visual prologue  
**Continuity authority:** [Robotics Bible](ROBOTICS_BIBLE.md), [PHYSALIA Visual Design Specification](PHYSALIA_DESIGN.md), [Creative Direction V2](CREATIVE_DIRECTION_V2.md), [Visual Bible](VISUAL_BIBLE.md)

## 1. Deliverables and runtime distinction

The current repository renders a 63-second, 1,512-frame film built around a lighthouse, a mother whale and calf, a descent toward a drowned city, a concealed bathysphere entrance, and the bottle that holds all of it. Preserve it as the trailer/visual prologue.

The planned narrative short is a separate work with a target runtime of approximately five minutes (about 7,200 frames at 24 fps). Do not silently stretch the existing 63-second render or replace its story. (It was 51 seconds long until 2026-12-23, when the owner asked for the bathysphere's way down to be shown in full and for a slower ending.) The trailer can remain a teaser for the larger short and its world.

## 2. Short-film creative mandate

The five-minute film should make the robotics program tangible through a small, emotionally clear story. It should not attempt to introduce the entire catalog or explain every piece of lore.

The world is post-collapse Rapture, where survivors are slowly rebuilding. McClendon's pre-collapse robotics program is the hidden foundation of that recovery. Its advanced machines are conscious individuals, not disposable equipment.

**Core idea:** A small act of repair reveals that Rapture's machines have continued to care for the city—and for one another—long after their creators disappeared.

## 3. Relationship to the existing trailer

Preserve these trailer motifs as continuity anchors:
- The monumental Art Deco lighthouse above the Atlantic.
- The three silent flashes of the lamp and the whale's answer in three notes. (Until 24 December 2026 the lighthouse had the notes as well. The owner replaced its sounds with lightning and thunder.)
- The mother-and-calf relationship.
- The split-level image of cold surface water and green drowned city.
- The concealed pressure lock and bathysphere descent.
- The title and the idea of a second sea beneath the first.

The five-minute short may begin after the trailer's reveal or use the lighthouse/bathysphere as its entry point. The trailer's mother whale need not become a literal character in the short unless the final story gives her a meaningful role.

## 4. Recommended story shape — working proposal

This is a proposal, not locked screenplay continuity.

### 0:00–0:45 — The city still works

Begin below the surface. A dark Rapture corridor is illuminated by a repair robot completing a small, routine task. In the distance, lights come alive in a block that appears abandoned. A Security Bot passes, pauses at a familiar doorway and continues its patrol.

The audience understands that machines are maintaining parts of the city without explanation or exposition.

### 0:45–1:35 — A human need

A survivor settlement has a failing pressure barrier, water line or power connection. The repair requires access through a flooded, structurally unsafe area. A small MRI unit—ideally an LS-series prototype or MR maintenance robot—volunteers or insists on helping.

The human initially treats it as equipment. The machine's response establishes personality and agency.

### 1:35–2:35 — The old factory

The repair leads to a dormant McClendon facility or workshop. The characters discover that the robotics system is not just an abandoned production line: it contains machines with memories and relationships.

A mechanical Big Daddy—preferably an Atlas or Bouncer silhouette—wakes or emerges. It should be introduced through scale, sound and purposeful action rather than a long explanation.

### 2:35–3:50 — Meet PHYSALIA

PHYSALIA, designation MRI-BD-08-B, is a core character—not a monster-of-the-week reveal or disposable spectacle. The audience should encounter it as an individual with presence, memory and intent.

Its defining observation organ is a **complete sphere mounted above the central chassis**, not a conventional helmet or humanoid head. The sphere is covered over its entire surface—including top and underside—with individual pressure-resistant glass viewports, providing uninterrupted 360-degree awareness horizontally and vertically. There is no front, face or blind side. Each viewport has its own retaining ring, seal, fasteners and optical assembly, following the construction language of the Carmagnolle brothers' 1882 diving suit without copying its helmet shape. The lenses can track and focus independently, allowing PHYSALIA to observe multiple directions simultaneously.

The body is not required to be humanoid or bipedal. Its mechanical architecture is purpose-built around a living siphonophore-inspired colony: specialized, interdependent biological modules, flexible extensions and mechanical support structures functioning as one integrated organism. PHYSALIA must not look like an animal trapped inside a diving suit or a standard Big Daddy with an unusual head.

The audience should read its character through distributed attention, coordinated appendage movement, patience and deliberate choices—not through a biology lecture. The full visual requirements are in the [PHYSALIA Visual Design Specification](PHYSALIA_DESIGN.md).

### 3:50–4:40 — A choice

The machine's original directive conflicts with the survivors' immediate need. The resolution comes through communication, trust or a machine's independent decision—not simply overriding its programming.

A conscious robot chooses to help, or chooses a different way to protect the settlement.

### 4:40–5:00 — The second sea

End on a clear image of reconstruction: lights returning, machinery moving, a repaired passage opening, or multiple different robot families working together. The city is not restored, but it has a future.

A final image may echo the trailer's split waterline or the three flashes of its lighthouse.

## 5. Five-minute storytelling rules

- Limit the film to one central human need, one primary robot relationship and one major reveal.
- Use no more than three robot designs as foreground characters.
- Show other catalog families as background activity or environmental storytelling.
- Do not explain MAIA with a lecture; demonstrate consciousness through a decision, memory or relationship.
- Treat the biomechanical Big Daddy as a reveal with emotional and visual weight.
- Keep the whale/lighthouse trailer imagery as continuity, not mandatory exposition.
- Avoid a generic robot uprising, action montage or lore dump.
- Let sound and physical behaviour carry information.
- End with a small but meaningful sign that Rapture is being rebuilt.

## 6. Suggested foreground cast

| Role | Candidate | Dramatic function |
|---|---|---|
| Human viewpoint | One survivor / repair worker | Gives the audience a grounded need |
| Small robot | MRI-LS-02 Inspector or MRI-MR-01 Tinker | Intimate scale; establishes machine agency |
| Heavy robot | MRI-BD-04 Atlas or MRI-BD-01 Bouncer | Scale, protection and industrial power |
| Core robot character | MRI-BD-08-B PHYSALIA | A conscious biomechanical Big Daddy; central character, not a disposable reveal |

The exact cast remains open. The short may use fewer characters.

## 7. Production implications

Five minutes at 24 fps is approximately 7,200 frames. The existing render pipeline and 63-second trailer should remain intact while a separate narrative production plan is developed.

Before extending the codebase for the short:
1. Lock a one-page synopsis.
2. Write a timed beat sheet with a maximum of 8–12 sequences.
3. Create a storyboard / animatic with exact runtime.
4. Decide which robot models must be built as foreground assets.
5. Develop PHYSALIA's full-sphere observation organ, non-humanoid silhouette, colony/chassis interface and movement language against the [visual design specification](PHYSALIA_DESIGN.md).
6. Scope environment reuse from the trailer without forcing its lighthouse/whale story into every scene.
7. Create separate render, audio and review gates for the five-minute film.

## 8. Open story decisions

- Is the human viewpoint a returning surface visitor, a Rapture-born survivor or a member of an established settlement?
- Is the short set inside the McClendon complex, in a rebuilt district, or across both?
- Which small robot is the emotional anchor?
- Is PHYSALIA protecting a location, a machine, a colony or a person?
- Does the ending reveal the colony's agency, MAIA's agency, or the possibility of a composite consciousness?

Do not treat the recommended story shape as approved screenplay canon until these decisions are made.
