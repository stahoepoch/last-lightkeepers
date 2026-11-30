# The store is not a lock

**2026-11-30.** Chris, after walking Boswell's:

> *"I can walk up to that gate and then just turn my flashlight on and leave
> the whole store, so what's the point?"*
> *"Leaving the store should not be as easy as it is right now. You just
> should not be able to walk up to the door and just leave. There's going to
> have to be a lot more going on, I mean a lot, lot, lot more."*
> *"I want a loop... one loop for me is getting a puzzle and getting progress
> towards leaving the store."*

Every claim below is a measurement off `LLK_Boswells_OpeningPass`, taken with
`Tools/audit_boswells_exit_and_ceiling.py`, `Tools/audit_boswells_route_out.py`
and `Tools/audit_boswells_dock_wall.py`. 3559 actors.

---

## 1. He is right, and the number is worse than the complaint

| | |
| --- | --- |
| The way out | the south grille, tags `LLK.Opening.Grille*`, at y −2700 |
| Distance from the player start | **221 studs — 62 metres** |
| What it costs | **one lit lantern.** `ALLKOpeningGrille::CanRelease` asks for the issued lantern to be on, and nothing else |
| What the 62 metres cost | nothing. There is no door, gate, key, switch or refusal anywhere between the spawn and the grille |

So the store is not a level, it is a **corridor with a light switch at the
end**. Chris walked 62 metres of dressed department store and the building
asked him one question, which he could already answer when he spawned.

**And the second exit is worse.** `ANCHOR_LOADING_DOCK_EXIT` is 34 studs — 9.5
metres — from the player start, and its class is `ALLKExtractionZone`: the
co-op raid's finish line, a volume that counts who is standing in it. A volume
cannot refuse anybody.

## 2. The reason there is no lock: nothing in the building reads the power

`ULLKPowerSubsystem` has existed since 2026-11-22. It moves **104 mains
lights**, it is the loudest event in the game at 70 studs, and `grep` finds
exactly **one** caller in the whole of `Source/`: `ALLKBreakerPanel`, which
sets it. Nothing asks it.

That is the fifth instance of this project's failure shape (e) — *a finished
system the floor never asks a question of* — and the second one found this
week, after `ELLKSweeperState::Stock`. Chris's instinct in this message, *"oh,
the power's off. I guess I'm going to have to turn the power on to get there"*,
is not a new feature. **It is the existing feature finally being asked a
question.**

## 3. Built today: a door that refuses

`Source/LLK/Public/World/LLKDockShutter.h` — `LLKShutter`, a pure rule in the
house idiom (`LLKElevator`, `LLKServiceCall`, `LLKCharge`), plus
`ALLKDockShutter`, an `ILLKInteractable` and `ILLKNoiseSource`.

- **Shut at `BeginPlay`.** It opens only with the mains on.
- **The refusal is the tutorial.** `FocusVerb` returns *"The shutter motor is
  dead"* rather than going blank. A prompt that disappears teaches nothing and
  reads as a missing feature; a prompt that names the reason states the
  chapter's goal in the player's first thirty seconds, in the geometry, with
  no dialogue.
- **48 studs loud while the motor runs**, and silent once open. Between a
  pushed fixture's 16 and the mains' 70, because this is one motor in one bay
  and that is 104 lights across 4698 m².
- **Once up it never comes down.** `Advance` takes no power at all, so the
  mains going back off cannot stall a half-open door or re-lock a solved one.
  A door that shuts behind the keeper when a machine kills the lights is a trap
  with no tell, and row 5 is explicit that this game's costs are ones the
  player sees coming.
- **It retires nothing.** The extraction zone stays exactly as it is, behind
  it. AGENTS.md's rule in reverse.

`LLK.World.DockShutter` covers the four states that would make the chapter
unplayable rather than merely wrong: opening without power, re-locking,
stalling halfway, and a second press restarting the lift. **48 tests pass, up
from 47.**

## 4. And it is placed nowhere, because the map will not take a lock yet

This is the part worth reading twice.

`Tools/audit_boswells_dock_wall.py` walks the sales-floor boundary at y 2700
and finds it **solid**: `ROUTE_NORTH_WALL_W` runs x −4370..−400 and
`ROUTE_NORTH_WALL_E` runs x 400..4370. There is exactly **one opening, x
−400..400**, and `BSW_CAPTURE_HAUL_MACHINE` is parked across its middle,
leaving a 347 cm gap and a 300 cm gap.

So:

- The keeper spawns in receiving, at (400, 3340).
- **That one opening is the only way into the store.**
- The only mains switch in the map, `BSW_OPENING_BREAKER_PANEL`, is at
  (−3650, 2124) — **576 cm inside the boundary, on the far side of it.**

**Shutting that door therefore deadlocks the map.** The keeper would be sealed
in receiving with the switch that opens the door behind the door. Not a hard
puzzle — an unfinishable one.

And the other candidate doorway cannot be touched: the south grille is
`ALLKOpeningGrille`, and `git status` shows it **uncommitted, with another
writer in it right now** — tow-line geometry for the opening capture. Its own
header says so. `docs/LANES.md` is the rule and this is exactly the case it
names.

**So Chris's own next sentence is not flavour, it is structurally required:**

> *"I guess I'm going to have to turn the power on to get there or get the
> emergency generator on. That would be the key."*

A locked first door needs a power source on the keeper's side of it. The
generator is that source. Until it exists, or until the north wall has a
personnel door beside the shipping door, the shutter has nowhere to stand.

## 5. The loop, with what each link already has

Chris's sequence: *"press a customer service button to lure a robot away from
its post → third floor offices → enable some power system → operate the
elevator → basement → eventually the whole mall turns on."*

| Link | State today |
| --- | --- |
| **A.** Receiving: the shipping shutter is shut, motor dead | **built, unplaced** (§4) |
| **B.** A staff door beside it lets the keeper into the store | the wall has one opening, shared |
| **C.** Cross 62 m of dark store to the service core | the store exists, dressed, 7614 m² over three decks |
| **D.** Ring the service bell to pull a machine off the landing | `BSW_OPENING_SERVICE_BELL` at (−2150, −500, 734), 40 studs loud, a 4.9 s Sweeper walk away |
| **E.** Reach the third-floor offices | **no third floor.** §6 says it is 432 cm of free height away |
| **F.** Take the basement key from the offices | nothing |
| **G.** Stairs to the basement; run the emergency generator | **no basement, no generator** |
| **H.** The generator feeds the elevator and the breaker | the elevator works today and asks nothing; the breaker sets power and needs nothing |
| **I.** Throw the mains — 104 lights, 70 studs, every machine hears | `BSW_OPENING_BREAKER_PANEL`, built |
| **J.** Back to receiving; the shutter lifts; be shipped out | **A** plus the crate from `PROPOSAL-THE-TROJAN-HORSE.md` |

**The shortest honest loop is A–B–I–J**: spawn, find the exit dead, cross the
store west to the breaker, announce yourself to the entire building, cross
back, leave. That is 42 metres each way through the dark with the machines
awake, and it needs only the staff door and the generator question answered.
Everything from D to H is the long version, and it is the one Chris described.

## 6. The third floor: it is already paid for

> **CORRECTED 2026-11-30, hours after this was written.** More literally than
> this section meant. The measurements below are right and the premise is
> wrong: there is no need for a 30 cm slab on the z1050 ceiling, because
> `BSW_REALITY_OFFICE_LEVEL` is already in the map at z **1120..1142** with
> **345 cm clear** - 202 m2 of carpeted office floor, a shaft to 1488 and an
> elevator door labelled OFFICE, built by
> `Tools/repair_boswells_store_infrastructure.py` under a comment that says
> what it is for in nearly Chris's words. **Nothing reached it.** The 402 cm
> figure below is arithmetic for a floor nobody needed to build. See
> `docs/FINDINGS-THE-THIRD-FLOOR-WAS-ALREADY-THERE.md` and decision row 97;
> the atrium cap, the chandelier re-hang and the "already built" reading are
> the parts of this section that stood.


> *"The ceiling on the third floor needs to be dropped down where the
> chandelier is so that that's all one level and then that spot above it would
> actually be the third floor. So the second floor ceiling is going to be all
> level and then there'll be just a tiny third floor. It's just going to be
> the offices up there."*

The measurements say this costs almost nothing, because **most of it is
already built.**

| Thing | Where it is now |
| --- | --- |
| Upper deck floor | z 638..**662** (west, east and north slabs) |
| **Upper ceiling, already placed** | `BSW_UPPER_CEILING_*` at z **1050..1056** |
| Service core ceiling | z 1025..1043 |
| Chandelier | z **1107..1456** — *above* that ceiling, hanging in the uncapped atrium well |
| Roof underside | z **1488** |

So the second floor already has a level ceiling at 1050 over its departments.
The only thing breaking "all one level" is the **atrium well, which has no cap
at all** — you look up through it to a chandelier hanging 4 m higher than the
ceiling beside you. That is exactly the reading Chris had.

**The third floor fits on top of the ceiling that is already there:**

- Office floor slab: z 1056..1086 (30 cm), sitting directly on the existing
  ceiling field.
- **Clear office height: 1488 − 1086 = 402 cm.** A generous but real office
  storey, with no geometry moved and no roof raised.
- Upper sales floor clear height stays 1050 − 662 = **388 cm**, close to the
  lower floor's 514 and unchanged by any of this.
- Cap the well at 1050 and **re-hang the chandelier below it.** It is 349 cm
  tall; hung from 1050 it would reach down to 701, and a child's eye on the
  upper deck is at 662 + 124 = **786**. So it must either be shortened to
  about 200 cm or hang only over the void where the floor is 0. Either is a
  decision about how it reads, not a structural problem.
- *"Just a tiny third floor"*: the west deck is 37.5 × 18 m. An office suite
  over x −4350..−3000 is 13.5 × 18 m = **243 m²**, which is four offices, a
  corridor and a stair head.

**And it puts the offices directly above the service core**, which is where
the service bell and the staff stair already are — so link D leads to link E
without a new route being invented.

## 7. On "empty, not dense, not scary" — one correction and two agreements

> *"It didn't quite look polished enough, dense enough, scary enough. It felt
> like I was walking around an empty store."*
> *"I think we'll have to set it so that it's wide and big enough, the whole
> store, that you can get lost in it."*

**The correction: it is already big.** Lower floor 87.0 × 54.0 m = **4698 m²**,
plus three upper decks totalling about 2916 m² — **roughly 7614 m², 82,000
square feet.** That is a real mid-century department store and it is larger
than most horror games' entire maps. Making it wider will not make it feel
less empty; it will make the emptiness take longer to walk.

**What it is missing is not area, it is destinations.** An empty store is a
store with nowhere you have to go. Today there are exactly two places the
building asks the keeper to stand — the grille, and the lantern — and both are
on the straight line between the spawn and the exit. Sections 5 and 6 are the
fix: the breaker is 42 m west, the offices are two floors up, the generator is
below. Then 7614 m² is a place you get lost in because you are crossing it
with a purpose, which is the only way getting lost reads as pressure rather
than as confusion.

**The agreements.** The floating objects are real and counted — 186 of them,
158 being ceiling light markers hanging ~140 cm under the deck, in
`docs/FINDINGS-THE-BLACK-SQUARE-WAS-AN-ELEVATOR-WITH-NO-BUTTON.md`. And the
sound is real: as of this week the enemies have their first cues at all, and
the store has no score, no room tone and no machine ambience. **A silent store
cannot be scary**, and that is not a lighting or dressing problem.

## 8. The two machines, as Chris describes them

> *"A sweeper and a stalker are the two that we have really. The sweeper
> doesn't necessarily try to save you like the window walker would. You know,
> because there's different types of robots."*

Correct on the inventory: `ALLKSweeper` and `ALLKWindowWalker` are the only two
families with an actor. The other four in `data/enemies.json` are data.

And the distinction he is drawing is **new, and it is sharper than what is
written down.** Row 93 says every machine is hostile because each is *doing its
old job to save humanity*. What Chris adds here is that the jobs differ in
**what they want with you**:

- the **Sweeper** cleans. A child on the floor is debris or misplaced stock —
  it is not coming to rescue anybody, it is coming to tidy.
- the **Window Walker** was a mannequin. Its job is display, and *"trying to
  save you"* is the horror of being **collected** — handled, arranged, made
  presentable.

That is two different reasons to be afraid of the same approach, and it should
be the `behaviour` column in `data/enemies.json` rather than the current
variants of "stand still until lit". It needs a decision row before it is
written; it is Chris's wording, not mine.

## 9. What is unverified

Nothing in §3 is in the map. Nobody has been refused by a door, restored power
for a reason, or been shipped anywhere. The shutter is proved against its own
arithmetic and `grep` — which is precisely the evidence this project has
mistaken for a working feature before, and the reason §4 says plainly that it
is placed nowhere rather than reporting it as done.

§6's heights are read off saved actor bounds and are arithmetic, not a build.
§7's areas are actor bounds, so they include the atrium void.
