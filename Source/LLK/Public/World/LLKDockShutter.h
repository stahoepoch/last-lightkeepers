// The one door out of Boswell's, and the reason the store exists.
//
// Chris, 2026-11-30, after walking the store:
//
// > *"I can walk up to that gate and then just turn my flashlight on and
// > leave the whole store, so what's the point?"*
// > *"Leaving the store should not be as easy as it is right now. You just
// > should not be able to walk up to the door and just leave."*
//
// **He is describing a measurement, not a feeling.** `ANCHOR_LOADING_DOCK_EXIT`
// sits at (0, 2475, 110), **34 studs - 9.5 metres - from
// `ANCHOR_PLAYERSTART_ENTRANCE`**, and its class is `ALLKExtractionZone`: the
// co-op raid's finish line, a volume that notices who is standing in it. A
// volume cannot refuse anybody. So the chapter's exit is nine and a half
// metres of walking from its entrance, and every one of the 4698 square
// metres behind it is optional.
//
// **This is the lock.** Not a second exit, not a longer walk - the same door,
// closed, with a reason it is closed.
//
// ## Why power, and why this is the first thing to read it
//
// `ULLKPowerSubsystem` has existed since 2026-11-22. It turns 104 mains
// lights on, it is the loudest event in the game at 70 studs, and **nothing in
// the building asks it a question.** `grep` finds exactly one caller:
// `ALLKBreakerPanel`, which sets it. A finished system the floor never
// interrogates is the failure shape
// `docs/PROPOSAL-THE-TROJAN-HORSE.md` named in the `Stock` state, and this is
// the second instance of it in a week.
//
// So the shutter is a motor, and a motor needs the mains. That one dependency
// converts the breaker from a lighting toggle into the chapter's spine: the
// store is not a place you walk through, it is the thing standing between you
// and the switch that opens the door you are standing at.
//
// ## The refusal is the tutorial
//
// Being nine metres from the spawn is not the bug - **it is the best place in
// the building for this lock to be.** The keeper walks to the obvious way out
// in the first thirty seconds, presses E, and is told the shutter is dead.
// Nothing has to explain the chapter after that. Row 5 prices light; this
// prices the exit, and it does it before the player has formed a wrong idea
// about what the store is for.
//
// That is why `FocusVerb` answers with the refusal rather than going blank. A
// prompt that disappears teaches nothing and reads as a missing feature; a
// prompt that says *the shutter has no power* is the chapter's goal stated by
// the geometry.
//
// ## A shutter that is up stays up
//
// `Advance` never closes it, and losing the mains afterwards does not either.
// **A door that re-locks after you have solved it is not a puzzle, it is a
// bug** - and worse here than elsewhere, because the mains are a thing the
// building and its machines can plausibly take back. A locked door with the
// key on the far side of the store is the chapter. A door that shuts behind
// the keeper when a machine kills the lights is a trap with no tell, and row 5
// is explicit that the game's costs are ones the player can see coming.
//
// ## What it does NOT do, stated because both are real
//
//   1. **It does not replace the extraction zone.** AGENTS.md: *"Do not
//      silently restore an old mechanic because it has a locked row, test,
//      data field, or existing C++ class"* - and the same rule in reverse. The
//      zone stays exactly as it is, behind the shutter, still noticing who
//      reaches the dock. This adds a lock in front of it and retires nothing.
//      What the zone *means* once the chapter has an ending is a separate
//      decision with its own row.
//   2. **It is one link of a longer chain.** Chris's sequence runs through the
//      offices, a key, the basement and a generator before the mains are
//      honestly earned; see `docs/PROPOSAL-THE-STORE-IS-NOT-A-LOCK.md`. Today
//      the breaker is the only thing between the keeper and power, which makes
//      a complete loop out of pieces that already exist - cross the dark store
//      west, throw the breaker, announce yourself to every machine in it at 70
//      studs, cross back - rather than a chain with three missing parts.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Enemies/LLKHearing.h"
#include "Enemies/LLKNoiseSource.h"
#include "World/LLKInteractable.h"

#include "LLKDockShutter.generated.h"

class UStaticMeshComponent;

/**
 * The rule, with no actor and no world, so every part of it is testable.
 *
 * Same shape as `LLKElevator`, `LLKServiceCall` and `LLKCharge`: the decisions
 * live here and the actor below is the thing that owns a mesh and a timer.
 */
namespace LLKShutter
{
	/** Why a pull did nothing. The prompt says this out loud. */
	enum class ELLKRefusal : uint8
	{
		/** It moved. */
		None,

		/** No mains. The chapter in one word. */
		NoPower,

		/** Already up, or already going up. Pressing again is not an error. */
		AlreadyMoving,
	};

	/**
	 * How far a dock shutter's motor is heard, in studs.
	 *
	 * Between a pushed fixture's 16 and the mains' 70, and the reasoning is
	 * about what is making the sound. The mains are 104 lights striking across
	 * 4698 m2 - the building itself. This is one motor in one bay. At 48 studs
	 * (1344 cm) it carries roughly a third of the way down an 87 m sales floor:
	 * far enough that opening the exit is not free, near enough that it is not
	 * a second power-on.
	 */
	inline constexpr float OpenNoiseStuds = 48.f;

	/** How long the shutter takes to clear a child's height. */
	inline constexpr float RaiseSeconds = 4.f;

	struct FLLKShutter
	{
		/** Fully up. Once true it is never set false again - see the header. */
		bool bOpen = false;

		/** Seconds into the lift. Zero when idle and when finished. */
		float RaisingSeconds = 0.f;

		bool IsRaising() const { return !bOpen && RaisingSeconds > 0.f; }

		/** Up, or on the way up. What a second press should not interrupt. */
		bool IsMoving() const { return bOpen || IsRaising(); }
	};

	/** What a pull would do, without doing it. The prompt asks this. */
	inline ELLKRefusal WouldRefuse(const FLLKShutter& Shutter, const bool bPowerOn)
	{
		if (Shutter.IsMoving())
		{
			return ELLKRefusal::AlreadyMoving;
		}
		return bPowerOn ? ELLKRefusal::None : ELLKRefusal::NoPower;
	}

	/** Start the lift. Returns whether anything began. */
	inline bool Pull(FLLKShutter& Shutter, const bool bPowerOn)
	{
		if (WouldRefuse(Shutter, bPowerOn) != ELLKRefusal::None)
		{
			return false;
		}
		Shutter.RaisingSeconds = KINDA_SMALL_NUMBER;
		return true;
	}

	/**
	 * One frame of lifting.
	 *
	 * **The power is not re-checked.** A shutter whose motor stopped halfway
	 * because a light went out would leave the keeper with a half-open door
	 * and no way to read why, and the mains are not a thing the player holds
	 * steady - they are a switch 42 metres away. Once the motor has the
	 * current it needs to start, it finishes.
	 */
	inline void Advance(FLLKShutter& Shutter, const float DeltaSeconds)
	{
		if (DeltaSeconds <= 0.f || !Shutter.IsRaising())
		{
			return;
		}
		Shutter.RaisingSeconds += DeltaSeconds;
		if (Shutter.RaisingSeconds >= RaiseSeconds)
		{
			Shutter.bOpen = true;
			Shutter.RaisingSeconds = 0.f;
		}
	}

	/** 0 to 1, for moving a mesh and for a readout. */
	inline float OpenFraction(const FLLKShutter& Shutter)
	{
		return Shutter.bOpen
			? 1.f : FMath::Clamp(Shutter.RaisingSeconds / RaiseSeconds, 0.f, 1.f);
	}
}

UCLASS()
class LLK_API ALLKDockShutter : public AActor, public ILLKInteractable,
	public ILLKNoiseSource
{
	GENERATED_BODY()

public:
	ALLKDockShutter();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	// ---- ILLKInteractable -------------------------------------------------

	virtual bool CanFocus(const APawn* Keeper) const override;
	virtual FText FocusVerb() const override;
	virtual void BeginInteract(APawn* Keeper) override;
	virtual void EndInteract(APawn* Keeper) override;

	// ---- ILLKNoiseSource --------------------------------------------------

	virtual bool GetCurrentNoise(LLKHearing::FLLKNoise& OutNoise) const override;

	/** Is the way out open. */
	UFUNCTION(BlueprintPure, Category = "LLK|Exit")
	bool IsOpen() const { return Shutter.bOpen; }

	/** Is the motor running right now. */
	UFUNCTION(BlueprintPure, Category = "LLK|Exit")
	bool IsRaising() const { return Shutter.IsRaising(); }

	/** How far up, 0 to 1. Drives the mesh and nothing else. */
	UFUNCTION(BlueprintPure, Category = "LLK|Exit")
	float GetOpenFraction() const { return LLKShutter::OpenFraction(Shutter); }

	/**
	 * Height of the pull handle, in studs.
	 *
	 * Lower than the breaker's 4.5, because a dock shutter's chain or crank
	 * hangs where a loader standing on the dock can reach it and a nine-year
	 * old's eye is at 124 cm. 3.5 studs is 98 cm - the same height the service
	 * bell sits at, and for the same reason.
	 */
	UPROPERTY(EditAnywhere, Category = "LLK|Exit", meta = (ClampMin = "0"))
	float HandleHeightStuds = 3.5f;

	/** How close the keeper must be, in cm. */
	UPROPERTY(EditAnywhere, Category = "LLK|Exit", meta = (ClampMin = "0"))
	float ReachCm = 170.f;

	/** Cosine of the half-angle you must be looking within. */
	UPROPERTY(EditAnywhere, Category = "LLK|Exit",
		meta = (ClampMin = "-1", ClampMax = "1"))
	float MinAimDot = 0.8f;

	/** How far up the shutter mesh travels when it opens, in cm. */
	UPROPERTY(EditAnywhere, Category = "LLK|Exit", meta = (ClampMin = "1"))
	float TravelCm = 260.f;

	/** Where the keeper's hand goes. Not the actor origin. */
	UFUNCTION(BlueprintPure, Category = "LLK|Exit")
	FVector GetHandlePoint() const;

	/** For tests and for a debug readout: what the prompt is refusing on. */
	LLKShutter::ELLKRefusal GetRefusalForTest() const;

protected:
	virtual void GetLifetimeReplicatedProps(
		TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Whether the building's mains are on, asked of the subsystem. */
	bool HasPower() const;

	UPROPERTY(VisibleAnywhere, Category = "LLK|Exit")
	TObjectPtr<UStaticMeshComponent> Curtain;

	/** Replicated as two floats rather than a struct; see `LLKStoreElevator`. */
	UPROPERTY(Replicated)
	bool bOpenRep = false;

	UPROPERTY(Replicated)
	float OpenFractionRep = 0.f;

private:
	LLKShutter::FLLKShutter Shutter;
	FVector ClosedCurtainLocation = FVector::ZeroVector;
};
