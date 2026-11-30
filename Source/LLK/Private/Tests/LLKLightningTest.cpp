// Pass-1 tests for Chris's 2026-11-28 answers: the lightning skeleton, the
// flash's narrow visibility rule, WindowWalkers holding in the dark, the
// lantern's sputter and dial, and the nine-year-old's body.

#include "Data/LLKEnemyDef.h"
#include "Enemies/LLKPerception.h"
#include "Enemies/LLKWindowWalkerBrain.h"
#include "Lantern/LLKLanternComponent.h"
#include "Lantern/LLKLanternFeel.h"
#include "Misc/AutomationTest.h"

#include <limits>
#include "Storm/LLKLightField.h"
#include "Storm/LLKLightning.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FLLKLightningStatesTest,
	"LLK.Lightning.States",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FLLKLightningStatesTest::RunTest(const FString& Parameters)
{
	FLLKLightningRules Rules;
	FLLKLightningClock Clock;

	TestEqual(TEXT("the storm starts dark"), Clock.State, ELLKStormPowerState::Dark);
	TestFalse(TEXT("and dark is not a flash window"), LLKLightning::IsFlashWindow(Clock));

	// Auto strikes are off by default: a thousand seconds of nothing.
	for (int32 Frame = 0; Frame < 1000; ++Frame)
	{
		Clock = LLKLightning::Advance(Clock, 1.f, Rules, 30.f);
	}
	TestEqual(TEXT("with auto strikes off, dark stays dark"), Clock.State, ELLKStormPowerState::Dark);

	Clock = LLKLightning::Strike(Clock);
	TestEqual(TEXT("a strike is a flash"), Clock.State, ELLKStormPowerState::Flash);
	TestTrue(TEXT("and the flash is the window"), LLKLightning::IsFlashWindow(Clock));

	Clock = LLKLightning::Advance(Clock, Rules.FlashSeconds + 0.001f, Rules, 30.f);
	TestEqual(TEXT("the flash becomes the surge"), Clock.State, ELLKStormPowerState::Surge);
	TestFalse(TEXT("and the surge is NOT a visibility window"), LLKLightning::IsFlashWindow(Clock));

	Clock = LLKLightning::Advance(Clock, Rules.SurgeSeconds + 0.001f, Rules, 30.f);
	TestEqual(TEXT("the surge becomes the stutter"), Clock.State, ELLKStormPowerState::Intermittent);
	TestFalse(TEXT("and neither is the stutter"), LLKLightning::IsFlashWindow(Clock));

	Clock = LLKLightning::Advance(Clock, Rules.IntermittentSeconds + 0.001f, Rules, 30.f);
	TestEqual(TEXT("and the stutter dies back to dark"), Clock.State, ELLKStormPowerState::Dark);

	Clock = LLKLightning::Brownout(Clock);
	TestEqual(TEXT("a brownout is its own state"), Clock.State, ELLKStormPowerState::Brownout);
	TestFalse(TEXT("and is not a visibility window"), LLKLightning::IsFlashWindow(Clock));
	Clock = LLKLightning::Advance(Clock, Rules.BrownoutSeconds + 0.001f, Rules, 30.f);
	TestEqual(TEXT("and it ends"), Clock.State, ELLKStormPowerState::Dark);

	// Auto: the first frame draws a gap rather than striking at once.
	FLLKLightningRules Auto = Rules;
	Auto.bAutoStrikes = true;
	FLLKLightningClock Timed;
	Timed = LLKLightning::Advance(Timed, 0.016f, Auto, 10.f);
	TestEqual(TEXT("auto does not strike on the frame it starts"), Timed.State, ELLKStormPowerState::Dark);
	Timed = LLKLightning::Advance(Timed, 9.9f, Auto, 10.f);
	TestEqual(TEXT("nor before its gap"), Timed.State, ELLKStormPowerState::Dark);
	Timed = LLKLightning::Advance(Timed, 0.2f, Auto, 10.f);
	TestEqual(TEXT("and strikes when it runs out"), Timed.State, ELLKStormPowerState::Flash);

	// Hostile input stays bounded.
	FLLKLightningClock Hostile = LLKLightning::Strike(FLLKLightningClock());
	Hostile = LLKLightning::Advance(Hostile, std::numeric_limits<float>::quiet_NaN(), Rules, std::numeric_limits<float>::quiet_NaN());
	TestTrue(TEXT("a NaN frame leaves a finite clock"), FMath::IsFinite(Hostile.SecondsInState));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FLLKLightningCircuitsTest,
	"LLK.Lightning.Circuits",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FLLKLightningCircuitsTest::RunTest(const FString& Parameters)
{
	const FLLKLightningRules Rules;
	FLLKLightningClock Clock;

	TestTrue(TEXT("dark drives no circuit"), LLKLightning::CircuitDrive(Clock, 0, Rules) < 0.f);

	Clock = LLKLightning::Strike(Clock);
	TestEqual(TEXT("the flash powers every circuit fully"), LLKLightning::CircuitDrive(Clock, 3, Rules), 1.f);

	Clock = LLKLightning::Brownout(Clock);
	TestEqual(TEXT("a brownout holds its fraction"), LLKLightning::CircuitDrive(Clock, 0, Rules), Rules.BrownoutDrive);

	// The stutter: only ever off or at its drive, and two circuits differ.
	FLLKLightningClock Stutter = LLKLightning::Strike(FLLKLightningClock());
	Stutter.State = ELLKStormPowerState::Intermittent;
	int32 Differ = 0;
	bool bOnlyTwoValues = true;
	for (int32 Step = 0; Step < 120; ++Step)
	{
		Stutter.SecondsInState = Step * 0.05f;
		const float A = LLKLightning::CircuitDrive(Stutter, 0, Rules);
		const float B = LLKLightning::CircuitDrive(Stutter, 1, Rules);
		bOnlyTwoValues &= (A == 0.f || A == Rules.IntermittentDrive) && (B == 0.f || B == Rules.IntermittentDrive);
		Differ += (A != B) ? 1 : 0;
	}
	TestTrue(TEXT("a stuttering circuit is off or at its drive, nothing between"), bOnlyTwoValues);
	TestTrue(TEXT("and two circuits do not stutter in lockstep"), Differ > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FLLKLightningFlashIsDetectabilityOnlyTest,
	"LLK.Lightning.FlashIsDetectabilityOnly",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FLLKLightningFlashIsDetectabilityOnlyTest::RunTest(const FString& Parameters)
{
	// Built exactly as `GetLitLightSources` builds a flash source.
	const FLLKLightningRules Rules;
	const FVector Keeper(500.f, -200.f, 90.f);
	FLLKLightSource Flash;
	Flash.Position = Keeper;
	Flash.Intensity = 0.f;
	Flash.RadiusCm = Rules.FlashRadiusCm;
	Flash.Detectability = Rules.FlashDetectability;
	const TArray<FLLKLightSource> Sources = {Flash};

	TestTrue(TEXT("a flash marks the keeper it falls on"),
		LLKLightField::DetectabilityAt(Sources, Keeper) >= LLKLightField::DetectabilityFloor);
	TestEqual(TEXT("but adds no brightness, so no relic reads by it"),
		LLKLightField::BrightnessAt(Sources, Keeper), 0.f);

	FVector Brightest;
	float Brightness = 0.f;
	TestFalse(TEXT("and gives the Warden no brightest position"),
		LLKLightField::FindBrightestPosition(Sources, Brightest, Brightness));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FLLKLightningWindowWalkerHoldsInTheDarkTest,
	"LLK.Lightning.WindowWalkerHoldsInTheDark",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FLLKLightningWindowWalkerHoldsInTheDarkTest::RunTest(const FString& Parameters)
{
	// Chris, 2026-11-28: "WindowWalkers stay put in the dark between
	// flashes." A storm of flashes - lit for a flash window, dark between -
	// and the walker must never be asked to move on a dark frame, whatever
	// state the flashes left it in.
	FLLKEnemyDef Def;
	Def.Family = ELLKEnemyFamily::WindowWalkers;
	Def.MoveSpeed = 4.f;
	Def.AudioTelegraphSeconds = 1.f;
	Def.WakeRange = 32.f;
	Def.SightRange = 36.f;
	Def.bWakeRequiresActiveLantern = true;

	FLLKNotice Seen;
	Seen.Sense = ELLKNoticeSense::Wake;
	Seen.Visibility = ELLKVisibility::Clear;
	Seen.bNoticed = true;

	const FLLKLightningRules Rules;
	constexpr float Frame = 1.f / 60.f;
	FLLKWindowWalkerMind Mind;
	int32 DarkFramesMoving = 0;
	int32 DarkFrames = 0;
	float Clock = 0.f;

	// Flashes every 0.4 s - far denser than any storm, so the telegraph has
	// every chance to complete across them if the dark did not reset it.
	for (int32 Step = 0; Step < 60 * 30; ++Step, Clock += Frame)
	{
		const bool bFlash = FMath::Fmod(Clock, 0.4f) < Rules.FlashSeconds;
		FLLKWindowWalkerSenses Senses;
		Senses.DeltaSeconds = Frame;
		if (bFlash)
		{
			Senses.Wake = Seen;
			Senses.Hold = Seen;
			Senses.LightPosition = FVector(400.f, 0.f, 0.f);
		}

		const FLLKWindowWalkerStep Result = LLKWindowWalkerBrain::Advance(Mind, Senses, Def);
		Mind = Result.Mind;
		if (!bFlash)
		{
			++DarkFrames;
			DarkFramesMoving += Result.Move != ELLKWindowWalkerMove::Hold ? 1 : 0;
		}
	}

	TestTrue(TEXT("the storm had dark frames to test"), DarkFrames > 0);
	TestEqual(TEXT("no dark frame between flashes moves a WindowWalker"), DarkFramesMoving, 0);

	// And from mid-walk, the first dark frame stops it.
	FLLKWindowWalkerMind Walking;
	Walking.State = ELLKWindowWalkerState::Walk;
	FLLKWindowWalkerSenses Dark;
	Dark.DeltaSeconds = Frame;
	const FLLKWindowWalkerStep Stop = LLKWindowWalkerBrain::Advance(Walking, Dark, Def);
	TestEqual(TEXT("a walking WindowWalker holds on the first dark frame"), Stop.Move, ELLKWindowWalkerMove::Hold);
	TestEqual(TEXT("and is Still again"), Stop.Mind.State, ELLKWindowWalkerState::Still);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FLLKLanternSputterTest,
	"LLK.Lantern.Sputter",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FLLKLanternSputterTest::RunTest(const FString& Parameters)
{
	const FLLKLanternSputterRules Rules;
	float FullLow = 1.f;
	float EmptyLow = 1.f;
	bool bBounded = true;
	for (int32 Step = 0; Step < 2000; ++Step)
	{
		const float T = Step * 0.013f;
		const float Full = LLKLanternFeel::SputterScale(T, 1.f, Rules);
		const float Empty = LLKLanternFeel::SputterScale(T, 0.f, Rules);
		bBounded &= Full <= 1.f && Full >= 1.f - Rules.DepthAtFullCharge - KINDA_SMALL_NUMBER;
		bBounded &= Empty <= 1.f && Empty >= 1.f - Rules.DepthAtEmpty - KINDA_SMALL_NUMBER;
		FullLow = FMath::Min(FullLow, Full);
		EmptyLow = FMath::Min(EmptyLow, Empty);
	}
	TestTrue(TEXT("the sputter never exceeds its authored depth"), bBounded);
	TestTrue(TEXT("a low lantern sputters harder than a full one"), EmptyLow < FullLow);
	TestTrue(TEXT("and hostile input is finite"),
		FMath::IsFinite(LLKLanternFeel::SputterScale(std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::quiet_NaN(), Rules)));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FLLKLanternDialTest,
	"LLK.Lantern.Dial",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FLLKLanternDialTest::RunTest(const FString& Parameters)
{
	ULLKLanternComponent* Lantern = NewObject<ULLKLanternComponent>();
	TestEqual(TEXT("an unturned dial is unresolved"), Lantern->GetLevelIndex(), static_cast<int32>(INDEX_NONE));

	Lantern->ApplyLevelForTest(1, 3);
	TestEqual(TEXT("the dial takes a level"), Lantern->GetLevelIndex(), 1);
	Lantern->ApplyLevelForTest(9, 3);
	TestEqual(TEXT("and clamps at the brightest, not wrapping"), Lantern->GetLevelIndex(), 2);
	Lantern->ApplyLevelForTest(-4, 3);
	TestEqual(TEXT("and at the dimmest"), Lantern->GetLevelIndex(), 0);
	Lantern->ApplyLevelForTest(2, 1);
	TestEqual(TEXT("with no levels imported it has exactly one"), Lantern->GetLevelIndex(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FLLKKeeperBodyTest,
	"LLK.Lantern.KeeperBody",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FLLKKeeperBodyTest::RunTest(const FString& Parameters)
{
	using namespace LLKLanternFeel;
	TestEqual(TEXT("the keeper is a 134 cm nine-year-old"), KeeperHeightCm, 134.f);
	TestEqual(TEXT("whose eye is 0.93 of his stature"),
		KeeperEyeHeightCm, KeeperHeightCm * KeeperEyeFractionOfStature, 0.01f);
	TestEqual(TEXT("and the camera the character builds is that eye"),
		KeeperCapsuleHalfHeightCm + KeeperCameraRelativeZCm, KeeperEyeHeightCm, 0.01f);
	TestTrue(TEXT("standing, the eye is inside the head"), KeeperEyeHeightCm < 2.f * KeeperCapsuleHalfHeightCm);

	const float CrouchedEye = KeeperCrouchedHalfHeightCm + KeeperCrouchedCameraRelativeZCm;
	TestTrue(TEXT("crouched, the eye is inside the crouched body"), CrouchedEye < 2.f * KeeperCrouchedHalfHeightCm);
	TestTrue(TEXT("and below the standing eye"), CrouchedEye < KeeperEyeHeightCm);

	const FVector Centre(0.f, 0.f, 500.f);
	TestEqual(TEXT("the crouched world eye uses the crouched offset"),
		static_cast<float>(KeeperEyeWorldPosition(Centre, true).Z), 500.f + KeeperCrouchedCameraRelativeZCm, 0.01f);
	TestEqual(TEXT("and the default is still the standing eye"),
		static_cast<float>(KeeperEyeWorldPosition(Centre).Z), 500.f + KeeperCameraRelativeZCm, 0.01f);
	return true;
}

#endif
