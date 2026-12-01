// The lantern light's resolution, asserted. M1.3's placeholder.
//
// `tests/balance.test.mjs` asserts the authored numbers against each other -
// that the radius sits inside `aggroRadiusLit`, that the colour is warm, that
// the cone is a lantern's and not a torch's. This asserts something the Node
// suite structurally cannot: that the ENGINE applies those numbers, converted
// once through `LLKUnits`, to the actual light.
//
// The gap between those two is where this class could go wrong without any
// existing check noticing:
//
//   1. **The conversion.** `radiusStuds: 30` read straight into
//      `AttenuationRadius` is 30cm - a lantern that lights the keeper's own
//      boots. Row 61 makes `LLKUnits` the single authority, and this asserts
//      the call actually happens rather than trusting that it was written.
//   2. **The fallback agreeing with the data.** On the fallback path the
//      default IS the value, so a fallback that disagrees with
//      `data/lantern.json` is a silent disagreement - the exact bug already
//      found once in this project with `bAutoOffAtEmpty`.
//   3. **The cone's two halves.** The authored angle is the OUTER cone. If it
//      were applied to the inner one the lit area would be wrong while every
//      number in the asset stayed right.

#include "Data/LLKLanternData.h"
#include "Engine/Scene.h"
#include "Lantern/LLKLanternLightComponent.h"
#include "LLKUnits.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FLLKLanternLightTest,
	"LLK.Lantern.LightRules",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FLLKLanternLightTest::RunTest(const FString& Parameters)
{
	UE_LOG(LogTemp, Log, TEXT("LLK lantern light test reached RunTest."));

	ULLKLanternLightComponent* Light = NewObject<ULLKLanternLightComponent>(GetTransientPackage());

	// 1. It starts dark and unresolved. Row 5 makes being seen a decision,
	//    and a light that is on before anything resolved it would make the
	//    first second of a run a decision nobody got to make.
	TestFalse(TEXT("a new light is not visible"), Light->IsVisible());
	TestEqual(TEXT("and has resolved nothing yet"),
		Light->GetLightSource(), ELLKDataSource::Unresolved);

	// 2. With no asset it falls back, loudly and declaredly - the state a
	//    clean clone is in before `Tools/import_data.py` has run.
	//
	//    Cleared EXPLICITLY rather than relying on the default being unset.
	//    Since 2026-10-29 the default points at the importer's output path,
	//    so in an editor where that asset exists this test would otherwise
	//    resolve it and assert the fallback values against the asset's - and
	//    pass or fail depending on whether somebody had run the importer,
	//    which is not a test.
	//
	//    The fallback announces itself with a Warning rather than an Error by
	//    design: a clean clone is an expected state, not a broken one.
	Light->SetLanternData(TSoftObjectPtr<ULLKLanternData>());
	Light->ResolveAndApplyLight();
	TestEqual(TEXT("with no asset it reports the fallback"),
		Light->GetLightSource(), ELLKDataSource::Fallback);

	const FLLKLanternLightRules& Fallback = Light->GetResolvedRules();

	// 3. THE FALLBACK MUST AGREE WITH THE DATA. On this path the default IS
	//    the value, so these are the numbers the game runs on - and the one
	//    already-found bug of this exact shape in this project was a default
	//    that quietly disagreed with `lantern.json`.
	TestEqual(TEXT("the declared fallback radius matches lantern.json"), Fallback.RadiusStuds, 30.f);
	TestEqual(TEXT("the declared fallback cone matches lantern.json"), Fallback.ConeAngleDegrees, 110.f);
	// 25 -> 150 on 2026-12-01 with the exposure pin, not with the lantern.
	// See `_intensityRaisedNote` in data/lantern.json: the camera moved two
	// stops down to the light lab's measured optimum and 25 cd stopped
	// putting any pool on the floor. This assertion is the pairing itself -
	// the declared fallback and the JSON have to say the same number.
	TestEqual(TEXT("the declared fallback intensity matches lantern.json"), Fallback.Intensity, 150.f);
	TestTrue(TEXT("the declared fallback casts shadows, as lantern.json does"), Fallback.bCastsShadows);
	TestEqual(TEXT("the declared fallback colour is warm, as lantern.json is"), Fallback.WarmColor.R, 1.f);
	TestTrue(TEXT("and warm means r > g > b"),
		Fallback.WarmColor.R > Fallback.WarmColor.G && Fallback.WarmColor.G > Fallback.WarmColor.B);

	// 4. ROW 61, THE ONE THAT WOULD NOT LOOK LIKE A BUG. Read straight into
	//    AttenuationRadius, 30 studs is 30cm - a lantern lighting the keeper's
	//    own boots, which reads as a broken light rather than as wrong units.
	TestEqual(TEXT("the radius went through LLKUnits"),
		Light->AttenuationRadius, LLKUnits::DistanceFromStuds(30.f));
	TestEqual(TEXT("which is 840cm, not 30"), Light->AttenuationRadius, 840.f);

	// 5. The authored angle is the FULL beam, and Unreal's outer cone is a
	//    half angle. This asserted `OuterConeAngle == 110` until 2026-11-15,
	//    which was true of the property and false of the image: the renderer
	//    clamps at 88.9, so the light drawn was a 177.8-degree wash while
	//    this line passed. A test that reads the number the renderer discards
	//    is the same fault as counting a collision box on a mesh with no
	//    physics body.
	TestEqual(TEXT("the authored full beam is halved into the outer cone"),
		Light->OuterConeAngle, 55.f);
	TestTrue(TEXT("and the inner cone is strictly inside it"),
		Light->InnerConeAngle < Light->OuterConeAngle && Light->InnerConeAngle > 0.f);

	//    The one that would have caught it: what the RENDERER uses. Below the
	//    clamp these agree, and the day somebody authors a wider beam they
	//    stop agreeing and this fails instead of the image quietly changing.
	TestEqual(TEXT("and the renderer is not clamping it"),
		Light->GetEffectiveOuterConeDegrees(), Light->OuterConeAngle, 0.05f);
	//    **This guards the FALLBACK beam, and that is now the whole of its
	//    scope.** It was written when 110 was the only authored cone and a
	//    hemisphere could only mean the clamp bug of d65f19b. Since
	//    2026-11-30 the authored LEVELS are hood apertures - Open is 170,
	//    which IS very nearly a hemisphere and is meant to be: the hood
	//    lifted off a carried lamp throws light in almost every direction.
	//    So the distinction this line now makes is between a hemisphere
	//    nobody asked for, reached by a silent clamp, and one that is
	//    authored on purpose. The fallback is the former's territory.
	TestTrue(TEXT("so the drawn fallback beam is the authored one, not a clamped hemisphere"),
		Light->GetEffectiveOuterConeDegrees() * 2.f < 170.f);

	//    The bright core as a fraction of the beam.
	//
	//    **0.24 -> 0.12 on 2026-11-30**, with the expectation moved rather
	//    than loosened, the way tests/movement.test.mjs's ratio was. Chris:
	//    "the lantern is the problem, take it apart." With the light pitched
	//    60 degrees down and the hood opened, a quarter of the aperture at
	//    full brightness lands as a bright disc on the floor with a visible
	//    rim - a spotlight's hot spot, which is exactly the read being
	//    removed. Halving it puts nearly the whole pool in the gradient.
	TestEqual(TEXT("the inner cone is an eighth of the outer, so the pool has no rim"),
		Light->InnerConeAngle / Light->OuterConeAngle, 0.12f, 0.001f);

	TestEqual(TEXT("intensity reached the light"), Light->Intensity, 150.f);

	// THE BUG OF 2026-10-29, now asserted. The unit is what makes the number
	// mean anything: ULocalLightComponent defaults to Unitless with Intensity
	// 5000, so an authored 6 was not a dim lantern but 6 on a scale whose
	// normal value is five thousand - invisible, and indistinguishable from a
	// toggle that never fired. Pinning the unit is the fix; asserting it is
	// what stops a project setting from quietly undoing the fix.
	TestEqual(TEXT("the intensity unit is pinned to candelas"),
		Light->IntensityUnits, ELightUnits::Candelas);
	TestTrue(TEXT("and the lantern is bright enough to see at all"), Light->Intensity >= 20.f);
	TestTrue(TEXT("shadows reached the light"), Light->CastShadows);
	TestEqual(TEXT("the colour reached the light"), Light->LightColor.R, uint8(255));

	// 6. An asset wins over the fallback, and its numbers go through the same
	//    conversion. Values deliberately unlike the fallbacks so that a
	//    resolution which silently kept the fallback cannot pass.
	ULLKLanternData* Data = NewObject<ULLKLanternData>(GetTransientPackage());
	Data->Light.RadiusStuds = 11.f;
	Data->Light.ConeAngleDegrees = 50.f;
	Data->Light.Intensity = 2.f;
	Data->Light.bCastsShadows = false;
	Data->Light.WarmColor.R = 0.5f;
	Data->Light.WarmColor.G = 0.25f;
	Data->Light.WarmColor.B = 0.125f;

	Light->SetLanternData(Data);
	TestEqual(TEXT("an asset wins over the fallback"),
		Light->GetLightSource(), ELLKDataSource::Asset);
	TestEqual(TEXT("the asset's radius is the one reported"), Light->GetRadiusStuds(), 11.f);
	TestEqual(TEXT("and it went through the same conversion"),
		Light->AttenuationRadius, LLKUnits::DistanceFromStuds(11.f));
	// The asset authors a 50-degree FULL beam, so the outer half-angle is
	// 25. This expected 50 and would have passed only while the authored
	// number was being handed to Unreal unhalved - the bug the full-beam
	// change exists to fix, asserted as if it were the contract.
	TestEqual(TEXT("the asset's full beam is halved into the outer cone"),
		Light->OuterConeAngle, 25.f);
	TestEqual(TEXT("the asset's intensity reached the light"), Light->Intensity, 2.f);
	TestFalse(TEXT("the asset can turn shadows off"), Light->CastShadows);

	// 6b. **THE STALE-ASSET GUARD, found in playtest on 2026-10-29.**
	//
	//     DA_Lantern had been generated a day before the `light` block
	//     existed. The asset RESOLVED and handed back zeros, so this component
	//     reported "light from ULLKLanternData" and shone nothing - every
	//     declared-fallback guard in this project protects against a MISSING
	//     asset, and a stale one looks like data.
	//
	//     An asset that resolves must therefore be validated, not trusted.
	// The guard logs at Error severity, correctly - a stale asset is a real
	// defect, not a notice. Automation counts an Error as a failure, so it is
	// declared expected here rather than demoted to a Warning to make the
	// test quiet.
	AddExpectedError(TEXT("resolved but its `light` block is empty"),
		EAutomationExpectedErrorFlags::Contains, 0);

	ULLKLanternData* Stale = NewObject<ULLKLanternData>(GetTransientPackage());
	// Exactly what a pre-`light` asset deserialises to: the struct's own
	// zero defaults, with the movement block intact.
	Stale->Movement.WalkSpeed = 16.f;
	TestFalse(TEXT("a zeroed light block does not describe a real light"),
		Stale->Light.DescribesARealLight());

	Light->SetLanternData(Stale);
	TestEqual(TEXT("a stale asset is REFUSED and the fallback used instead"),
		Light->GetLightSource(), ELLKDataSource::Fallback);
	TestEqual(TEXT("so the radius is the declared 30 studs, not the asset's zero"),
		Light->GetRadiusStuds(), 30.f);
	TestTrue(TEXT("and the lantern still shines"), Light->Intensity >= 20.f);
	TestTrue(TEXT("with a real attenuation radius rather than none"),
		Light->AttenuationRadius > 1.f);

	// A partially-filled block is still not a light. Radius without intensity
	// is an invisible lantern; intensity without radius lights nothing.
	Stale->Light.RadiusStuds = 30.f;
	TestFalse(TEXT("radius alone is not a light"), Stale->Light.DescribesARealLight());
	Stale->Light.Intensity = 250.f;
	TestFalse(TEXT("radius and intensity without a cone is not a light"),
		Stale->Light.DescribesARealLight());
	Stale->Light.ConeAngleDegrees = 72.f;
	TestTrue(TEXT("all three present is a light"), Stale->Light.DescribesARealLight());

	// And now it is accepted, which proves the guard gates on the data rather
	// than refusing assets in general.
	//
	// Re-resolved directly rather than through SetLanternData, because that
	// early-returns on an unchanged pointer - the double-resolve fix from
	// earlier today. Mutating an asset in place does not re-resolve, which is
	// fine for real assets and a trap for a test. The test found it.
	Light->ResolveAndApplyLight();
	TestEqual(TEXT("a complete asset is accepted"),
		Light->GetLightSource(), ELLKDataSource::Asset);

	// Put the deliberately-unlike-fallback asset back for the idempotence
	// check below.
	Light->SetLanternData(Data);

	// 7. Resolution is idempotent. It is public so a live retune can be
	//    pushed without a restart, which only holds if calling it twice is
	//    the same as calling it once.
	const float RadiusAfterFirst = Light->AttenuationRadius;
	Light->ResolveAndApplyLight();
	TestEqual(TEXT("resolving twice changes nothing"), Light->AttenuationRadius, RadiusAfterFirst);
	TestEqual(TEXT("and still reports the asset"),
		Light->GetLightSource(), ELLKDataSource::Asset);

	// 8. Resolution never turns the light on. The lantern's state decides
	//    that and nothing else does - the arrow points one way, and a retune
	//    that lit every dark keeper would be a rule change disguised as a
	//    tuning change.
	TestFalse(TEXT("resolving the numbers does not light the lantern"), Light->IsVisible());

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
