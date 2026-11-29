// The lift must not ride you, and arriving must not ride you again.
//
// Chris, 2026-11-29, on the first PIE walk of the dressed opening floor:
//
// > *"i also kept getting teleporting upstairs when i stepped on a black
// > square there."*
//
// `ALLKStoreElevator` bound `OnComponentBeginOverlap` to the ride. Its trigger
// is 190 x 190 cm and spans the floor it stands on, its visual is an engine
// cube scaled flat, and the ride disabled input for 2.5 s and teleported the
// pawn. Each stop sits inside the trigger of the pad at that floor, so arrival
// re-fired the ride: the ping-pong Chris walked into.
//
// **What is tested here, and what is not.** The stop-selection rule, which is
// now `LLKElevator::CalledStop` - three positions, no actor, no world - and
// which is the exact arithmetic the re-entry loop ran on. What is NOT tested
// is `CanFocus` and `BeginInteract`: both need a spawned pawn in a built
// collision scene, which is PIE work. Said plainly so a green run here is not
// mistaken for proof that the prompt appears. The structural fix - no overlap
// binding at all - is visible in `BeginPlay` and cannot be asserted without a
// world either; what this file guarantees is that when the prompt IS taken,
// the floor it names is the one you are not on.

#include "Misc/AutomationTest.h"
#include "World/LLKStoreElevator.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FLLKStoreElevatorTest,
	"LLK.World.StoreElevator",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FLLKStoreElevatorTest::RunTest(const FString&)
{
	// The placed pair in LLK_Boswells_OpeningPass, read off the level.
	const FVector Lower(-850.f, 1750.f, 55.f);
	const FVector Upper(-850.f, 1750.f, 717.f);

	TestEqual(TEXT("standing on the lower pad calls the upper stop"),
		LLKElevator::CalledStop(Lower, Lower, Upper), Upper);
	TestEqual(TEXT("standing on the upper pad calls the lower stop"),
		LLKElevator::CalledStop(Upper, Lower, Upper), Lower);

	// The re-entry case, stated as the thing it is: arriving at a stop must
	// offer the OTHER stop. Under the old overlap binding this was taken
	// rather than offered, which is how one step became a loop.
	TestEqual(TEXT("arriving upstairs offers the way back down, not another ride up"),
		LLKElevator::CalledStop(Upper, Lower, Upper), Lower);
	TestNotEqual(TEXT("arriving upstairs never calls the stop it just reached"),
		LLKElevator::CalledStop(Upper, Lower, Upper), Upper);

	// A keeper standing on the floor beside the lower pad is nearer the lower
	// stop, so the ride goes up. This is the common case in the chapter.
	TestEqual(TEXT("a keeper on the sales floor calls the upper stop"),
		LLKElevator::CalledStop(FVector(-850.f, 1700.f, 90.f), Lower, Upper), Upper);

	// Just under the mezzanine deck, which is 638: still upstairs business.
	TestEqual(TEXT("a keeper on the mezzanine calls the lower stop"),
		LLKElevator::CalledStop(FVector(-850.f, 1700.f, 700.f), Lower, Upper), Lower);

	// The midpoint of the shaft. A tie has to resolve somewhere and the
	// chapter's route is upward, so it resolves up; asserted so the choice is
	// a decision rather than an accident of operator precedence.
	const FVector Middle = (Lower + Upper) * .5f;
	TestEqual(TEXT("a tie at the middle of the shaft resolves upward"),
		LLKElevator::CalledStop(Middle, Lower, Upper), Upper);

	return true;
}

#endif
