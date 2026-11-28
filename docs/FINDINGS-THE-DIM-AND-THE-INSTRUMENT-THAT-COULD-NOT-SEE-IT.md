# The dim worked, and my instrument could not see it

**2026-11-28.** Chris, from the five-step list in
`docs/FINDINGS-WHY-IT-FEELS-FAKE.md`:

> *"Dim the 41"*

Done. And the first measurement of it reported that it had done nothing, which
was false, and the reason is worth more than the pass itself.

---

## 1. What changed

`Tools/dim_boswells_route_lighting.py`, over five named families on the
`LLK_Emergency` circuit:

| family | n live | from | to | authority for the number |
| --- | --- | --- | --- | --- |
| `BSW_EGRESS_LOWER_MAIN` | 7 | 34.0 | **3.0** | top of the 1.0-3.0 band in `FINDINGS-EMERGENCY-POWER-IS-THE-VIBE.md` |
| `BSW_EGRESS_UPPER_LINK` | 4 | 34.0 | **3.0** | same |
| `BSW_EGRESS_LOWER_WING` | 5 | 34.0 | **2.2** | kept below the main path |
| `BSW_EGRESS_UPPER_WING` | 5 | 34.0 | **2.2** | same |
| `GALLERIA_NEAR_ROUTE_LIGHT_*` | 10 | 19.0 | **8.0** | `Tools/verify_galleria_near_concourse.py` asserts 8 |

**The emergency circuit falls from 1,044 cd to 275.** Everything lit in
Boswell's is now inside the band the project wrote for itself. The tool
asserts the exact before-value and the `LLK_Emergency` tag on every light it
touches, so a drifted map stops it and it cannot reach a mains or untagged
fixture. `LLK automation passed: LLK`.

**A correction to yesterday's count.** That document said 41 fixtures. It is
**31 emitting fixtures and 10 already at 0.0 cd** - the WING runs alternate
live and dead, and the family averages hid it. So the building's dead-light
count is not 27 but **37**, and the 904 cd figure was carried by 31 lights,
not 41.

## 2. The null result, and why it was wrong

The four poses from yesterday said the dim had changed nothing:

| frame | mean before | mean after | p10 before | p10 after |
| --- | --- | --- | --- | --- |
| deck pose 1 | 42.41 | 42.26 | 10.52 | 10.01 |
| ground pose 1 | 28.90 | 27.92 | 1.79 | 1.79 |

An 85% cut in authored candela, and the frame moved by three tenths of one
percent. I was about to report that as a finding about the building.

**The main egress run is a single file of lights along x = 0**, from y −2350
to y +2350 at 800 cm spacing. **Both ground poses stand at x = −2100 and
x = +1200** - twenty-one metres and twelve metres off that axis, looking
across the floor rather than down the aisle. The instrument was pointed away
from the thing it was measuring.

This is the same defect as the one named in
`docs/FINDINGS-THE-STORE-HAD-NO-OUTSIDE.md` section 4 - *"a verifier that
remembers where things used to be is worse than no verifier"* - in a new
costume. **A camera rig chosen before a change is not a test of that change**,
and four poses that were right for judging ambient mood are the wrong four for
judging a specific circuit.

Re-measured from inside the aisle, at (0, −1550) looking down the run:

| frame | mean | p10 | median | p75 | p90 | <8/255 |
| --- | --- | --- | --- | --- | --- | --- |
| ground aisle, 34 cd | 24.08 | 1.00 | 18.15 | 28.65 | 59.00 | 37.9% |
| **ground aisle, 3.0 cd** | **19.39** | 1.00 | **15.44** | **24.73** | **43.78** | 38.4% |
| deck aisle, 34 cd | 29.69 | 1.79 | 15.30 | 56.72 | 64.93 | 35.6% |
| deck aisle, 3.0 cd | 29.45 | 1.79 | 15.22 | 56.72 | 64.79 | 37.2% |
| the mall, for reference | 22.91 | 0.00 | 2.86 | 36.11 | 65.04 | 60.6% |

**On the ground floor the dim is real: the mean falls 19%, the p90 falls 26%,
the median falls 15%.** Those are the numbers of a pass that worked.

**And the near-black fraction did not move at all** - 37.9% to 38.4%. The dim
lowered the ceiling of the frame and left its floor exactly where it was.
Which is precisely what `docs/FEAR-AND-LIGHT.md` section 4 said would happen:
*"The fix is not more light. It is structure - pools with dark between them."*
Dimming a wash gives a dimmer wash. It is a necessary step and it is not the
one that produces fear.

## 3. Two ablations, both negative, both worth having

**Every light in the level switched off** - all 254, including the sky light:

| deck pose 1 | mean | p10 | median | p90 | <8/255 |
| --- | --- | --- | --- | --- | --- |
| as committed | 42.26 | 10.01 | 28.51 | 75.29 | 7.2% |
| **all lights off** | **8.02** | 0.00 | **0.00** | 45.71 | **85.9%** |

So the lighting rig genuinely is what lights the room — and with every light
off, the p90 is still 45.71 while the median is 0. That is the emissive
surfaces glowing and lighting nothing around them, which is
`docs/FINDINGS-EMISSIVE-LIGHTS-NOTHING.md` measured a second way, from the
other side.

**The sky light alone, 0.40 to 0:** 42.26 to **42.23**. Nothing. The
envelope-sealed result from `docs/FINDINGS-THE-LOTS-AND-THE-SKY.md` holds
under a direct test — the night outside contributes nothing measurable to the
inside of this building.

**And a gap that test exposed in every census this project has ever run.**
`BSW_EXT_SKYLIGHT` appears in none of them, mine from yesterday included,
because a `SkyLight`'s intensity is not in candela and all of our light audits
filter on the candela light classes. The one light in the level that could
plausibly wash a whole floor has never once been counted. It turns out to
contribute nothing, but that is luck, not diligence.

## 4. What this did not fix

**The upper deck is unchanged, and now it is clear why.** Only 9 of the
deck's 63 burning lights were in this pass. What lights it is 40
`BSW_EMERGENCY_FILL_*` at 1.6-2.5 cd, already inside the band, spread evenly
under a 400 cm ceiling that reads flat across the top third of every frame.
**The deck is not an intensity problem. It is a count-and-ceiling problem**,
and that is the next pass: fewer sources, and an overhead that is not a lit
lid.

**37 lights still emit nothing.** 20 `ANCHOR_EMERGENCY_*`, 6
`BSW_KIDS_CEILING_FILL`, `BSW_CAPTURE_STORM_FLASH`, and the 10 dead fixtures
in the WING runs. Untouched deliberately; step 4 of the previous document.

**10 interior lights still answer to no breaker**, carrying 209 cd. Step 3.

**`Tools/verify_galleria_near_concourse.py` does not reach the intensity it
asserts.** It fails first, at line 56, with *"far end can be walked off"* -
the known bulkhead at the mall's far end. So the 8 cd it has been asserting
has never actually been checked by it, including now. That verifier is not
evidence for this pass and the far-end hole is unrelated to it.

**Navigation.** The map was saved headless five times during this pass. Per
`docs/FINDINGS-THE-OPENING-HAS-NO-NAVMESH.md` X11, navigation must be rebuilt
before anything judges the Sweeper.

**One scare during the pass, recorded because it nearly went unnoticed.** The
temporary restore-to-34 experiment ended with
`git checkout -- Content/LLK_Boswells_OpeningPass.umap` failing: *"unable to
unlink old ... Invalid argument"*, with the editor still holding the file. For
a few minutes the map on disk was the 34 cd version while the commit said 3.0.
The retry succeeded and the committed values were read back out of the saved
map to prove it — `BSW_EGRESS_LOWER_MAIN_00` at 3.0, tree clean. **A revert
that fails quietly is how a map silently stops matching its own history**, and
this one only surfaced because the output was read rather than assumed.

**Nobody has played it.** Every number here is a render.
