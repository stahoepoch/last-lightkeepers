// A machine should not charge from a lantern it cannot see.
//
// Chris, 2026-11-29, asked whether charge should be blocked by walls before
// anything is wired to it:
//
// > *"Blocked yes"*
//
// `LLKLightField::DetectabilityAtVisible` is the occluded form of the field:
// the same falloff, with a line of sight asked per source. The failures worth
// guarding are not about the arithmetic, which is unchanged - they are about
// which lights get counted.
//
//   1. **Occluding the sum instead of each source.** One wall would switch
//      off every lantern in the building. A keeper hidden behind a pillar
//      with a second lantern out in the open must still be charging from the
//      second one.
//   2. **Treating `Unknown` as `Clear`.** `Enemies/LLKVisibility.h` is
//      explicit that a trace which cannot answer is not a safe one. A map
//      with no collision built must charge nothing - machines that never wake
//      is a visible failure; machines charging through every wall is not.
//   3. **Falling back to the unoccluded sum on a null source.** A caller that
//      forgot to pass visibility would get light through walls and no sign of
//      it, which is the bug this function exists to remove.
//   4. **Paying for traces that cannot change the answer.** The two existing
//      guards - no detectability, no radius - have to run *before* the trace.
//
// **Not covered:** whether `ECC_Visibility` is blocked by the right geometry
// in the built map. That is a map-readiness question and
// `FLLKWorldVisibility` is the thing that would answer it, in a world.

#include "Enemies/LLKVisibility.h"
#include "Misc/AutomationTest.h"
#include "Storm/LLKLightField.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace LLKLightFieldOcclusionFixture
{
	/**
	 * Blocks named light positions and counts how often it is asked.
	 *
	 * `FLLKFixedVisibility` answers one constant for every pair, which cannot
	 * express the case that matters most here: one lantern behind a wall and
	 * one in the open.
	 */
	struct FBlockList final : public ILLKVisibilitySource
	{
		TArray<FVector> Blocked;
		TArray<FVector> UnknownFrom;
		mutable int32 Asks = 0;

		virtual ELLKVisibility VisibilityBetween(
			const FVector& From, const FVector&) const override
		{
			++Asks;
			for (const FVector& One : UnknownFrom)
			{
				if (One.Equals(From))
				{
					return ELLKVisibility::Unknown;
				}
			}
			for (const FVector& One : Blocked)
			{
				if (One.Equals(From))
				{
					return ELLKVisibility::Blocked;
				}
			}
			return ELLKVisibility::Clear;
		}
	};

	// Named `LitLantern` rather than `Lantern` because `LLKLanternLevelTest`
	// declares a `Lantern` fixture in an ANONYMOUS namespace, which is visible
	// at global scope in whichever unity blob the two files land in together.
	// With `using namespace` in `RunTest`, both candidates are then equally
	// visible and every call is ambiguous - a build failure that depends on
	// how many test files exist, which is why it appeared when an unrelated
	// test was added rather than when this one was written.
	FLLKLightSource LitLantern(const FVector& Where, const float Detectability = 1.f,
		const float RadiusCm = 840.f)
	{
		FLLKLightSource Source;
		Source.Position = Where;
		Source.Intensity = 1200.f;
		Source.RadiusCm = RadiusCm;
		Source.Detectability = Detectability;
		return Source;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FLLKLightFieldOcclusionTest,
	"LLK.LightField.Occlusion",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FLLKLightFieldOcclusionTest::RunTest(const FString&)
{
	using namespace LLKLightFieldOcclusionFixture;

	// A machine at the origin, and two lanterns the same distance away on
	// either side, so each contributes exactly the same amount.
	const FVector Machine(0.f, 0.f, 0.f);
	const FVector West(-400.f, 0.f, 0.f);
	const FVector East(400.f, 0.f, 0.f);

	TArray<FLLKLightSource> Both;
	Both.Add(LitLantern(West));
	Both.Add(LitLantern(East));

	TArray<FLLKLightSource> OnlyWest;
	OnlyWest.Add(LitLantern(West));

	const float Unoccluded = LLKLightField::DetectabilityAt(Both, Machine);
	const float OneLantern = LLKLightField::DetectabilityAt(OnlyWest, Machine);
	TestTrue(TEXT("the fixture is set up so two lanterns beat one"),
		Unoccluded > OneLantern);

	// ---- a null visibility source charges nothing -----------------------

	TestEqual(TEXT("no visibility source means no light, not unoccluded light"),
		LLKLightField::DetectabilityAtVisible(Both, Machine, nullptr), 0.f);

	// ---- clear is identical to the unoccluded field ---------------------

	FLLKFixedVisibility AllClear(ELLKVisibility::Clear);
	TestEqual(TEXT("with nothing in the way it matches DetectabilityAt exactly"),
		LLKLightField::DetectabilityAtVisible(Both, Machine, &AllClear), Unoccluded);

	// ---- blocked is nothing ---------------------------------------------

	FLLKFixedVisibility AllBlocked(ELLKVisibility::Blocked);
	TestEqual(TEXT("a machine behind a wall charges from nothing"),
		LLKLightField::DetectabilityAtVisible(Both, Machine, &AllBlocked), 0.f);

	// ---- unknown is nothing, and specifically not clear ------------------

	FLLKFixedVisibility AllUnknown(ELLKVisibility::Unknown);
	const float WhenUnknown =
		LLKLightField::DetectabilityAtVisible(Both, Machine, &AllUnknown);
	TestEqual(TEXT("a trace that cannot answer charges nothing"), WhenUnknown, 0.f);
	TestNotEqual(TEXT("and is not quietly treated as clear"), WhenUnknown, Unoccluded);

	// ---- THE ONE THAT MATTERS: per source, not per field -----------------

	FBlockList OneWalled;
	OneWalled.Blocked.Add(East);
	const float Mixed =
		LLKLightField::DetectabilityAtVisible(Both, Machine, &OneWalled);
	TestEqual(TEXT("one lantern behind a wall leaves exactly the other one"),
		Mixed, OneLantern);
	TestTrue(TEXT("so a single wall does not switch off the whole field"),
		Mixed > 0.f);
	TestTrue(TEXT("and the blocked lantern really is excluded"), Mixed < Unoccluded);

	// Mixed verdicts across three sources, including an Unknown, so the three
	// states cannot be collapsed into two anywhere in the loop.
	TArray<FLLKLightSource> Three = Both;
	const FVector North(0.f, 400.f, 0.f);
	Three.Add(LitLantern(North));

	FBlockList Mixedy;
	Mixedy.Blocked.Add(East);
	Mixedy.UnknownFrom.Add(North);
	TestEqual(TEXT("blocked and unknown are both excluded, clear is kept"),
		LLKLightField::DetectabilityAtVisible(Three, Machine, &Mixedy), OneLantern);

	// ---- the existing guards run before the trace -----------------------

	TArray<FLLKLightSource> WithDuds;
	WithDuds.Add(LitLantern(West));
	WithDuds.Add(LitLantern(East, 0.f));            // hooded to nothing
	WithDuds.Add(LitLantern(North, 1.f, 0.f));      // no reach

	FBlockList Counting;
	const float Guarded =
		LLKLightField::DetectabilityAtVisible(WithDuds, Machine, &Counting);
	TestEqual(TEXT("a source with no detectability or no radius adds nothing"),
		Guarded, OneLantern);
	TestEqual(TEXT("and is never traced, because the answer could not matter"),
		Counting.Asks, 1);

	// ---- still clamped, because it is the same quantity ------------------

	TArray<FLLKLightSource> Crowd;
	for (int32 Index = 0; Index < 8; ++Index)
	{
		Crowd.Add(LitLantern(FVector(0.f, 0.f, static_cast<float>(Index))));
	}
	TestEqual(TEXT("eight lanterns on top of a machine still clamp at 1"),
		LLKLightField::DetectabilityAtVisible(Crowd, Machine, &AllClear), 1.f);

	// ---- and an empty world is zero rather than undefined ----------------

	const TArray<FLLKLightSource> Nothing;
	TestEqual(TEXT("no lanterns at all is zero"),
		LLKLightField::DetectabilityAtVisible(Nothing, Machine, &AllClear), 0.f);

	return true;
}

#endif
