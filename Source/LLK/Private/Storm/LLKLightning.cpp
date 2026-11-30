#include "Storm/LLKLightning.h"

namespace LLKLightning
{
	namespace
	{
		FLLKLightningClock Enter(const FLLKLightningClock& From, ELLKStormPowerState State)
		{
			FLLKLightningClock Next = From;
			Next.State = State;
			Next.SecondsInState = 0.f;
			return Next;
		}

		float Finite(float Value, float Fallback = 0.f)
		{
			return FMath::IsFinite(Value) ? Value : Fallback;
		}
	}

	FLLKLightningClock Strike(const FLLKLightningClock& Clock)
	{
		FLLKLightningClock Next = Enter(Clock, ELLKStormPowerState::Flash);
		++Next.Strikes;
		return Next;
	}

	FLLKLightningClock Brownout(const FLLKLightningClock& Clock)
	{
		return Enter(Clock, ELLKStormPowerState::Brownout);
	}

	FLLKLightningClock Advance(
		const FLLKLightningClock& Clock, float DeltaSeconds, const FLLKLightningRules& Rules, float NextGap)
	{
		const float Dt = FMath::Max(0.f, Finite(DeltaSeconds));
		FLLKLightningClock Next = Clock;
		Next.SecondsInState += Dt;

		switch (Clock.State)
		{
		case ELLKStormPowerState::Dark:
			if (!Rules.bAutoStrikes)
			{
				return Next;
			}
			if (Next.SecondsToNextStrike <= 0.f)
			{
				// Unset (first frame, or auto just turned on): draw a gap
				// rather than striking on the frame the storm starts.
				Next.SecondsToNextStrike = FMath::Max(1.f, Finite(NextGap, Rules.MinSecondsBetweenStrikes));
				return Next;
			}
			Next.SecondsToNextStrike -= Dt;
			if (Next.SecondsToNextStrike <= 0.f)
			{
				Next = Strike(Next);
				Next.SecondsToNextStrike = FMath::Max(1.f, Finite(NextGap, Rules.MinSecondsBetweenStrikes));
			}
			return Next;

		case ELLKStormPowerState::Flash:
			return Next.SecondsInState >= Rules.FlashSeconds ? Enter(Next, ELLKStormPowerState::Surge) : Next;

		case ELLKStormPowerState::Surge:
			return Next.SecondsInState >= Rules.SurgeSeconds ? Enter(Next, ELLKStormPowerState::Intermittent) : Next;

		case ELLKStormPowerState::Intermittent:
			return Next.SecondsInState >= Rules.IntermittentSeconds ? Enter(Next, ELLKStormPowerState::Dark) : Next;

		case ELLKStormPowerState::Brownout:
			return Next.SecondsInState >= Rules.BrownoutSeconds ? Enter(Next, ELLKStormPowerState::Dark) : Next;
		}
		return Next;
	}

	bool IsFlashWindow(const FLLKLightningClock& Clock)
	{
		return Clock.State == ELLKStormPowerState::Flash;
	}

	float CircuitDrive(const FLLKLightningClock& Clock, int32 CircuitIndex, const FLLKLightningRules& Rules)
	{
		switch (Clock.State)
		{
		case ELLKStormPowerState::Dark:
			return -1.f;
		case ELLKStormPowerState::Flash:
			return 1.f;
		case ELLKStormPowerState::Surge:
			return FMath::Clamp(Rules.SurgeDrive, 0.f, 1.f);
		case ELLKStormPowerState::Brownout:
			return FMath::Clamp(Rules.BrownoutDrive, 0.f, 1.f);
		case ELLKStormPowerState::Intermittent:
		{
			// A fixed, per-circuit phase from the circuit and the strike, so
			// the banks stutter out of step and each strike differently -
			// deterministic, so a test and a replay see the same pattern.
			const uint32 Seed = HashCombine(GetTypeHash(CircuitIndex), GetTypeHash(Clock.Strikes));
			const float Phase = static_cast<float>(Seed % 1000u) / 1000.f;
			const float Cycle = FMath::Frac(Clock.SecondsInState * FMath::Max(0.1f, Rules.IntermittentHertz) + Phase);
			return Cycle < FMath::Clamp(Rules.IntermittentDuty, 0.f, 1.f)
				? FMath::Clamp(Rules.IntermittentDrive, 0.f, 1.f)
				: 0.f;
		}
		}
		return -1.f;
	}

	const TCHAR* NameOf(ELLKStormPowerState State)
	{
		switch (State)
		{
		case ELLKStormPowerState::Dark:         return TEXT("Dark");
		case ELLKStormPowerState::Flash:        return TEXT("Flash");
		case ELLKStormPowerState::Surge:        return TEXT("Surge");
		case ELLKStormPowerState::Intermittent: return TEXT("Intermittent");
		case ELLKStormPowerState::Brownout:     return TEXT("Brownout");
		}
		return TEXT("Unknown");
	}
}
