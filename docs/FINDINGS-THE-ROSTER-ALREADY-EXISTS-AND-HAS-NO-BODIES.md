# The roster already exists, it already has your mannequins, and five of the six have no body

**2026-11-28.** Chris, after the Sweeper's sixty-five-second walk:

> *"well, in general, we need more robots, not just one. like the mannequins,
> the sweeper, and whatever else would be in a mall. stockers are like
> mannequins i guess, robots that would be in a mall department store and
> stuff"*

**You already approved exactly that roster, and two of the three things you
just named are in it by name.** This is a read of what exists, what conflicts
with row 92, and what the cheapest first body is. Nothing was built.

---

## 1. What is already authored and approved

`data/enemies.json` holds **six families**, and its own `_scopeNote` records
that the count is a guardrail that has moved twice, both times by your
approval — four, then WindowWalkers on 2026-10-20, then the Ficus the day
Codex drew it (*"Codex did it, I like the ficus"*). A seventh needs the same.

| family | former job | the mechanic, as written | speed |
| --- | --- | --- | --- |
| **Sweepers** | floor cleaners | weak alone, swarm lit players and dropped loot | 6 |
| **Stockers** | shelf stackers | slow, tall, strong line of sight; break sight and pass in darkness | 4 |
| **Glimmers** | maintenance drones | 2-second scan, then tags a player for 20 s | 9 |
| **WindowWalkers** | **department-store display mannequins** | **stand still until a nearby active lantern catches them, then walk directly at the light** | 4 |
| **Ficus** | indoor landscaping | stands as a potted plant until light catches it, then creeps at the light | 3 |
| **Warden** | mall security | converges on the brightest position once its arrival meter fills; unkillable | 8 |

So "mannequins" are **WindowWalkers**, and "stockers" are **Stockers**. You
named them a month after approving them. The thing that is missing is not the
design.

And the infrastructure behind it is real, not a sketch:
`ULLKEnemyRosterSubsystem` loads the table and deliberately has **no
fallback** — its header argues that *"an enemy running on invented radii is
worse than an enemy that does not spawn"* — `FLLKEnemyDef` carries every
field, `ELLKEnemyFamily` carries all six values, perception reads the rule
with no world or asset, and `tests/enemies.test.mjs` proves every authored
number reaches the table on each run.

## 2. Five of the six have no body

`Source/LLK/Public/Enemies/` contains exactly one actor: `LLKSweeper`, with
its brain, presence, three tests and a collision test. There is no
`LLKStocker`, no `LLKWindowWalker`, no `LLKGlimmer`, no `LLKFicus`, no
`LLKWarden`.

**This is the project's recurring failure shape at roster scale** — a correct
system over an absent thing, with a clean log. The table loads, the subsystem
resolves, the tests pass, and five sixths of the roster cannot appear in a
level.

## 3. And there is nothing in the building for a mannequin to be

Censused over all **3,465 actors** in the opening map:

| | count |
| --- | --- |
| clothing racks | **165** |
| stock actors | 267 |
| cartons and carts | 30 |
| planters | **6** |
| trees (all outside, in the car parks) | 28 |
| **mannequins, dummies, display forms, busts, torsos** | **0** |

**A department store with a hundred and sixty-five clothing racks and not one
mannequin.** That is wrong as dressing before it is wrong as gameplay —
Boswell's currently displays all its apparel on racks with nobody wearing
anything — and it means the one family whose entire design is *"a
department-store display mannequin"* has nothing in the level to inhabit.

The Ficus is better off: six planters exist, all in the near concourse.

## 4. Why the mannequins are the answer to today's problem, not more Sweepers

Today's measurement was that the Sweeper needs **65.3 s** to reach the keeper,
and `docs/FINDINGS-MOVING-THE-MACHINE-CANNOT-FIX-SIXTY-FIVE-SECONDS.md` found
that moving it cannot fix that, because every route off the deck funnels
through one descent.

**A WindowWalker has no travel time at all.** It is already in the room,
standing in the apparel department wearing the clothes, and it is indexed as
scenery until your light touches it. There is no path to query, no descent to
funnel through, and nothing for X11 to strip: its behaviour as written —
*"walk directly after the light source"*, *"they do not navigate around a lost
target"* — **requires no navmesh**. In a project where every map-saving tool
destroys the navmesh and nav has now been built three times, an enemy that
needs none of it is worth a great deal.

It is also the purest statement of the locked rules:

- **Row 5**, LOCKED: *"Light reveals value and attracts danger. There is no
  'light repels enemies' exception."* A mannequin that wakes to lantern light
  and nothing else is that rule given a body. `docs/FEAR-AND-LIGHT.md` section
  2 says light in this game is currently a pure cost with nothing coded as
  safe; this makes the cost legible and learnable rather than abstract.
- **Row 47**, LOCKED: *"every place tries to finish the last job it was built
  to do."* A display mannequin's last job was to stand in the light and be
  looked at.
- **Row 16**, LOCKED: two distinguishable telegraph channels. The file gives
  WindowWalkers `audioTelegraphSeconds: 1.0`; the second channel is free here
  and it is the good one — **it was already in your view and you did not look
  at it.**
- And per `docs/FEAR-AND-LIGHT.md` section 1, it is the **predictable**
  condition: you cause it, you can learn it, you can avoid it. The Sweeper's
  dwell-less patrol is the unpredictable one the clinical literature says is
  merely exhausting.

## 5. The conflict that has to be named before any of this is built

**Three of the six families are written for the co-op extraction raid that
`AGENTS.md` says is history.** Quoting the file:

- **Sweepers** — *"Swarm lit **players** and dropped loot"*, `swarmCallRadius: 45`,
  `attractedToDroppedLoot: true`. Loot and swarm-calling are extraction terms.
- **Glimmers** — *"tag one **player**"*, `tagRevealsPositionToAllRobots`,
  `tagAddsPressure`. Tagging that reveals you to *all robots* is a multiplayer
  pressure mechanic.
- **Warden** — *"Hide, kite, distract, or **extract**"*, `spawnStage: Rooftop`,
  an arrival meter in `zone-pressure.json`. It is explicitly *"the mall zone's
  final warning"* in a raid with a pressure clock.

**Three transfer unchanged, as written, with no editing at all:** Stockers
(*"break sight and pass in darkness"*), WindowWalkers and Ficus (*"go dark and
break sight"*). Not one of those three mentions a second player, loot, a
payout or a clock.

Row 92 says *"Existing systems may be reused where they serve this game"*, so
reuse is sanctioned — but per `AGENTS.md` a locked row, a data field and an
existing class are not a ratification. **The three extraction-shaped families
need their behaviour re-specified by you before they get bodies**, and that is
a different and larger conversation than building the three that are already
right.

## 6. What this says to build, in order

1. **Mannequins as dressing.** Display forms in the apparel departments, on
   the racks' own floor, where a store would have them. Pure `Content/` work,
   no gameplay, and it fixes a store that reads wrong today regardless of what
   ever wakes up.
2. **`ALLKWindowWalker`.** The simplest behaviour in the file, no navigation,
   no pathing, zero travel time. One new actor class, a wake radius, a sight
   range, and the two telegraph channels row 16 requires.
3. **The Ficus**, which is the same mechanic at a different speed over the six
   planters that already exist — so it is nearly free once step 2 lands.
4. **`ALLKStocker`**, which does need navigation and a sight cone, and can
   reuse the Sweeper's brain rather than growing its own.
5. **Then, and only with your decision, the three extraction families.**

## What is measured and deliberately not fixed

**Nothing was built and nothing was changed.** This is a read of
`data/enemies.json`, the `Source/LLK/Public/Enemies/` tree, the decision rows
the code cites, and one census of the saved map.

**A seventh family needs Chris's approval**, by the file's own rule. "Whatever
else would be in a mall" is an invitation to add one, and this document
deliberately does not invent it. Candidates the building already contains and
would cost almost nothing to inhabit: 267 stock actors, 30 carts and cartons,
7 pallet trucks. The escalator, the breaker panel and the loading dock are all
machinery that had a job.

**Two code comments cite row numbers that no longer match.**
`LLKEnemyDef.h` attributes *"every enemy has an answer that is not a weapon"*
to row 17, and row 17 is *"The hub is called Lanternhold"*. The rule is real
and the citation has drifted; named here rather than edited, because the
decision rows are Chris's.

**The Sweeper's 65.3 s is untouched** and so is the deck's single descent.
Building mannequins does not fix the Sweeper; it makes the Sweeper stop being
the only thing in the building that can threaten anyone.

**Nobody has played any of this.**

---

## Correction, 2026-11-28, later the same day

**Section 3's count of 0 mannequins is wrong. It is 2.**

That census searched actor *labels* for "mannequin", "dummy", "display
form", "bust" and "torso". The two figures that exist are labelled
`BSW_JUNIORS_DRESS_FIGURE_1` and `_4`, so none of those words matched.
Searching by **mesh** found them immediately, both using masters
`SM_BSW_Juniors_DisplayA` / `DisplayB`, which were authored, imported, and
then placed once each in a building with thirty-six designed apparel
fixtures.

It is the same mistake as judging a dimmed circuit from four cameras
pointed at the wrong wall: a correct measurement of the wrong variable.

Section 3's conclusion stands - two figures in a store this size is the
same defect at a different decimal place, and the apparel floor still had
nobody wearing anything - but the number was not 0 and section 1's claim
that *"the thing that is missing is not the design"* was truer than this
document knew: the **mesh** was not missing either.

Twenty-seven more forms now stand on the apparel floor. See
`docs/FINDINGS-THE-MANNEQUINS-WERE-ALREADY-MODELLED-AND-PLACED-TWICE.md`.
