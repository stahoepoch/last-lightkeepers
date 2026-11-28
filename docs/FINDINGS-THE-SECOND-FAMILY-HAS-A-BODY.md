# The second of six families has a body, and it cannot touch you

**2026-11-28.** Chris, after the apparel floor was dressed:

> *"Build the WindowWalker"*

`ALLKWindowWalker` exists. Four of Boswell's twenty-seven display forms are
now pawns wearing the same mesh as the twenty-three that are not, the brain
is asserted by nine scenarios with no world, and a booted game reports all
four resolving their authored row.

**It has no contact rule, deliberately, and that is the next thing this
family needs from Chris.**

---

## 1. What was built

| | |
| --- | --- |
| `Source/LLK/Public/Enemies/LLKWindowWalkerBrain.h` + `.cpp` | the pure state machine: three states, no world, no actor, no asset |
| `Source/LLK/Public/Enemies/LLKWindowWalker.h` + `.cpp` | the pawn: measures, moves, concludes nothing |
| `Source/LLK/Private/Tests/LLKWindowWalkerBrainTest.cpp` | `LLK.Enemies.WindowWalkerBrain`, nine scenarios |
| `ALLKTestGameMode::ReportWindowWalkers` | a boot-time measurement, not a claim |
| `Tools/wake_boswells_display_forms.py` | replaces four static forms with pawns |

Every behaviour is a sentence out of `data/enemies.json`, which Chris
approved on 2026-10-20:

> *"Remain still until a nearby active lantern catches them, then walk
> directly after the light source."*
> *"Go dark and break sight; they do not navigate around a lost target."*

Three states and no fourth: **Still**, **Telegraph**, **Walk**.

## 2. The three decisions that are not the Sweeper's, and why

**There is no Search.** The Sweeper walks to where you were, on purpose,
because losing a Sweeper has to cost something. Losing a WindowWalker *is*
the entire authored counterplay, so it stops where it stands, mid-stride,
and **clears the position it was walking to**. A retained position is exactly
how *"they do not navigate around a lost target"* becomes a family that does,
and the test asserts the cleared vector rather than just the state.

**It re-announces every time it wakes.** `LLKSweeperBrain`'s rule 2 is the
opposite - re-acquiring must not re-telegraph, because a free second every
time a keeper rounds a corner inflates the warning to nothing. The same
reasoning inverts here: a WindowWalker that has gone still **is furniture
again**, indistinguishable from the twenty-three forms around it, so a second
wake is a new event to the player and a silent one would turn the authored
counterplay into a trap.

**Going dark inside the telegraph cancels it.** Checked before the countdown,
on purpose. Row 16 wants a warning the player can act on; a second that
cannot be escaped is an animation played before an inevitability.

## 3. Two ranges, and still only one distance check in the project

The row carries `wakeRange: 32` and `sightRange: 36`. The first wakes it, the
second holds it, and the four studs between them are what stops a keeper
shaking it off by stepping backwards.

`Enemies/LLKPerception.h` opens by saying that six copies of a distance check
is the failure it exists to prevent, so the pawn does not write a second one.
It calls `LLKPerception::Notice` **twice**, the second time with the family's
own `SightRange` moved into the slot the `Wake` sense reads. The lantern gate
and the visibility trace are then identical by construction instead of by
maintenance, and *"go dark"* works at both ranges because both calls carry
`wakeRequiresActiveLantern`.

## 4. What it cannot do, and why that is left open

`enemies.json` gives this family health, two ranges, a speed, a lantern gate
and a telegraph. It gives it **no contact range, no damage, no knockdown and
no cooldown.** `data/lantern.json`'s `sweeperContact` block is authored for
Sweepers by name, and row 55 keeps those four values Chris's.

**So a WindowWalker that reaches you arrives, and stands there.**

That gap is real and it is left open rather than filled. `AGENTS.md` is
explicit that a locked row, a data field and an existing C++ class are not a
ratification, and `ULLKEnemyRosterSubsystem`'s own header argues the general
case: *"an enemy running on invented radii is worse than an enemy that does
not spawn."* Borrowing the Sweeper's three-hits-at-1.5-seconds would teach
the player a lantern lesson the data does not contain. The boot log says so
out loud - *"It cannot touch you"* - rather than leaving it to be discovered.

**This is the next value this family needs, and it is Chris's.**

## 5. Why this family and not a Stocker

`docs/FINDINGS-MOVING-THE-MACHINE-CANNOT-FIX-SIXTY-FIVE-SECONDS.md` measured
the Sweeper at **65.3 s** from its post to the keeper and found that moving it
cannot fix that, because the deck has one way down. A WindowWalker's travel
time is zero: it is already standing in the room.

And it **queries no path**. *Directly* is the authored word, so this is
correctness rather than a shortcut - but it also means the one defect that has
cost this project three navmesh rebuilds this week cannot make this family
inert. A Sweeper on a freshly saved map stands still; these do not care.

## 6. What the running game says

From `Saved/Logs/LLK-NavProof.log`, booted after the map change:

```
LLKWindowWalker_0 is a WindowWalker: wakes at 32 studs in light, holds to 36,
announces for 1.0s, then walks at 112 cm/s. It cannot touch you.
... x4

4 WindowWalker(s) in LLK_Boswells_OpeningPass. Nearest is 2794 cm from the
keeper; wakeRange 32 studs is 896 cm. With a full lantern raised at the
keeper's position, 0 would wake and 0 are in range but behind something.
They need no navmesh.
```

All four resolved the roster row, converted `moveSpeed: 4` to 112 cm/s at the
boundary (row 61), and loaded the display mesh.

`LLK.Enemies.WindowWalkerBrain` ran in the suite - **42 tests, all Success** -
and navigation rebuilt to 614,382 bytes with the Sweeper's path unchanged at
10,965 cm.

## 7. A measured placement problem, named and not tuned away

**The nearest walker is 2,794 cm from where the keeper starts, and wakeRange
is 896 cm.** They are furniture until the player walks into the apparel
department carrying a light, which is correct for the family and may be wrong
for the chapter:

- Walker 03 stands at (1250, -238) and Walker 04 at (-1650, 238). The store's
  central spine is x 0.
- **So a keeper who walks straight down the spine passes 1,250 cm from the
  nearest one and never wakes anybody.**

Whether the opening crossing routes a player *through* the departments or
*past* them is a level-design question this document cannot answer and did not
guess at. The four positions are the four display forms nearest the arrival,
chosen by measurement and separated by at least 900 cm so two do not wake
together and give the trick away on first contact.

## What is measured and deliberately not fixed

**Four is a guess and it is Chris's to change.** Nothing in `data/` authors how
many of a family a floor gets, so the count is not read from anywhere and is
not pretending to be. One in seven keeps every figure suspicious without making
the aisle a corridor of enemies. Re-run `wake_boswells_display_forms.py` with a
different `WAKE_COUNT` after a revert.

**Nothing plays the telegraph.** `OnTelegraph` and `OnStilled` broadcast on the
server and nothing is listening, exactly as `ALLKSweeper::OnTelegraph` did
before its sound existed. Row 16 is satisfied in the state machine - it cannot
move until it has finished announcing - and **not yet satisfied in the room**,
because a sound is `Content/` and Chris's alone (row 41).

**Row 16 wants two distinguishable channels and this has one and a half.** The
audible one is a hook with nothing on it; the visible one is that it starts
walking, which is not a telegraph at all but the thing being telegraphed. A
real second channel for this family is open work.

**The screenshot cannot point at the walker**, which is the design working
rather than the evidence failing: it wears `SM_BSW_Juniors_DisplayA` with no
alteration, so it is the same figure as its twenty-three neighbours until the
moment it moves.

**Five of six families still have no actor.** Stockers, Glimmers, Ficus and the
Warden are unchanged. The Ficus is next and nearly free - the same mechanic at
speed 3 over the six planters that already exist - and the three
extraction-shaped families still need Chris's re-specification first, per
`docs/FINDINGS-THE-ROSTER-ALREADY-EXISTS-AND-HAS-NO-BODIES.md` section 5.

**Nobody has played any of this.** Every statement above is a passing assertion
or a line in a boot log, not a person being followed across a dark shop floor.
