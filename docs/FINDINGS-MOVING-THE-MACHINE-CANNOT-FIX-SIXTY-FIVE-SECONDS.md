# Moving the machine cannot fix sixty-five seconds, because the deck has one way down

**2026-11-28.** Chris, told that the rebuilt navigation reports the Sweeper
needs 65.3 s to walk from its post to the keeper:

> *"Too slow, move it"*

I moved it, measured it, and **it got slower.** The map is back at its
committed state and the reason is worth more than the move was.

---

## 1. The three measurements

| machine at | straight line | path | detour | time to arrive |
| --- | --- | --- | --- | --- |
| **(-850, -1300)** — its built post, on the children's deck | 4,850 cm | 10,965 cm | 2.26x | **65.3 s** |
| **(-100, 1400)** — traced to sit 2,000 cm from the keeper | 2,108 cm | **11,625 cm** | **5.51x** | **69.2 s** |

**The straight line fell by 57% and the path grew by 6%.** Whatever this
machine's position, it walks about eleven thousand centimetres to reach the
player, because every route it can take funnels through the same place.

## 2. What is actually governing it

`docs/FINDINGS-WHICH-MAP-IS-THE-GALLERIA.md` already filed this, as a design
question nobody had answered:

> **It has no second way down.** One stair, at one end. For a stealth floor
> that is a dead end with a single exit, and whether that is a trap or a
> defect is a design question nobody has answered.

It is now answerable, because it has a number. The machine stands on the
children's deck at z 750 and the keeper spawns at the entrance at z 102. The
store's escalator landings are at (-200, 800) ascending and (200, -600)
descending, and `BSW_OPENING_PUSH_ESCALATOR` sits at (900, 600, 30) on the
floor below. **Every path from the deck to the ground floor goes through that
one descent**, so the machine's own position on the deck changes the first leg
of its journey and nothing else.

Moving it 2,700 cm nearer the player as the crow flies moved it *further* from
the only staircase it is allowed to use. That is the whole result.

**This is the project's recurring shape again, in a new place.** Not a correct
system over an absent thing this time, but a *correct measurement of the wrong
variable*: time-to-arrive looks like a function of distance, and on this floor
it is a function of topology. The same mistake as measuring the mean when the
question was the distribution, and as judging a dimmed circuit from four
cameras pointed away from it.

## 3. What was built, and what it refused to do

`Tools/move_boswells_sweeper_onto_the_route.py` is kept because the instrument
is right even though the hypothesis was wrong. It:

- **traces** the deck for cells with floor at 662.5 and a clear 180 cm
  capsule, rather than taking a typed coordinate — 3,743 free cells;
- places the machine at the free cell closest to a target straight line;
- adds **`BSW_KIDS_PATROL_4`**, a fourth point tagged `LLK.Patrol`, because
  `ALLKSweeper::NextPatrolPoint` takes *"whatever the map tagged, in the order
  the map made them"* and wraps, so a fourth point joins the route additively;
- and **asserts that `BSW_KIDS_PATROL_1/2/3` are still at their built
  coordinates afterwards**, so it fails rather than saves if it disturbs the
  children's-floor hide encounter from `7c737df`. That encounter includes the
  two solid displays at (-2150, -1650) and (-2150, -500) that
  `docs/FINDINGS-KIDS-FLOOR-STEALTH.md` records were built *specifically so
  that crouching works* there, and translating the cluster north would have
  left that cover behind.

**Two bugs of mine, both caught by reading output rather than trusting it.**

The deck trace first started at z 1100 and hit the deck's own ceiling at
~1062 before reaching the floor, so it reported **13 free cells on the whole
deck** instead of 3,743. A floor-finding trace that starts above the ceiling
finds the ceiling.

And `BSW_KIDS_PATROL_4` was first chosen as the deck's northernmost free cell.
A whole row of cells ties on y, so it landed at **(-4000, 2600)** — the far
west corner, 4,462 cm from the keeper and nowhere near their route. A patrol
point exists to be somewhere the player has to be, so the criterion is
nearness to the arrival, not a compass direction. Re-chosen, it lands at
(-200, 2300), 1,201 cm out.

## 4. The decision this leaves, which is Chris's

Sixty-five seconds cannot be fixed by moving the machine. There are two ways
to fix it and they are different games:

1. **Put the machine on the keeper's own floor.** The map still contains a
   complete disused ground-floor route — `ANCHOR_PATROL_1/2/3` at z 110,
   retagged `LLK.Patrol` to `LLK.Patrol.Lower` and made inert by `7c737df`
   when the encounter moved upstairs. Switching floors means retagging those
   three live and the children's three inert, because one machine gathering
   every `LLK.Patrol` actor across both floors would spend its life on the
   escalator. **This reverses a deliberate decision and switches off the
   children's hide encounter**, which is why it is not done here.
2. **Give the deck a second way down.** Keeps both encounters, makes the deck
   stop being a dead end with one exit, and shortens every route on it. It is
   a build task, and `docs/FINDINGS-WHICH-MAP-IS-THE-GALLERIA.md` has been
   asking for it since the level got a second storey.

## What is measured and deliberately not fixed

**The map is at its committed state.** Both experiments were reverted with
`git checkout`, verified at 6,527,278 bytes with navigation built.

**`BSW_KIDS_PATROL_4` is not in the map.** It only existed inside the two
reverted experiments. The 77% of the floor that three patrol points leave
unwatched is unchanged.

**65.3 s is still the number**, and `docs/FEAR-AND-LIGHT.md` is the reason it
matters: a threat that cannot arrive is not the unpredictable condition that
produces anxiety, nor the predictable one that produces fear. It is the absent
one.

**Nobody has played any of this.** Every number here is a path query in a
booted game, not a person being chased.
