// What a WindowWalker decides. The second family to get a body.
//
// **`data/enemies.json`, approved 2026-10-20, in full:**
//
//   formerJob    "Department-store display mannequins"
//   behaviour    "Remain still until a nearby active lantern catches them,
//                 then walk directly after the light source."
//   counterplay  "Go dark and break sight; they do not navigate around a
//                 lost target."
//   health 80, moveSpeed 4, wakeRange 32, sightRange 36,
//   wakeRequiresActiveLantern true, audioTelegraphSeconds 1.0
//
// Three states and no fourth. Every line below is one of those sentences, and
// where a rule is not in that row it is not here either.
//
// **The thin half of `ALLKWindowWalker`**, the same split the Sweeper uses:
// the pawn measures, this concludes, and this has no world, no actor and no
// asset so it is tested with none of them.
//
// ---
//
// **Why there is no Search state.** *"They do not navigate around a lost
// target."* The Sweeper has a Search because losing a Sweeper has to cost
// something; losing a WindowWalker is the entire counterplay, and a figure
// that kept walking toward where you were would make going dark a delay
// rather than an answer. So it stops. Where it stands, mid-stride, which is
// also the most legible thing it could do: the player sees the exact moment
// their lantern stopped mattering.
//
// **Why it re-telegraphs, when the Sweeper deliberately does not.**
// `LLKSweeperBrain`'s rule 2 is that re-acquiring must not re-announce,
// because a free second every time a keeper rounds a corner inflates the
// warning to worthlessness. The opposite is true here, and for the same
// underlying reason. A WindowWalker that has lost you is **furniture again** -
// indistinguishable from the twenty-seven display forms standing around it -
// so a second wake really is a new event to the player, and a silent one
// would turn the authored counterplay into a trap. Row 16 wants the announce
// to mean "this is starting"; here it starts every time.
//
// **Why losing it during the telegraph works.** A keeper who hoods their
// lantern inside that one second never gets chased. That is the telegraph
// doing the job row 16 gives it - a warning you can act on - rather than a
// one-second animation before an inevitability.
//
// **Two ranges, one perception function.** `wakeRange` 32 wakes it;
// `sightRange` 36 holds it. The pawn gets both out of `LLKPerception::Notice`
// by asking twice, the second time with the family's own `SightRange` in the
// wake slot, rather than writing a second distance check here. The file
// header of `Enemies/LLKPerception.h` is explicit that six copies of a
// distance check is the failure this project is avoiding, and a seventh in a
// brain would be no better. **Both notices carry the lantern gate**, which is
// what makes *"go dark"* work at either range.

#pragma once

#include "CoreMinimal.h"
#include "Data/LLKEnemyDef.h"
#include "Enemies/LLKPerception.h"
#include "LLKWindowWalkerBrain.generated.h"

/** Where a WindowWalker has got to. Three, and the data authors all three. */
UENUM(BlueprintType)
enum class ELLKWindowWalkerState : uint8
{
	/**
	 * Furniture. *"Remain still."*
	 *
	 * Not "idle" and not "patrol": it is doing its last job, which row 47
	 * says every place in this building is still trying to do. A display
	 * mannequin's last job was to stand in the light and be looked at.
	 */
	Still,

	/** Row 16: announcing itself. It has woken and has not moved yet. */
	Telegraph,

	/** *"Walk directly after the light source."* */
	Walk
};

/** What the pawn should do this frame. */
UENUM(BlueprintType)
enum class ELLKWindowWalkerMove : uint8
{
	/** Stand still. Still, and the whole telegraph. */
	Hold,

	/**
	 * Straight at the light, as last measured.
	 *
	 * *Directly* is the authored word and it is load-bearing: this move is
	 * not a path request. See `ALLKWindowWalker::StepToward` for why that
	 * matters more in this project than it would in another one.
	 */
	Light
};

/** A WindowWalker's own state, carried between frames. */
USTRUCT(BlueprintType)
struct FLLKWindowWalkerMind
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "LLK|Enemies")
	ELLKWindowWalkerState State = ELLKWindowWalkerState::Still;

	/** Counts down during Telegraph, from `audioTelegraphSeconds`. */
	UPROPERTY(BlueprintReadOnly, Category = "LLK|Enemies")
	float TelegraphSecondsRemaining = 0.f;

	/**
	 * Where the light was when it was last held. Only meaningful awake.
	 *
	 * **Cleared the instant it returns to Still**, which is the difference
	 * between this and `FLLKSweeperMind::LastKnownKeeperPosition`. A Sweeper
	 * keeps that position precisely so it can go and look; this family is
	 * authored not to, and a retained position is how a "does not navigate
	 * around a lost target" quietly becomes one that does.
	 */
	UPROPERTY(BlueprintReadOnly, Category = "LLK|Enemies")
	FVector LightPosition = FVector::ZeroVector;
};

/** What the world looked like this frame. Measured by the pawn, concluded by nobody. */
struct FLLKWindowWalkerSenses
{
	float DeltaSeconds = 0.f;

	/**
	 * `LLKPerception::Notice` at `wakeRange`. The only thing that wakes it.
	 *
	 * Carries the `wakeRequiresActiveLantern` gate and the visibility trace,
	 * because it is the shared function and not a local test.
	 */
	FLLKNotice Wake;

	/**
	 * The same call at `sightRange`, which is the only thing that keeps it
	 * awake. Wider than `Wake` by four studs, so stepping back one metre does
	 * not shake it off - but still gated on light, so hooding the lantern
	 * does, at any distance.
	 */
	FLLKNotice Hold;

	/** Where the light is, as measured. Only read when a notice is positive. */
	FVector LightPosition = FVector::ZeroVector;
};

/** What the brain decided. */
struct FLLKWindowWalkerStep
{
	FLLKWindowWalkerMind Mind;

	ELLKWindowWalkerMove Move = ELLKWindowWalkerMove::Hold;

	/** Row 16: play the telegraph now. True on the frame it begins, never after. */
	bool bTelegraphStarted = false;

	/**
	 * It gave up this frame and became furniture again.
	 *
	 * Exists for the same reason `ALLKSweeper::OnStockInterrupted` does: this
	 * is the moment the player caused on purpose by going dark, and a
	 * mechanic whose result cannot be perceived is not a mechanic. The sound
	 * and the effect are Chris's (row 41); this is the hook.
	 */
	bool bStilled = false;
};

namespace LLKWindowWalkerBrain
{
	/**
	 * One frame. Pure: same inputs, same answer, no world touched.
	 *
	 * `Def` is read for `AudioTelegraphSeconds` only. The two ranges are
	 * already resolved into `Senses.Wake` and `Senses.Hold` by the pawn, so
	 * this function cannot disagree with `LLKPerception` about them.
	 */
	LLK_API FLLKWindowWalkerStep Advance(
		const FLLKWindowWalkerMind& Mind,
		const FLLKWindowWalkerSenses& Senses,
		const FLLKEnemyDef& Def);

	LLK_API const TCHAR* NameOf(ELLKWindowWalkerState State);
	LLK_API const TCHAR* NameOf(ELLKWindowWalkerMove Move);
}
