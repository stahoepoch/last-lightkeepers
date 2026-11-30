# The third floor was already there

**2026-11-30.** Asked whether to put the emergency generator in receiving so
the first door could lock, or to build the third floor first, Chris answered:

> **"Third floor"**

His instruction, from the message before it:

> *"The ceiling on the third floor needs to be dropped down where the
> chandelier is so that that's all one level and then that spot above it would
> actually be the third floor. So the second floor ceiling is going to be all
> level and then there'll be just a tiny third floor. It's just going to be the
> offices up there and that'll allow us to get power to turn on the elevator to
> go to the basement, I guess, to turn on the generator to go back up. Or the
> way to the basement through the offices, you can get a key to walk down the
> stairs."*

---

## 1. The finding, in one paragraph

A tool was written to build an office floor on top of the second-floor
ceiling. Its pre-flight check refused to save:

    THIRD_FLOOR the roof over the suite is at 1120, not the 1487 this file is
    built against

Something was already up there. `Tools/repair_boswells_store_infrastructure.py`,
lines 91-95:

```python
# The upper services edge is now a real third, office-only level: it is not a
# third mall floor.  The shaft offers three plainly modeled stops.
box("OFFICE_LEVEL", -4200, -1500, 1850, 2600, 1120, 1142, "carpet", ...)
box("ELEVATOR_SHAFT", -1200, -500, 1860, 2560, 0, 1488, "teal", ...)
for label, z in (("LOWER", 24), ("UPPER", 686), ("OFFICE", 1144)):
    box("ELEVATOR_DOOR_" + label, -520, -480, 2040, 2380, z, z + 250, ...)
```

**Chris's "just a tiny third floor, just the offices up there" has existed as a
carpeted slab and a named elevator stop for weeks.** 27.0 x 7.5 m, **202 m2**,
floor top at z **1142**, **345 cm clear** under the roof. The comment in that
file even says what it is for, in nearly his words, written before he said
them.

And nothing in the building reached it:

| | |
| --- | --- |
| Routes to the slab | **none.** No stair, no ramp. A floating platform with four unguarded edges |
| `ALLKStoreElevator` stops | **two**: `LowerStop` at 0, `UpperStop` at 660. `LLKElevator::CalledStop` is a two-stop rule |
| The OFFICE door at z 1144 | geometry the C++ **cannot reach**, built `solid=False`, so no collision either |
| Floor in front of that door | **none.** The slab stops at x -1500; the shaft runs x -1200..-500 and the door is on its *east* face, 1020 cm away |

That is the **sixth** instance of this project's failure shape (e) — *a finished
thing the floor never asks a question of* — and the third this week, after
`ELLKSweeperState::Stock` (a state whose gate can never open) and
`ULLKPowerSubsystem` (104 lights, one caller).

**This corrects row 96.** That row said the third floor was "nearly free"
because a 30 cm slab on the z1050 ceiling would leave 402 cm of office height.
The arithmetic was right and the premise was wrong: the floor is at 1142, not
1086, and it was already paid for in full rather than nearly.

## 2. So this pass built the way *onto* it, not another one

`Tools/build_boswells_third_floor.py`. 159 actors, idempotent, every height
read off the map rather than typed. Navigation rebuilt and proved from a
running game afterwards.

**The atrium, which was the only thing breaking "all one level."** The
measurement: the ceiling field is 402 tiles at z 1050..1056 over the whole
87 x 54 m footprint, with exactly one hole in it — **x -450..450, y -900..900,
18 cells** — and the chandelier hanging through it at z 1107..1456, four metres
above the ceiling beside it. Capped. That is precisely the reading Chris had
from the floor.

**The chandelier is re-hung, not shortened.** Moved down 412 cm, mount now
flush under the cap at 1044, foot at 696. A child's eye on the deck is at 786,
so over a deck that would be a lamp in the face — but a trace straight down
through its own footprint finds `ANCHOR_FULL_FLOOR_LOWER` at z 0. It hangs over
the void the escalators climb, 7 m of clear air beneath it. The move is
idempotent by construction: the delta is measured from where the family is, so
the second run reports *"already hung under the cap at z 1044"* and moves
nothing. A fixed −412 would have driven it through the floor on the third run.

**A staff stair, and its width is a measurement rather than a preference.** A
probe for a clear 348 cm column anywhere on the upper deck beside or under the
slab came back with nothing: the upper stock racking stands on a 500 cm pitch
(164–170 cm wide, y 662..1738) with a home-display vignette in every aisle
(±95 cm of each 500, y 1558..1742). **The widest free column in the whole band
is 158 cm.** The one that runs the full length of a flight is **x -4158..-4014,
144 cm, between `BSW_REALITY_PILLAR` and the first stock run** — which is where
a department store would put a staff stair anyway. So: 116 cm between walls, 92
between handrails, 27 treads at 17.78 cm, 810 cm of run, z 662 → 1142.

**And the flight stops short of the service hall's roof on purpose.**
`BSW_SERVICE_CORE_SERVICE_CEILING` is a *single actor* 6600 cm long at z
1025..1043 covering y 1540..2580. Punching a 144 cm hole in it would mean
destroying and rebuilding the whole service hall's roof. Instead the flight
tops out at y 1540, and a **310 cm landing at z 1142 crosses over** that roof
into the offices — which is also what the building would do.

**Rooms.** Four offices, 658 x 408 cm, **27 m2** each, off a 300 cm corridor
along the slab's south edge, all 346 cm clear to the roof underside. No
dropped ceiling: light reaches the corridor through doorways rather than over
partition tops, which is the version a keeper can read. Perimeter walls floor
to roof, which also closes the four unguarded edges the slab has had all along.

**The landing the elevator door has never had.** 1020 cm of floor from the
suite's south wall, east along y 1750..1850 under the slab's edge and south of
the shaft, then north up the shaft's east face to the door at y 2040..2380.
Parapets on every open edge. **The elevator is not given a third stop here** —
its replacement behaviour is unspecified, the basement does not exist, and
AGENTS.md is explicit about not extending a mechanic because a data field for
it exists. This makes the door a door rather than a picture of one.

**19 lights, on the circuits that already exist.** Mains at 26 cd and
`comp.set_visibility(False)`, because `ULLKPowerSubsystem::ApplyToLights`
toggles `ULightComponent::SetVisibility` and the authored default *is* the
power state. Emergency on, 1.4 cd in the rooms and 2.2 in the corridor and the
stairwell — because the only route between two floors must not be the darkest
thing on either of them, which `build_galleria_upper_level.py` learned in a
render. **Those two values are unjudged.** Nobody has stood in these rooms.

## 3. Four things this file got wrong first, and what each cost

Kept because each is the kind of mistake this project keeps making, and the
shape is more useful than the fix.

**(a) The office floor it did not need to build.** §1. Caught by a pre-flight
check that compared a measured roof height against a typed one, which is the
only reason it was caught at all.

**(b) A stair position chosen by hand.** The first attempt put the shaft at
x -3300 and the clearance check refused it:
`BSW_DEPARTMENT_14_BED_VIGNETTE_FRAME` was standing in it at z 682. Picking
another number by hand is how a stair ends up through a display bed in a render
nobody runs, so the position became a **search** over clear columns — which is
what then proved no 348 cm column exists at all.

**(c) 442 one-metre patches.** The ceiling leaked: a trace from the deck
reached the roof at x -4000 over 19 m of y, even though all 402 grid cells were
occupied. A patch-and-re-probe loop was written, and at one pitch it closed
that slot; at three pitches it found **442 separate single-point leaks**
scattered across the field and dutifully placed 442 metre squares. Most are a
ray slipping between two tiles that abut exactly. **A store with 442 metre
squares under its ceiling would be a worse-looking fix than the defect.**
Replaced with **one continuous backing layer six centimetres above the tile
plane** — above, not below, so the tiles stay the surface a keeper sees and a
seam now shows a dark reveal instead of the roof. Four boxes, cut round the
stairwell. The three-pitch probe survives as pure verification, with nothing
left to find.

**(d) A tool that was only idempotent after its own checks.** The second run
searched for a clear column for the stairwell *while the previous run's
stairwell was standing in it*, picked a column 140 cm east, and then reported
the office floor obstructed — by its own partition walls. The clear-previous
step now runs **before** the pre-flight checks. Confirmed: two runs in a row
pick the same column, place the same 159 actors, and move the chandelier zero
centimetres.

## 4. What is verified, and by what

Every check below is asked of the world, not of the constants that built it,
and the tool refuses to save if any fails.

| | |
| --- | --- |
| The second-floor ceiling is level | a probe at **three pitches** over the whole 87 x 54 m floor finds **no point** that still sees the roof, outside the stairwell |
| The chandelier | hangs z 696..1044, under a 1050 cap, over the void |
| The stair | 27 treads, top at z 1142, **no step over 30 cm**, every tread stood on by a trace from above it |
| The stair head | a horizontal trace at knee height passes from the flight into the corridor |
| The landing | floor at 1142 at every 60 cm from the flight's head to the slab |
| Each office | floor 1142, ceiling 1488, **346 cm clear**, doorway clear to the corridor |
| The elevator door | floor at 1142 along the whole 1020 cm walk to it, for the first time |
| Navigation | rebuilt, and a running game reports `LLKSweeper_0 can reach the keeper: 11342 cm of path over 4850 cm straight (2.34x), 67.5 s at 168 cm/s` |

## 5. What is NOT verified, and what is not built

**Nobody has walked it.** Every number here is a trace or a bound. The two
emergency intensities, the 116 cm stair width, the 27 m2 rooms and the look of
the capped atrium with the chandelier 412 cm lower are all judgements that
need Chris in PIE, and this project has mistaken arithmetic for a working
feature before — that is the whole of failure shape (c).

**No key, no basement door, no generator, no desks, no papers, nothing to pick
up, nothing interactive at all.** The offices are a shell with light in them.
This is the floor, not the puzzle. The rooms are sized and placed so that the
generator decision, the basement stair and the key have somewhere to be.

**The elevator still has two stops.** Chris's chain needs *"power to turn on
the elevator to go to the basement"*; `ALLKStoreElevator` cannot stop at 1144,
and there is no basement for it to stop at either. Both are decisions, not
code that is missing.

**Still open from before this pass:** `ALLKDockShutter` is built, tested and
placed nowhere (row 96); `LLKHearing::NoiseReaching` has no occlusion; 158
ceiling light markers float under the deck; `ELLKSweeperState::Stock` can never
trigger; `ANCHOR_LOADING_DOCK_EXIT` is still an `ALLKExtractionZone`; the store
has no score, room tone or machine ambience, and **a silent store cannot be
scary**.
