// The customer service bell. You press it so a machine will come, and leave.
//
// Chris, 2026-11-29, describing a puzzle sequence:
//
// > *"u have to press a customer service button to lure a robot to you away
// > from its post."*
//
// **This is the half of hearing that was never built.** `LLKHearing` has
// modelled a noise as a position and a radius since the day it existed, and
// `ILLKNoiseSource` exists so that a thrown bottle, a breaker and a grinding
// fixture all have the same shape. Two things implement it and both are
// prices: the breaker announces you to the whole building, and pushing a
// fixture announces you locally. `FINDINGS-NOTHING-CAN-HEAR-THE-PLAYER.md`
// named the missing piece - a sound the player makes *on purpose, somewhere
// they are not* - and row 86's note has been carrying it as a promise since
// combat was removed: *"rung 2's reward becomes the noisemaker alone, which is
// a decoy rather than a weapon."*
//
// A bell screwed to a service desk is better than a thrown noisemaker, and
// the difference is the chapter: a carried decoy is an item you spend, while a
// fixed one is a place on the map that means something. It can be learned,
// planned around, and used again on the way back.
//
// **The machine does the rest already.** `LLKSweeperBrain` handles a heard
// noise at `LLKSweeperBrain.cpp:168` - *"Heard something, and did not see it.
// Go and look"* - by walking to the sound rather than to the player. Nothing
// in the brain changes for this. The button is one actor that makes a sound a
// listener was already asking about.
//
// **Repeatable, which the breaker deliberately is not.** The breaker is
// one-way because being able to put the lights back would let a player undo
// the price and keep the light. A lure has no such asymmetry: its cost is
// paid every time, in the thing arriving. What it needs instead is a
// cooldown, so that holding E is not a machine on a string.
//
// **A child can reach this one, and that is the design contrast.**
// `ALLKBreakerPanel::HandleHeightStuds` is authored at 4.5 studs precisely so
// a level author can mount it out of a nine-year-old's reach and make them
// find something to climb. A service bell sits on a counter for customers,
// and the shortest customer in the building is the player. The first thing in
// this chapter that is at a child's height on purpose should be the thing
// that calls a machine toward them.

#pragma once

#include "CoreMinimal.h"
#include "Enemies/LLKNoiseSource.h"
#include "GameFramework/Actor.h"
#include "World/LLKInteractable.h"

#include "LLKServiceButton.generated.h"

class UStaticMeshComponent;

/**
 * The ring and the wait, as a pure state machine.
 *
 * Out of the actor for the same reason `LLKElevator::CalledStop` and
 * `FLLKZoneOccupancy` are out of theirs: the rules worth getting wrong here
 * are about time, and time can be tested without a world, a pawn or an audio
 * device.
 */
namespace LLKServiceCall
{
	/** How far the bell carries, in studs.
	 *
	 * Between the two noises that already exist, on purpose. A shoved fixture
	 * is 16 - a local scrape - and the mains coming on is 70, the building
	 * itself waking. A call bell is neither: it is a deliberate announcement
	 * built to be heard by staff anywhere in the department and by nobody in
	 * the next one. 40 studs is 1,120 cm, which on the measured floor reaches
	 * across the sales floor's short axis and not along its length.
	 */
	inline constexpr float CallNoiseStuds = 40.f;

	/**
	 * How long it keeps sounding. Longer than one frame for the reason the
	 * breaker gives: *"a sound a listener has to be sampling on exactly the
	 * right tick is a sound that works by luck."*
	 */
	inline constexpr float RingSeconds = 3.f;

	/**
	 * The wait before it can ring again, measured from when the ringing
	 * stops. Long enough that a machine that started walking gets to arrive -
	 * a Sweeper at 168 cm/s crosses the bell's own 1,120 cm radius in 6.7 s -
	 * so a second press cannot cancel the consequence of the first.
	 */
	inline constexpr float CooldownSeconds = 8.f;

	/** Where the bell has got to. Carried between frames by the actor. */
	struct FLLKCall
	{
		/** Counts down while it is audible. */
		float RingingSeconds = 0.f;

		/** Counts down after that, while it refuses to ring. */
		float CooldownSeconds = 0.f;

		bool IsRinging() const { return RingingSeconds > 0.f; }
		bool IsReady() const { return RingingSeconds <= 0.f && CooldownSeconds <= 0.f; }
	};

	/** E went down. Returns true if that actually started a ring. */
	inline bool Press(FLLKCall& Call)
	{
		if (!Call.IsReady())
		{
			return false;
		}
		Call.RingingSeconds = RingSeconds;
		return true;
	}

	/**
	 * One frame of time.
	 *
	 * The cooldown starts when the ringing *finishes*, not when the press
	 * happens, so the two windows are consecutive rather than overlapping.
	 * Overlapping them would make the real cooldown eight seconds minus three,
	 * which is the sort of arithmetic nobody remembers doing.
	 */
	inline void Advance(FLLKCall& Call, const float DeltaSeconds)
	{
		if (DeltaSeconds <= 0.f)
		{
			return;
		}
		if (Call.RingingSeconds > 0.f)
		{
			Call.RingingSeconds -= DeltaSeconds;
			if (Call.RingingSeconds <= 0.f)
			{
				Call.RingingSeconds = 0.f;
				Call.CooldownSeconds = CooldownSeconds;
			}
			return;
		}
		if (Call.CooldownSeconds > 0.f)
		{
			Call.CooldownSeconds = FMath::Max(0.f, Call.CooldownSeconds - DeltaSeconds);
		}
	}
}

UCLASS()
class LLK_API ALLKServiceButton : public AActor, public ILLKInteractable,
	public ILLKNoiseSource
{
	GENERATED_BODY()

public:
	ALLKServiceButton();

	virtual void Tick(float DeltaSeconds) override;

	// ---- ILLKInteractable -------------------------------------------------

	virtual bool CanFocus(const APawn* Keeper) const override;
	virtual FText FocusVerb() const override;
	virtual void BeginInteract(APawn* Keeper) override;
	/** One press is one ring; there is nothing to hold. */
	virtual void EndInteract(APawn* Keeper) override {}

	// ---- ILLKNoiseSource --------------------------------------------------

	virtual bool GetCurrentNoise(LLKHearing::FLLKNoise& OutNoise) const override;

	UFUNCTION(BlueprintPure, Category = "LLK|Service")
	bool IsRinging() const { return Call.IsRinging(); }

	UFUNCTION(BlueprintPure, Category = "LLK|Service")
	bool IsReady() const { return Call.IsReady(); }

	/** Rang. Broadcast on the server on the frame a press takes. */
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FLLKServiceRang, FVector, Position);

	UPROPERTY(BlueprintAssignable, Category = "LLK|Service")
	FLLKServiceRang OnRang;

	/**
	 * How high the button sits, in studs. 3.5 is 98 cm - a service counter.
	 *
	 * See the header: this is the first thing in the chapter deliberately
	 * within a nine-year-old's reach, against the breaker's 4.5.
	 */
	UPROPERTY(EditAnywhere, Category = "LLK|Service", meta = (ClampMin = "0"))
	float ButtonHeightStuds = 3.5f;

	/** How close the keeper's eye must be, in cm. */
	UPROPERTY(EditAnywhere, Category = "LLK|Service", meta = (ClampMin = "0"))
	float ReachCm = 150.f;

	/** Cosine of the half-angle. 0.8 is about 37 degrees off centre. */
	UPROPERTY(EditAnywhere, Category = "LLK|Service",
		meta = (ClampMin = "-1", ClampMax = "1"))
	float MinAimDot = 0.8f;

	/** Where the keeper's hand goes. The focus point, not the actor origin. */
	UFUNCTION(BlueprintPure, Category = "LLK|Service")
	FVector GetButtonPoint() const;

protected:
	UPROPERTY(VisibleAnywhere, Category = "LLK|Service")
	TObjectPtr<UStaticMeshComponent> Body;

	virtual void GetLifetimeReplicatedProps(
		TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Replicated so a client can draw the prompt as unavailable. */
	UPROPERTY(Replicated)
	bool bRingingReplicated = false;

	LLKServiceCall::FLLKCall Call;
};
