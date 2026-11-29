# Light is their power

**2026-11-29.** Chris:

> *"So the robots are always on a path and doing something, the lightning turns
> them on, and they can see keep moving on a charge for a little bit after the
> lightning. Some more intense light burst charge them faster, seeing your light
> charges them, they'll all need a light power variable to charge depending on
> receipt of light"*

**This is the first thing today that changes what the lantern is.** Row 5
prices light by making it the sense that finds you. This keeps that and adds
that the same light is their **fuel** — so an open lantern does not merely make
you easier to notice, it pays for the thing that comes to look.

The model is built and tested. **Nothing is wired to any actor**, because four
authored things would be superseded and that is Chris's to say.

---

## 1. The model

`Source/LLK/Public/Enemies/LLKCharge.h` — a pure header, no actor, no world, in
the same shape as `LLKLightField`, `LLKSweeperPresence` and `LLKHearing`.

**Charge is measured in seconds of running time**, which is the decision that
makes everything else readable. It is not an abstract 0–1 bar: it is *how long
this machine keeps going after the light stops*. Chris's "keep moving on a
charge for a little bit" is the unit. A level author reading `CapacitySeconds =
8` knows they have authored eight seconds of machine after the room goes dark.

| Field | What it is |
| --- | --- |
| `CapacitySeconds` | how much running the reservoir holds |
| `WakeSeconds` | charge needed to start moving — below capacity, so a machine can hold charge and still be inert |
| `ChargePerSecondAtFullLight` | fill rate under detectability 1, scaling linearly with received light |
| `DrainPerSecondRunning` | spend while up. 1 means charge *is* run-time |
| `DrainPerSecondIdle` | whether a dark machine bleeds its partial charge or keeps it |

Two functions: `Advance(state, spec, receivedLight, delta)` for a frame, and
`Burst(state, spec, seconds)` for lightning or any instantaneous flood.

**"More intense light charges them faster" needs no second rule.** The fill
rate is proportional to received light, and a brighter or nearer source *is* a
larger received light, so intensity and proximity both fall out of the one
multiplication.

**The hysteresis is the reservoir.** It starts at `WakeSeconds` and stops only
when *empty*. A naive `running = charge >= threshold` would flicker on and off
every frame while a keeper stood still at the wrong distance.
`LLKLightField`'s header already refuses a hard cutoff for exactly this
reason — *"an enemy that changes its mind on a boundary reads as broken rather
than as dangerous"* — and a battery gives the same protection structurally
rather than by tuning.

`LLK.Enemies.Charge` covers the failures that would make it read as broken:
flicker at the threshold, dying on the frame a lantern opens on it, a 30-second
frame hitch wrapping instead of draining, a zero-length frame advancing
anything, and an unauthored family acting on an invented default. **46 tests
pass, up from 45.** Every number in the test is a fixture, not a proposal.

## 2. The input already exists, and it is the same function

`LLKLightField::DetectabilityAt(Sources, Point)` answers *how much light falls
on this point*, summed across every lit source on the game's one falloff curve.
It is called today with the **keeper's** position, to ask how marked they are.
Called with the **machine's** position it asks how fast that machine charges.

One function, one curve, two questions. So a hooded lantern charges a Sweeper
on precisely the curve by which it conceals the keeper, and nobody has to hold
two models of light in agreement — which is the failure
`FLLKPerceivedKeeper`'s header was already worried about when brightness and
detectability were split.

`DetectabilityFloor` (0.01) becomes more load-bearing, not less. Its comment
already says that without a floor *"`wakeRequiresActiveLantern` would wake every
mannequin on the map the moment anyone lit anything."* Under a reservoir that
risk is worse, because a vanishing trickle accumulates. The floor is what stops
the whole building slow-charging overnight.

## 3. The two things the model does not do

**Occlusion, and Chris's own words name it.** He said *"seeing your light
charges them"*, and seeing is the one part the light field does not do: it is a
summed falloff with no line of sight, so a machine behind a wall charges from a
lantern it cannot see. In a store this dense that leaks everywhere.
`FLLKWorldVisibility` traces `ECC_Visibility` and `LLKPerception::Notice`
already takes a visibility source for this reason, so the seam exists. **This
is the first thing to decide before wiring.**

It is also the second occlusion gap found today. The first: the service bell
carries through the mezzanine deck slab, because `LLKHearing::NoiseReaching` is
a bare radius test. Light through walls and sound through floors are the same
missing idea, and if charge is going to be the enemy model then the light half
stops being cosmetic.

**The values.** `CapacitySeconds`, `WakeSeconds` and the rates are balance, and
row 55 makes every value in `data/` Chris's. The spec is passed in; this header
authors nothing. An unauthored spec produces a machine that never wakes, which
is a visible and harmless failure — chosen over plausible defaults, because a
default that behaves reasonably is indistinguishable from a decision somebody
made, and this project has found several of those months later.

## 4. What it supersedes, cited rather than deleted

AGENTS.md: *"Do not silently restore an old mechanic because it has a locked
row, test, data field, or existing C++ class."* The same rule in reverse — do
not silently retire one. Nothing below has been changed.

| Authored thing | Where | What charge would do to it |
| --- | --- | --- |
| `wakeRequiresActiveLantern` | WindowWalkers, Ficus | a **boolean becomes a rate**. "Requires a lantern" stops being a gate and becomes "a lantern is one source of charge" |
| `wakeRange` | WindowWalkers 32, Ficus 28 | a **radius becomes a consequence**. How far a machine wakes from stops being authored and starts falling out of the falloff curve and the fill rate |
| `scanRequiresActiveLantern` | Glimmers | same shape as the wake boolean |
| *"Remain still until a nearby active lantern catches them"* | WindowWalkers' `behaviour` | the mannequin stops *waiting* for you and is simply **flat**. It is not watching; it is a machine with no charge |

**What it does not touch:** `aggroRadiusDark` / `aggroRadiusLit` and the lerp
between them by keeper detectability. That is the other axis and it stays —
*how visible you are* and *how awake it is* are different questions, and the
charge model answers only the second. Row 5 is strengthened, not amended: light
now costs you twice.

## 5. What it unifies, which is the argument for it

**It makes row 93 literally true.** Chris said on this same day that every
machine is *"programmed to do their job"*, and the finding was that four of the
six families' behaviours are some variant of "stand still until lit, then move
toward the light" — a stat block, not a job. Under charge, standing still stops
being a *behaviour* and becomes an *absence of power*. The job is what they do
when they have charge, which means the behaviour column can finally be the job
and the inertness is handled by the battery.

`ELLKSweeperState::Patrol` already does Chris's *"always on a path and doing
something"*. Charge is what explains why the other five are not.

**It gives the breaker its real price.** Restoring the mains is already the
loudest act in the game — 70 studs, every machine hears it. Under this model it
is also the **brightest**: 104 mains lights coming on at once would charge
every machine in the building simultaneously. The power puzzle becomes a
genuine trade rather than a noise cost: you must light the building to make its
systems work, and lighting it is what fills every machine in it. That sits
exactly on top of yesterday's chain — restore power, be filed as stock, ship
out — and makes the middle of it frightening.

**And the Ficus's counterplay stops being a joke.** *"Do not light every
decorative plant in a department store"* is currently a line in a data file. In
an overgrown mall, with charge, it is the rule of the room.

**The lightning does not exist.** There is no lightning, strike, flash or bolt
anywhere in `Source/` — the storm is `LLKNightStage` and `LLKZonePressureSubsystem`,
a pressure clock rather than weather. *"The lightning turns them on"* is a new
world event: a global `Burst` plus whatever it looks and sounds like. It is also
the cleanest possible way to start the night, because it charges everything at
once without the player having done anything, and then the building runs down.

## 6. What is unverified

Nothing is wired. No actor reads a charge, no family has a spec, there is no
lightning, and nobody has seen a machine run down. The model is proved against
its own arithmetic and nothing else — which is worth saying plainly, because a
green suite on a pure header is exactly the evidence this project has
repeatedly mistaken for a working feature.

Row 3 also applies: this is a change to the enemy model of a chapter whose
first walk was today. It is cheap to *hold* — one unwired header — and
expensive to adopt, because adopting it means every family's values and a
decision about occlusion.
