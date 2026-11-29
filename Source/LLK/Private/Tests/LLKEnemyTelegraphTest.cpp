// Every machine must be audible before it is visible, and two of them were not.
//
// `data/enemies.json` opens with the rule: *"Every enemy must telegraph with
// sound before sight - that is an accessibility requirement, not polish."*
// Chris, 2026-11-29, on why that rule is load-bearing rather than a nicety:
//
// > *"all robots are hostile, they are programmed to do their job, and save
// > humanity. thats what makes all robots scary."*
//
// A machine that is always hostile has to announce itself every time, and for
// a month neither of the two enemies that exist in engine did:
//
//   * `ALLKWindowWalker::Act` broadcast `OnTelegraph` to **no subscriber**. A
//     mannequin woke and walked at a nine-year-old in total silence.
//   * `ALLKSweeper` played `/Engine/EngineSounds/1kSineTonePing` - a stock
//     engine test tone, under a member named `TemporaryCueSound`.
//
// All seven cues had been rendered by `assets/audio/make_cues.py`, committed,
// and left unimported, because `assets/MANIFEST.md` said the next step was to
// upload them and *"swap them into the rigs"* - a Roblox instruction in a
// project that moved to Unreal on 2026-10-27, so the step could never be
// taken. The failure was never a missing asset. It was a finished instruction
// pointing at a dead platform.
//
// **This test exists because the fix is a string.** Both cues are resolved by
// `ConstructorHelpers::FObjectFinder` on a `/Game/Audio/...` path. A typo, a
// rename, or a deleted asset silently yields null and the machine goes back to
// being silent, with no error and nothing in the log. That is this project's
// oldest failure shape - a correct system over an absent thing, with a clean
// log - and a CDO check is the cheapest place to refuse it.
//
// **What this does NOT prove:** that the cue is audible, correctly attenuated
// in a real room, or distinguishable by ear from the other six. Those need a
// listening pass. It proves the references resolve, they are not the
// placeholder, and the two enemies do not share one sound.

#include "Enemies/LLKSweeper.h"
#include "Enemies/LLKWindowWalker.h"
#include "LLKUnits.h"
#include "Misc/AutomationTest.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FLLKEnemyTelegraphTest,
	"LLK.Enemies.Telegraphs",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FLLKEnemyTelegraphTest::RunTest(const FString&)
{
	const ALLKWindowWalker* Walker = GetDefault<ALLKWindowWalker>();
	const ALLKSweeper* Sweeper = GetDefault<ALLKSweeper>();
	if (!TestNotNull(TEXT("the WindowWalker class has a default object"), Walker)
		|| !TestNotNull(TEXT("the Sweeper class has a default object"), Sweeper))
	{
		return false;
	}

	// ---- the mannequin, which had no sound at all ----------------------

	USoundBase* Wake = Walker->GetWakeCueForTest();
	if (!TestNotNull(TEXT("a WindowWalker has a wake cue to play at all"), Wake))
	{
		// Said explicitly, because a null here means the exact month-long
		// silence this test was written for has come back.
		AddError(TEXT("/Game/Audio/WindowWalker/window-walker-wake-v1 did not "
			"resolve. Run Tools/import_enemy_cues.py; the source is "
			"assets/audio/window-walker-wake-v1.wav."));
		return false;
	}

	const USoundAttenuation* WalkerCone = Walker->GetCueAttenuationForTest();
	if (TestNotNull(TEXT("the wake cue is spatialised"), WalkerCone))
	{
		TestTrue(TEXT("a mannequin's crack attenuates with distance"),
			WalkerCone->Attenuation.bAttenuate);
		TestTrue(TEXT("and is positional, so it tells you WHERE it woke"),
			WalkerCone->Attenuation.bSpatialize);

		// wakeRange is 32 studs in data/enemies.json. Heard exactly as far as
		// it can wake: a mannequin audible from across the floor stops being
		// something you discover by walking near it.
		// Cast through float explicitly: `AttenuationShapeExtents` is an
		// FVector, which is double under large-world coordinates, and the
		// units helper returns float.
		TestEqual(TEXT("full volume reaches the family's own 32-stud wakeRange"),
			static_cast<float>(WalkerCone->Attenuation.AttenuationShapeExtents.X),
			LLKUnits::DistanceFromStuds(32.f));
		TestTrue(TEXT("and it is quieter than the Sweeper's 38-stud cue"),
			WalkerCone->Attenuation.AttenuationShapeExtents.X
			< LLKUnits::DistanceFromStuds(38.f));
	}

	// ---- the Sweeper, which played an engine test tone ------------------

	USoundBase* Telegraph = Sweeper->GetTelegraphCueForTest();
	if (!TestNotNull(TEXT("a Sweeper has a real telegraph cue"), Telegraph))
	{
		AddError(TEXT("/Game/Audio/Sweeper/sweeper-telegraph-v1 did not "
			"resolve; the Sweeper has fallen back to 1kSineTonePing."));
		return false;
	}

	USoundBase* Fallback = Sweeper->GetFallbackCueForTest();
	TestTrue(TEXT("the telegraph is not the engine ping it used to be"),
		Telegraph != Fallback);
	TestTrue(TEXT("the telegraph does not live in /Engine"),
		!Telegraph->GetPathName().StartsWith(TEXT("/Engine/")));

	// ---- the per-enemy rule --------------------------------------------

	// make_cues.py builds each cue from a different MECHANISM rather than a
	// different knob on one sample, precisely so the families are tellable
	// apart. Sharing one asset between two enemies would defeat that before
	// anybody got as far as listening.
	TestTrue(TEXT("the mannequin and the floor machine do not share a sound"),
		Wake != Telegraph);

	return true;
}

#endif
