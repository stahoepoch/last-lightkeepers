# The puzzle chain, link by link, against what exists

**2026-11-29.** Chris, describing a sequence:

> *"Like I have a small sequence in my head of a puzzle where u have to press a
> customer service button to lure a robot to you away from its post that allows
> u to go up to the third floor offices and enable some power system. To operate
> the elevator which takes you to the basement to do something. Eventually I feel
> like the whole mall will turn on and allow us to escape. Like somewhere too u
> have a lift thing that they use to hang stuff in the mall we can use to reach
> the second floor, the mall should have crazy overgrowth from plants."*

Eight links. **Three are already built, one was built today, and four need
geometry that does not exist.** Measured against the map and the module, not
estimated.

---

## The chain

| # | Link | State |
| --- | --- | --- |
| 1 | Press a service button to lure a machine off its post | **built today** — `ALLKServiceButton`, placed and proven audible |
| 2 | Go up to the third floor | **missing** — the playable map is ground + a deck at 650 |
| 3 | Offices up there | **missing** |
| 4 | Enable a power system | `ULLKPowerSubsystem` exists but is **one boolean**, no stages |
| 5 | Operate the elevator | **built this morning** — two stops, no power gate |
| 6 | It takes you to the basement | **missing** — nothing is below z 0 inside the building |
| 7 | The whole mall turns on | **already how it is wired** |
| 8 | A hanging lift to reach the mall's second floor | the floor exists; **the lift does not** |
| 9 | Crazy overgrowth | 6 planters stand there; **no foliage, and the Ficus has no actor** |

## 1. The service button — built, placed, audible

`ALLKServiceButton` is one actor implementing two interfaces that already
existed: `ILLKInteractable` (press E) and `ILLKNoiseSource` (make a sound a
machine can hear). **Nothing in any brain changed**, because
`LLKSweeperBrain.cpp:168` has always handled a heard noise by walking to the
*sound* rather than to the player — *"Heard something, and did not see it. Go
and look."*

This is the half of hearing the codebase has been missing by name.
`FINDINGS-NOTHING-CAN-HEAR-THE-PLAYER.md` said a sense that can only get you
caught is purely a cost; the two existing noise sources are both prices (the
breaker announces you to the whole building, shoving a fixture announces you
locally). **This is the first noise the player makes on purpose, somewhere they
are about to not be.** Row 86's note has carried it as a promise since combat
was removed: *"the noisemaker alone, which is a decoy rather than a weapon."*

A bell screwed to a desk is better than a thrown noisemaker, and the difference
is the chapter: a carried decoy is an item you spend, a fixed one is a place on
the map that means something and can be used again on the way back.

| | value | why |
| --- | --- | --- |
| reach | **40 studs** (1,120 cm) | between the two noises that exist: a shoved fixture is 16, the mains coming on is 70. A call bell is a deliberate announcement built to carry across a department and no further |
| ring | **3 s** | the breaker's lesson — *"a sound a listener has to be sampling on exactly the right tick is a sound that works by luck"* |
| cooldown | **8 s**, starting when the ringing stops | long enough that a Sweeper at 168 cm/s crosses the bell's own radius (6.7 s) before a second press can cancel the first one's consequence |
| button height | **3.5 studs** (98 cm) | a counter. The breaker is authored at 4.5 so a level author can put it out of a child's reach; **this is the first thing in the chapter deliberately within it** |

It is **repeatable**, where the breaker is deliberately one-way: the breaker
can't be undone because being able to restore darkness would let a player keep
the light for free, and a lure has no such asymmetry — its cost is paid every
time, in the thing arriving.

The prompt carries the cooldown, because there is no HUD for a bell: **"Ring
for service"**, then **"Ringing"**, then **"Wait"**. And a refused press is
silent on purpose — a failure sound would be a second noise the machines could
hear, making a mistimed press cost the same as a good one.

`LLK.World.ServiceButton` covers the timing, which is the only thing worth
getting wrong: that a second press while ringing does nothing and does not
extend the ring, that the two windows are consecutive rather than overlapping,
that a 30-second frame hitch lands in the cooldown rather than past it, and
that the reach sits between the two existing noises. **45 tests pass, up from
44.** Not covered: that a Sweeper hears it, walks to it, or that 40 studs is
right on the built floor. Those need PIE.

### Where it is, and the rule that put it there

`Tools/place_boswells_service_bell.py` **refuses to place a bell it cannot
prove is audible**, because a lure no machine can hear is this project's
signature defect and the opening map makes it very easy to commit: the
Sweeper's entire patrol is three points on the mezzanine.

The first run picked the *nearest* counter-height surface to the route and put
the bell **151 cm** from it. Audible, and pointless — luring a machine a metre
and a half is not a puzzle. The rule is now **the furthest counter still
comfortably within reach**, which is what a lure actually wants:

```
chosen: BSW_KIDS_COVER_NORTH_BASE at 824 cm (29.4 studs)
audible from the route: 824 cm of 1120 (74% of its reach)
a Sweeper at 168 cm/s walks that in 4.9 s
```

`BSW_OPENING_SERVICE_BELL` stands at **(-2150, -500, 734)**, on the kids'
floor, 8.2 m from the patrol route. Ring it and a machine spends about five
seconds coming. The ring is 3 s and the cooldown 8 s, so the numbers compose:
it arrives while the sound is still fresh, and cannot be re-called before it
gets there.

**It is on the route's own floor on purpose, and the reason is a gap worth
recording.** `LLKHearing::NoiseReaching` is a plain radius test with no
occlusion, so a bell on the sales floor is heard by a machine on the mezzanine
**6.4 m straight above it, through the deck slab** — the ground-floor spine
islands measure 23 studs from the patrol route almost entirely in Z. That
would be the longest lure in the building and it would work by exploiting a
modelling gap rather than by design. Sound passing through a concrete floor is
a defect; building a puzzle on it would make the defect load-bearing.

## 2–3, 6. The floors that do not exist

The playable map is **ground + one deck at 650**, with the mall roof at 1,490.
There is no third floor and nothing below z 0 inside the building — the
geometry that reaches z −1,044 is the sloping car park outside.

`LLK_Galleria_Shell` *does* model Boswell's with three floors, and
`build_galleria_upper_level.py` already recorded why that map cannot be
imported: the two disagree about which way the mall runs and about how big the
store is, the shell's anchor is roughly half the store Chris has been walking,
at a different origin. **So the shell is a drawing of the building Chris is
describing, and the playable map is the building.** A third floor and a
basement are new storeys in the playable map, not an import.

## 4. Staged power

`ULLKPowerSubsystem` is a single boolean with one switch. Chris's chain needs
at least two stages — something enabled upstairs that makes the elevator
work, and a later state where the mall comes on — which means power becomes a
sequence of zones rather than one flag.

That is a real change and it is the right shape for it: the subsystem already
finds its lights by tag rather than by a list, so a second stage is another tag
and another boolean, not a rewrite.

## 5. The elevator, which is suddenly in the right place

The lift was fixed this morning for an unrelated reason: it rode you on contact
and re-fired on arrival, so it now requires E and prompts **"Ride"**. Chris's
chain wants it **gated on power** and wants a **third stop** in the basement.

Both are small, and the first composes exactly with this morning's change:
`CanFocus` already returns false while travelling, so *"and the mains are on"*
is one more condition in the same function. A lift that will not answer until
you have found the power is a much better object than one that works from the
start — and it is the reason the ride is worth asking for.

## 7. The whole mall turning on — already true

Measured: **104 actors tagged `LLK_Mains`** and 123 tagged `LLK_Emergency`, and
they are not only the store. **12 mains and 22 emergency lights are in the
Galleria concourse**, and all 34 mall light actors carry a power tag.

So one breaker already lights both buildings. *"Eventually the whole mall will
turn on"* is not a feature to add; it is what the existing switch does, and
what the chain needs is for it to happen **later** than it currently can —
which is the staging in link 4, not new wiring.

## 8. The hanging lift

The mall's second floor exists: `build_galleria_upper_level.py` built a deck at
650 with stairs, because `MALL_GLASS_ENTRANCE` is 1,468 cm tall with a
horizontal mullion at 660 — *"a two-storey mall screen, divided at the floor
level of a storey nobody built."*

What is missing is the lift: the scissor or boom lift a mall uses to hang
decorations, parked on the concourse. The nearest existing pieces are
`ALLKPushableFixture` (shove something into position, 16 studs of noise) and
the climb, which reaches **125 cm** — so a lift the player pushes under a
balcony and climbs is two verbs the chapter already teaches, combined. That is
the cheapest of the four missing links and the only one that needs no new
storey.

It also puts the Christmas question on the floor rather than in the palette: a
lift parked mid-job, with half the garlands up, dates the building to the week
the staff stopped.

## 9. Overgrowth, and the enemy that lives in it

There is **no foliage in this project at all**. Six planters stand in the
concourse (`GALLERIA_NEAR_PLANTER_0..2`, x ±690) and the only other green
things are car-park trees made of a cone and a cylinder.

**But the Ficus family is "indoor landscaping".** It has a full stat line,
concept art at `assets/enemies/ficus-stalker-concept-v1.png`, an imported wake
cue as of today, and **no actor**. Its authored counterplay is already the joke
the overgrowth would set up: *"Go dark, break sight, and do not light every
decorative plant in a department store."*

A mall overgrown with plants is therefore not only art direction — it is the
habitat that makes one of the six families mean something, and it converts
*"which of these is alive"* from a one-off scare into a property of every room.
It is also the single largest art task in the chain.

## The conflict this has to cite

**Row 3 is LOCKED: *"Do not expand scope before the opening chapter passes its
playtest question."*** The gate in row 3 as amended is: can a fresh player
orient, use the lantern for a reason, answer a machine cue, escape, solve a
route and reach the chapter end wanting to continue?

This chain is a third floor, a basement, staged power, a new traversal vehicle
and a foliage pass. **The opening crossing has been walked exactly once, on
2026-11-29, and the player teleported into a loop and found things floating.**
Nothing here is wrong and nothing is being argued against — but four of the
nine links are new geometry for a chapter whose first walk has not yet
succeeded, and row 3 exists precisely for that moment.

**What fits inside row 3 today** is links 1, 5 and 7: the bell (done), the
elevator's power gate (one condition), and staging the power so the mall comes
on late rather than at once. All three are in the existing map, all three use
systems that already work, and together they are a recognisable version of
Chris's sequence — press a thing, draw a machine off its post, find the power,
make the lift work, leave — at one floor instead of four.

The rest is a good chapter two, and the shell map is already a drawing of it.
