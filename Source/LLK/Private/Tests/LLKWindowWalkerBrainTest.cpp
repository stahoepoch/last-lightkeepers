// What a WindowWalker decides. The second family to get a body.
//
// **Every assertion below is a sentence out of `data/enemies.json`**, which
// Chris approved on 2026-10-20 and which this suite exists to stop drifting:
//
//   behaviour    "Remain still until a nearby active lantern catches them,
//                 then walk directly after the light source."
//   counterplay  "Go dark and break sight; they do not navigate around a
//                 lost target."
//
// No world, no pawn, no navmesh and no asset - the brain is pure, so these
// run on a machine with no content at all.
//
// **The two rules that are different from the Sweeper's, and are the ones
// most likely to be "fixed" into agreement by somebody later:**
//
//   1. **Losing it stops it where it stands**, and clears the position it
//      had. The Sweeper walks to your last known spot on purpose; this
//      family is authored not to, and a retained position is exactly how
//      "does not navigate around a lost target" becomes one that does.
//   2. **Re-waking re-announces.** The Sweeper's brain test asserts the
//      opposite for the Sweeper and gives the reason - a free second every
//      time a keeper rounds a corner inflates the warning. Here a figure
//      that has gone still IS furniture again, so a silent second wake would
//      turn the authored counterplay into a trap.
//
// And the one that makes the telegraph worth having: **going dark inside the
// announcement cancels it.** A warning you cannot act on is an animation.

#include "Data/LLKEnemyDef.h"
#include "Enemies/LLKPerception.h"
#include "Enemies/LLKWindowWalkerBrain.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace LLKWindowWalkerBrainTestFixture
{
	/** `enemies.json`'s WindowWalkers row, so a retune moves the test. */
	FLLKEnemyDef WindowWalker()
	{
		FLLKEnemyDef Def;
		Def.Family = ELLKEnemyFamily::WindowWalkers;
		Def.FormerJob = TEXT("Department-store display mannequins");
		Def.MoveSpeed = 4.f;
		Def.AudioTelegraphSeconds = 1.f;
		Def.Health = 80.f;
		Def.WakeRange = 32.f;
		Def.SightRange = 36.f;
		Def.bWakeRequiresActiveLantern = true;
		return Def;
	}

	/** A positive notice through the Wake sense, as the pawn would build it. */
	FLLKNotice Reached()
	{
		FLLKNotice Notice;
		Notice.Sense = ELLKNoticeSense::Wake;
		Notice.Visibility = ELLKVisibility::Clear;
		Notice.bNoticed = true;
		return Notice;
	}

	/** Nothing reached: dark, too far, or a rack in the way. */
	FLLKNotice Missed()
	{
		return FLLKNotice();
	}

	/** Lit and close: both ranges reach. */
	FLLKWindowWalkerSenses Lit(const float Delta)
	{
		FLLKWindowWalkerSenses Senses;
		Senses.DeltaSeconds = Delta;
		Senses.Wake = Reached();
		Senses.Hold = Reached();
		Senses.LightPosition = FVector(400.f, 0.f, 0.f);
		return Senses;
	}

	/**
	 * Lit and awake, but stepped back past `wakeRange` and inside
	 * `sightRange`. The four studs between 32 and 36 exist for this frame.
	 */
	FLLKWindowWalkerSenses JustOutOfWake(const float Delta)
	{
		FLLKWindowWalkerSenses Senses = Lit(Delta);
		Senses.Wake = Missed();
		Senses.LightPosition = FVector(960.f, 0.f, 0.f);
		return Senses;
	}

	/** Dark, or out of sight entirely. Neither range reaches. */
	FLLKWindowWalkerSenses Dark(const float Delta)
	{
		FLLKWindowWalkerSenses Senses;
		Senses.DeltaSeconds = Delta;
		Senses.Wake = Missed();
		Senses.Hold = Missed();
		return Senses;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FLLKWindowWalkerBrainTest,
	"LLK.Enemies.WindowWalkerBrain",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FLLKWindowWalkerBrainTest::RunTest(const FString& Parameters)
{
	using namespace LLKWindowWalkerBrainTestFixture;

	const FLLKEnemyDef Def = LLKWindowWalkerBrainTestFixture::WindowWalker();

	// ---- 1. furniture, in the dark, forever -----------------------------
	{
		FLLKWindowWalkerMind Mind;
		const FLLKWindowWalkerStep Step =
			LLKWindowWalkerBrain::Advance(Mind, Dark(0.1f), Def);

		TestEqual(TEXT("an unlit WindowWalker is furniture"),
			LLKWindowWalkerBrain::NameOf(Step.Mind.State), TEXT("Still"));
		TestEqual(TEXT("and it does not move"),
			LLKWindowWalkerBrain::NameOf(Step.Move), TEXT("Hold"));
		TestFalse(TEXT("and it says nothing"), Step.bTelegraphStarted);
		TestFalse(TEXT("and it did not just give up, having never started"),
			Step.bStilled);
	}

	// ---- 2. the lantern wakes it, and it announces before it moves ------
	//
	// Row 16 as a build requirement: an enemy that has noticed you cannot be
	// moving toward you until it has finished saying so.
	{
		FLLKWindowWalkerMind Mind;
		const FLLKWindowWalkerStep Woken =
			LLKWindowWalkerBrain::Advance(Mind, Lit(0.1f), Def);

		TestEqual(TEXT("light wakes it"),
			LLKWindowWalkerBrain::NameOf(Woken.Mind.State), TEXT("Telegraph"));
		TestTrue(TEXT("and it announces on the frame it wakes"),
			Woken.bTelegraphStarted);
		TestEqual(TEXT("for the authored second"),
			Woken.Mind.TelegraphSecondsRemaining, 1.f);
		TestEqual(TEXT("and it has NOT moved yet"),
			LLKWindowWalkerBrain::NameOf(Woken.Move), TEXT("Hold"));

		// Half a second in: still announcing, still rooted.
		const FLLKWindowWalkerStep Half =
			LLKWindowWalkerBrain::Advance(Woken.Mind, Lit(0.5f), Def);
		TestEqual(TEXT("half a second in it is still announcing"),
			LLKWindowWalkerBrain::NameOf(Half.Mind.State), TEXT("Telegraph"));
		TestEqual(TEXT("and still rooted"),
			LLKWindowWalkerBrain::NameOf(Half.Move), TEXT("Hold"));
		TestFalse(TEXT("and does not announce a second time"),
			Half.bTelegraphStarted);

		// The second is up.
		const FLLKWindowWalkerStep Walking =
			LLKWindowWalkerBrain::Advance(Half.Mind, Lit(0.6f), Def);
		TestEqual(TEXT("then it walks"),
			LLKWindowWalkerBrain::NameOf(Walking.Mind.State), TEXT("Walk"));
		TestEqual(TEXT("directly at the light"),
			LLKWindowWalkerBrain::NameOf(Walking.Move), TEXT("Light"));
	}

	// ---- 3. going dark INSIDE the telegraph cancels it ------------------
	//
	// The telegraph is a warning you can act on, or it is an animation
	// played before something that was going to happen anyway.
	{
		FLLKWindowWalkerMind Mind;
		const FLLKWindowWalkerStep Woken =
			LLKWindowWalkerBrain::Advance(Mind, Lit(0.1f), Def);
		const FLLKWindowWalkerStep Hooded =
			LLKWindowWalkerBrain::Advance(Woken.Mind, Dark(0.1f), Def);

		TestEqual(TEXT("hooding the lantern mid-announcement stops it"),
			LLKWindowWalkerBrain::NameOf(Hooded.Mind.State), TEXT("Still"));
		TestEqual(TEXT("and it never took a step"),
			LLKWindowWalkerBrain::NameOf(Hooded.Move), TEXT("Hold"));
		TestTrue(TEXT("and the player is told the counterplay worked"),
			Hooded.bStilled);
	}

	// ---- 4. going dark while it walks stops it where it stands ----------
	//
	// *"They do not navigate around a lost target."* No Search, and nothing
	// remembered - this is the assertion that stops a Sweeper's behaviour
	// being copied into this family later.
	{
		FLLKWindowWalkerMind Mind;
		Mind.State = ELLKWindowWalkerState::Walk;
		Mind.LightPosition = FVector(400.f, 0.f, 0.f);

		const FLLKWindowWalkerStep Lost =
			LLKWindowWalkerBrain::Advance(Mind, Dark(0.1f), Def);

		TestEqual(TEXT("going dark stops it mid-stride"),
			LLKWindowWalkerBrain::NameOf(Lost.Mind.State), TEXT("Still"));
		TestEqual(TEXT("it does not walk to where you were"),
			LLKWindowWalkerBrain::NameOf(Lost.Move), TEXT("Hold"));
		TestEqual(TEXT("and it does not keep the position it was walking to"),
			Lost.Mind.LightPosition, FVector::ZeroVector);
		TestTrue(TEXT("and it tells the player it stopped"), Lost.bStilled);
	}

	// ---- 5. sightRange holds it where wakeRange would not wake it -------
	//
	// 32 to wake, 36 to hold. Backing off one metre must not shake it off,
	// and the gap is the only reason the row carries two numbers.
	{
		FLLKWindowWalkerMind Mind;
		Mind.State = ELLKWindowWalkerState::Walk;
		Mind.LightPosition = FVector(400.f, 0.f, 0.f);

		const FLLKWindowWalkerStep Held =
			LLKWindowWalkerBrain::Advance(Mind, JustOutOfWake(0.1f), Def);

		TestEqual(TEXT("past wakeRange but inside sightRange it keeps coming"),
			LLKWindowWalkerBrain::NameOf(Held.Mind.State), TEXT("Walk"));
		TestEqual(TEXT("still directly at the light"),
			LLKWindowWalkerBrain::NameOf(Held.Move), TEXT("Light"));
		TestEqual(TEXT("and it tracks the light rather than its old position"),
			Held.Mind.LightPosition, FVector(960.f, 0.f, 0.f));
	}

	// ---- 6. but that wider range does NOT wake furniture ----------------
	//
	// Otherwise the authored `wakeRange` of 32 is silently 36.
	{
		FLLKWindowWalkerMind Mind;
		const FLLKWindowWalkerStep Step =
			LLKWindowWalkerBrain::Advance(Mind, JustOutOfWake(0.1f), Def);

		TestEqual(TEXT("sightRange cannot wake a still figure"),
			LLKWindowWalkerBrain::NameOf(Step.Mind.State), TEXT("Still"));
		TestFalse(TEXT("and nothing was announced"), Step.bTelegraphStarted);
	}

	// ---- 7. waking again announces again --------------------------------
	//
	// The opposite of `LLKSweeperBrain`'s rule 2, on purpose. A figure that
	// went still is indistinguishable from the scenery, so its second wake
	// is a new event to the player and must not be silent.
	{
		FLLKWindowWalkerMind Mind;
		const FLLKWindowWalkerStep First =
			LLKWindowWalkerBrain::Advance(Mind, Lit(0.1f), Def);
		const FLLKWindowWalkerStep Gone =
			LLKWindowWalkerBrain::Advance(First.Mind, Dark(0.1f), Def);
		const FLLKWindowWalkerStep Again =
			LLKWindowWalkerBrain::Advance(Gone.Mind, Lit(0.1f), Def);

		TestEqual(TEXT("lighting it a second time wakes it again"),
			LLKWindowWalkerBrain::NameOf(Again.Mind.State), TEXT("Telegraph"));
		TestTrue(TEXT("and it announces again, because it was furniture again"),
			Again.bTelegraphStarted);
		TestEqual(TEXT("with the full authored second, not a remainder"),
			Again.Mind.TelegraphSecondsRemaining, 1.f);
	}

	// ---- 8. the move is only ever Hold or Light -------------------------
	//
	// There is no patrol point, no last-known and no stock bay in this
	// family's row, so there must be nowhere else it can be sent. Walking a
	// route would make it a Sweeper that happens to look like a mannequin.
	{
		FLLKWindowWalkerMind Mind;
		Mind.State = ELLKWindowWalkerState::Walk;

		const FLLKWindowWalkerStep Walking =
			LLKWindowWalkerBrain::Advance(Mind, Lit(0.1f), Def);
		TestTrue(TEXT("a walking figure is sent at the light and nowhere else"),
			Walking.Move == ELLKWindowWalkerMove::Light);

		const FLLKWindowWalkerStep Stopped =
			LLKWindowWalkerBrain::Advance(Mind, Dark(0.1f), Def);
		TestTrue(TEXT("and a stopped one is sent nowhere"),
			Stopped.Move == ELLKWindowWalkerMove::Hold);
	}

	// ---- 9. a row with no telegraph is wrong, and visibly wrong ---------
	//
	// `FLLKEnemyDef::AudioTelegraphSeconds` calls a zero a design bug. The
	// brain must not paper over it with an invented second - it steps
	// straight to Walk, which is wrong in a way somebody reports rather than
	// wrong in a way nobody can see.
	{
		FLLKEnemyDef Silent = Def;
		Silent.AudioTelegraphSeconds = 0.f;

		FLLKWindowWalkerMind Mind;
		const FLLKWindowWalkerStep Step =
			LLKWindowWalkerBrain::Advance(Mind, Lit(0.1f), Silent);

		TestEqual(TEXT("a row with no telegraph gives no warning at all"),
			LLKWindowWalkerBrain::NameOf(Step.Mind.State), TEXT("Walk"));
		TestEqual(TEXT("it walks on the frame it wakes"),
			LLKWindowWalkerBrain::NameOf(Step.Move), TEXT("Light"));
	}

	return true;
}

#endif
