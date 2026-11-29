// Light is what the machines run on. A battery, not a trigger.
//
// Chris, 2026-11-29:
//
// > *"So the robots are always on a path and doing something, the lightning
// > turns them on, and they can see keep moving on a charge for a little bit
// > after the lightning. Some more intense light burst charge them faster,
// > seeing your light charges them, they'll all need a light power variable to
// > charge depending on receipt of light"*
//
// **This inverts the thing the lantern is for.** Row 5 prices light by making
// it the sense that finds you: the brighter you are, the further you are
// noticed. That stays true. What this adds is that the same light is their
// *fuel* - so a keeper with an open lantern is not merely easier to see, they
// are paying for the thing that comes to look. The lantern stops being a
// risk you take and becomes a resource you hand over.
//
// **A reservoir measured in seconds, which is the whole reason this is
// legible.** Charge is not an abstract 0-to-1; it is *how long this machine
// can keep going without light*. Chris's "keep moving on a charge for a
// little bit" is the unit itself. A level author reading `Capacity = 8` knows
// exactly what they have authored: eight seconds of machine after the room
// goes dark. Nothing has to be converted to understand it.
//
// **Hysteresis, because a machine on a threshold is a machine that looks
// broken.** It starts at `WakeSeconds` and does not stop until the reservoir
// is *empty*. `LLKLightField`'s own header already refuses a hard cutoff for
// this reason - *"an enemy that changes its mind on a boundary reads as broken
// rather than as dangerous"* - and a battery gives the same protection for
// free, because the thing that decides is a store rather than a comparison.
//
// **The input already exists and is already position-queryable.**
// `LLKLightField::DetectabilityAt(Sources, Point)` answers *how much light
// falls on this point*, summed over every lit source with the same falloff
// the rest of the game uses. It is called today with the **keeper's** position
// to ask how marked they are. Called with the **machine's** position it asks
// how fast that machine is charging. One function, one falloff curve, two
// questions - so a hooded lantern charges a Sweeper on exactly the same curve
// by which it hides the keeper, and nobody has to keep two models of light in
// agreement.
//
// **What this does NOT model, said plainly, because both gaps are real.**
//
//   1. **Occlusion - decided, and it lives in the field rather than here.**
//      This said a machine behind a wall would charge from a lantern it could
//      not see, and that deciding it was the first thing to do. Chris, asked:
//      *"Blocked yes"*. So `LLKLightField::DetectabilityAtVisible` is the
//      occluded form - the same falloff with a line of sight asked per source
//      - and **that** is what a caller should pass as `ReceivedLight`. It
//      stays out of this file on purpose: charge is about time, light is
//      about space, and a reservoir that traced its own rays would need a
//      world to be tested in. The hearing half of the same gap is still open:
//      `LLKHearing::NoiseReaching` is a bare radius test, so the service bell
//      carries through the mezzanine deck slab.
//   2. **Per-family values.** `Capacity`, `WakeSeconds` and `ChargeRate` are
//      balance, and row 55 makes every value in `data/` Chris's. The spec is
//      passed in; this header authors nothing and the test's numbers are
//      fixtures rather than proposals.
//
// **What it supersedes, and does not touch yet.** `wakeRequiresActiveLantern`
// is a boolean on the WindowWalkers and the Ficus, and `wakeRange` is a radius
// - a light switch and a circle. This replaces both with a rate and a store.
// AGENTS.md is explicit that an existing mechanic is not retired because a new
// one would be tidier, so **nothing here is wired to any actor**: the old gate
// still runs, unchanged, until Chris says the words. See
// `docs/PROPOSAL-LIGHT-IS-THEIR-POWER.md` for the row-by-row list.

#pragma once

#include "CoreMinimal.h"

namespace LLKCharge
{
	/**
	 * One family's battery, in authored values. Every number is Chris's.
	 *
	 * Defaults are deliberately inert rather than plausible: a spec nobody
	 * filled in produces a machine that never wakes, which is a visible and
	 * harmless failure. A spec with invented defaults produces a machine that
	 * behaves like a balance decision somebody made, which is the thing this
	 * project keeps finding months later.
	 */
	struct FLLKChargeSpec
	{
		/** Seconds of running the reservoir holds when full. */
		float CapacitySeconds = 0.f;

		/**
		 * Charge needed to start moving, in seconds.
		 *
		 * Below capacity, so a machine can be partly charged and still inert -
		 * which is what lets a distant glow be felt without being a trigger.
		 * At zero, any light at all starts it.
		 */
		float WakeSeconds = 0.f;

		/**
		 * Seconds of charge gained per second under light of detectability 1.
		 *
		 * The rate scales linearly with received light, which is what makes
		 * *"some more intense light burst charge them faster"* fall out of the
		 * model rather than needing a second rule: a brighter source is a
		 * larger `DetectabilityAt`, so it fills faster at the same distance.
		 */
		float ChargePerSecondAtFullLight = 0.f;

		/**
		 * Seconds of charge spent per second while running.
		 *
		 * 1 means charge is literally run-time. Authored rather than fixed at
		 * 1 because a family that idles cheaply and sprints expensively is a
		 * real design and this is where it would live.
		 */
		float DrainPerSecondRunning = 1.f;

		/**
		 * Seconds of charge lost per second while NOT running.
		 *
		 * Separate from the running drain so that a machine standing in the
		 * dark can be authored to hold its partial charge (0) or to bleed it
		 * away (above 0). This is the difference between a building that
		 * remembers the last time you lit a room and one that does not.
		 */
		float DrainPerSecondIdle = 0.f;

		bool IsAuthored() const
		{
			return CapacitySeconds > 0.f && ChargePerSecondAtFullLight > 0.f;
		}
	};

	/** What a machine is carrying. Server-side truth, replicated by its pawn. */
	struct FLLKCharged
	{
		/** Seconds left in the reservoir. Never above `CapacitySeconds`. */
		float Seconds = 0.f;

		/**
		 * Whether it is up and moving.
		 *
		 * Stored rather than derived, and that is the hysteresis: `Seconds`
		 * alone cannot distinguish a machine filling toward its wake threshold
		 * from one running its last second down. One number, two meanings, is
		 * exactly the bug this field exists to prevent.
		 */
		bool bRunning = false;
	};

	/** A lightning strike, or any instantaneous flood. Clamped at capacity. */
	inline void Burst(FLLKCharged& State, const FLLKChargeSpec& Spec,
		const float Seconds)
	{
		if (Seconds <= 0.f)
		{
			return;
		}
		State.Seconds = FMath::Min(Spec.CapacitySeconds, State.Seconds + Seconds);
	}

	/**
	 * One frame.
	 *
	 * `ReceivedLight` is `LLKLightField::DetectabilityAt` evaluated at this
	 * machine's own position: 0 in the dark, 1 under a full open lantern at
	 * touching distance. Charging and draining both happen, in that order, so
	 * a machine standing in light bright enough to outpace its own drain keeps
	 * running indefinitely - which is the point. **Your light is what keeps it
	 * coming.**
	 *
	 * Returns true on the frame it starts running, so a caller can play the
	 * telegraph without tracking the previous state itself.
	 */
	inline bool Advance(FLLKCharged& State, const FLLKChargeSpec& Spec,
		const float ReceivedLight, const float DeltaSeconds)
	{
		if (DeltaSeconds <= 0.f || !Spec.IsAuthored())
		{
			return false;
		}

		// Charge first. A burst and a frame of bright light arriving together
		// should both count; resolving the drain first would let a machine
		// die on the frame it was lit.
		const float Light = FMath::Clamp(ReceivedLight, 0.f, 1.f);
		if (Light > 0.f)
		{
			State.Seconds = FMath::Min(Spec.CapacitySeconds,
				State.Seconds + Light * Spec.ChargePerSecondAtFullLight * DeltaSeconds);
		}

		const float Drain = State.bRunning
			? Spec.DrainPerSecondRunning : Spec.DrainPerSecondIdle;
		State.Seconds = FMath::Max(0.f, State.Seconds - Drain * DeltaSeconds);

		// Starts at the threshold, stops only when empty. The asymmetry IS
		// the hysteresis; making both ends the same number would put a machine
		// on a knife edge every time a keeper stood still.
		if (!State.bRunning)
		{
			if (State.Seconds >= Spec.WakeSeconds && State.Seconds > 0.f)
			{
				State.bRunning = true;
				return true;
			}
		}
		else if (State.Seconds <= 0.f)
		{
			State.bRunning = false;
		}
		return false;
	}

	/** How full it is, 0 to 1. For a debug readout and for presentation. */
	inline float Fraction(const FLLKCharged& State, const FLLKChargeSpec& Spec)
	{
		return Spec.CapacitySeconds > 0.f
			? FMath::Clamp(State.Seconds / Spec.CapacitySeconds, 0.f, 1.f) : 0.f;
	}
}
