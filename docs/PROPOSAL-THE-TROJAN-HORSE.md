# The Trojan horse, and how much of it is already standing

**2026-11-29.** Chris, immediately after being told that six machines are
defined by jobs none of them performs:

> *"And that just made the entire mall click for me. It's about restoring its
> power, and hiding in stock, like a box, that gets treated as stock, So I can
> trojan horse out of the mall."*

**Three verbs, and two of them are already built.** This is a feasibility read
taken against the map and the module, not a plan I am proposing: every actor
named below exists at the coordinates given, and nothing here was built today.

---

## 1. Restoring the power is finished and playable

| Piece | Where | State |
| --- | --- | --- |
| `ALLKBreakerPanel` | `BSW_OPENING_BREAKER_PANEL` at **(-3650, 2124, 170)** | built, on the `ILLKInteractable` seam |
| `ULLKPowerSubsystem` | world subsystem, finds lights by tag | built |
| mains lights | **104 actors** tagged `LLK_Mains`, authored off | placed |
| emergency lights | **123 actors** tagged `LLK_Emergency`, authored on | placed |

`ULLKPowerSubsystem`'s header already says what Chris just said:

> *"the lighting is not a setting, it is a **state the building is in**... This
> changes the building."*

And it already costs something. `PowerOnNoiseStuds` is **70** — against a
pushed fixture and a climb, it is the loudest act in the game, and
`LLKHearing` makes every machine on the floor hear it. Restoring power
announces you to the whole building.

**So this half needs no design and no code.** It needs a reason in the
chapter, and the trojan horse supplies one: the machines have to be *working*
for you to be filed, and work needs power.

## 2. Being treated as stock is three-quarters built, and it is the Sweeper

`ELLKSweeperState::Stock` already exists, and its own header comment is the
mechanic Chris described:

> *"Dealing with stock in the wrong place. **It has not noticed you.**... A
> Sweeper that walks its route and files the crate you were walking toward
> teaches indifference in one beat with no dialogue."*

What is built:

- **`FindMisplacedItem`** — the nearest actor carrying a `ULLKRelicComponent`
  that has not been taken. That is the whole definition of "stock in the wrong
  place".
- **`ELLKSweeperMove::MisplacedItem`** — it leaves its patrol route to go and
  deal with the thing, deliberately, after the floor refuted the first version.
- **`NearestStockBay`** — any actor tagged `LLK.StockBay`.
- **The filing**, which places the thing at the bay's authored XY with the
  floor traced for Z, so a filed object stays recoverable rather than ending up
  inside a gondola.
- **Three cues** — `StockStarted`, `StockInterrupted`, `StockFiled` — all
  imported and all played.
- **Interruption**: being noticed stops the filing. *"The only way to stop a
  Sweeper taking your crate is to let it see you."*

And the destination is already in the right place:

| Actor | Where | What it is |
| --- | --- | --- |
| `ANCHOR_STOCK_BAY_RECEIVING` | **(3300, 2100, 100)** | the one `LLK.StockBay` in the map |
| `ANCHOR_LOADING_DOCK_EXIT` | **(0, 2475, 110)** | still an `ALLKExtractionZone` |
| `BSW_OPENING_PUSH_STOCK_EAST` / `_WEST` | (-800, 2400) / (-3250, 2400) | pushable stock fixtures |
| `BSW_OPENING_BREAKER_PANEL` | (-3650, 2124, 170) | the mains |

**Every one of those is in the north service strip, within about 33 m of each
other.** Where stock gets filed, where the building's power lives, and the way
out of the building are already the same corner of the map. Nobody planned that
for this; it falls out of the fact that a real store's receiving area is where
all three of those things are.

## 3. What is actually missing — one mechanic, and it is the interesting one

**Nothing in this game is a container you can get inside.** The round racks
made hideable on 2026-11-28 are cover you *stand in*; `ALLKPushableFixture` is
a thing you *shove*. There is no crate with an interior.

**And the filing is a relocation, not a journey.** This is the real cost and it
is worth stating precisely, because the gap is easy to underestimate from the
state diagram. Today, `Stock` ends by setting the filed actor's location at the
bay. For a Trojan horse, the crate has to be **attached to the machine and
carried**, because the whole value of the idea is the ride: thirty seconds of
being moved through the building by something that has not noticed you, unable
to steer, hearing it work. A teleport at the end of a timer is the same state
machine and none of the experience.

So the missing work, smallest first:

1. **A crate with an interior.** Enter, exit, and the player's view from
   inside. The occlusion instrument written for the racks
   (`check_rack_occlusion.py`) answers the sightline half directly.
2. **The crate carries its occupant.** Attachment, so the keeper moves with it,
   and the camera survives the ride.
3. **`Stock` becomes a carry rather than a relocation.** The Sweeper holds the
   crate for the walk instead of placing it on arrival.
4. **Being stock without being loot.** `FindMisplacedItem` looks for a
   `ULLKRelicComponent`, which is also what makes a thing a *pickup*. A crate
   the player hides in must read as misplaced stock without being something
   they can pocket. This probably wants the "is stock" question split off the
   relic component rather than a fifth relic added.

**Two things that must not be assumed, because they are Chris's:**

- **Whether the ride can be refused.** Can the player get out mid-carry? If
  not, entering a crate is a commitment of the same kind as the lift, and
  commitment is what makes it frightening. If so, it is a vehicle.
- **What happens if the crate is opened.** A machine that files a crate and
  then finds a child in it is the single best horror beat available here, and
  it is also a contact rule, which is the one thing the standing instruction
  says to leave alone until Grok finishes and one opening is accepted.

## 4. The conflict this has to cite

`ANCHOR_LOADING_DOCK_EXIT` is still an `ALLKExtractionZone` — a leftover from
the co-op raid, and on the open-defect list for weeks precisely because row 85
proposes *"No extraction. The unit of play is a night and a camp."*

**The Trojan horse does not restore extraction, and the distinction matters.**
Row 92's own closing note says row 85 *"rules out a raid payout as the product
loop without forbidding every future leave or return mechanic."* Being shipped
out in a crate is a leave: there is no haul, no payout, no timer and no
securing. It is the chapter ending, by the building's own logistics, doing to
the player exactly what it does to merchandise.

What it does mean is that the dock exit needs to stop being an extraction zone
and become whatever ships things, and that is a rename of the actor rather than
a restoration of the system. **Nothing here is a reason to keep
`ALLKExtractionZone` alive**, and if the crate ride ends at the dock then the
zone's own `requires` gate, occupancy input and phase machine are all the wrong
shape for it — a shipment has no hold to contest.

## 5. What this also fixes, for free

Section 2 of
`FINDINGS-THE-MACHINES-WERE-SILENT-BECAUSE-OF-A-ROBLOX-INSTRUCTION.md`
recorded the gap Chris's hostility rule exposed: six families named for jobs,
not one of whose behaviours is its job. **The Trojan horse is the answer to
that for at least two of them**, and it arrives as a mechanic rather than as
flavour:

- the **Sweeper** files misplaced stock, which is already code;
- a **Stocker** that stacks shelves is the machine that would *load* a crate,
  and it is the family with no actor and the longest sight range in the roster;
- the **mannequins** displaying and restocking the clothes is the same verb one
  floor up, where `BSW_KIDS_PATROL_1..3` already put the patrol route.

A chapter whose exit is the building's logistics system needs the logistics
system to be legible, which means the machines have to be seen doing their jobs
before the player can think of using one. That is the same requirement from
both directions.

## 6. The filing has never happened, and as the map stands it cannot

I wrote that this was unmeasured and cheap to measure, so I measured it. The
gate to notice misplaced stock is `Def.AggroRadiusDark`
(`LLKSweeperBrain.cpp:216`), which for Sweepers is **12 studs — 336 cm**.
Distance from each relic to the nearest point on the patrol route, legs
included rather than just the three vertices:

| Relic | Floor | Closest approach on the route | |
| --- | --- | --- | --- |
| `ANCHOR_RELIC_PERFUME_LEDGER` | ground | **1,156 cm** (41.3 studs) | never noticed |
| `ANCHOR_RELIC_RADIO` | ground | 2,297 cm (82.0 studs) | never noticed |
| `ANCHOR_RELIC_SERVICE_KEY` | ground | 2,481 cm (88.6 studs) | never noticed |
| `ANCHOR_RELIC_TEDDY` | mezzanine | 3,736 cm (133.4 studs) | never noticed |

**The nearest misplaced thing in the building gets 41.3 studs from the route
against a 12-stud gate. It is short by 820 cm.** The route is three points
(`BSW_KIDS_PATROL_1..3`) all at **z 750**, on the mezzanine; the one stock bay
is at z 100 and three of the four relics at z 140, and the bay is **4,813 cm**
from the nearest patrol point.

So `ELLKSweeperState::Stock` has a stock bay, a relic set, an approach timer, a
divert move, three imported cues and a brain test — and **it has never run
once in this map, and cannot.** That is this project's signature failure shape
again, in its oldest form: a finished system over a thing that is not there,
with a clean log and a green suite. The brain test proves the state machine is
correct. Nothing proved the floor ever asks it a question.

**This is not presented as a bug to go and fix, because the fix is a design
decision.** Where a Sweeper patrols is the shape of the chapter's one existing
encounter, and `ALLKSweeper::NextPatrolPoint` is deliberately unopinionated -
*"whatever the map tagged, in the order the map made them... if a floor ever
wants a real route shape, that belongs in the map."* Giving it a ground-floor
leg past a relic would make filing happen on the first playthrough and is
roughly four tagged actors of work. It would also change the encounter Chris
has not yet seen. That is his call, not mine.

**What is still unknown after this:** nobody has restored power in a session I
can verify, nobody has watched a Sweeper file anything (because nothing can),
and nobody has heard the three stock cues that were imported today.
