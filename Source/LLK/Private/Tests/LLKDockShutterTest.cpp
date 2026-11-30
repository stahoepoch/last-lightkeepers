// The way out of the store, and the four ways a lock like this betrays you.
//
// Chris, 2026-11-30: *"Leaving the store should not be as easy as it is right
// now. You just should not be able to walk up to the door and just leave."*
//
// `LLKShutter` is the rule behind `ALLKDockShutter`. What is worth testing is
// not the arithmetic of a lift - it is the four states that would make the
// chapter unplayable rather than merely wrong:
//
//   1. **Opening without the mains.** The whole store is between the keeper
//      and the breaker. A shutter that lifts anyway deletes the chapter.
//   2. **Re-locking.** The mains are a switch 42 metres away and the building
//      can plausibly lose them again. A door that shuts behind the keeper is a
//      trap with no tell, and row 5 is explicit that this game's costs are
//      ones the player sees coming.
//   3. **Stalling halfway.** If the lift re-checked the power every frame, a
//      flicker would leave a half-open door and no way to read why.
//   4. **A second press doing something.** A player who presses E twice on a
//      rising shutter must not restart it, and must not be told they did
//      something wrong either.
//
// **Not covered:** reach, aim, replication, or the mesh moving. Those need a
// world and a pawn; `CanFocus` follows `ALLKBreakerPanel`'s tested shape and
// the lift is driven from one place.

#include "Misc/AutomationTest.h"
#include "World/LLKDockShutter.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FLLKDockShutterTest,
	"LLK.World.DockShutter",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FLLKDockShutterTest::RunTest(const FString&)
{
	using namespace LLKShutter;

	const float Frame = 1.f / 60.f;

	// ---- dead without the mains, and it says so ------------------------

	FLLKShutter Dead;
	TestEqual(TEXT("an unpowered shutter refuses, and names the reason"),
		static_cast<int32>(WouldRefuse(Dead, false)),
		static_cast<int32>(ELLKRefusal::NoPower));
	TestFalse(TEXT("pulling it does nothing"), Pull(Dead, false));
	TestFalse(TEXT("so it is not moving"), Dead.IsMoving());

	// Ten seconds of pulling a dead shutter is still a dead shutter.
	for (int32 Tick = 0; Tick < 600; ++Tick)
	{
		Pull(Dead, false);
		Advance(Dead, Frame);
	}
	TestFalse(TEXT("and no amount of trying opens it"), Dead.bOpen);
	TestEqual(TEXT("with nothing to show for it"), OpenFraction(Dead), 0.f);

	// ---- the mains open it ---------------------------------------------

	FLLKShutter Live;
	TestEqual(TEXT("with power there is nothing to refuse"),
		static_cast<int32>(WouldRefuse(Live, true)),
		static_cast<int32>(ELLKRefusal::None));
	TestTrue(TEXT("and the pull starts the motor"), Pull(Live, true));
	TestTrue(TEXT("which is moving but not yet open"), Live.IsRaising());
	TestFalse(TEXT("so the way out is not open on the press frame"), Live.bOpen);

	// ---- a second press is not an error, and does not restart it --------

	TestEqual(TEXT("pressing again reports it is already going"),
		static_cast<int32>(WouldRefuse(Live, true)),
		static_cast<int32>(ELLKRefusal::AlreadyMoving));
	Advance(Live, 2.f);
	const float Halfway = OpenFraction(Live);
	TestTrue(TEXT("halfway up is halfway up"), Halfway > .4f && Halfway < .6f);
	TestFalse(TEXT("a second pull mid-lift changes nothing"), Pull(Live, true));
	TestEqual(TEXT("and does not rewind it"), OpenFraction(Live), Halfway);

	// ---- losing the mains mid-lift does not stall it --------------------

	// Advance takes no power at all, which is the structural guard. Finishing
	// the lift with the power off proves the motor cannot be interrupted by
	// something happening 42 metres away.
	Advance(Live, 2.f);
	TestTrue(TEXT("the lift finishes even if the building goes dark"), Live.bOpen);
	TestEqual(TEXT("fully open reads as 1"), OpenFraction(Live), 1.f);
	TestFalse(TEXT("and the motor has stopped"), Live.IsRaising());

	// ---- IT NEVER CLOSES AGAIN -----------------------------------------

	// The one that would be cruel. A keeper who crossed the store twice must
	// not find the door shut because the mains came back off.
	for (int32 Tick = 0; Tick < 600; ++Tick)
	{
		Advance(Live, Frame);
	}
	TestTrue(TEXT("ten seconds later it is still open"), Live.bOpen);
	TestEqual(TEXT("and still fully open"), OpenFraction(Live), 1.f);
	TestEqual(TEXT("an open shutter refuses a pull as already moving, "
				   "not as powerless"),
		static_cast<int32>(WouldRefuse(Live, false)),
		static_cast<int32>(ELLKRefusal::AlreadyMoving));
	TestFalse(TEXT("and cannot be pulled shut by pulling it again"),
		Pull(Live, false));
	TestTrue(TEXT("so it is open with the power off, which is the point"),
		Live.bOpen);

	// ---- frames ---------------------------------------------------------

	FLLKShutter Paused;
	Pull(Paused, true);
	const float Started = OpenFraction(Paused);
	Advance(Paused, 0.f);
	Advance(Paused, -3.f);
	TestEqual(TEXT("a zero or negative frame moves nothing"),
		OpenFraction(Paused), Started);
	TestFalse(TEXT("and cannot finish the lift"), Paused.bOpen);

	// A hitch longer than the whole lift must finish it, not overshoot.
	FLLKShutter Hitched;
	Pull(Hitched, true);
	Advance(Hitched, 30.f);
	TestTrue(TEXT("a long hitch finishes the lift"), Hitched.bOpen);
	TestEqual(TEXT("and does not read past fully open"),
		OpenFraction(Hitched), 1.f);

	// ---- the fraction only ever goes up ---------------------------------

	// What the mesh is driven by. A shutter whose curtain jittered downward on
	// any frame would read as broken even though the state was correct.
	FLLKShutter Rising;
	Pull(Rising, true);
	float Last = 0.f;
	bool bMonotonic = true;
	for (int32 Tick = 0; Tick < 300; ++Tick)
	{
		Advance(Rising, Frame);
		const float Now = OpenFraction(Rising);
		bMonotonic = bMonotonic && Now >= Last;
		Last = Now;
	}
	TestTrue(TEXT("the curtain never travels downward"), bMonotonic);
	TestEqual(TEXT("and ends up open"), Last, 1.f);

	// ---- an untouched shutter is shut, which is the chapter --------------

	const FLLKShutter Fresh;
	TestFalse(TEXT("a shutter nobody has touched is shut"), Fresh.bOpen);
	TestFalse(TEXT("and still"), Fresh.IsMoving());
	TestEqual(TEXT("and reads as fully down"), OpenFraction(Fresh), 0.f);

	return true;
}

#endif
