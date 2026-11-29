# The black square was an elevator with no button

**2026-11-29.** Chris walked the dressed opening floor in PIE for the first
time:

> *"yea i dont think it works, a lot of stuff is floating around, pathways are
> sometimes blocked by clothing, that might be fine to a certain degree, but i
> also kept getting teleporting upstairs when i stepped on a black square
> there. am i in the right map? did u and grok save and compile everything
> correctly?"*

**He was in the right map and everything was saved.**
`Content/LLK_Boswells_OpeningPass.umap`, which is both `EditorStartupMap` and
`GameDefaultMap`, last written by the rack-unhide pass. Three separate real
defects: one mine from six days ago, one a measuring mistake I made while
answering this, and one a judgement call that is his.

---

## 1. The teleport: `ALLKStoreElevator` rode you on contact

`BSW_CIRCULATION_ELEVATOR_LOWER_CALL` stands at **(-850, 1750, 55)** with a
**190 x 190 x 230 cm** trigger - that is z -60 to 170, which is *the floor you
walk on*. Its visible part is `/Engine/BasicShapes/Cube` scaled
`(0.9, 0.9, 0.04)`: a 90 x 90 x 4 cm plate wearing the default engine
material. **That is the black square.**

`BeginPlay` bound `CabTrigger->OnComponentBeginOverlap` straight to the ride.
Step into the square and, with no prompt and no way to decline, the actor
disabled your input for 2.5 s and teleported you to the other stop.

**And it repeated**, which is the part Chris felt ("kept getting teleporting"):

```
REPEATS: the lower stop lands inside BSW_CIRCULATION_ELEVATOR_LOWER_CALL's trigger
REPEATS: the upper stop lands inside BSW_CIRCULATION_ELEVATOR_UPPER_CALL's trigger
```

Each pad's stop is inside the trigger of the pad at that floor, and a teleport
into a volume generates a begin-overlap, so arriving fired the next ride.

### The fix is that the ride is now asked for

`ALLKStoreElevator` implements `ILLKInteractable`. Standing in the cab makes it
*focusable* - the prompt says **Ride** - and nothing happens until E. There is
no overlap binding at all any more. **This kills the loop by construction:**
arriving in a trigger now offers a ride rather than taking one.

The stop rule came out of the actor as `LLKElevator::CalledStop(Keeper, Lower,
Upper)` - three positions, no actor, no world - because that arithmetic is
what the loop ran on and it was the one part testable without PIE.
`LLK.World.StoreElevator` asserts six cases including the two that matter:
arriving upstairs offers the way down, and never calls the stop it just
reached. 43 tests pass, up from 42.

**What is not tested:** `CanFocus` and `BeginInteract` need a spawned pawn in a
built collision scene. Said plainly, so a green run is not mistaken for proof
that the prompt appears. Somebody has to stand on the plate.

**Still ugly, deliberately untouched:** the plate is still an engine cube with
the default material, and there is still no cab, no doors and no shaft. It no
longer *does* anything by surprise, which was the bug. Whether the opening
crossing wants a working lift at all is a chapter question, not a defect.

## 2. The floaters: 186 drawn meshes touch nothing, and my first instrument lied

`Tools/audit_boswells_pie_complaints.py`, by height band:

| Count | Band | What they are |
| --- | --- | --- |
| 1 | underfoot | `ANCHOR_DOCK_WORK_LAMP` at z 11 |
| **22** | **in the walking eyeline (z 20-250)** | 16 arrival-court cases at z 60; 5 dock carton details at z 203; a release bar |
| 5 | overhead, below the deck | dock hoods and witness markers |
| **158** | ceiling and above (z 460+) | light-fixture marker cubes, 8 cm thick, hanging ~140 cm under a deck at 638 with nothing holding them |

**The first version of this instrument was wrong and it is worth recording
why.** It traced downward for *collision* under each mesh. But most
merchandise here deliberately rests on fixtures set to `NoCollision` - that is
the established pattern, a visible mesh with a hidden proxy - so the trace
fell through the shelf to the floor and reported a folded jumper on a table as
"floating by 90 cm". It found 287 floaters and the top of its list was stair
rails, exit signs and ceiling panels, all of which are *meant* to be in the
air.

That is this project's standing failure shape for the fourth time: **a correct
measurement of the wrong variable.** The eye does not judge collision, it
judges contact. The second version expands each drawn mesh's bounds by a 6 cm
skin and asks whether any other drawn mesh intersects it. A sign bolted to a
wall touches the wall; a jumper on a table touches the table; a case hanging
in space touches nothing.

### What was fixed: the sixteen cases a child meets first

The arrival court's jewellery, watch and perfume cases - `SM_BSW_CaseGoods_*`,
140 x 38 cm each, four groups of four at x +/-770 - all sat from z 60 to 96 in
mid-air. They had been placed as if on a counter that was never placed, and
they are the first thing in frame after the mall doors.

`Tools/stand_boswells_court_cases.py` builds **one counter per group, not
sixteen plinths**, because case goods sit in a run along a shared base. Each
is ~148 x 252 cm, z 0 to 60, charcoal - the material its own neighbour the
checkout counter uses - solid, and affecting navigation. 16 of 16 cases now
stand on one, verified by reading the level back rather than by trusting the
spawn.

The Sweeper's path lengthened from **11,174 cm / 66.5 s to 11,342 cm / 67.5 s**
because four counters now exist to walk round. That is the only behavioural
change.

### What was not fixed, and why

**The 158 ceiling markers** are the same cohort as the open lighting defects -
37 lights at 0.0 cd, the `BSW_EMERGENCY_FILL` count-and-ceiling problem, and
the nav proof's own warning that *11 of 253 lights have no geometry within
260 cm*. Chris has Grok on lighting. Hanging 158 stems from them would be a
guess at a pass somebody else is in.

**The 5 dock carton details** are not floating so much as arranged wrong: each
"stack" is a diagonal staircase, 55 cm along x and 32 cm up per step, so the
top step hangs off the end of the ramp. They are at y 3100-4300, which is the
dock, not the opening crossing.

## 3. The lanes: nothing is impassable, several things are mean

`Tools/audit_boswells_aisle_width.py`, lanes at the apparel rows:

```
y  -1850 : 241 | 117 | 132 | 296 | 276 | 396 | 311 | 315 | 143 | 165 | 165 | 480
y   -650 : 304 | 115 | 130 | 325 | 339 | 194 | 278 | 194 | 340 | 326 | 130 | 165 | 165 | 468
y   +650 : 316 | 115 | 130 | 325 | 339 | 194 | 278 | 194 | 340 | 332 | 145 | 136 | 221 | 230 | 468
y  +1650 : 304 | 117 | 132 | 2333 | 125 | 120 | 125 | 205 | 210 | 468
```

The narrowest is **115 cm**, and the nav agent radius is 35, so the widest
thing that has to fit is 70 cm. Nothing is blocked. But a 115-125 cm slot with
garments overhanging both sides reads as blocked while you are in it, and
y +1650 has **three ~120 cm slots in a row**. The pinch at y -2700 is 70 cm
and is the mall grille, which is a door.

Chris said this "might be fine to a certain degree", so it is recorded rather
than changed. The lever is `MIN_LANE` in `Tools/narrow_boswells_spine.py`,
currently 200.

## 4. Two things that are not defects

> *"i see the mannequins. lol. they aren't really robots. i feel like
> mannequins should just be stockers, like they showcase the clothing they
> stock lol. plus i want a more christmas theme here."*

Both are direction, and both are his to set. They are not written into the
plan by this document, and `data/enemies.json` is not touched: **a seventh
enemy family needs explicit approval**, and a mannequin that restocks the
shelves it models is a different enemy with a different read, not a reskin of
the WindowWalker. The WindowWalker as it stands has `WAKE_COUNT = 4`
unauthored, no contact rule, and nothing playing `OnTelegraph` or `OnStilled`,
so there is very little to unbuild if the answer is that they are staff.

Christmas is an art direction over the whole floor - the twelve clips in
`docs/FINDINGS-TWELVE-MINUTES-OF-BOSCOVS.md` were shot in late November and
section 6 already records the real store's decoration and ceiling density -
and it would touch the palette, the ceiling, the court islands and the
lighting pass at once. It wants one decision about how far into the season the
building is, before anybody places a single garland.
