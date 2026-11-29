// A machine runs on light, and the ways that can go wrong are all about time.
//
// Chris, 2026-11-29: *"the lightning turns them on, and they can see keep
// moving on a charge for a little bit after the lightning... seeing your light
// charges them."*
//
// `LLKCharge` is a reservoir measured in seconds of running time. These are
// the failures that would make it read as broken rather than as dangerous:
//
//   1. **Flicker.** A machine sitting exactly at its wake threshold while a
//      keeper stands still, switching on and off every frame. The guard is
//      hysteresis: it starts at `WakeSeconds` and stops only at empty.
//   2. **Dying on the frame it was lit.** If the drain resolved before the
//      charge, a running machine at zero would stop on the same frame a
//      lantern opened on it.
//   3. **Frame-rate dependence.** A long hitch must not skip the coast, and a
//      zero-length frame must not advance anything.
//   4. **An unauthored family acting anyway.** Row 55 makes the values
//      Chris's; a spec nobody has filled in must produce a machine that never
//      wakes, not one running on a default somebody invented.
//
// **Every number below is a test fixture, not a balance proposal.** Capacity,
// wake threshold and charge rate are `data/enemies.json` values and therefore
// Chris's. These are picked to make the arithmetic obvious - a 10-second
// battery that wakes at 2 and fills at 4/s - and nothing here should be read
// as a recommendation.
//
// **Not covered:** that `DetectabilityAt` is the right input, that light
// should be occluded by walls (it is not, and the header says so), or anything
// about an actor. Nothing is wired to a pawn yet.

#include "Enemies/LLKCharge.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace LLKChargeTestFixture
{
	LLKCharge::FLLKChargeSpec Spec()
	{
		LLKCharge::FLLKChargeSpec Spec;
		Spec.CapacitySeconds = 10.f;
		Spec.WakeSeconds = 2.f;
		Spec.ChargePerSecondAtFullLight = 4.f;
		Spec.DrainPerSecondRunning = 1.f;
		Spec.DrainPerSecondIdle = 0.f;
		return Spec;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FLLKChargeTest,
	"LLK.Enemies.Charge",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FLLKChargeTest::RunTest(const FString&)
{
	using namespace LLKCharge;
	const FLLKChargeSpec Spec = LLKChargeTestFixture::Spec();

	// ---- dark is dead ---------------------------------------------------

	FLLKCharged Dark;
	for (int32 Frame = 0; Frame < 600; ++Frame)
	{
		Advance(Dark, Spec, 0.f, 1.f / 60.f);
	}
	TestFalse(TEXT("ten seconds in the dark wakes nothing"), Dark.bRunning);
	TestEqual(TEXT("and leaves no charge"), Dark.Seconds, 0.f);

	// ---- light charges it, and the threshold is not instant -------------

	FLLKCharged Lit;
	// Half a second under full light at 4/s is 2 seconds of charge, which is
	// exactly the wake threshold.
	const bool bWokeEarly = Advance(Lit, Spec, 1.f, 0.25f);
	TestFalse(TEXT("a quarter second of light is not enough to wake it"), bWokeEarly);
	TestFalse(TEXT("so it is still inert"), Lit.bRunning);
	TestTrue(TEXT("but it is holding charge"), Lit.Seconds > 0.f);

	const bool bWoke = Advance(Lit, Spec, 1.f, 0.25f);
	TestTrue(TEXT("half a second of full light reaches the wake threshold"), bWoke);
	TestTrue(TEXT("and it is running"), Lit.bRunning);

	// Waking is reported once, not every frame it stays up.
	TestFalse(TEXT("the next frame does not report waking again"),
		Advance(Lit, Spec, 1.f, 1.f / 60.f));

	// ---- the coast: Chris's "a little bit after the lightning" -----------

	FLLKCharged Coasting;
	Burst(Coasting, Spec, Spec.CapacitySeconds);
	TestEqual(TEXT("lightning fills the reservoir"),
		Coasting.Seconds, Spec.CapacitySeconds);
	Advance(Coasting, Spec, 0.f, 1.f / 60.f);
	TestTrue(TEXT("and a full machine starts running in the dark"), Coasting.bRunning);

	// It must keep going for about its capacity, in the dark, and then stop.
	// Nine more seconds: still up, because the drain is 1 per second.
	for (int32 Frame = 0; Frame < 540; ++Frame)
	{
		Advance(Coasting, Spec, 0.f, 1.f / 60.f);
	}
	TestTrue(TEXT("nine seconds later it is still coasting"), Coasting.bRunning);

	for (int32 Frame = 0; Frame < 120; ++Frame)
	{
		Advance(Coasting, Spec, 0.f, 1.f / 60.f);
	}
	TestFalse(TEXT("and once the reservoir empties it stops"), Coasting.bRunning);
	TestEqual(TEXT("with nothing left"), Coasting.Seconds, 0.f);

	// ---- hysteresis: the flicker failure --------------------------------

	// A machine parked at its wake threshold with light exactly cancelling its
	// drain. Under a naive "running = Seconds >= WakeSeconds" rule this is the
	// frame-by-frame on/off that reads as a bug.
	FLLKCharged Steady;
	Burst(Steady, Spec, Spec.WakeSeconds);
	Advance(Steady, Spec, 0.f, 1.f / 60.f);
	TestTrue(TEXT("at the threshold it wakes"), Steady.bRunning);

	// 0.25 of full light charges 1/s against a 1/s drain: a standstill.
	bool bStayedUp = true;
	for (int32 Frame = 0; Frame < 600; ++Frame)
	{
		Advance(Steady, Spec, 0.25f, 1.f / 60.f);
		bStayedUp = bStayedUp && Steady.bRunning;
	}
	TestTrue(TEXT("light that cancels the drain keeps it up without flickering"),
		bStayedUp);

	// ---- your light is its fuel -----------------------------------------

	// The horror claim, as arithmetic: a machine running under light brighter
	// than its own drain gains charge while chasing you.
	FLLKCharged Fed;
	Burst(Fed, Spec, Spec.WakeSeconds);
	Advance(Fed, Spec, 1.f, 1.f / 60.f);
	const float Before = Fed.Seconds;
	for (int32 Frame = 0; Frame < 120; ++Frame)
	{
		Advance(Fed, Spec, 1.f, 1.f / 60.f);
	}
	TestTrue(TEXT("standing lit in front of a machine refills it"),
		Fed.Seconds > Before);
	TestTrue(TEXT("and it never exceeds its capacity"),
		Fed.Seconds <= Spec.CapacitySeconds + KINDA_SMALL_NUMBER);

	// ---- it must not die on the frame it is lit --------------------------

	// One frame from empty, with a lantern opening on it. Charge resolves
	// before drain, so this frame is a reprieve rather than a death.
	FLLKCharged Rescued;
	Burst(Rescued, Spec, Spec.WakeSeconds);
	Advance(Rescued, Spec, 0.f, 1.f / 60.f);
	Rescued.Seconds = 0.005f;   // mid-frame state, below one frame of drain
	Advance(Rescued, Spec, 1.f, 1.f / 60.f);
	TestTrue(TEXT("a lantern opening on a nearly dead machine keeps it alive"),
		Rescued.bRunning);

	// ---- frames ----------------------------------------------------------

	FLLKCharged Paused;
	Burst(Paused, Spec, 5.f);
	const float Held = Paused.Seconds;
	Advance(Paused, Spec, 1.f, 0.f);
	Advance(Paused, Spec, 1.f, -3.f);
	TestEqual(TEXT("a zero or negative frame changes nothing"),
		Paused.Seconds, Held);
	TestFalse(TEXT("and cannot wake it"), Paused.bRunning);

	// A 30-second hitch while coasting must empty it, not wrap it.
	FLLKCharged Hitched;
	Burst(Hitched, Spec, Spec.CapacitySeconds);
	Advance(Hitched, Spec, 0.f, 1.f / 60.f);
	Advance(Hitched, Spec, 0.f, 30.f);
	TestEqual(TEXT("a long hitch drains to empty and no further"),
		Hitched.Seconds, 0.f);
	TestFalse(TEXT("and stops the machine"), Hitched.bRunning);

	// ---- an unauthored family is inert, not defaulted --------------------

	const FLLKChargeSpec Blank;
	TestFalse(TEXT("a blank spec is not authored"), Blank.IsAuthored());
	FLLKCharged Unauthored;
	Burst(Unauthored, Spec, Spec.CapacitySeconds);
	for (int32 Frame = 0; Frame < 600; ++Frame)
	{
		Advance(Unauthored, Blank, 1.f, 1.f / 60.f);
	}
	TestFalse(TEXT("a family Chris has not authored never wakes"),
		Unauthored.bRunning);

	// ---- the readout -----------------------------------------------------

	FLLKCharged Half;
	Burst(Half, Spec, Spec.CapacitySeconds * .5f);
	TestEqual(TEXT("half a reservoir reads as 0.5"), Fraction(Half, Spec), 0.5f);
	TestEqual(TEXT("and an unauthored spec reads as 0 rather than dividing by it"),
		Fraction(Half, Blank), 0.f);

	return true;
}

#endif
