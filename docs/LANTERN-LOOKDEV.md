# Lantern lookdev

## Status, 2026-12-01

Chris has chosen the housing: the **Inspection Wand (H1)**. See that section
below, recorded as `DECISIONS.md` row 104. The A/B/C rigs that follow are the
2026-10-31 lighting comparison; they are not a housing pick, and the numbers
in them are the lab's, not today's `data/lantern.json`.

## A/B/C for Chris to pick from

Built 2026-10-31 by Claude in `LLK_LightLab`. **This was a comparison, not a
decision.** Nothing here changes `data/lantern.json`, gameplay code, or the
gameplay light field. It asked which lighting rig felt carried.

**Contact sheets:** `docs/lightlab/lantern/SHEET_close.png` (the important one)
and `docs/lightlab/lantern/SHEET_far.png`. Individual frames alongside them.

---

## The finding the rigs are built on

The lantern does not feel carried, and **intensity is not why**.
`data/lantern.json` authors `coneAngleDegrees: 72` on a `USpotLightComponent`,
which is a point emitting a directional cone — a flashlight. No intensity value
fixes a cone. The three rigs vary the *shape and the housing*, not the brightness
(beyond the one measured change from 250 → 25 cd).

Candela on a spot is **independent of cone angle**: widening the cone changes
how much of the room is lit, not how brightly a lit surface is lit. So the
~25 cd measured in `docs/FINDINGS-FIXTURE-LIGHT-BAND.md` stays valid across
every cone below, and cone and intensity can be tuned separately.

## The rigs

| | A — control | B — wide hood + visible source | C — B plus near-field fill |
| --- | --- | --- | --- |
| Outer cone | 72° (as authored) | 170° | 170° (and a 110° variant) |
| Inner cone | 17.28° | 60° | 60° / 40° |
| Intensity | 250 cd (as authored) | 25 cd | 25 cd |
| Colour | warm RGB tint 1.0/0.82/0.56 | **2700 K** via Use Temperature | **2700 K** via Use Temperature |
| Source radius | 0 (a mathematical point) | 0 | **10** — soft shadow edges |
| Shadows | on | on | on, **wash only** |
| Near-field fill | — | — | 3 cd point, 300 cm, **shadow casting OFF** |
| Visible housing | none | caged chamber in frame | caged chamber in frame |

All three: attenuation 840 cm, candelas pinned, same camera positions.

**2700 K, electric, confirmed.** The lantern is a sealed old service
instrument — caged glass chamber, hood and shutter, institutional rather than
cosy. No combustion flicker is built into any rig, deliberately: any future
instability should read as failing circuitry or storm interference, which is
brief and electrical, not a continuous organic flutter. Nothing here should be
inherited as an approved flame.

## The housing is doing most of the work

The caged chamber is six primitives parented to the lantern body: a hood above,
a rear plate, three cage bars, and a base disc. They are stand-ins, not art.
What they buy is visible in `SHEET_close.png` and it is the whole point:

- **A dark disc directly beneath the housing**, from the base plate.
- **Bar shadows** thrown across floor and wall by the cage.
- **Limited rear spill** — the rear plate physically explains why light goes
  forward and down, which is what sells "a hood" instead of "a cone".

Those three cues come from **geometry, not light settings**, and they are what
separate B and C from A far more than the cone angle does. A is a bright wash
with no source and no story about where the light comes from.

## What the frames show

Twelve captures: **A, B, C170, C110 at close, mid and far**, identical framing
within each distance, all clean viewport crops at 1014x610.
`SHEET_close.png`, `SHEET_mid.png`, `SHEET_far.png` are 2x2 grids in that
order (A top-left, B top-right, C170 bottom-left, C110 bottom-right).

**Close (2 studs, hands and near floor)**

- **A** blows the near floor and blocker face to near-white. No visible source,
  no shadow pattern, nothing that reads as held.
- **B** reads as a lantern immediately: glowing chamber in frame, hard cage-bar
  shadows, the dark disc beneath, warm wash falling off into dark.
- **C170** is B with softer shadow edges and the housing legible as an object —
  the fill lifts the underfoot floor and the lamp body out of silhouette.
  **This is the one that reads as carried equipment.**
- **C110** is a tighter, more directed pool. Still carried, more purposeful.

**Mid (8 studs, a shelf edge)**

- **A** floods the whole corridor — both walls, the floor, the far end — and
  blows the near blocker to white.
- **B / C170 / C110** put a warm pool on the near blocker and wall and let the
  corridor beyond fall away. C110 is marginally more contained than C170; the
  two are close enough that the aperture is a taste call, not a legibility one.

**Far (40 studs down the Bay B run)**

- **A** lights the entire corridor: both walls to full length, the ceiling, the
  floor, the far wall. It is a flashlight that happens to also be a room light.
- **B / C170 / C110** give a modest warm pool that dies within a few metres,
  with the ceiling and the far end of the run genuinely dark.

## Correction: 170 degrees does NOT turn the corridor into a lit room

The earlier far sheet suggested that at 170 degrees the lantern lights the
ceiling and most of the corridor, and that this might be wrong for a game whose
premise is that darkness is a place you enter.

**The clean captures do not support that, and reverse it.** At far range the
170-degree rigs leave the ceiling and the far half of the run dark; it is
**A — the authored 72 degrees at 250 cd — that lights the whole corridor,
ceiling included.** The wide cone spreads 25 cd thinly over a large solid
angle, so each surface gets little; the narrow cone concentrates 250 cd and
then bounces it off everything.

The earlier impression came from a compromised sheet: full editor screenshots
at a different aspect, with the emissive stand-in blooming and the lantern at a
different offset. It was a real observation about a bad image. **Worth keeping
as the reason the recapture was demanded** — the matched-framing requirement is
what made the difference visible.

So the premise is safe. If anything the risk runs the other way: at 25 cd the
wide rigs may be *too* contained, and the number to argue about is intensity,
not cone.

## Limits, stated

- **The source is visible in B, C170 and C110 at every distance**, at a reduced
  body scale (0.08 close, 0.05 mid and far) so the plain engine emissive does
  not bloom over the frame. Dimming it properly needs a material instance,
  which would be a new asset in `Content/` and is outside this brief.
- The cage is six stand-in primitives, not art. It is there to prove the cues
  exist, not to propose a silhouette.
- **C170 and C110 are close at mid and far.** The aperture reads mostly at
  close range. If the shutter is going to be a visible mechanic, it will need
  to move further than 170 → 110 to be felt down a corridor.
- No IES profile was tried (optional item D). It shapes distribution only and
  costs nothing at runtime, so it is still worth a later pass.
- **The visible chamber contributes no light to any of these frames.** This
  project renders with global illumination set to None, so an emissive material
  lights its own pixels and nothing else — measured in
  `docs/FINDINGS-EMISSIVE-LIGHTS-NOTHING.md`. Everything lit in the rigs above
  comes from the spot and the fill. That does not change which rig to pick, but
  it does mean the glowing chamber and the beam are two independent channels
  that will not track each other unless something drives both.

## What this does not touch

`data/lantern.json` is unchanged — `intensity` is still 250 and
`coneAngleDegrees` still 72. No gameplay code was modified. The gameplay light
field reads `GetGameplayRadiusCm()`, not `AttenuationRadius` (`d065469`, with a
test that moves attenuation behind the game's back and requires the gameplay
answer not to follow), so **nothing in this lab is capable of changing whether a
relic is readable.** That separation is deliberate and was left intact.

---

## Iris wand (H1) — the chosen housing, 2026-12-01

**LOCKED** by Chris, 2026-12-01, as `DECISIONS.md` row 104. This is a look
decision, not a built mesh. Nothing here changes `data/lantern.json`,
gameplay reach, or the light field.

Chris, choosing among look concepts: *"i like a combination of somehow C, D,
E. mostly the wand with the iris eye."* Then, approving H1 and a local docs
commit: *"commit the docs, i like the choice."* The concept page is
[Lantern look: the Iris wand hybrid](https://cursor.com/canvas/store-cd8a541e-9f52-44c9-8a64-77b5e5547bac/dc74394b-0396-44ab-b602-0c137579513c).

### What it is

A short inspection wand, about 28 cm, held like a flashlight rather than
hung from a bail, sized for a 134 cm nine-year-old. Worn institutional
service hardware: matte gunmetal barrel, brushed brass, a rubber-wrapped
rear grip. 2700 K amber, no flame, no chrome, no screens, and no verbatim
fraternal-order emblems (`PREMISE.md`: do not name any real fraternal
order; invent the marks).

| Piece | Role |
| --- | --- |
| Mechanical iris at the head | The Hooded / Working / Open dial |
| Sealed glass cube in a mid-barrel lattice window | The power cell, facing the child |
| Glyph wheel with three original glyphs | Detents for the three states, and the sputter tell |
| Slim ring collar | The only armillary leftover on this housing |
| Sprung sleeve | The shutter: a separate verb from the dial |

It is a combination of three earlier directions, weighted the way Chris
asked: **D** (the iris wand) leads; **E** supplies the cube, the lattice
and the glyph wheel; **C** is a slim collar, and how much more ring belongs
on the wand is still open.

### Self-visibility, and the finding in `d81030d`

The iris only shapes the forward beam. The sealed cube sits in a mid-barrel
lattice window that faces the child, so the carrier sees amber glow even
when the aperture points down or away.

Commit `d81030d` found that an emitter facing only down photographed as a
black stick: the keeper could not tell, from his own eye, whether his
lantern was lit. Hooded still shows a dim cube, which is what keeps that
from happening at the darkest setting. The cube's glow is cosmetic. It is
not a second `LLKLightField` source, and it does not change detectability,
relic readability or enemy reach (`docs/GAME-THESIS.md`: visual light and
gameplay detection stay separate).

### Dial states

The iris opening is the authored level. Values are today's
`data/lantern.json` seeds, not locks, default Working:

| State | Reach (studs) | Cone (degrees) | Detectability | On the object |
| --- | --- | --- | --- | --- |
| **Hooded** | 8 | 80 | 0.20 | Iris almost shut, a pinhole of light, cube dim but still visible in the lattice |
| **Working** | 20 | 130 | 0.55 | Iris half open, steady medium cube |
| **Open** | 30 | 170 | 1.00 | Iris retracted to the rim, a bright flood, cube at full amber |

In engine, Open should keep a thin ring of retracted blades so the head
does not look like a different object. Perception reads the authored
level, never a flicker (row 106).

### Built, 2026-12-01 — what the engine actually has

`llk.Lantern.Form 5`, commit `e28e924`. Engine primitives, like every housing
before it, and still explicitly a placeholder for authored art.

`llk.Lantern.Iris 0|1|2` builds all three dial openings and shows one, because
the only way to see Hooded against Open is to put them beside each other. It
moves no reach, no cone and no detectability - a picture of the dial, not the
dial. `llk.Lantern.Pose <degrees>` turns the mock assembly for a still: **a
wand is the first housing that cannot photograph itself**, because it points
where the beam goes, so a first-person still is a barrel receding end-on with
its iris facing away. The pose turns the mocks alone, never `LanternBob`
(which carries the light) and never `LanternAnchor`.

Three places the build is behind the concept, and they are the next pass, not
decisions:

- **The reflector is built, and the blades now have an edge.** Each dial state
  carries a cone bowl behind the blades, widening and brightening with the
  opening. It was not only the missing Open bowl: the blades are unlit bars in
  front of an unlit head, so the whole face read as one dark disc and the only
  thing that changed between states was the size of the bright centre. A lit
  bowl is what gives nine dark blades something to be seen against.
- **The iris still does not read as a mechanism, and primitives will not get
  it there.** The aperture grows convincingly and the retracted blades show
  around the rim at Open, so the three states are unmistakable. What is absent
  is the spiral - overlapping curved brass leaves - and nine straight bars
  cannot imply it at the size the head occupies in frame. That is an authored
  mesh or a textured face, not another arrangement of cubes, and it is the
  clearest argument so far for taking this housing to real art.
- **The glyph wheel counts.** It was three fixed slots; it now shows one, two
  or three marks with the dial, which is the alphabet below made legible
  without colour. The concept's exploded view makes the wheel a spoked disc,
  which is still a plain medallion in engine. It is on the flank where a thumb
  reaches it, not the pommel, which is the one placement the concept pass
  explicitly rejected.

### Authored, 2026-12-01 — `llk.Lantern.Form 6`

`Tools/generate_lantern_wand.py` writes four OBJ masters to
`assets/models/lantern`; `Tools/import_lantern_wand.py` brings them in, the
same path `Tools/import_boswells_fixture_kit.py` uses for the store's
fixtures. Form 5 stays as the primitive version to compare against.

Four masters, because they move or shade differently: a turned **body** with
its lattice, rivets and wheel; the sealed **cell**; **one iris leaf**; and the
**reflector**. The leaf is the reason any of this was authored - a crescent
struck from an offset centre, instanced nine times per stop. One shape, three
states.

**What it bought.** At Hooded the head now shows nine curved leaves closed
into a spiral against the lit bore, which is exactly what nine straight bars
could not imply. The body reads as turned rather than stacked: the knurl
bands, the collar and the shoulder are steps in one profile with no seams
between them.

**What is still wrong, and it is kinematics rather than modelling.** The ring
of leaves is pushed off the axis to open the aperture, which is not what a
hinge does: at Open the leaves scatter across the bore instead of retracting
cleanly to the rim. A real iris rotates each leaf about a pivot on the rim, so
the next pass is a pivot and one angle, not more geometry.

**Two solids had to become hollow, and both failed the same way.** The first
body lathed a single profile from pommel to rim, which wrapped a solid barrel
through the cell bay and sealed the cube inside it - the lattice was a cage
around a closed tube and the window photographed dark. The head was a closed
plug for the same reason and swallowed the reflector and the blades whole, so
the front of the wand photographed black. The body is now two turnings with
the lattice spanning the gap, and the head is a tube with a 3.2 cm bore. A
window has to be a hole.

### The marks

Invented, per `PREMISE.md` (Chris, 2026-10-20: do not name any real fraternal
order; keep the texture and invent the names). `assets/art/lantern-sigil.png`
is the hall mark - a lintel on two piers over an open aperture: the building
that held, and the light kept under it, which are the order's founding fact
and its work. `assets/art/lantern-glyphs.png` is the dial alphabet: the same
aperture ring with one, two or three notches, so Hooded, Working and Open read
by **count as well as by opening** and need no colour. The wand's wheel shows
them in engine as one, two or three marks.

**The first draft of the hall mark is worth recording as a near miss.** It put
a solid triangle with a dot inside the lintel, which reads as an eye in a
triangle - a borrowed emblem of exactly the kind the rule forbids, arrived at
by accident while avoiding a different one. The mark that shipped is built out
of the dial alphabet instead, so the housing and the order share one language.

The mark this replaced was the point within a circle bounded by two parallel
lines, committed in `8ed1cb7`: a verbatim emblem of a real order, and against
the rule. It is gone.

### Three things worth checking in this document

- **`data/lantern.json` does not author 2700 K.** It authors
  `warmColor` as linear RGB 1.0 / 0.82 / 0.56, and `ULLKLanternLightComponent`
  sets that colour rather than a temperature. By eye that sits nearer
  3400-3600 K than 2700 K - noticeably less warm than this document says, and
  less warm than the 2026-10-31 rigs, which really did use Use Temperature at
  2700 K. Either the data moves or the description does; it is Chris's number
  either way (`DECISIONS.md` row 55).
- **The duplicate row numbers are fixed, and there were two pairs, not one.**
  `DECISIONS.md` carried two rows numbered **93** and two numbered **94**, one
  pair in Current product direction and one in Content, with different content
  in each. The Content pair kept the numbers, because rows 95 and 96 and
  `docs/PROPOSAL-LIGHT-IS-THEIR-POWER.md` already cite 93 and 94 meaning those;
  renumbering the cited ones would have broken four live references to fix two.
  So the direction pair moved: lightning flashes and the WindowWalkers is now
  **row 105**, and the lantern's dial and sputter is now **row 106**. Both rows
  say what they were. The citations in this document moved with them.
- **The sputter is no longer "a faint breathing".** Commit `30c3b26` took
  `DepthAtFullCharge` from 0.04 to 0.14 and added `CoolingAtFullDip` 0.35, so a
  full lantern now visibly dips and reddens. That is what this section's ember
  tell describes, so the two agree - but `THE-LANTERN.md` still says the
  lantern is **"still steady"** and reserves a flicker for when it means
  something. Those two sentences cannot both be true, and the conflict is
  named here rather than quietly resolved.

### Shutter and sputter

The shutter is a **separate sleeve**, as `docs/THE-LANTERN.md` requires:
two verbs, two mechanisms. It hides visible spill and leaves the core
powered and humming. **Open:** whether the sleeve also covers the lattice
window, so the only remaining tell that the core is on is the hum.

The sputter is visual and never reaches detection. The tell is the cube
cooling toward a **red ember**, with the glyph slots dropping out, then
snapping back. Charge is infinite today, so row 106's sputter is a faint
breathing for now; a deep ember remains a reserved event or damage reading,
not a fuel gauge.

### What this maps onto, and what it does not

The shape maps onto existing `llk.Lantern.Form` 1, the lens head: a
barrel, a bladed iris as the hood, and a sprung sleeve as the shutter.
What H1 would add, if it is built, is a visible cube in a lattice window
in place of a hidden core, and the glyph wheel. **It is not built yet,
and this page is not a request to edit those housings.**

Commit `8ed1cb7` added Form 4, an armillary exploration (the caged core
keeps its sphere and loses its cage for three rings). That work stays in
the tree. It is not this choice.

### Open questions

- How much of the armillary rings should sit on the wand? H1 has only a
  slim collar. A small ring guard around the iris would add more of that
  direction without leaving the barrel.
- When the shutter closes, should the sleeve cover the lattice window as
  well as the iris, leaving only the hum as the tell that the core is
  still powered?
- Should the three glyphs be a learnable alphabet for Hooded, Working and
  Open, or only decoration? Learnable would give a colour-independent cue.
- A wand wants a stowed pose. `docs/THE-LANTERN.md` already has a chest
  harness and a service mount on the handling-upgrade shelf. Whether a
  belt or chest carry is designed now is still open.
