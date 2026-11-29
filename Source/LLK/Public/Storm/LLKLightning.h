// Lightning: the storm's hand on the building's power, and the one exception
// to "only the keeper's lantern joins the light field".
//
// **Skeleton, 2026-11-28, from Chris's answers.** Three rulings shape it:
//
//   1. "Lightning flashes DO make the player visible to enemies." That
//      amends the locked rule in `docs/FIXTURE-LIGHT-CONTRACT.md`, narrowly:
//      during a FLASH window, and only then, every registered keeper is a
//      detectability source. Not the surge, not the flicker, not the
//      brownout, and never a brightness source - a flash adds detectability
//      with intensity 0, so it cannot make a relic legible or give the
//      Warden a brightest position. `tests/light-authority.test.mjs` holds
//      both halves.
//   2. "WindowWalkers stay put in the dark between flashes." Nothing here
//      moves anything. A flash can wake one; the dark after it fails the
//      hold sense and `LLKWindowWalkerBrain` returns it to Still with a Hold
//      move, which `LLK.Lightning.WindowWalkerHoldsInTheDark` asserts.
//   3. Power states: dark, flash, surge, intermittent, brownout. A strike is
//      flash -> surge -> intermittent -> dark. A brownout is its own state.
//
// The pure part lives here so it can be tested with no world; the
// subsystem in `LLKLightningSubsystem.h` is the thin, ticking shell.

#pragma once

#include "CoreMinimal.h"
#include "LLKLightning.generated.h"

UENUM(BlueprintType)
enum class ELLKStormPowerState : uint8
{
	/** No storm on the wiring. The breaker alone decides every light. */
	Dark,
	/** The strike itself. The only state that makes keepers visible. */
	Flash,
	/** The wiring takes the strike: circuits come up at `SurgeDrive`. */
	Surge,
	/** The aftermath: circuits stutter on and off out of step. */
	Intermittent,
	/** Mains sag. Lit circuits run at `BrownoutDrive`; dead ones stay dead. */
	Brownout
};

USTRUCT(BlueprintType)
struct FLLKLightningRules
{
	GENERATED_BODY()

	/** The flash window. Also exactly how long keepers count as lit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LLK|Lightning", meta = (ClampMin = "0.01"))
	float FlashSeconds = 0.15f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LLK|Lightning", meta = (ClampMin = "0"))
	float SurgeSeconds = 1.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LLK|Lightning", meta = (ClampMin = "0"))
	float IntermittentSeconds = 6.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LLK|Lightning", meta = (ClampMin = "0"))
	float BrownoutSeconds = 12.f;

	/** Fraction of authored intensity a circuit reaches in the surge. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LLK|Lightning", meta = (ClampMin = "0", ClampMax = "1"))
	float SurgeDrive = 0.8f;

	/** Fraction a stuttering circuit reaches while it is on. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LLK|Lightning", meta = (ClampMin = "0", ClampMax = "1"))
	float IntermittentDrive = 0.45f;

	/** On/off rate of the stutter, per circuit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LLK|Lightning", meta = (ClampMin = "0.1"))
	float IntermittentHertz = 3.f;

	/** Fraction of each stutter cycle a circuit is on. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LLK|Lightning", meta = (ClampMin = "0", ClampMax = "1"))
	float IntermittentDuty = 0.35f;

	/** Fraction of authored intensity lit circuits hold in a brownout. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LLK|Lightning", meta = (ClampMin = "0", ClampMax = "1"))
	float BrownoutDrive = 0.35f;

	/**
	 * How marked a keeper is during the flash. 1 = as visible as a keeper
	 * holding an Open lantern. Chris's ruling is "visible", so 1 is the seed.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LLK|Lightning", meta = (ClampMin = "0", ClampMax = "1"))
	float FlashDetectability = 1.f;

	/**
	 * The flash source's radius around each keeper, cm. Large on purpose:
	 * the source sits on the keeper, so this only decides how much a second
	 * keeper nearby shares in it.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LLK|Lightning", meta = (ClampMin = "1"))
	float FlashRadiusCm = 1400.f;

	/** Candelas for lights tagged `LLK_StormFlash` during the flash. The opening's pulse is 180. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LLK|Lightning", meta = (ClampMin = "0"))
	float FlashLightIntensityCd = 180.f;

	/**
	 * Off by default: a skeleton that struck on its own would change every
	 * run before anybody tuned it. `LLK.Lightning.Auto 1` turns it on.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LLK|Lightning")
	bool bAutoStrikes = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LLK|Lightning", meta = (ClampMin = "1"))
	float MinSecondsBetweenStrikes = 25.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LLK|Lightning", meta = (ClampMin = "1"))
	float MaxSecondsBetweenStrikes = 70.f;
};

/** Where the storm is. Plain data, advanced by `LLKLightning::Advance`. */
USTRUCT(BlueprintType)
struct FLLKLightningClock
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "LLK|Lightning")
	ELLKStormPowerState State = ELLKStormPowerState::Dark;

	UPROPERTY(BlueprintReadOnly, Category = "LLK|Lightning")
	float SecondsInState = 0.f;

	/** Counts down in Dark when auto strikes are on. */
	UPROPERTY(BlueprintReadOnly, Category = "LLK|Lightning")
	float SecondsToNextStrike = 0.f;

	/** Strikes so far. Seeds the per-circuit stutter so each strike differs. */
	UPROPERTY(BlueprintReadOnly, Category = "LLK|Lightning")
	int32 Strikes = 0;
};

namespace LLKLightning
{
	/** Starts a strike from any state. A strike during a strike restarts the flash. */
	LLK_API FLLKLightningClock Strike(const FLLKLightningClock& Clock);

	/** Enters a brownout from any state. */
	LLK_API FLLKLightningClock Brownout(const FLLKLightningClock& Clock);

	/**
	 * Advances by one frame. Pure. `NextGap` is the gap to draw when an auto
	 * strike fires or the countdown is unset - passed in so the caller owns
	 * the randomness and a test owns the number.
	 */
	LLK_API FLLKLightningClock Advance(
		const FLLKLightningClock& Clock, float DeltaSeconds, const FLLKLightningRules& Rules, float NextGap);

	/** The one question perception asks. True only in Flash. */
	LLK_API bool IsFlashWindow(const FLLKLightningClock& Clock);

	/**
	 * A circuit's drive this frame, or a negative value for "not driven"
	 * (Dark: the breaker alone). `CircuitIndex` staggers the stutter so the
	 * circuits do not flicker in lockstep.
	 */
	LLK_API float CircuitDrive(const FLLKLightningClock& Clock, int32 CircuitIndex, const FLLKLightningRules& Rules);

	LLK_API const TCHAR* NameOf(ELLKStormPowerState State);
}
