# Hinge the iris leaves

Written 2026-12-01 as a handoff to Grok, after landing the authored wand in
`d60345f`; taken back in-house 2026-12-09 and renamed from
`HANDOFF-GROK-LANTERN-IRIS.md`.
The wand's iris is nine authored leaves and it is placed with the wrong
motion: the leaves are *pushed off the axis* to open, where a real iris
*rotates each leaf about a pivot on the rim*. At Hooded it reads correctly.
At Open the leaves scatter across the bore instead of retracting to it.

This is a self-contained job: one pivot, one angle, three stops. The geometry
is below and the acceptance criteria are measurable from stills.

---

## Status, 2026-12-09: this is no longer a handoff

Chris: *"its only you now. you are the solo creator of the game at this
point."* Grok has stopped being a writer, so the lane question this document
opened with — widen his lane, or have him return the maths for me to wire — is
answered by there being nobody to ask. **The work below is mine.** Nothing in
the geometry, the three stops or the acceptance criteria changes; only who does
it, and that the two-step version is now one step.

Renamed but not rewritten, and `docs/HANDOFFS.md` keeps its rows filed under
Grok pointing here, because the spec is good: it was written to be
answerable without touching the repository, which means it states the geometry
explicitly instead of gesturing at the code. That is worth more now, not less.

**One thing the handoff framing was hiding, found while taking this over.** The
push-not-hinge placement exists in *two* places, not one. The form-6 block in
`LLKCharacter.cpp` has it, and `ALLKLanternPickup`'s constructor now has its
own copy — nine blades, `FRotator(0, 0, 40 * Index)`, offset by
`RotateVector(FVector(0, 1.75, 0))`, hardcoded to the Working aperture because
a lantern on the floor has no dial. A spec handed to an outside party would
have fixed the held wand and left the one on the floor scattering its leaves,
and the stills in the acceptance criteria below would all have passed. Both
sites get the hinge, and the pickup's copy should call the same function rather
than repeat the arithmetic.

## Where it is now

`llk.Lantern.Form 6` is the authored wand. `llk.Lantern.Iris 0|1|2` picks
Hooded, Working or Open. `llk.Lantern.Pose 186` turns it to face the camera
for a still, and `llk.Lantern.Pose 100` shows it broadside.

**The leaf**, from `Tools/generate_lantern_wand.py`, `build_blade()`. It is
modelled in its own frame, lying in the **YZ plane**, extruded ±0.18 cm along
local X:

| Property | Value |
| --- | --- |
| Arc centre, in the leaf's own YZ frame | (3.90, 2.60) cm |
| Outer edge radius from that centre | 4.55 cm |
| Inner edge radius from that centre | 3.35 cm |
| Angular span | 1.02 rad, starting at `atan2(-2.60, -3.90)` |
| Thickness | 0.36 cm total |
| Local origin | the leaf's **tip**, within about 1.4 mm of it |

That last row is the thing to notice: the leaf's own origin sits at its tip,
not at its hinge. It was modelled that way for the push-it-outward placement
that is being replaced, and **you may move it** — see *What to deliver*.

**The head it sits in**, same file, `build_body()`: a tube bored through at
radius **3.2 cm**, running x 6.0 → 9.8 cm, outer radius up to 4.65 at the rim.
The leaves currently sit on the plane **x = 9.1**.

**How they are placed now**, in `LLKCharacter.cpp`'s form-6 block: nine
copies, the k-th at

```
location = (9.1, push * cos(40k°), -1.0 + push * sin(40k°))
rotation = FRotator(0, 0, 40k°)          // roll, about the barrel axis
```

with `push` = 0.35 / 1.75 / 3.25 cm for the three stops. The whole ring slides
outward. That is the bug: a hinge swings a leaf, it does not translate it.

---

## What a real iris does

Each leaf is pinned at a fixed **pivot** on a circle of radius `Rp`, concentric
with the bore and outside the largest aperture. The leaf rotates about an axis
through its pivot **parallel to the barrel axis**. One angle `φ`, the same for
every leaf, sets the aperture: at `φ_closed` the leaves overlap and their tips
meet near the axis; as `φ` increases they swing back and their inner edges
sweep outward, until at `φ_open` they are stacked against the bore wall.

The aperture radius is the distance from the axis to the nearest point of the
leaf's inner edge. With the leaf's inner edge an arc of radius `r_in` struck
from a centre that sits `d` from the pivot, the aperture radius for a given
`φ` is

```
r_aperture(φ) = | P + R(φ)·(C - P) | - r_in
```

where `P` is the pivot in bore coordinates, `C` the arc centre in the leaf's
rest frame, `R(φ)` a rotation about the pivot, and `| … |` the distance from
the bore axis. Solve it the other way — `φ` for a wanted `r_aperture` — by
bisection; it is monotonic over the useful range, so ten iterations is plenty
and there is no need for a closed form.

---

## The three stops

From `data/lantern.json`, and they are seeds, not locks. Do not edit that file.

| Stop | `llk.Lantern.Iris` | Authored cone | Aperture radius to hit |
| --- | --- | --- | --- |
| Hooded | 0 | 80° | **0.45 cm** — a pinhole, leaves fully overlapped |
| Working | 1 | 130° | **1.75 cm** |
| Open | 2 | 170° | **2.95 cm** — just inside the 3.2 cm bore |

The aperture is **cosmetic**. It does not set the cone, the reach or the
detectability — those are authored per level and read by perception. Nothing
in this job may touch them. See `docs/LANTERN-LOOKDEV.md`.

---

## What to build

In this order, because each step is checkable before the next:

1. **`Rp`**, the pivot circle radius, and the pivot angle for leaf *k* given
   nine leaves. State whether the leaves sit on the plane x = 9.1 or want
   moving.
2. **Where the leaf's local origin should be** — most likely its hinge rather
   than its tip. If you move it, give the offset to apply inside
   `build_blade()` so the master comes out hinged, and say what the leaf's
   extent becomes.
3. **The three angles** `φ` that produce 0.45, 1.75 and 2.95 cm, to two
   decimal places of a degree.
4. **A Python function** `leaf_pose(aperture_cm, k) -> (x, y, z, roll_deg)` in
   the wand's own frame, with its working shown. Pure, no Unreal imports. If
   it needs the bisection above, include it.
5. **One sentence on overlap**: with nine leaves of 1.02 rad span on your `Rp`,
   do they still overlap at Hooded, or does the ring open gaps? If they open
   gaps, say what span the leaf needs instead and I will re-author it.

Then wire it into both placement sites and `build_blade()`, under the rules
below. The pickup's nine blades call the same function as the held wand's, at
the Working aperture, rather than carrying a second copy of the arithmetic.

---

## Acceptance criteria

Judged from stills, because that is how everything in this game is judged —
Chris is remote and a rendered frame is how either of us sees it.

```powershell
.\Tools\shoot_map.ps1 -Map /Game/LLK_Boswells_OpeningPass -Shots @{ iris0 = '1600 -2370 124 0 -162 0' } -Then 'llk.Lantern.Grant 1, llk.Lantern.Form 6, llk.Lantern.Iris 0, llk.Lantern.Pose 186'
```

Repeat with `Iris 1` and `Iris 2`. Then:

1. **Open reads as retracted.** Every leaf lies against the bore wall; none
   crosses the lit opening. Today they scatter across it, which is the defect.
2. **Hooded reads as closed.** The leaves overlap into a spiral with a pinhole
   at the centre; no straight-line gap from the bore to the axis.
3. **One object.** The head silhouette does not change size or shape between
   stops — only the opening does. This is `docs/LANTERN-LOOKDEV.md`'s own note:
   *"Open should keep a thin ring of retracted blades so the head does not look
   like a different object."*
4. **The leaves stay inside the head.** No leaf pokes through the outer barrel
   at any stop.

---

## Rules this job works under

- **Cosmetic only.** `data/lantern.json` is untouched; so are reach, cone,
  detectability, `ResolvedRules` and `LanternAnchor`. The light field reads
  `LanternAnchor` and nothing here goes near it.
- **One writer per file**, which is now trivially satisfied for the source and
  still binding on `Content/`: the four `SM_LLK_LanternWand_*` assets get
  reimported, and Chris may have the editor open on them.
- **Regenerate, never hand-edit the OBJ.** `assets/models/lantern/*.obj` are
  generated output. Change `Tools/generate_lantern_wand.py` and run it, then
  `Tools/run_editor_python.ps1 -Script Tools/import_lantern_wand.py` with the
  editor closed. The generator validates its own indices and will refuse a bad
  face; keep that check.
- **Tests stay green**: `node tests/light-authority.test.mjs` (159 checks) and
  `Tools/run_automation.ps1 -TestFilter LLK.Lantern`.
- **This job should save no map at all.** If one is saved anyway,
  `run_editor_python.ps1` rebuilds its navigation automatically from
  2026-12-09 (X11 closed); before that date it had to be done by hand.

---

## Two traps already paid for

**A window has to be a hole.** The body was first lathed as one profile from
pommel to rim, which wrapped a solid barrel through the cell bay and sealed the
cube inside it — the lattice was a cage around a closed tube and the window
photographed dark. The head was a closed plug for the same reason and swallowed
the reflector and the blades whole, so the front of the wand photographed
black. If something you expect to glow comes back dark, check first whether it
is inside solid geometry.

**A still cannot photograph a moving thing.** `shoot_map` fires its commands
and its capture on the same frame of a freshly loaded map, so every launch
photographs the same frame number — four stills of a deterministic animation
came back pixel-identical and the first reading was "it is not running". It
was. That is why `llk.Lantern.FlameTime` and `llk.Lantern.Pose` exist. If the
iris is ever animated rather than posed, it will need the same treatment.
