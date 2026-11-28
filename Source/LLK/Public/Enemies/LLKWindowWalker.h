// A WindowWalker with a body. The second of six families to get one.
//
// Chris, 2026-11-28, after the apparel floor was dressed with twenty-seven
// display forms: *"Build the WindowWalker"*.
//
// **It wears the same mesh as the scenery, and that is the design.**
// `SM_BSW_Juniors_DisplayA` is the master standing at twenty-seven aisle ends
// in Boswell's after `a25649d`. This pawn uses it unaltered, so a player
// cannot tell by looking which figures are furniture and which are waiting.
// `docs/FEAR-AND-LIGHT.md` section 1 calls the missing ingredient the
// *predictable* threat - the one you cause, and can therefore learn and
// avoid - and the whole of this class is row 5 given a body: **light reveals
// value and attracts danger.** You find out which is which by lighting it.
//
// **The thin half of `LLKWindowWalkerBrain`**: it measures, it moves, and it
// concludes nothing, the same split `ALLKSweeper` uses.
//
// ---
//
// **It does not use the navmesh, and that is worth more here than
// elsewhere.** The authored behaviour is *"walk **directly** after the light
// source"* and *"they do not navigate around a lost target"*, so a path
// request would be wrong on its own terms. It is also the reason this family
// was the one to build first: every map-saving tool in this project destroys
// the opening map's navigation (X11), which has cost three rebuilds this
// week, and a `ALLKSweeper` on a stripped map is inert while this pawn is
// unaffected. See
// `docs/FINDINGS-MOVING-THE-MACHINE-CANNOT-FIX-SIXTY-FIVE-SECONDS.md` for the
// other half of that argument: the Sweeper needs 65.3 s to cross the store
// and a figure already standing in the room needs none.
//
// **What it does NOT do, deliberately: touch you.**
//
// `enemies.json` gives this family health, two ranges, a speed, a lantern
// gate and a telegraph. It gives it **no contact range, no damage, no
// knockdown and no cooldown** - `data/lantern.json`'s `sweeperContact` block
// is authored for Sweepers by name, and row 55 keeps all four of those values
// Chris's. So a WindowWalker that reaches you arrives, and stands there.
//
// That is a real gap and it is left open rather than filled, because
// `AGENTS.md` is explicit that a locked row, a data field and an existing C++
// class are not a ratification, and `ULLKEnemyRosterSubsystem`'s header
// argues the general case: *"an enemy running on invented radii is worse than
// an enemy that does not spawn."* Inventing a contact rule here would teach
// the player a lantern lesson the data does not contain. **The next value
// this family needs is Chris's.**

#pragma once

#include "CoreMinimal.h"
#include "Data/LLKEnemyDef.h"
#include "Enemies/LLKWindowWalkerBrain.h"
#include "GameFramework/Character.h"
#include "LLKWindowWalker.generated.h"

class ULLKVitalsComponent;
class UStaticMesh;
class UStaticMeshComponent;

/**
 * Row 16's cue, for whatever plays it.
 *
 * Fires on the frame the telegraph begins, on the server. The sound is
 * `Content/` and Chris's alone (row 41), so this is the seam that waits for
 * it - matching `FLLKSweeperTelegraph` exactly, so there is one pattern
 * rather than two.
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FLLKWindowWalkerCue, FVector, Position);

UCLASS(Blueprintable)
class LLK_API ALLKWindowWalker : public ACharacter
{
	GENERATED_BODY()

public:
	ALLKWindowWalker();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION(BlueprintPure, Category = "LLK|Enemies")
	ELLKWindowWalkerState GetState() const { return Mind.State; }

	UFUNCTION(BlueprintPure, Category = "LLK|Enemies")
	const FLLKWindowWalkerMind& GetMind() const { return Mind; }

	/** The keeper it has woken for, or null. Server-side truth. */
	UFUNCTION(BlueprintPure, Category = "LLK|Enemies")
	ULLKVitalsComponent* GetTarget() const { return Target; }

	/** It woke and is announcing itself. */
	UPROPERTY(BlueprintAssignable, Category = "LLK|Enemies")
	FLLKWindowWalkerCue OnTelegraph;

	/**
	 * It lost the light and became furniture again, mid-stride.
	 *
	 * **The important one.** This is the moment the player caused on purpose
	 * by hooding their lantern, and without a cue they cannot tell that the
	 * counterplay worked - the same argument `ALLKSweeper::OnStockInterrupted`
	 * makes for itself.
	 */
	UPROPERTY(BlueprintAssignable, Category = "LLK|Enemies")
	FLLKWindowWalkerCue OnStilled;

#if WITH_DEV_AUTOMATION_TESTS
	void SetMindForTest(const FLLKWindowWalkerMind& InMind) { Mind = InMind; }
	void SetDefForTest(const FLLKEnemyDef& InDef) { Def = InDef; bHasDef = true; }
#endif

protected:
	/** Measures the world into `FLLKWindowWalkerSenses`. Concludes nothing. */
	FLLKWindowWalkerSenses Observe(float DeltaSeconds);

	/** The nearest keeper still in the run, and how far in studs. */
	ULLKVitalsComponent* FindNearestKeeper(float& OutDistanceStuds) const;

	/** Acts on the brain's verdict. The only function that moves this pawn. */
	void Act(const FLLKWindowWalkerStep& Step);

	/**
	 * Walks straight at a world position. No path, by design.
	 *
	 * See the file header: *directly* is the authored word. This also means
	 * a WindowWalker can be stopped by a rack it cannot walk round, which is
	 * a counterplay the floor plan provides for free and the authored
	 * `counterplay` field already names - *"break sight"*.
	 */
	void StepToward(const FVector& Destination);

	bool HasEnemyAuthority() const;

	/** `enemies.json`'s WindowWalkers row, resolved once from the roster. */
	FLLKEnemyDef Def;

	bool bHasDef = false;

	FLLKWindowWalkerMind Mind;

	/**
	 * The display form's own master, so this is indistinguishable from the
	 * scenery until it moves.
	 *
	 * Soft, and resolved in `BeginPlay`: a `Content/` asset is Chris's (row
	 * 41) and a hard constructor reference would make this class fail to
	 * load in a checkout that does not have it. Unresolved leaves an
	 * invisible but working pawn, and says so once.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "LLK|Presentation")
	TSoftObjectPtr<UStaticMesh> FormMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(
		TEXT("/Game/LLK/Boswells/Fixtures/SM_BSW_Juniors_DisplayA.SM_BSW_Juniors_DisplayA")));

	UPROPERTY(VisibleAnywhere, Category = "LLK|Presentation")
	TObjectPtr<UStaticMeshComponent> Form;

	UPROPERTY()
	TObjectPtr<ULLKVitalsComponent> Target;

	/** Said once rather than every frame. */
	bool bWarnedAboutNoDef = false;

	bool bWarnedAboutNoForm = false;
};
