// Chris's three guarantees, asserted rather than intended. M2.5 feel slice.
//
// He found the constraint before anybody made the lantern feel good and behave
// wrong: the light component is both the visible cone and the position
// `ULLKZonePressureSubsystem::GetLitLightSources` reports into
// `LLKLightField`. Sway the component and the player sees one light position
// while the server judges another - and that position decides storm accrual,
// relic legibility, and what the Warden converges on.
//
// So the three things he asked to be guaranteed, in his order:
//
//   1. **No camera/input lag.** The look is an input to the filter and never
//      an output of it. Partly a claim about a signature, which is why the
//      assertion below is about what `AdvanceFeel` can and cannot return.
//   2. **The lantern never crosses blocking geometry.** The offset is clamped
//      against a measured free distance, and an unmeasured frame collapses to
//      the anchor rather than guessing.
//   3. **Cosmetic sway cannot change storm, relic or enemy logic.** The
//      gameplay anchor is a function of the capsule and an authored constant
//      and takes no feel state as an argument, so this is guaranteed by
//      construction. The test is here anyway, because "by construction" is a
//      claim about a signature somebody can widen.
//
// Plus the failures a feel filter actually ships with, which are not in his
// list because they are mine to worry about: a filter that explodes on a
// hitch, one that drifts because it reads its own output, and one whose
// amplitude is frame-rate dependent so it feels different on his machine than
// on a tester's.

#include "Lantern/LLKLanternFeel.h"

#include "Misc/AutomationTest.h"

#include <limits>

#if WITH_DEV_AUTOMATION_TESTS

namespace LLKLanternFeelTestFixture
{
	/** The authored defaults, so the test moves when Chris retunes. */
	FLLKLanternFeelRules Rules()
	{
		return FLLKLanternFeelRules();
	}

	/**
	 * A walk, expressed as a RELATIONSHIP rather than as the authored number.
	 *
	 * This said `Input.SpeedCm = 448.f; // the authored walk speed` until
	 * 2026-11-04, when the retune halved the walk to 224 and left the comment
	 * asserting something false. The fixture then described a keeper moving
	 * at twice walking pace while calling it a walk - and because the
	 * production literal it was testing against had rotted the same way, the
	 * test and the code agreed with each other and both were wrong.
	 *
	 * So: one fixture constant, used both as the speed and its denominator.
	 * `SpeedFraction` is 1.0 for this walk scenario. This does not prove the
	 * loaded DataAsset's speed: the importer verifies that separately, and a
	 * deliberate gait retune must update this scenario too.
	 */
	constexpr float WalkCm = 140.f;

	/** Current escape sprint divided by the child-scale walk: 12.5 / 5. */
	constexpr float SprintOverWalk = 2.5f;

	FLLKLanternFeelInput Walking(float DeltaSeconds)
	{
		FLLKLanternFeelInput Input;
		Input.DeltaSeconds = DeltaSeconds;
		Input.SpeedCm = WalkCm;
		Input.ReferenceWalkSpeedCm = WalkCm;
		Input.FreeDistanceCm = 1000.f; // nothing in the way
		return Input;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FLLKLanternFeelTest,
	"LLK.Lantern.Feel",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FLLKLanternFeelTest::RunTest(const FString& Parameters)
{
	using namespace LLKLanternFeelTestFixture;

	const FLLKLanternFeelRules R = Rules();

	// ---- GUARANTEE 3: no cosmetic value can reach the gameplay anchor ----
	{
		const FVector Capsule(1200.f, -400.f, 90.f);
	// ------------------------------------------- the eye, above the floor
	//
	// **The relationship between the two constants, pinned.** On
	// 2026-11-15 three call sites added KeeperEyeHeightCm - a height above
	// the FEET - to a character's actor location, which is already a
	// half-height off the floor. The eye landed 72.5 cm above the boy's
	// own head and the lantern pickup became unreachable from the whole
	// level. Nothing failed: the arithmetic was consistent everywhere and
	// consistently wrong.
	//
	// So this asserts the one thing that makes it wrong - that measured
	// from the floor, the keeper's eye is at exactly the authored eye
	// height - and it is written in terms of the floor rather than the
	// capsule so that it cannot be satisfied by the same mistake.
	{
		const float FloorZ = 412.f;  // arbitrary, and that is the point
		const FVector EyeTestCapsule(
			-300.f, 75.f, FloorZ + LLKLanternFeel::KeeperCapsuleHalfHeightCm);
		const FVector Eye = LLKLanternFeel::KeeperEyeWorldPosition(EyeTestCapsule);

		TestEqual(
			TEXT("the keeper's eye is the authored eye height above the floor"),
			static_cast<float>(Eye.Z - FloorZ),
			LLKLanternFeel::KeeperEyeHeightCm, 0.01f);
		TestEqual(TEXT("and it is directly above the capsule"),
			FVector2D(Eye.X, Eye.Y), FVector2D(EyeTestCapsule.X, EyeTestCapsule.Y));

		// The shape of the old bug, named so it cannot come back wearing
		// the same clothes: the eye must NOT be the capsule's centre plus
		// an eye height measured from the feet.
		TestTrue(
			TEXT("and it is not the capsule centre plus a feet-relative height"),
			!FMath::IsNearlyEqual(
				static_cast<float>(Eye.Z),
				static_cast<float>(
					EyeTestCapsule.Z + LLKLanternFeel::KeeperEyeHeightCm),
				0.01f));
	}

		const FVector Anchor = LLKLanternFeel::GameplayLightPosition(
			Capsule, LLKLanternFeel::KeeperEyeHeightCm);

		TestEqual(TEXT("the gameplay anchor is the capsule plus the authored eye height"),
			Anchor,
			FVector(1200.f, -400.f, 90.f + LLKLanternFeel::KeeperEyeHeightCm));

		// Run the filter hard for two seconds and assert the anchor is
		// untouched. It cannot be otherwise - GameplayLightPosition takes no
		// feel state - and that is exactly the claim: the only way to break
		// guarantee 3 is to widen this signature, and then this test stops
		// compiling rather than silently passing.
		FLLKLanternFeelState State;
		for (int32 Frame = 0; Frame < 120; ++Frame)
		{
			FLLKLanternFeelInput Input = Walking(1.f / 60.f);
			Input.Look = FRotator(Frame * 3.f, Frame * 7.f, 0.f);
			Input.LandingImpactSpeed = Frame % 20 == 0 ? 900.f : 0.f;
			State = LLKLanternFeel::AdvanceFeel(State, Input, R);
		}

		TestTrue(TEXT("GUARANTEE 3: after 120 frames of sway, trail and landing kicks, "
			"the gameplay anchor has not moved"),
			LLKLanternFeel::GameplayLightPosition(Capsule, LLKLanternFeel::KeeperEyeHeightCm)
				.Equals(Anchor));
		TestTrue(TEXT("and the cosmetic offset is not zero, so the test above is not "
			"passing because nothing happened"),
			!State.OffsetCm.IsNearlyZero());
	}

	// ---- GUARANTEE 1: the look is an input, never an output --------------
	{
		// The filter returns a state containing a TRAIL, which is where the
		// cone is - not where the camera is. There is no field on
		// FLLKLanternFeelState that a camera could be driven from, and the
		// trail always lags the live look rather than replacing it.
		FLLKLanternFeelState State;
		const FRotator Look(0.f, 90.f, 0.f);

		FLLKLanternFeelInput Input = Walking(1.f / 60.f);
		Input.Look = Look;
		State = LLKLanternFeel::AdvanceFeel(State, Input, R);

		const FRotator Lag = (Look - State.TrailDegrees).GetNormalized();
		TestTrue(TEXT("GUARANTEE 1: the cone lags the look on the frame the look moves"),
			FMath::Abs(Lag.Yaw) > 0.01f);
		TestTrue(TEXT("and never by more than the authored maximum, however far the look jumps"),
			FMath::Abs(Lag.Yaw) <= R.MaxTrailDegrees + KINDA_SMALL_NUMBER);

		// A 180-degree snap, the worst case a mouse can produce in one frame.
		FLLKLanternFeelInput Snap = Walking(1.f / 60.f);
		Snap.Look = FRotator(0.f, -90.f, 0.f);
		const FLLKLanternFeelState Snapped = LLKLanternFeel::AdvanceFeel(State, Snap, R);
		const FRotator SnapLag = (Snap.Look - Snapped.TrailDegrees).GetNormalized();
		TestTrue(TEXT("a 180-degree flick still leaves the cone within the trail limit, "
			"so the light cannot be left pointing behind the keeper"),
			FMath::Abs(SnapLag.Yaw) <= R.MaxTrailDegrees + KINDA_SMALL_NUMBER);
	}

	// ---- GUARANTEE 2: the cone cannot cross blocking geometry -----------
	{
		const FVector Desired(0.f, 10.f, 0.f);

		// Pressed against something 8cm away, with 6cm of authored clearance.
		const FVector Clamped = LLKLanternFeel::ClampedOffset(Desired, 8.f, R);
		TestTrue(TEXT("GUARANTEE 2: an offset longer than the free distance is shortened"),
			Clamped.Size() <= 8.f - R.WallClearanceCm + KINDA_SMALL_NUMBER);
		TestTrue(TEXT("and keeps its direction, so the cone eases back rather than snapping"),
			FVector::DotProduct(Clamped.GetSafeNormal(), Desired.GetSafeNormal()) > 0.99f);

		// Flush against a wall. Zero room, zero offset - not a negative one.
		const FVector Flush = LLKLanternFeel::ClampedOffset(Desired, 2.f, R);
		TestTrue(TEXT("less room than the clearance gives no offset at all, never a "
			"negative one that would push the cone through the wall"),
			Flush.IsNearlyZero());

		// Unmeasured. The conservative direction.
		const FVector Unmeasured = LLKLanternFeel::ClampedOffset(Desired, -1.f, R);
		TestTrue(TEXT("an unmeasured frame collapses to the anchor rather than guessing, "
			"which is the same direction ELLKVisibility::Unknown resolves in"),
			Unmeasured.IsNearlyZero());

		// Plenty of room: the offset survives, or the clamp is just an off
		// switch and none of the above proves anything.
		const FVector Roomy = LLKLanternFeel::ClampedOffset(Desired, 500.f, R);
		TestTrue(TEXT("and with room to spare the offset is kept, so the clamp is not "
			"simply disabling the feature"), Roomy.Equals(Desired, 0.01f));
	}

	// ---- the hard rail, under inputs no frame would produce -------------
	{
		const FVector Absurd(10000.f, -50000.f, 99999.f);
		const FVector Clamped = LLKLanternFeel::ClampedOffset(Absurd, 1.0e9f, R);
		TestTrue(TEXT("no free distance, however large, lets the offset exceed MaxOffsetCm"),
			Clamped.Size() <= R.MaxOffsetCm + KINDA_SMALL_NUMBER);

		const FVector NotANumber(
			std::numeric_limits<float>::quiet_NaN(), 0.f,
			std::numeric_limits<float>::infinity());
		const FVector Sanitised = LLKLanternFeel::ClampedOffset(NotANumber, 100.f, R);
		TestTrue(TEXT("a NaN or infinite offset is sanitised rather than propagated into "
			"a transform, where it would teleport the light and log nothing useful"),
			!Sanitised.ContainsNaN() && Sanitised.Size() <= R.MaxOffsetCm + KINDA_SMALL_NUMBER);
	}

	// ---- a hitch must not explode the filter ---------------------------
	{
		FLLKLanternFeelState State;
		State.KickCm = 7.f;

		FLLKLanternFeelInput Hitch = Walking(2.5f); // a two-and-a-half second frame
		Hitch.LandingImpactSpeed = 5000.f;
		State = LLKLanternFeel::AdvanceFeel(State, Hitch, R);

		TestTrue(TEXT("a 2.5-second frame leaves the offset inside its bounds"),
			State.OffsetCm.Size() <= R.MaxOffsetCm + KINDA_SMALL_NUMBER);
		TestFalse(TEXT("and does not leave NaN in the state"), State.OffsetCm.ContainsNaN());

		FLLKLanternFeelInput Negative = Walking(-1.f);
		const FLLKLanternFeelState Unmoved = LLKLanternFeel::AdvanceFeel(State, Negative, R);
		TestTrue(TEXT("a negative delta advances nothing rather than running time backwards"),
			Unmoved.SwayPhase == State.SwayPhase);
	}

	// ---- frame-rate independence, which is why the approach is exponential
	{
		// The same second of walking, at 30fps and at 144fps. If these
		// diverge, feel tuned on Chris's machine is a different game on a
		// tester's - and the usual cause is a `Delta * Rate` lerp.
		FLLKLanternFeelState Slow;
		for (int32 Frame = 0; Frame < 30; ++Frame)
		{
			FLLKLanternFeelInput Input = Walking(1.f / 30.f);
			Input.Look = FRotator(0.f, 45.f, 0.f);
			Slow = LLKLanternFeel::AdvanceFeel(Slow, Input, R);
		}

		FLLKLanternFeelState Fast;
		for (int32 Frame = 0; Frame < 144; ++Frame)
		{
			FLLKLanternFeelInput Input = Walking(1.f / 144.f);
			Input.Look = FRotator(0.f, 45.f, 0.f);
			Fast = LLKLanternFeel::AdvanceFeel(Fast, Input, R);
		}

		TestTrue(TEXT("one second of walking lands the trail in the same place at 30fps "
			"and at 144fps"),
			FMath::Abs((Slow.TrailDegrees - Fast.TrailDegrees).GetNormalized().Yaw) < 0.5f);
	}

	// ---- and the sway is evidence of walking, not a wobble --------------
	{
		FLLKLanternFeelState Still;
		for (int32 Frame = 0; Frame < 60; ++Frame)
		{
			FLLKLanternFeelInput Input = Walking(1.f / 60.f);
			Input.SpeedCm = 0.f;
			Still = LLKLanternFeel::AdvanceFeel(Still, Input, R);
		}

		TestTrue(TEXT("a standing keeper's lantern does not sway - a time-driven sway on a "
			"stationary player reads as a wobbling camera rather than as a body"),
			Still.OffsetCm.IsNearlyZero());

		FLLKLanternFeelState Sprinting;
		FLLKLanternFeelState Walked;
		float SprintPeak = 0.f;
		float WalkPeak = 0.f;
		for (int32 Frame = 0; Frame < 120; ++Frame)
		{
			FLLKLanternFeelInput Run = Walking(1.f / 60.f);
			Run.SpeedCm = WalkCm * SprintOverWalk; // a sprint, at any scale
			Run.bSprinting = true;
			Sprinting = LLKLanternFeel::AdvanceFeel(Sprinting, Run, R);
			SprintPeak = FMath::Max(SprintPeak, Sprinting.OffsetCm.Size());

			Walked = LLKLanternFeel::AdvanceFeel(Walked, Walking(1.f / 60.f), R);
			WalkPeak = FMath::Max(WalkPeak, Walked.OffsetCm.Size());
		}

		TestTrue(TEXT("and a sprint swings it further than a walk"), SprintPeak > WalkPeak);
		TestTrue(TEXT("while still obeying the hard rail"), SprintPeak <= R.MaxOffsetCm);
	}

	// ---- the flame has a shape, and the shape moves ----------------------
	//
	// 2026-12-01. The lamp passed every check it had while being, in motion,
	// four rigid cones changing brightness in unison. None of those checks
	// could have caught it: they all read one frame. These compare frames.
	{
		const FLLKLanternSputterRules S;

		// A tongue is never still for a second at a time. Sampled across six
		// seconds rather than two frames apart, because adjacent frames of a
		// slow noise are nearly equal by design and a test that only proves
		// THAT would pass on a flame frozen at a lean.
		float MinPitch = 1e9f;
		float MaxPitch = -1e9f;
		float MinHeight = 1e9f;
		float MaxHeight = -1e9f;
		for (int32 Frame = 0; Frame < 360; ++Frame)
		{
			const LLKLanternFeel::FLLKFlameSway Sway =
				LLKLanternFeel::FlameSway(Frame / 60.f, 1.f, S.DepthAtFullCharge, 1.7f, S);
			MinPitch = FMath::Min(MinPitch, Sway.PitchDegrees);
			MaxPitch = FMath::Max(MaxPitch, Sway.PitchDegrees);
			MinHeight = FMath::Min(MinHeight, Sway.HeightScale);
			MaxHeight = FMath::Max(MaxHeight, Sway.HeightScale);
		}

		TestTrue(TEXT("the flame leans, and keeps changing its mind over six seconds"),
			MaxPitch - MinPitch > 1.f);
		TestTrue(TEXT("and it breathes, so the silhouette changes as well as the angle"),
			MaxHeight - MinHeight > 0.02f);
		TestTrue(TEXT("but it never leans further than authored, so the tip stays inside "
					  "the chimney"),
			FMath::Max(FMath::Abs(MaxPitch), FMath::Abs(MinPitch)) <= S.FlameSwayDegrees + 0.01f);

		// **The phase column is the whole reason the flame is a flame.** Four
		// cones on one phase lean in lockstep, which is a mast tipping. This
		// is the assertion that would have failed the first version of this
		// feature, had it shipped with a bool instead of a phase.
		const LLKLanternFeel::FLLKFlameSway Inner =
			LLKLanternFeel::FlameSway(3.f, 1.f, S.DepthAtFullCharge, 1.7f, S);
		const LLKLanternFeel::FLLKFlameSway Outer =
			LLKLanternFeel::FlameSway(3.f, 1.f, S.DepthAtFullCharge, 6.3f, S);
		TestTrue(TEXT("two tongues on different phases lean differently on the same frame"),
			FMath::Abs(Inner.PitchDegrees - Outer.PitchDegrees) > 0.2f);

		// Constant volume, exactly: a tongue that stretches thins. Asserted
		// rather than trusted because the look depends on it - a flame scaled
		// uniformly reads as a mesh being pulsed.
		TestTrue(TEXT("a stretched tongue thins, holding the cone's volume"),
			FMath::IsNearlyEqual(
				Inner.WidthScale * Inner.WidthScale * Inner.HeightScale, 1.f, 0.002f));

		// A guttering flame thrashes. The dip has to reach the motion, or the
		// brightness, the colour and the shape are three effects that happen
		// to overlap rather than one event.
		float CalmSpan = 0.f;
		float GutterSpan = 0.f;
		for (int32 Frame = 0; Frame < 360; ++Frame)
		{
			const float T = Frame / 60.f;
			CalmSpan = FMath::Max(CalmSpan, FMath::Abs(
				LLKLanternFeel::FlameSway(T, 1.f, S.DepthAtFullCharge, 1.7f, S).PitchDegrees));
			GutterSpan = FMath::Max(GutterSpan, FMath::Abs(
				LLKLanternFeel::FlameSway(
					T, 1.f - S.DepthAtFullCharge, S.DepthAtFullCharge, 1.7f, S).PitchDegrees));
		}
		TestTrue(TEXT("and it thrashes harder at the bottom of a dip than at the top"),
			GutterSpan > CalmSpan);

		// Switched off means still, not subtly moving. The honest way to turn
		// a feature off is for its own zero to mean nothing at all.
		FLLKLanternSputterRules Off;
		Off.FlameSwayDegrees = 0.f;
		Off.FlameStretch = 0.f;
		const LLKLanternFeel::FLLKFlameSway Dead =
			LLKLanternFeel::FlameSway(4.f, 0.8f, 0.14f, 1.7f, Off);
		TestTrue(TEXT("zero amplitude holds the flame perfectly still"),
			Dead.PitchDegrees == 0.f && Dead.RollDegrees == 0.f
				&& Dead.HeightScale == 1.f && Dead.WidthScale == 1.f);

		// A hitch, a bad frame, a NaN out of a division nobody expected: the
		// flame may look wrong for a frame but it may not become a flame of
		// infinite height, which is a mesh filling the screen.
		const LLKLanternFeel::FLLKFlameSway Hostile = LLKLanternFeel::FlameSway(
			std::numeric_limits<float>::quiet_NaN(), -3.f, 9.f, 1.7f, S);
		TestTrue(TEXT("a NaN clock cannot produce an infinite flame"),
			FMath::IsFinite(Hostile.HeightScale) && Hostile.HeightScale > 0.f
				&& FMath::IsFinite(Hostile.PitchDegrees));
	}

	return true;
}

#endif
