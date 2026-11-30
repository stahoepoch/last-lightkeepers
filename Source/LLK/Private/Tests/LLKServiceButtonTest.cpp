// A bell you can ring twice in a row is a machine on a string.
//
// Chris, 2026-11-29, on the first link of a puzzle chain:
//
// > *"u have to press a customer service button to lure a robot to you away
// > from its post."*
//
// `ALLKServiceButton` is the first `ILLKNoiseSource` in this project that the
// player uses as a *tool* rather than pays as a price. The breaker and the
// pushable both announce the keeper; this one announces a place the keeper is
// about to leave. Everything downstream already works - `LLKSweeperBrain`
// walks to a heard noise rather than to the player - so the only thing worth
// getting wrong here is the timing, and the timing is all that this covers.
//
// **Why the timing is the risk.** The lure's value is that a machine commits
// to walking somewhere. If a second press can land while the first is still
// ringing, or the moment it stops, the player can hold a machine in place
// indefinitely and the stealth layer stops having a cost. If the two windows
// overlap, the real cooldown becomes eight seconds minus three and nobody
// remembers doing that subtraction.
//
// **What this does NOT cover:** that a Sweeper hears it, that it walks to the
// bell, that 40 studs is the right reach on the built floor, or that the
// prompt reads correctly. Those need a world and a pawn, which is PIE work.
// `LLKHearing::NoiseReaching` is already tested on its own.

#include "Misc/AutomationTest.h"
#include "World/LLKServiceButton.h"
#include "LLKUnits.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FLLKServiceButtonTest,
	"LLK.World.ServiceButton",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FLLKServiceButtonTest::RunTest(const FString&)
{
	using namespace LLKServiceCall;

	// A bell nobody has touched is ready and silent.
	FLLKCall Call;
	TestTrue(TEXT("an untouched bell is ready"), Call.IsReady());
	TestFalse(TEXT("and is not ringing"), Call.IsRinging());

	// One press rings it.
	TestTrue(TEXT("the first press rings"), Press(Call));
	TestTrue(TEXT("it is now ringing"), Call.IsRinging());
	TestFalse(TEXT("and is no longer ready"), Call.IsReady());

	// **The failure this file exists for.** A second press while it rings must
	// do nothing at all - not extend the ring, not restart it.
	const float RingingBefore = Call.RingingSeconds;
	TestFalse(TEXT("pressing again while ringing does nothing"), Press(Call));
	TestEqual(TEXT("and does not extend the ring"),
		Call.RingingSeconds, RingingBefore);

	// Ring out. One second short of the full ring: still audible.
	Advance(Call, RingSeconds - 1.f);
	TestTrue(TEXT("a second before the end it is still ringing"), Call.IsRinging());

	// Now finish it. The cooldown must begin when the ringing STOPS, so the
	// two windows are consecutive rather than overlapping.
	Advance(Call, 1.f);
	TestFalse(TEXT("the ring ends"), Call.IsRinging());
	TestFalse(TEXT("and it is not immediately ready again"), Call.IsReady());
	TestEqual(TEXT("the full cooldown starts when the ringing stops"),
		Call.CooldownSeconds, CooldownSeconds);

	TestFalse(TEXT("pressing during the cooldown does nothing"), Press(Call));

	// Almost ready: a hundredth of a second left on the clock.
	Advance(Call, CooldownSeconds - 0.01f);
	TestFalse(TEXT("a hundredth of a second early it still refuses"), Call.IsReady());
	TestFalse(TEXT("and a press there is still refused"), Press(Call));

	// **Then one real frame, not another hundredth.** The first draft of this
	// advanced by exactly 0.01 to land on zero and failed: in float,
	// `8.0 - 7.99 - 0.01` is 2.3e-7 rather than 0, so the cooldown was still
	// nominally running. That was this test being too clever, not a defect -
	// a frame is about 1/60 s and `Advance` clamps at zero, so the remainder
	// is gone the moment any real frame touches it. Reconstructing a total out
	// of two floats that happen to sum to it is the mistake; game code should
	// not grow an epsilon to make that reconstruction work.
	Advance(Call, 1.f / 60.f);
	TestTrue(TEXT("one frame later it is ready again"), Call.IsReady());
	TestTrue(TEXT("and rings on the next press"), Press(Call));

	// A zero or negative frame must not advance anything. A paused frame that
	// retired a cooldown would make the wait depend on frame rate.
	FLLKCall Paused;
	Press(Paused);
	const float Held = Paused.RingingSeconds;
	Advance(Paused, 0.f);
	Advance(Paused, -5.f);
	TestEqual(TEXT("a zero or negative frame advances nothing"),
		Paused.RingingSeconds, Held);

	// One oversized frame must not skip a window. A 30-second hitch during a
	// ring should land in the cooldown, not past it, or a stutter would hand
	// the player a free second press.
	FLLKCall Hitched;
	Press(Hitched);
	Advance(Hitched, 30.f);
	TestFalse(TEXT("a long hitch ends the ring"), Hitched.IsRinging());
	TestFalse(TEXT("but does not skip the cooldown"), Hitched.IsReady());
	TestEqual(TEXT("the cooldown is whole, not reduced by the overshoot"),
		Hitched.CooldownSeconds, CooldownSeconds);

	// The reach has to sit between the two noises that already exist, because
	// a lure as loud as the mains is an alarm and one as quiet as a shove
	// cannot reach a machine at its post.
	TestTrue(TEXT("the bell carries further than shoving a fixture (16 studs)"),
		CallNoiseStuds > 16.f);
	TestTrue(TEXT("and not as far as the mains coming on (70 studs)"),
		CallNoiseStuds < 70.f);

	// A Sweeper at 168 cm/s must be able to cross the bell's own radius
	// before it can ring again, or a second press cancels the first one's
	// consequence.
	// Through LLKUnits, not a literal 28 (row 61). A raw multiplier here is a
	// second place the stud scale is authored, and this test asserts a
	// relationship between a reach and a walk speed - the one shape where a
	// stale scale passes green while the game disagrees with it.
	const float ReachCm = LLKUnits::DistanceFromStuds(CallNoiseStuds);
	const float WalkSeconds = ReachCm / 168.f;
	TestTrue(TEXT("a Sweeper can cross the bell's radius within the cooldown"),
		WalkSeconds <= RingSeconds + CooldownSeconds);

	return true;
}

#endif
