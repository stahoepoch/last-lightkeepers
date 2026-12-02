// The keeper. M1.1.
//
// **Row 44 is LOCKED: first person is not a camera setting here.** There is
// no third-person boom on this class and none is kept working. The lantern,
// hands, carry states, tools and the downed crawl are all first-person
// systems, and the saving that buys is no full-body player animation in the
// first slice beyond what co-op players see of each other.
//
// **Server-authoritative from the first commit**, because `docs/ROADMAP.md`
// lists "replication retrofitted late" as a named risk with an owner. Sprint
// is a replicated server decision, never a client-set speed. Crouch uses
// ACharacter's own replicated crouch rather than a second mechanism beside it.
//
// **Gameplay does not depend on Content.** This class still runs from a
// capsule, camera and declared fallback speeds if an optional presentation
// asset is absent. The temporary keeper mesh is a co-op visual only; losing
// it must never prevent a playable build or change a lantern calculation.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputActionValue.h"
#include "Data/LLKDataTypes.h"
#include "Characters/LLKVitalsComponent.h"
#include "Data/LLKLanternData.h"
#include "Data/LLKLootRulesData.h"
#include "Enemies/LLKNoiseSource.h"
#include "LLKCharacter.generated.h"

class UCameraComponent;
class USceneComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class ULLKClimbComponent;
class UMaterialInstanceDynamic;
class ULLKLanternComponent;
class ULLKLanternLightComponent;
class ULLKInteractorComponent;
class ULLKVitalsComponent;
class UInputAction;
class UInputMappingContext;
enum class ELLKLanternChangeReason : uint8;

/**
 * One tongue of the lamp's flame, and the pose it was authored at.
 *
 * **The authored pose has to be kept, because the sway is absolute.** 2026-12-01.
 * A flame's lean is recomputed every frame from a noise function, not nudged
 * from wherever it ended up last frame: an incremental sway accumulates its own
 * rounding, and a flame that drifts out of its chimney over ten minutes is a
 * bug nobody finds in a playtest and everybody sees in a capture. So the
 * component's own transform is never read back - this is the pose the part
 * table declared, and every frame is built from it.
 *
 * `PhaseOffset` is what makes four nested cones a flame rather than a
 * telescope. Give them the same phase and they lean in lockstep, which is a
 * solid object tipping; give them different ones and the silhouette changes.
 */
USTRUCT()
struct FLLKFlameTongue
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Piece = nullptr;

	/** Centimetres, relative to the lantern bob, as the part table declared. */
	UPROPERTY()
	FVector CentreCm = FVector::ZeroVector;

	/** Authored size in centimetres. The Z is the full height of the cone. */
	UPROPERTY()
	FVector SizeCm = FVector::OneVector;

	UPROPERTY()
	float PhaseOffset = 0.f;
};

/**
 * The actions the keeper needs, and the context that maps keys to them.
 *
 * One struct rather than five loose pointers so that "do we have input?" is a
 * single question with a single answer. A half-bound keeper - move but no
 * look, say - is worse than an unbound one, because it looks like a physics
 * bug rather than a missing asset.
 */
USTRUCT()
struct FLLKInputBindings
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<UInputMappingContext> Context = nullptr;

	UPROPERTY()
	TObjectPtr<UInputAction> Move = nullptr;

	UPROPERTY()
	TObjectPtr<UInputAction> Look = nullptr;

	UPROPERTY()
	TObjectPtr<UInputAction> Sprint = nullptr;

	UPROPERTY()
	TObjectPtr<UInputAction> CrouchToggle = nullptr;

	UPROPERTY()
	TObjectPtr<UInputAction> Jump = nullptr;

	UPROPERTY()
	TObjectPtr<UInputAction> LanternToggle = nullptr;

	UPROPERTY()
	TObjectPtr<UInputAction> Interact = nullptr;

	bool IsComplete() const
	{
		return Context != nullptr && Move != nullptr && Look != nullptr
			&& Sprint != nullptr && CrouchToggle != nullptr && Jump != nullptr
			&& LanternToggle != nullptr && Interact != nullptr;
	}
};

/** Where the keeper's input bindings came from. Mirrors ELLKDataSource. */
UENUM(BlueprintType)
enum class ELLKInputSource : uint8
{
	/** Nothing resolved yet. */
	Unresolved,
	/** Real Input Action assets from `Content/`. These always win. */
	MappingContextAsset,
	/** Built in code because the assets do not exist yet. A stopgap, by design. */
	TransientFallback
};

UCLASS()
class LLK_API ALLKCharacter : public ACharacter, public ILLKNoiseSource
{
	GENERATED_BODY()

public:
	ALLKCharacter();

	virtual void Tick(float DeltaSeconds) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// ---------------------------------------------------------------- intent
	// M1.6 (Enhanced Input, Codex's row) binds to these. They are the seam
	// between "a key was pressed" and "the server decided", and they are
	// deliberately not Input Actions themselves - nothing here is bound to a
	// key, so the binding scheme can be rebuilt without touching movement.

	/** Axis: X forward/back, Y right/left, each -1..1. */
	void MoveInput(const FVector2D& Axis);

	/** Axis: X yaw, Y pitch, in degrees for this frame. */
	void LookInput(const FVector2D& Axis);

	/** Asks to sprint. The server decides; the client never sets its own speed. */
	UFUNCTION(BlueprintCallable, Category = "LLK|Movement")
	void SetSprinting(bool bWantsToSprint);

	/** Asks to crouch. Routes to ACharacter's replicated crouch. */
	UFUNCTION(BlueprintCallable, Category = "LLK|Movement")
	void SetCrouching(bool bWantsToCrouch);

	UFUNCTION(BlueprintPure, Category = "LLK|Movement")
	bool IsSprinting() const { return bSprinting; }

	/** Which path the speeds came from. Read this in tests rather than trusting a log line. */
	UFUNCTION(BlueprintPure, Category = "LLK|Movement")
	ELLKDataSource GetSpeedSource() const { return SpeedSource; }

	/** Walk speed in cm/s, after the stud conversion. */
	UFUNCTION(BlueprintPure, Category = "LLK|Movement")
	float GetWalkSpeed() const { return WalkSpeedCms; }

	UFUNCTION(BlueprintPure, Category = "LLK|Movement")
	float GetSprintSpeed() const { return SprintSpeedCms; }

	/**
	 * What carrying a haul costs this keeper, as a multiplier on every speed.
	 *
	 * 1.0 empty-handed. The rule is `LLKBurden`'s and the points are the
	 * interactor's relic count; this is the seam, so a readout and the
	 * movement path cannot disagree about how slow a keeper is.
	 */
	UFUNCTION(BlueprintPure, Category = "LLK|Movement")
	float GetBurdenMultiplier() const;

	/** The authored burden rules this pawn resolved, for a readout to explain. */
	const FLLKBurdenRules& GetBurdenRules() const { return BurdenRules; }

	/**
	 * A Sweeper clipped the keeper's feet. Server-authoritative; a repeat
	 * contact restarts the window rather than stacking.
	 *
	 * **It costs distance and tempo, never input.** No camera lock, no input
	 * suppression, nothing to wait out - a control removal the player cannot
	 * act through is a knockdown with a shorter timer, and the knockdown is
	 * already the authored consequence of three landed contacts. This is the
	 * cost of the first two.
	 */
	void ApplyStumble();

	UFUNCTION(BlueprintPure, Category = "LLK|Movement")
	bool IsStumbling() const { return bStumbling; }

	/** Third Sweeper contact: a short automatic get-up, not a revive state. */
	void ApplyFall();

	UFUNCTION(BlueprintPure, Category = "LLK|Movement")
	bool IsFallen() const { return bFallen; }

	/**
	 * The stumble's speed scale, composing with burden rather than replacing
	 * it: a burdened keeper who is clipped pays both, which is the same
	 * argument that applies burden to every speed.
	 */
	UFUNCTION(BlueprintPure, Category = "LLK|Movement")
	float GetStumbleMultiplier() const;

	/** Launch speed in cm/s, after the stud conversion. */
	UFUNCTION(BlueprintPure, Category = "LLK|Movement")
	float GetJumpVelocity() const;

	/**
	 * Apex height in cm, from the jump speed and gravity actually applied.
	 *
	 * Published because it is the number with design meaning: row 63 needs a
	 * counter to be un-jumpable, and `LLK.Movement.JumpWeight` asserts that
	 * against this rather than against the two inputs separately.
	 */
	UFUNCTION(BlueprintPure, Category = "LLK|Movement")
	float GetJumpApexCm() const;

	/** Seconds from launch to landing on flat ground. The float, measured. */
	UFUNCTION(BlueprintPure, Category = "LLK|Movement")
	float GetJumpAirtimeSeconds() const;

	/** Which path the input bindings came from. Assets win; the fallback announces itself. */
	UFUNCTION(BlueprintPure, Category = "LLK|Input")
	ELLKInputSource GetInputSource() const { return InputSource; }

	UFUNCTION(BlueprintPure, Category = "LLK|Lantern")
	ULLKLanternComponent* GetLantern() const { return Lantern; }

	/** What the keeper is looking at and whether they can take it. The HUD reads this. */
	UFUNCTION(BlueprintPure, Category = "LLK|Interact")
	ULLKInteractorComponent* GetInteractor() const { return Interactor; }

	/** Standing or on the floor. M2.1. */
	UFUNCTION(BlueprintPure, Category = "LLK|Vitals")
	ULLKVitalsComponent* GetVitals() const { return Vitals; }

	UFUNCTION(BlueprintPure, Category = "LLK|Vitals")
	bool IsDowned() const;

	/**
	 * Console commands, so knockdown can be tested before M2.2 exists.
	 *
	 * `LLKDown` and `LLKUp` from the console. There is no way back up until
	 * M2.2 lands the revive, and a state you can enter and not leave is
	 * untestable by hand - which for a feature whose whole proof is "a human
	 * looked at it" would mean shipping it unlooked-at.
	 *
	 * Server-routed like everything else: the exec runs on the client that
	 * typed it and asks, so these cannot be used to stand up in a co-op game
	 * where the server disagrees.
	 */
	UFUNCTION(Exec)
	void LLKDown();

	UFUNCTION(Exec)
	void LLKUp();

	/**
	 * Builds the stopgap bindings in code: WASD, mouse look, shift, ctrl.
	 *
	 * **This exists so the keeper can be walked before anyone authors a
	 * `.uasset`**, because `Content/` is Chris's alone (row 41) and M1.6's
	 * real Input Actions are not made yet. `UInputAction` and
	 * `UInputMappingContext` are plain `UDataAsset` subclasses, so nothing
	 * about Enhanced Input requires them to come off disk.
	 *
	 * Static and outer-parameterised so a test can build the table and
	 * inspect it without a world, a pawn or a running game.
	 */
	static FLLKInputBindings BuildTransientBindings(UObject* Outer);

protected:
	/**
	 * The generated asset built from `data/lantern.json` by M0.5's writer.
	 *
	 * Defaults to the importer's output path. A soft pointer that resolves to
	 * nothing simply fails, so a clean clone with no `Content/Data/` still
	 * runs - it just announces the fallback. That is strictly better than
	 * leaving this unset, which was the original shape: the assets existed on
	 * disk and nothing pointed at them, so the game ran on declared fallbacks
	 * that happened to match while reporting that it had read no data.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "LLK|Data")
	TSoftObjectPtr<ULLKLanternData> LanternData =
		TSoftObjectPtr<ULLKLanternData>(FSoftObjectPath(TEXT("/Game/Data/DA_Lantern.DA_Lantern")));

	// The fallbacks, in STUDS, matching `data/lantern.json` at the time of
	// writing. They are duplicated values and that is a real cost, so they
	// are declared rather than hidden: GetSpeedSource() reports when they are
	// in use, and the log says so at BeginPlay. A copy nobody can detect is
	// the problem; a copy that announces itself is a fallback.
	// Halved 2026-11-04 with the retune, from 16/23/9. These lagged the
	// authored values by one commit - `7426625` edited
	// `FallbackStumbleMultiplier` in this same file and left these three
	// declaring the old scale - and because `DA_Lantern` has not been
	// regenerated yet, this IS the live path. So the loud warning beside them
	// was confidently naming 448/644/252 as the declared fallback at the same
	// moment nothing in the project intended those numbers any more. A
	// fallback that announces itself is only better than a hidden copy while
	// what it announces is true. The 2026-11-21 child-scale trial changes walk
	// to 5 and crouch to 3; sprint remains 12.5 to preserve the escape margin.
	UPROPERTY(EditDefaultsOnly, Category = "LLK|Data", meta = (ClampMin = "0"))
	float FallbackWalkStuds = 5.f;

	UPROPERTY(EditDefaultsOnly, Category = "LLK|Data", meta = (ClampMin = "0"))
	// 12.5 since 2026-11-04: Chris asked for a faster escape sprint. The
	// 2026-11-21 slower walk widens that gear change again for a feel trial.
	float FallbackSprintStuds = 12.5f;

	UPROPERTY(EditDefaultsOnly, Category = "LLK|Data", meta = (ClampMin = "0"))
	float FallbackCrouchStuds = 3.f;

	/**
	 * Jump launch speed in STUDS/s, and the gravity it falls under.
	 *
	 * **Chris, 2026-10-29, playing the harness: "the jump feels like gravity
	 * is a little light, i float a little much."** He is right, and two
	 * things were compounding. Unreal's defaults are `JumpZVelocity` 420 with
	 * `GravityScale` 1 against -980 gravity, which is a 90cm apex and 0.86
	 * seconds of airtime. The keeper was then walking at 448cm/s rather than
	 * Unreal's default 600, so less ground passed per second of air. The
	 * current trial is slower still; apex and airtime below remain the physical
	 * jump calculation, while the travel feel needs another play pass.
	 *
	 * **The arithmetic, so these can be argued with rather than guessed at.**
	 * Apex is `v^2 / (2 * 980 * G)` and airtime is `2v / (980 * G)`. At 13.2
	 * studs/s (369.6cm/s) and G 1.25 that is a **56cm apex over 0.60s**,
	 * against the stock 90cm over 0.86s.
	 *
	 * **These are Codex's numbers, not mine, and his were better.** He
	 * proposed `JumpZVelocity` 370 with `GravityScale` 1.25; I had reached
	 * 392 at 1.6, which is a 49cm apex over 0.50s. Both clear the row 63 bar
	 * below, but his warning was the right one - *"without turning jumps into
	 * tiny hops"* - and mine was heading that way. A smaller departure from
	 * stock is also the safer first move when the thing being tuned is feel,
	 * and the difference between 0.50s and 0.60s is for Chris to judge by
	 * playing rather than for either of us to argue about. 13.2 studs is 369.6
	 * cm/s: his 370, expressed in the unit row 61 requires, and within half a
	 * centimetre per second of it.
	 *
	 * **And it protects row 63, which matters more than the feel.** A 90cm
	 * apex clears a 90cm counter, so the stock jump already did the vault's
	 * job - and a vault you do not need is not "desperate and physical", it
	 * is a slower way to do something you could already do. At 49cm a counter
	 * has to be mantled. The traversal work now has a reason to exist, and
	 * that was true before anybody noticed the floating.
	 *
	 * **These are not in `data/` yet and should be.** `Tools/` is Codex's
	 * lane, and a new key in `lantern.json` needs his importer validator to
	 * know about it or the data suite fails on an unrecognised key. Requested
	 * in `NOTES-FOR-CODEX.md`; declared here until then, and deliberately not
	 * added to `FLLKMovementRules` - a reflected field the generated asset
	 * has no value for would resolve to zero and beat this fallback, which is
	 * exactly the stale-asset bug that cost an evening earlier today.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "LLK|Movement", meta = (ClampMin = "0"))
	float JumpStuds = 13.2f;

	UPROPERTY(EditDefaultsOnly, Category = "LLK|Movement", meta = (ClampMin = "0.1"))
	float GravityScale = 1.25f;

	UFUNCTION(Server, Reliable)
	void ServerSetSprinting(bool bWantsToSprint);

	UFUNCTION(Server, Reliable)
	void ServerSetDownedForDebug(bool bDown);

	/** Re-applies speed and un-sprints when the keeper goes down or gets up. */
	UFUNCTION()
	void OnDownedChanged(bool bIsDowned, ELLKDownedReason Reason);

	UFUNCTION()
	void OnRep_Sprinting();

	/** Resolves speeds from the asset or the fallbacks, then applies them. */
	void ResolveSpeeds();

	/** Pushes the current speed to the movement component. Server and clients. */
	void ApplyMovementSpeed();

	/** Clears the stumble and re-applies the speed. Server-side, on a timer. */
	void EndStumble();

	/** Clears the short Sweeper fall and returns control. */
	void EndFall();

	UFUNCTION()
	void OnRep_Stumbling();

	UFUNCTION()
	void OnRep_Fallen();

	/**
	 * The stumble's two numbers, declared here rather than authored in
	 * `data/lantern.json` because they are **Chris's to set and he has not
	 * set them**. Declared rather than hidden, for the reason the speed
	 * fallbacks above give: a copy nobody can detect is the problem; a copy
	 * that announces itself is a fallback. They move to
	 * `sweeperContact` the moment he has a feel for them.
	 *
	 * Both are reasoned against numbers that *are* authored, not chosen:
	 *
	 * - **0.7** is a 30% cost, against burden's `maxSpeedPenalty` of 0.12.
	 *   Being clipped by a maintenance machine should read as worse than
	 *   carrying a full haul, and two and a half times is enough to feel
	 *   without being a stop.
	 * - **1.0 s** sits under the authored `contactCooldownSeconds` of 1.5, and
	 *   that bound is the load-bearing half. A stumble that outlasts the
	 *   cooldown would be re-applied before it expired, so repeated contact
	 *   would become a permanent slow that nothing in the code says is
	 *   permanent. Under the cooldown, each contact is a separate, visible
	 *   cost. The 16-stud example was the October harness, not the current
	 *   5-stud child-scale walk.
	 */
	/**
	 * **0.70, and the floor under it is a hard constraint, not a preference.**
	 *
	 * Chris, 2026-11-02, overruling a 0.55 that went too far: **sprint must
	 * always work.** That is consistent with what he asked for at the start -
	 * *"we should be able to escape it"* - and with `data/lantern.json`,
	 * which says sprint costs nothing on purpose: *"Movement is a readability
	 * and route-choice tool, not a stamina minigame. Sprint gets you to an
	 * exit or away from a Sweeper."*
	 *
	 * **Raised from 0.65 to 0.70 on 2026-11-04, because 0.65 was below the
	 * real floor and the rule was being enforced against the wrong number.**
	 *
	 * This comment used to say the floor was `392 / 644 = 0.6087`, the
	 * Sweeper's speed over the keeper's sprint. That is the floor for an
	 * **empty-handed** keeper, and an empty-handed keeper is not who this
	 * rule exists to protect. The two penalties COMPOUND - see
	 * `LLKCharacter.cpp:572`, where the burden multiplier and this one are
	 * multiplied together and the product applied to sprint - so the state
	 * that decides the rule is stumbled **and** carrying, and the floor is
	 *
	 *     Sweeper / (sprint x minBurdenMultiplier)
	 *
	 * At the old speeds that was `392 / (644 x 0.88) = 0.692`, and 0.65 sat
	 * **beneath** it: a keeper stumbled while carrying three relics sprinted
	 * at 368 cm/s against the Sweeper's 392 and was run down with no
	 * recourse, in precisely the state the game is about. Nobody met it
	 * because nobody had ever carried a relic to the dock.
	 *
	 * At 0.70, against the 2026-11-21 trial's 140 walk / 350 sprint / 84
	 * crouch and the Sweeper's 168:
	 *
	 *   - a stumbled **walk** is 98, losing 70 cm/s. Walking it off fails.
	 *   - a stumbled **sprint** is 245, gaining 77 cm/s.
	 *   - a stumbled sprint **carrying three relics** is 215.6, gaining 47.6.
	 *     This is the row that matters, and it is the row that used to be
	 *     negative.
	 *
	 * The floor is now `168 / (350 x 0.88) = 0.545`, cleared by 0.155. Check
	 * that number when tuning, not the unburdened one; `tests/movement.test.mjs`
	 * asserts it in the worst state so authoring past it fails the suite
	 * rather than a playtest.
	 *
	 * **What the stumble costs now:** 30% of 140 cm/s for 1.2 s is 50.4 cm
	 * of unopposed walk travel. Against the Sweeper, a stumbled walker loses
	 * 84 cm over that interval. Player feel still needs a walk-through.
	 *
	 * That is not fixable here. The multiplier is floor-bound by the
	 * invariant above, so **duration is the only free lever** - and it is
	 * bounded in turn by the contact-recovery window, since a stumble
	 * outlasting recovery becomes a permanent slow. Restoring the old 188 cm
	 * of unopposed walk travel at this gait would take about 4.5s, beyond the
	 * live 2.5s recovery. Recovery lives in
	 * `LLKSweeperBrain.cpp` and is Codex's; the two numbers have to move
	 * together or not at all. See `docs/PROPOSAL-MOVEMENT-RETUNE.md`.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "LLK|Data", meta = (ClampMin = "0", ClampMax = "1"))
	float FallbackStumbleMultiplier = 0.70f;

	/**
	 * 1.2s, still safely under the 1.5s contact cooldown.
	 *
	 * That bound is the load-bearing half and it is unchanged: a stumble
	 * outlasting the cooldown would be re-applied before expiring, and
	 * repeated contact would become a permanent slow nothing in the code
	 * calls permanent. 0.3s of full speed between contacts is the recovery
	 * window, and it is what keeps this a cost rather than a spiral.
	 *
	 * The duration is doing the work the multiplier is no longer allowed to:
	 * with escape guaranteed, length is how a contact costs ground.
	 *
	 * **Corrected 2026-11-04: the 1.5s above is the authored value and it
	 * governs nothing.** `LLKSweeperBrain.cpp:390` sets
	 * `ContactRecoverySecondsRemaining` from `FallbackPatrolDwellSeconds`
	 * (`:61`, **2.5s**), so the live window is 2.5s and the "0.3s of full
	 * speed between contacts" is really 1.3s. The bound is still satisfied -
	 * 1.2 < 2.5 - so nothing here is unsafe, but it is satisfied by accident
	 * rather than by the number this comment cites. Left at 1.2 deliberately:
	 * raising it is the lever for the ground the retune cost (see the
	 * multiplier above), and it cannot move until recovery is settled, which
	 * is Codex's.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "LLK|Data", meta = (ClampMin = "0"))
	float FallbackStumbleSeconds = 1.2f;

	/** Replicated so an owning client's movement agrees with the server's. */
	UPROPERTY(ReplicatedUsing = OnRep_Stumbling)
	bool bStumbling = false;

	FTimerHandle StumbleTimer;

	/** A fall is deliberately brief: the Sweeper leaves before the keeper stands. */
	UPROPERTY(EditDefaultsOnly, Category = "LLK|Data", meta = (ClampMin = "0"))
	float FallbackFallSeconds = 2.f;

	UPROPERTY(ReplicatedUsing = OnRep_Fallen)
	bool bFallen = false;

	FTimerHandle FallTimer;

	UPROPERTY(VisibleAnywhere, Category = "LLK|Camera")
	TObjectPtr<UCameraComponent> FirstPersonCamera;

	/** Stable hand-space origin shared by the rendered lantern and game light field. */
	UPROPERTY(VisibleAnywhere, Category = "LLK|Lantern")
	TObjectPtr<USceneComponent> LanternAnchor;

	/**
	 * Co-op-only presentation anchor, mounted on the keeper mesh's right palm.
	 * It intentionally never feeds the gameplay light field: animation and mesh
	 * replacement are presentation concerns, while LanternAnchor remains the
	 * stable source for interaction and perception.
	 */
	UPROPERTY(VisibleAnywhere, Category = "LLK|Lantern")
	TObjectPtr<USceneComponent> RemoteLanternAnchor;

	/**
	 * The node the whole carried lamp swings on. Cosmetic, and only cosmetic.
	 *
	 * **Added 2026-12-01 because the bulb used to swing without the lamp.**
	 * `ULLKLanternLightComponent` applies its sway to itself, and every mesh
	 * part hung off `LanternAnchor` instead - so walking slid the light out
	 * of its own glass chamber while the glass stayed nailed to the screen.
	 * Glass, cage, handle, core glow and the spot now all parent here, and
	 * the light component is told to write its offset to this node, so the
	 * instrument moves as one object.
	 *
	 * `LanternAnchor` above remains the only thing gameplay reads, which is
	 * now enforced by name rather than by attachment order: the light is
	 * handed that anchor through `SetGameplayAnchor`.
	 */
	UPROPERTY(VisibleAnywhere, Category = "LLK|Lantern")
	TObjectPtr<USceneComponent> LanternSway;

	UPROPERTY(VisibleAnywhere, Category = "LLK|Lantern")
	TObjectPtr<USceneComponent> RemoteLanternSway;

	/**
	 * The walk bob. One node per writer, which is why there are two of them.
	 *
	 * The step cycle used to be written onto each mesh part's own relative
	 * location, six `SetRelativeLocation` calls a frame, and the light was
	 * not one of the six - so the lamp bobbed as the keeper walked and its
	 * light held perfectly still. Now the bob moves this node and everything
	 * below it, light included, so the pool on the floor rises and falls with
	 * the step.
	 *
	 * It is a separate node from `LanternSway` because the feel filter owns
	 * that one. Two writers adding offsets to the same relative location
	 * overwrite each other every frame, and the loser is whichever ticked
	 * first - a bug that would present as an intermittently dead bob.
	 */
	UPROPERTY(VisibleAnywhere, Category = "LLK|Lantern")
	TObjectPtr<USceneComponent> LanternBob;

	UPROPERTY(VisibleAnywhere, Category = "LLK|Lantern")
	TObjectPtr<USceneComponent> RemoteLanternBob;

	/**
	 * The segments of the glass chamber, bottom to top.
	 *
	 * Kept apart from the rest of the assembly because these are the only
	 * pieces that are not just shape: they carry the core material, and so
	 * they are what the flicker is driven through. Five of them rather than
	 * one because the gradient a flame makes inside a chimney had to be built
	 * out of geometry - see `EmissiveScale` in the part table for why a
	 * shader could not do it in this build.
	 */
	UPROPERTY(VisibleAnywhere, Category = "LLK|Lantern")
	TArray<TObjectPtr<UStaticMeshComponent>> LanternGlass;

	UPROPERTY(VisibleAnywhere, Category = "LLK|Lantern")
	TArray<TObjectPtr<UStaticMeshComponent>> RemoteLanternGlass;

	/**
	 * How bright each segment burns relative to the authored value.
	 *
	 * Derived from the part table at construction, never restated. One array
	 * indexes either lamp, because both are built from the same table in the
	 * same order.
	 */
	UPROPERTY(VisibleAnywhere, Category = "LLK|Lantern")
	TArray<float> LanternGlassScales;

	/**
	 * Every piece of the carried lamp, in the order it was built.
	 *
	 * **One inventory, not two.** This used to be twelve named component
	 * pointers plus a hand-written list of the same twelve inside
	 * `OnLanternPossessionChanged`. A part added to the assembly and not to
	 * that list would stay visible in the hand of a boy who has not picked up
	 * a lantern yet, and nothing anywhere would say so. The list is now built
	 * where the parts are, so it cannot fall behind them.
	 *
	 * Presentation only. Not one of these may reach the gameplay light field:
	 * see `LanternAnchor`.
	 */
	UPROPERTY(VisibleAnywhere, Category = "LLK|Lantern")
	TArray<TObjectPtr<UStaticMeshComponent>> LanternParts;

	/** The same lamp again, on the keeper mesh's palm, for everyone else. */
	UPROPERTY(VisibleAnywhere, Category = "LLK|Lantern")
	TArray<TObjectPtr<UStaticMeshComponent>> RemoteLanternParts;

	/**
	 * Show or hide the whole carried instrument.
	 *
	 * The boy starts without a lantern, so the silhouette cannot be drawn in
	 * his hand before he picks one up. Bound to the lantern component's
	 * possession delegate rather than checked per frame: possession changes
	 * about twice a run.
	 */
	UFUNCTION()
	void OnLanternPossessionChanged(bool bHasLantern);

	/** Cosmetic near-field glow only. It is never exposed to the gameplay light field. */
	UPROPERTY(VisibleAnywhere, Category = "LLK|Lantern")
	TObjectPtr<UPointLightComponent> LanternCoreGlow;

	UPROPERTY(VisibleAnywhere, Category = "LLK|Lantern")
	TObjectPtr<UPointLightComponent> RemoteLanternCoreGlow;

	/**
	 * Purely visual elapsed time for the local held instrument. The gameplay
	 * light remains rooted at LanternAnchor, so this may never feed sight,
	 * relic inspection, or enemy perception.
	 */
	float LanternPresentationSeconds = 0.f;

	/**
	 * The core glow's authored brightness, captured so the sputter can scale
	 * it with the spot and the two read as one bulb. Cosmetic.
	 */
	float LanternCoreGlowBaseCd = 40.f;

	/** Copies the spot's warm colour and this frame's sputter onto both core glows. */
	void MatchCoreGlowToLantern();

	/**
	 * The glass chamber's own emissive, so the lamp dims when its light does.
	 *
	 * **The flicker used to stop at the glass.** `MatchCoreGlowToLantern`
	 * scaled the spot and the fill light with the sputter and the chamber the
	 * light supposedly comes from held a constant brightness through all of
	 * it - a bulb that does not dim while its own beam does, which reads as a
	 * texture rather than as a flame. `MI_LLK_LanternCore_Working` exposes one
	 * scalar, `CoreEmissive`; these are the dynamic instances that let it be
	 * driven per frame. Cosmetic: nothing reads them back.
	 */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> LanternGlassMaterials;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> RemoteLanternGlassMaterials;

	/** The authored `CoreEmissive` the sputter scales. Read from the instance at BeginPlay. */
	float LanternCoreEmissiveBase = 1.f;

	/**
	 * The parts of the lamp that are flame rather than lamp, and so move.
	 *
	 * **The still was the trap.** The lamp got a hot core and a colour that
	 * cools as it dips on 2026-12-01, and in a frame it looked like a flame.
	 * In motion it was four rigid cones changing brightness in unison, which
	 * is a bulb behind orange glass - and shape is most of how a flame is
	 * recognised. A candle is identifiable across a dark room with no colour
	 * information at all, from the way the tongue moves.
	 *
	 * Built from the part table, like the gradient above, so a flame part
	 * added without a phase cannot end up in a list that says it moves.
	 * Cosmetic: these are static meshes on the bob, and `LanternAnchor` - the
	 * only position the light field reads - is upstream of all of it.
	 */
	UPROPERTY(VisibleAnywhere, Category = "LLK|Lantern")
	TArray<FLLKFlameTongue> LanternFlame;

	UPROPERTY(VisibleAnywhere, Category = "LLK|Lantern")
	TArray<FLLKFlameTongue> RemoteLanternFlame;

	/**
	 * Leans and stretches every tongue of the flame for this frame.
	 *
	 * Called from the same place the brightness and the colour are driven, so
	 * the three cannot run on different frames and disagree about how deep the
	 * dip is.
	 */
	void MoveFlame(float SputterScaleThisFrame, float Depth);

	/**
	 * Three futuristic housings, built beside the current lamp so one can be
	 * chosen by looking at it. `llk.Lantern.Form 1|2|3`; 0 is the lamp.
	 *
	 * **Temporary, and deliberately additive.** `docs/THE-LANTERN.md`
	 * specifies a sealed-cell inspection lantern and the assembly above it is
	 * a hurricane oil lamp, which is wrong by fiction - but deleting the only
	 * lamp that currently works, before knowing what replaces it, would leave
	 * the keeper holding nothing. Two of these three get deleted the moment
	 * Chris picks one; the winner replaces the lamp.
	 */
	UPROPERTY(VisibleAnywhere, Category = "LLK|Lantern")
	TArray<TObjectPtr<UStaticMeshComponent>> LanternMockParts;

	/** Which housing each mock part belongs to, parallel to the array above. */
	UPROPERTY(VisibleAnywhere, Category = "LLK|Lantern")
	TArray<int32> LanternMockForms;

	/** Which dial state each mock part belongs to, or -1 for all of them. */
	UPROPERTY(VisibleAnywhere, Category = "LLK|Lantern")
	TArray<int32> LanternMockIris;

	UPROPERTY(VisibleAnywhere, Category = "LLK|Lantern")
	TArray<TObjectPtr<UStaticMeshComponent>> LanternMockGlass;

	UPROPERTY(VisibleAnywhere, Category = "LLK|Lantern")
	TArray<float> LanternMockGlassScales;

	/**
	 * Shows the selected housing and hides the others.
	 *
	 * Possession is remembered rather than re-asked, because the form can
	 * change on any frame and the answer to "is he carrying one" arrives on a
	 * delegate that fires about twice a run.
	 */
	void ApplyLanternForm(bool bForce);

	/** Whether the keeper is carrying a lantern at all. See `ApplyLanternForm`. */
	bool bCarryingLantern = false;

	/** The form last applied, so a per-frame check costs one integer compare. */
	int32 AppliedLanternForm = -1;

	/** The iris opening last applied, for the same reason. */
	int32 AppliedLanternIris = -1;

	/** The display pose last applied, in degrees of yaw. */
	float AppliedLanternPose = 0.f;

	/**
	 * The node the mocked housings hang from.
	 *
	 * Its own node rather than `LanternBob`, so `llk.Lantern.Pose` can turn a
	 * wand across the view for a still without turning the light that lives
	 * on the bob - and nowhere near `LanternAnchor`, which is the only
	 * position the light field reads.
	 */
	UPROPERTY(VisibleAnywhere, Category = "LLK|Lantern")
	TObjectPtr<USceneComponent> LanternMockRoot;

	/**
	 * The order's mark, projected through the lantern by `llk.Lantern.Sigil`.
	 *
	 * A light function material: Unreal multiplies the light by it per pixel
	 * in the light's own projected space, which is what a patterned aperture
	 * plate does to a beam. Built by `Tools/make_lantern_sigil.py` from
	 * `assets/art/lantern-sigil.png`. Null is a legal state and means the
	 * lantern throws a plain pool.
	 */
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> LanternSigil;

	/** Whether the mark is currently on the light, so it is written only on change. */
	bool bSigilApplied = false;

	// ---- crouch camera (2026-11-28) ---------------------------------------
	//
	// The camera is a child of the capsule, so a crouch used to carry the
	// STANDING offset down with the shrunken capsule and put the eye 20 cm
	// above the crouched body. It now snaps to
	// `KeeperCrouchedCameraRelativeZCm` and back. A snap, not an ease:
	// LanternAnchor, the gameplay light position, hangs off this camera.
	virtual void OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;
	virtual void OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;

	// ---- exposure (2026-11-28) --------------------------------------------
	//
	// Chris: bounded, slow auto-exposure for gameplay - the eyes adjusting -
	// while the screenshot and measurement tooling keeps the pinned values.
	// The map's unbound PostProcessVolume still pins min = max (0.5 legacy
	// luminance, `Tools/lock_boswells_exposure.py`); this camera override
	// sits on top of it and widens that to a bounded band. Console variable
	// `llk.Exposure.Pinned 1` turns the override off and hands the frame
	// back to the map's pin, which is what `Tools/shoot_map.ps1` sets.
	//
	// **Legacy luminance, not EV100**: `ExtendDefaultLuminanceRange=0` in
	// DefaultEngine.ini.
	//
	// **The band is derived from the map's pin at runtime, not typed here.**
	// Until 2026-11-30 these were two absolute numbers whose own comment said
	// they were "one stop either side of the map's 0.5 pin" - a sentence, and
	// nothing else, holding them to it. The pin then moved to 1.0 and these
	// did not, which would have let the camera open a stop BRIGHTER than the
	// value it exists to bracket, silently. `ApplyExposurePolicy` now reads
	// the unbound pinned volume and brackets whatever it finds.

	/**
	 * How far the eye may adapt DOWN toward light, in stops. It never adapts up.
	 *
	 * **One-sided since 2026-11-30, and that is the fix for "still bright".**
	 * This was "either side", which put the band's bright end a stop below
	 * the pin - at 0.5, the exact legacy luminance this whole pass existed to
	 * get rid of. A dark room clamps to that end, so the pin never reached
	 * the player and the dark rendered at the old value no matter what the
	 * map said.
	 *
	 * The pin is now the floor: the dark renders at the number chosen for it,
	 * and only a LIT scene may pull the exposure further down. That is the
	 * honest asymmetry too - bright rooms make you squint, dark ones do not
	 * grant night vision.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "LLK|Exposure", meta = (ClampMin = "0"))
	float ExposureStopsDarker = 2.0f;

	/**
	 * Declared fallback: brightest the eye may adapt UP to when no pin is found.
	 *
	 * Used only when the level carries no unbound volume with min == max -
	 * a test map, or a map that has not been through
	 * `Tools/fix_boswells_dark_store.py`. The log line says which source won,
	 * the same way the lantern's does, because a copy nobody can detect is
	 * the problem and a copy that announces itself is a fallback.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "LLK|Exposure", meta = (ClampMin = "0.01"))
	float ExposureMinBrightness = 0.5f;

	/** Declared fallback: darkest the eye may adapt DOWN to. See above. */
	UPROPERTY(EditDefaultsOnly, Category = "LLK|Exposure", meta = (ClampMin = "0.01"))
	float ExposureMaxBrightness = 2.0f;

	/** Adaptation toward brighter scenes, in stops per second. Quicker, like a pupil closing. */
	UPROPERTY(EditDefaultsOnly, Category = "LLK|Exposure", meta = (ClampMin = "0.01"))
	float ExposureSpeedUp = 1.5f;

	/** Adaptation toward darker scenes, in stops per second. Slow, like eyes getting used to the dark. */
	UPROPERTY(EditDefaultsOnly, Category = "LLK|Exposure", meta = (ClampMin = "0.01"))
	float ExposureSpeedDown = 0.35f;

	/** Writes the bounded band onto the camera, or clears it when pinned. Local only. */
	void ApplyExposurePolicy();

	/** The `llk.Exposure.Pinned` value last applied, so Tick only reapplies on change. */
	int32 AppliedExposurePinned = -1;

	/** The `llk.Exposure.Offset` value last applied, for the same reason. NaN-safe sentinel. */
	float AppliedExposureOffsetStops = -999.f;

public:
	/**
	 * What the keeper sounds like right now. `ILLKNoiseSource`.
	 *
	 * **The keeper is a noise source like everything else, and that replaced
	 * a special case.** `ALLKSweeper::Observe` used to compute the keeper's
	 * noise itself from their velocity, beside a loop that asked every
	 * `ILLKNoiseSource` actor in the world. Two code paths for one question,
	 * and the climb fell straight down the gap between them: a mantle moves
	 * the capsule directly, so velocity reads zero, and the component that
	 * knew the real answer was a *component* - invisible to a loop that casts
	 * actors. `LLK.World.ClimbChain` caught it, which is what it is for.
	 *
	 * So there is one path now. This returns the loudest thing the keeper is
	 * doing, and `Observe` just iterates sources.
	 */
	virtual bool GetCurrentNoise(LLKHearing::FLLKNoise& OutNoise) const override;

protected:
	/**
	 * The mantle. Tried before a jump, so one key covers both.
	 *
	 * Its own component because it owns its own state and its own tick, the
	 * same argument `ULLKInteractorComponent` makes - this class already
	 * carries movement, sprint, crouch, burden, stumble, the lantern and the
	 * input fallback.
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LLK|Climb")
	TObjectPtr<ULLKClimbComponent> Climb;

	/**
	 * The keeper's lantern state. M1.2 owns on/off and owns no light.
	 */
	UPROPERTY(VisibleAnywhere, Category = "LLK|Lantern")
	TObjectPtr<ULLKLanternComponent> Lantern;

	/**
	 * M1.3's placeholder light, which only listens.
	 *
	 * The real lantern - mesh, materials, the sound of it striking - is M1.3
	 * proper and Chris's (`Content/` is his, row 41). This is a code-built
	 * spot light so that the keeper's light can be seen and the subscription
	 * shape can be proven before any of that exists, which is exactly what
	 * M1.3's proof line asks for. It is attached to the camera, not the
	 * capsule: a first-person keeper's light comes from where they are
	 * looking, and row 44 makes the camera the head.
	 */
	UPROPERTY(VisibleAnywhere, Category = "LLK|Lantern")
	TObjectPtr<ULLKLanternLightComponent> LanternLight;

	/** Matches cosmetic core glow to the replicated lantern state. */
	UFUNCTION()
	void OnLanternVisualStateChanged(bool bIsOn, ELLKLanternChangeReason Reason);

	/**
	 * Resolves what the keeper is looking at, once, for everyone.
	 *
	 * On the character rather than in the HUD because the prompt and the take
	 * key have to agree about which object they mean. Two searches disagree
	 * the moment two relics are nearly equidistant, and then the game takes
	 * something the player was not looking at.
	 */
	UPROPERTY(VisibleAnywhere, Category = "LLK|Interact")
	TObjectPtr<ULLKInteractorComponent> Interactor;

	/**
	 * Standing or contained. Row 47's machines put people on the floor rather
	 * than killing them, so this is the keeper's whole condition - there is no
	 * health here and no death.
	 */
	UPROPERTY(VisibleAnywhere, Category = "LLK|Vitals")
	TObjectPtr<ULLKVitalsComponent> Vitals;

	/**
	 * The real Input Action assets, pointed at the paths M1.6 authors.
	 *
	 * **Pointed rather than left unset, on Codex's handoff for `98ff8b2`.**
	 * The paths below are exactly what his editor validator enforces, and a
	 * soft pointer that resolves to nothing simply fails - so until Chris
	 * creates them in `/Game/Input` these all resolve null, the set is
	 * incomplete, and the transient code bindings carry on exactly as before.
	 * The moment the assets exist the real rebindable and gamepad route
	 * activates with no code change, which is the point of doing this now
	 * rather than on the day.
	 *
	 * **All SIX must resolve or none are used.** A partial set falls back
	 * wholesale rather than mixing two sources, because a keeper with
	 * authored movement and a code-bound lantern is a keeper whose rebinding
	 * screen lies about one key. The count moved from five to six when the
	 * lantern was added; `IsComplete()` is what enforces it.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "LLK|Input")
	TSoftObjectPtr<UInputMappingContext> MappingContextAsset =
		TSoftObjectPtr<UInputMappingContext>(FSoftObjectPath(TEXT("/Game/Input/IMC_LLK.IMC_LLK")));

	UPROPERTY(EditDefaultsOnly, Category = "LLK|Input")
	TSoftObjectPtr<UInputAction> MoveActionAsset =
		TSoftObjectPtr<UInputAction>(FSoftObjectPath(TEXT("/Game/Input/IA_LLK_Move.IA_LLK_Move")));

	UPROPERTY(EditDefaultsOnly, Category = "LLK|Input")
	TSoftObjectPtr<UInputAction> LookActionAsset =
		TSoftObjectPtr<UInputAction>(FSoftObjectPath(TEXT("/Game/Input/IA_LLK_Look.IA_LLK_Look")));

	UPROPERTY(EditDefaultsOnly, Category = "LLK|Input")
	TSoftObjectPtr<UInputAction> SprintActionAsset =
		TSoftObjectPtr<UInputAction>(FSoftObjectPath(TEXT("/Game/Input/IA_LLK_Sprint.IA_LLK_Sprint")));

	UPROPERTY(EditDefaultsOnly, Category = "LLK|Input")
	TSoftObjectPtr<UInputAction> CrouchActionAsset =
		TSoftObjectPtr<UInputAction>(FSoftObjectPath(TEXT("/Game/Input/IA_LLK_Crouch.IA_LLK_Crouch")));

	UPROPERTY(EditDefaultsOnly, Category = "LLK|Input")
	TSoftObjectPtr<UInputAction> JumpActionAsset =
		TSoftObjectPtr<UInputAction>(FSoftObjectPath(TEXT("/Game/Input/IA_LLK_Jump.IA_LLK_Jump")));

	UPROPERTY(EditDefaultsOnly, Category = "LLK|Input")
	TSoftObjectPtr<UInputAction> LanternActionAsset =
		TSoftObjectPtr<UInputAction>(FSoftObjectPath(TEXT("/Game/Input/IA_LLK_Lantern.IA_LLK_Lantern")));

	/**
	 * **A SEVENTH action, which the authored contract does not know about yet.**
	 *
	 * Codex's validator in `98ff8b2` enforces six: Move, Look, Sprint, Crouch,
	 * Jump, Lantern. Interact makes seven, and his validator and the assets in
	 * `/Game/Input` both need the extra entry. Until they have it this path
	 * resolves null, the set is incomplete, and the whole scheme falls back to
	 * the transient bindings - which is the existing all-or-nothing rule
	 * working as intended rather than a new problem.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "LLK|Input")
	TSoftObjectPtr<UInputAction> InteractActionAsset =
		TSoftObjectPtr<UInputAction>(FSoftObjectPath(TEXT("/Game/Input/IA_LLK_Interact.IA_LLK_Interact")));

	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void PawnClientRestart() override;

	/** Picks the asset path if it is complete, the code path otherwise. */
	void ResolveInputBindings();

	/** Pushes the resolved context into the local player's input subsystem. */
	void ApplyMappingContext();

	void OnMoveInput(const FInputActionValue& Value);
	void OnLookInput(const FInputActionValue& Value);
	void OnSprintStarted();
	void OnSprintStopped();
	void OnCrouchStarted();
	void OnCrouchStopped();
	void OnJumpStarted();
	void OnJumpStopped();
	void OnLanternToggled();
	void OnLanternDial(const FInputActionValue& Value);
	void OnInteract();
	void OnInteractReleased();

	UPROPERTY()
	FLLKInputBindings ActiveBindings;

	/**
	 * The brightness dial's action and its own mapping context, kept OUT of
	 * `FLLKInputBindings` on purpose. That struct is all-or-nothing, and a
	 * new required member would make every authored asset set "incomplete"
	 * and silently drop the player onto the transient fallback. So the dial
	 * is a second, transient context added on top of whichever set resolved:
	 * mouse wheel, plus Q (dimmer) and R (brighter) for a trackpad.
	 */
	UPROPERTY()
	TObjectPtr<UInputAction> LanternDialAction;

	UPROPERTY()
	TObjectPtr<UInputMappingContext> LanternDialContext;

	/** Builds the dial's transient action and context. Static so a test can read it. */
	static void BuildLanternDialBindings(UObject* Outer, TObjectPtr<UInputAction>& OutAction,
		TObjectPtr<UInputMappingContext>& OutContext);

	UPROPERTY(VisibleInstanceOnly, Category = "LLK|Input")
	ELLKInputSource InputSource = ELLKInputSource::Unresolved;

	UPROPERTY(ReplicatedUsing = OnRep_Sprinting)
	bool bSprinting = false;

	UPROPERTY(VisibleInstanceOnly, Category = "LLK|Movement")
	ELLKDataSource SpeedSource = ELLKDataSource::Unresolved;

	float WalkSpeedCms = 0.f;
	float SprintSpeedCms = 0.f;
	float CrouchSpeedCms = 0.f;

	/**
	 * `loot.json`'s `burden` block, resolved once beside the speeds.
	 *
	 * Read here rather than in the interactor because this is where a speed
	 * is decided, and row 55 keeps the values Chris's: 0.04 per relic to a cap
	 * of 0.12, which is his playtest call that *"ordinary loot must not make a
	 * raid feel sluggish."*
	 */
	FLLKBurdenRules BurdenRules;

	UPROPERTY(EditDefaultsOnly, Category = "LLK|Movement")
	TSoftObjectPtr<ULLKLootRulesData> LootRules =
		TSoftObjectPtr<ULLKLootRulesData>(FSoftObjectPath(TEXT("/Game/Data/DA_LootRules.DA_LootRules")));

	/** Re-applies the speeds when the haul changes. Bound to the interactor. */
	UFUNCTION()
	void OnCarriedCountChanged(int32 CarriedCount);
};
