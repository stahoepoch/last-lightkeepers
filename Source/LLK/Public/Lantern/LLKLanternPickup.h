#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LLKLanternPickup.generated.h"

class ALLKCharacter;
class UPointLightComponent;
class USceneComponent;
class UStaticMeshComponent;

/**
 * The one lantern, lying in the world until somebody takes it.
 *
 * **Why this exists.** The pawn has carried a lantern since it was first
 * written: switched off, but in hand from the first frame and toggleable
 * immediately. The story says the child starts without one and finds his
 * father's, so "having a lantern" had to become a thing that happens rather
 * than a thing that is true.
 *
 * **What this deliberately does NOT do.** It does not decide how it is
 * taken. There is no overlap volume, no prompt, no interactor focus type and
 * no auto-grant, because the pickup, grille and release interfaces are being
 * agreed between the runtime and the map before either side connects them -
 * and a speculative trigger written now is one that has to be removed later
 * by someone who does not know it was speculative. `GrantTo` is the whole
 * surface; something else calls it.
 *
 * It also takes no position on WHERE it sits. The opening is unsettled - the
 * lantern may end up on the lower entrance tile or on the upper landing -
 * and nothing in this class cares which.
 */
UCLASS()
class LLK_API ALLKLanternPickup : public AActor
{
	GENERATED_BODY()

public:
	ALLKLanternPickup();
	virtual void SetActorHiddenInGame(bool bNewHidden) override;

	/**
	 * Give this lantern to a keeper. Server only, and once only.
	 *
	 * Returns true if the keeper did not have a lantern and now does. False
	 * covers every other case - no authority, no keeper, no lantern
	 * component, already taken, or a keeper who already had one - and the
	 * caller is expected to read it rather than assume. A pickup that
	 * reports success it did not achieve is the failure this project has
	 * spent a day removing from three other scripts.
	 */
	UFUNCTION(BlueprintCallable, Category = "LLK|Lantern")
	bool GrantTo(ALLKCharacter* Keeper);

	/** True once somebody has taken it. */
	UFUNCTION(BlueprintPure, Category = "LLK|Lantern")
	bool IsTaken() const { return bTaken; }

	/**
	 * Where the lantern is reached for.
	 *
	 * The housing's bounds centre, not the actor origin. A lantern standing
	 * on a tile has its pivot at the tile, and a line traced to that point
	 * ends inside the floor - so an obstruction check aimed at the origin
	 * reports the floor blocking the lantern, every time, from everywhere.
	 * The wand lies flat rather than standing, which makes the gap smaller
	 * and the bug no less certain.
	 */
	UFUNCTION(BlueprintPure, Category = "LLK|Lantern")
	FVector GetInteractionPoint() const;

	/**
	 * Every pickup alive in this world.
	 *
	 * **A registry rather than a collision query, because the body is
	 * NoCollision on purpose** - a prop on the floor should not be something
	 * the player can get stuck on in a doorway. That decision makes it
	 * invisible to every overlap and hit trace, so the interactor cannot
	 * find it the way it finds a relic, and something has to know it exists.
	 *
	 * There is exactly one lantern in the game, so this list is one entry
	 * long and iterating it is free. Weak pointers, filtered by world, so a
	 * PIE session cannot see an editor-world actor.
	 *
	 * **Nothing here reads an actor label.** The opening's lantern is
	 * labelled `BSW_OPENING_LANTERN` for a human reading the outliner;
	 * gameplay finds it by class and registration, so renaming it in the
	 * editor breaks nothing.
	 */
	static TArray<ALLKLanternPickup*> GetLivePickups(const UWorld* World);

protected:
	/**
	 * The lantern as it lay before the wand was authored: a scaled, tipped
	 * cylinder. Kept because levels have it serialized with a non-uniform
	 * transform, and it is still the map anchor the wand parts hang from;
	 * shown only where the authored housing failed to load, so a missing
	 * mesh leaves a visible prop rather than an empty floor.
	 *
	 * Visual only, like everything on this actor - a pickup is a prop, not
	 * a light source, and it does not enter the gameplay light field.
	 * PickupGlow is the one exception and is argued for where it is built.
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LLK|Lantern")
	TObjectPtr<UStaticMeshComponent> Body;

	/**
	 * Replicated so a client cannot draw a lantern on the floor that the
	 * server knows is already in somebody's hand.
	 */
	UPROPERTY(ReplicatedUsing = OnRep_Taken)
	bool bTaken = false;

	UFUNCTION()
	void OnRep_Taken();

	virtual void GetLifetimeReplicatedProps(
		TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	void UpdatePickupPresentation();

	UPROPERTY(VisibleAnywhere, Category = "LLK|Lantern")
	TObjectPtr<USceneComponent> WandVisual;

	UPROPERTY(VisibleAnywhere, Category = "LLK|Lantern")
	TObjectPtr<UStaticMeshComponent> WandHousing;

	UPROPERTY(VisibleAnywhere, Category = "LLK|Lantern")
	TObjectPtr<UStaticMeshComponent> WandCell;

	UPROPERTY(VisibleAnywhere, Category = "LLK|Lantern")
	TObjectPtr<UStaticMeshComponent> WandBowl;

	/** A small cosmetic spill. Gameplay light comes from the held wand. */
	UPROPERTY(VisibleAnywhere, Category = "LLK|Lantern")
	TObjectPtr<UPointLightComponent> PickupGlow;

	/** Registered on BeginPlay, removed on EndPlay. Weak, so a destroyed
	 *  pickup cannot keep itself alive in here. */
	static TArray<TWeakObjectPtr<ALLKLanternPickup>> LivePickups;
};
