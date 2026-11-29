#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "World/LLKInteractable.h"

#include "LLKStoreElevator.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class APawn;

/**
 * Which stop a ride from here goes to. Free function on three positions,
 * with no actor, no pawn and no world in it, so the rule can be asserted
 * without PIE - the same reason `FLLKZoneOccupancy` is a plain struct.
 *
 * **This is where the re-entry bug lived.** It is a nearest-of-two test, so
 * a stop always offers the *other* stop, which is correct for a lift and was
 * catastrophic while arrival rode automatically.
 */
namespace LLKElevator
{
	LLK_API FVector CalledStop(const FVector& Keeper, const FVector& Lower,
		const FVector& Upper);
}

/**
 * A two-stop department-store elevator. Standing in the cab offers the
 * opposite stop; E rides it, after a short interrupt-proof travel beat. It is
 * intentionally a single-player chapter connector, not a fake static shaft.
 *
 * **It used to ride on contact, and that was the whole of a PIE bug.** Chris,
 * 2026-11-29, on the first walk of the dressed floor:
 *
 * > *"i also kept getting teleporting upstairs when i stepped on a black
 * > square there."*
 *
 * The black square is this actor's `CabVisual` - an engine cube scaled flat,
 * wearing the default material - and `OnComponentBeginOverlap` fired the ride
 * the instant a pawn entered a 190 x 190 cm trigger that spans the floor it
 * stands on. There was no call, no doors and no way to decline: entering
 * was riding. Worse, each stop lands inside the trigger of the actor at that
 * floor, so arriving re-fired the ride and the player ping-ponged.
 *
 * So the ride is now an interaction. Standing in the cab makes it *focusable*
 * and nothing else; the prompt says so and E does it. That kills the
 * re-entry loop by construction, because arriving in a trigger offers a ride
 * rather than taking one.
 */
UCLASS()
class LLK_API ALLKStoreElevator : public AActor, public ILLKInteractable
{
	GENERATED_BODY()

public:
	ALLKStoreElevator();
	virtual void BeginPlay() override;

	// ---- ILLKInteractable -----------------------------------------------
	/**
	 * Standing in the cab, and that alone.
	 *
	 * No aim test, unlike the pushable and the grille. A lift's control is at
	 * waist height on a wall this greybox does not have, and requiring a
	 * nine-year-old to look down at a floor plate to leave a floor would be a
	 * worse rule than the one being replaced.
	 */
	virtual bool CanFocus(const APawn* Keeper) const override;
	virtual FText FocusVerb() const override;
	virtual void BeginInteract(APawn* Keeper) override;
	/** A ride is one-shot; the release has nothing to stop. */
	virtual void EndInteract(APawn* Keeper) override {}

	UFUNCTION(BlueprintPure, Category = "LLK|Elevator")
	bool IsTravelling() const { return bTravelling; }

	UFUNCTION(BlueprintPure, Category = "LLK|Elevator")
	FVector GetLowerStop() const { return LowerStop; }

	UFUNCTION(BlueprintPure, Category = "LLK|Elevator")
	FVector GetUpperStop() const { return UpperStop; }

	/** Which stop E would take you to from here. Public so a test can assert it. */
	UFUNCTION(BlueprintPure, Category = "LLK|Elevator")
	FVector GetCalledStop(const APawn* Keeper) const;

private:
	void CompleteTravel();
	bool CanUse(const APawn* Pawn) const;

	UPROPERTY(VisibleAnywhere, Category = "LLK|Elevator")
	TObjectPtr<UBoxComponent> CabTrigger;

	/** A second instance is placed at the other floor; both call the same stops. */

	UPROPERTY(VisibleAnywhere, Category = "LLK|Elevator")
	TObjectPtr<UStaticMeshComponent> CabVisual;

	UPROPERTY(EditInstanceOnly, Category = "LLK|Elevator")
	FVector LowerStop = FVector(0.f, 0.f, 0.f);

	UPROPERTY(EditInstanceOnly, Category = "LLK|Elevator")
	FVector UpperStop = FVector(0.f, 0.f, 660.f);

	UPROPERTY(EditInstanceOnly, Category = "LLK|Elevator", meta = (ClampMin = "0.1"))
	float TravelSeconds = 2.5f;

	UPROPERTY(Replicated)
	bool bTravelling = false;

	TWeakObjectPtr<APawn> Passenger;
	FVector PendingStop = FVector::ZeroVector;
	FTimerHandle TravelTimer;
};
