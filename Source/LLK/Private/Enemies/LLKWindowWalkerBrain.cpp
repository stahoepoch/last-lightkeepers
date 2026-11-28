#include "Enemies/LLKWindowWalkerBrain.h"

namespace
{
	/**
	 * The authored announce, or nothing.
	 *
	 * **No fallback, deliberately, and it is the same argument
	 * `ULLKEnemyRosterSubsystem` makes in its header.** A row that reached
	 * here with 0 is a design bug - `FLLKEnemyDef::AudioTelegraphSeconds`
	 * says so in as many words - and inventing one second here would hide it
	 * behind behaviour that looks correct. A WindowWalker on a broken row
	 * steps straight from Still to Walk with no warning, which is wrong in a
	 * way somebody will report, rather than wrong in a way nobody can see.
	 */
	float TelegraphSeconds(const FLLKEnemyDef& Def)
	{
		return FMath::Max(0.f, Def.AudioTelegraphSeconds);
	}

	/** Furniture again, and nothing remembered. */
	FLLKWindowWalkerStep BecomeStill(const FLLKWindowWalkerMind& From)
	{
		FLLKWindowWalkerStep Step;
		Step.Mind.State = ELLKWindowWalkerState::Still;
		Step.Mind.TelegraphSecondsRemaining = 0.f;
		// Cleared, not carried. See `FLLKWindowWalkerMind::LightPosition`.
		Step.Mind.LightPosition = FVector::ZeroVector;
		Step.Move = ELLKWindowWalkerMove::Hold;
		Step.bStilled = From.State != ELLKWindowWalkerState::Still;
		return Step;
	}
}

FLLKWindowWalkerStep LLKWindowWalkerBrain::Advance(
	const FLLKWindowWalkerMind& Mind,
	const FLLKWindowWalkerSenses& Senses,
	const FLLKEnemyDef& Def)
{
	// ---- Still -----------------------------------------------------------
	//
	// Only `Wake` can start this, never `Hold`. The wider range exists to
	// keep a woken figure walking; letting it also wake one would silently
	// move the authored `wakeRange` of 32 out to `sightRange` 36.
	if (Mind.State == ELLKWindowWalkerState::Still)
	{
		if (!Senses.Wake.bNoticed)
		{
			FLLKWindowWalkerStep Step;
			Step.Mind = Mind;
			Step.Mind.LightPosition = FVector::ZeroVector;
			Step.Move = ELLKWindowWalkerMove::Hold;
			return Step;
		}

		FLLKWindowWalkerStep Step;
		Step.Mind.State = ELLKWindowWalkerState::Telegraph;
		Step.Mind.TelegraphSecondsRemaining = TelegraphSeconds(Def);
		Step.Mind.LightPosition = Senses.LightPosition;
		Step.Move = ELLKWindowWalkerMove::Hold;
		Step.bTelegraphStarted = true;

		// An authored zero would otherwise leave it announcing forever. The
		// row is wrong either way and the comment on `TelegraphSeconds` says
		// so; this only decides which wrong it is.
		if (Step.Mind.TelegraphSecondsRemaining <= 0.f)
		{
			Step.Mind.State = ELLKWindowWalkerState::Walk;
			Step.Move = ELLKWindowWalkerMove::Light;
		}
		return Step;
	}

	// ---- awake, and the light went out or went behind something ----------
	//
	// Checked before the telegraph countdown on purpose: hooding the lantern
	// inside that one second has to save you, or the warning is decoration.
	if (!Senses.Hold.bNoticed)
	{
		return BecomeStill(Mind);
	}

	// ---- Telegraph -------------------------------------------------------
	if (Mind.State == ELLKWindowWalkerState::Telegraph)
	{
		FLLKWindowWalkerStep Step;
		Step.Mind = Mind;
		Step.Mind.LightPosition = Senses.LightPosition;
		Step.Mind.TelegraphSecondsRemaining =
			Mind.TelegraphSecondsRemaining - Senses.DeltaSeconds;

		if (Step.Mind.TelegraphSecondsRemaining > 0.f)
		{
			// Still announcing. It has not moved and must not: a telegraph
			// that can be walked through is not a telegraph.
			Step.Move = ELLKWindowWalkerMove::Hold;
			return Step;
		}

		Step.Mind.State = ELLKWindowWalkerState::Walk;
		Step.Mind.TelegraphSecondsRemaining = 0.f;
		Step.Move = ELLKWindowWalkerMove::Light;
		return Step;
	}

	// ---- Walk ------------------------------------------------------------
	FLLKWindowWalkerStep Step;
	Step.Mind = Mind;
	Step.Mind.State = ELLKWindowWalkerState::Walk;
	Step.Mind.TelegraphSecondsRemaining = 0.f;
	// Re-measured every frame while it holds. This is what "after the light
	// source" means rather than "to where the light source was".
	Step.Mind.LightPosition = Senses.LightPosition;
	Step.Move = ELLKWindowWalkerMove::Light;
	return Step;
}

const TCHAR* LLKWindowWalkerBrain::NameOf(const ELLKWindowWalkerState State)
{
	switch (State)
	{
	case ELLKWindowWalkerState::Still:     return TEXT("Still");
	case ELLKWindowWalkerState::Telegraph: return TEXT("Telegraph");
	case ELLKWindowWalkerState::Walk:      return TEXT("Walk");
	default:                               return TEXT("Unknown");
	}
}

const TCHAR* LLKWindowWalkerBrain::NameOf(const ELLKWindowWalkerMove Move)
{
	switch (Move)
	{
	case ELLKWindowWalkerMove::Hold:  return TEXT("Hold");
	case ELLKWindowWalkerMove::Light: return TEXT("Light");
	default:                          return TEXT("Unknown");
	}
}
