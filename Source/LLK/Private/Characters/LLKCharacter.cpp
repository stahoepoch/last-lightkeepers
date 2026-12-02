#include "Characters/LLKCharacter.h"

#include "Camera/CameraComponent.h"
#include "Engine/PostProcessVolume.h"
#include "EngineUtils.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "LLK.h"
#include "Lantern/LLKLanternFeel.h"
#include "Lantern/LLKLanternComponent.h"
#include "Lantern/LLKLanternLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Characters/LLKClimbComponent.h"
#include "Enemies/LLKHearing.h"
#include "Characters/LLKVitalsComponent.h"
#include "Loot/LLKInteractorComponent.h"
#include "Loot/LLKBurden.h"
#include "Run/LLKRunStateSubsystem.h"
#include "LLKUnits.h"
#include "Storm/LLKZonePressureSubsystem.h"
#include "Net/UnrealNetwork.h"
#include "HAL/IConsoleManager.h"

namespace
{
	// `Tools/shoot_map.ps1` sets this to 1 so every measured still is taken at
	// the map's pinned exposure, comparable with every still before it. Play
	// leaves it at 0 and gets the bounded, slow band on the keeper's camera.
	// **The dial Chris turns while he is standing in the room.**
	//
	// The exposure has been wrong for twenty rounds, and every one of those
	// rounds was somebody away from the game choosing a number, saving a map
	// and asking him to look. This makes the question answerable from inside
	// the store: walk to the spot that feels wrong, type one line, see it
	// change on the next frame, and the answer is a judgement made where the
	// judgement belongs rather than a guess made in a tool.
	//
	// It shifts the whole band in STOPS, which is the unit the eye actually
	// works in: +1 is half as much light reaching the film and a darker
	// picture, -1 is twice as much and a brighter one. The map's pin is still
	// the authority; this offsets what the camera brackets around it and
	// writes nothing to disk, so nothing here can quietly become the shipped
	// value. When he picks one, it goes into the map through
	// `BOSWELLS_EXPOSURE` and this returns to 0.
	TAutoConsoleVariable<float> CVarLLKExposureOffsetStops(
		TEXT("llk.Exposure.Offset"),
		0.f,
		TEXT("Shifts the keeper camera's exposure band, in stops, around the map's pin. ")
		TEXT("POSITIVE IS DARKER (+1 = one stop down, half the light). Live, not saved. ")
		TEXT("Try 0.5, 1, 1.5, 2 while walking, then put the chosen value in the map ")
		TEXT("with BOSWELLS_EXPOSURE and set this back to 0."),
		ECVF_Cheat);

	TAutoConsoleVariable<int32> CVarLLKExposurePinned(
		TEXT("llk.Exposure.Pinned"),
		0,
		TEXT("1 = the keeper camera adds no exposure override, so the map's pinned ")
		TEXT("PostProcessVolume values decide (measurement and screenshots). ")
		TEXT("0 = bounded, slow auto-exposure for play."),
		ECVF_Default);

	/**
	 * Turn the mocked housing across the view so a still can see it.
	 *
	 * **A wand is the first housing that cannot be photographed as carried.**
	 * The hanging lamps all presented their side to the eye; a wand points
	 * where the beam goes, so a first-person still shows a barrel receding
	 * end-on with its iris at the far end, facing away. That is exactly right
	 * in play and useless for choosing a shape.
	 *
	 * So this yaws the mock assembly alone - not `LanternBob`, which carries
	 * the light, and never `LanternAnchor`, which carries the gameplay. The
	 * same class of tool as `llk.Lantern.FlameTime`: the camera this project
	 * has cannot otherwise see the thing being judged.
	 */
	TAutoConsoleVariable<float> CVarLLKLanternPose(
		TEXT("llk.Lantern.Pose"),
		0.f,
		TEXT("Yaws the mocked housing by this many degrees, for photographing it. ")
		TEXT("Try 70. Moves no light and no gameplay node; 0 is as carried."),
		ECVF_Cheat);

	/**
	 * Which way the wand's iris is open: 0 Hooded, 1 Working, 2 Open.
	 *
	 * The authored levels in `data/lantern.json` are 8 studs / 80 degrees,
	 * 20 / 130 and 30 / 170, and on a wand they are three openings of a
	 * mechanical iris. This shows one of the three; it changes no reach, no
	 * cone and no detectability, so it is a picture of the dial rather than
	 * the dial.
	 */
	TAutoConsoleVariable<int32> CVarLLKLanternIris(
		TEXT("llk.Lantern.Iris"),
		1,
		TEXT("The wand's iris opening: 0 Hooded, 1 Working, 2 Open. Cosmetic - ")
		TEXT("it does not move reach, cone or detectability."),
		ECVF_Cheat);

	/**
	 * Throw the order's mark instead of a plain pool.
	 *
	 * **The *Present* verb is a sign, and a light function is a gobo.**
	 * `docs/THE-LANTERN.md`: at a service port the keeper *"focuses the
	 * lantern's inspection beam to present a valid maintenance pattern"*, and
	 * *"the building responds because the Lightkeeper's issued equipment is
	 * doing a job it recognises."* That is recognition by sign - the order in
	 * `PREMISE.md` is an inherited one that keeps records and keeps a light
	 * burning - and Unreal already has the mechanism: a light function
	 * material multiplies a light per pixel in its own projected space, which
	 * is exactly a patterned aperture plate.
	 *
	 * **It does not project yet, and the plumbing is not why.** A diagnostic
	 * confirmed the material reaches the light - `LightFunctionMaterial` reads
	 * back as `M_LLK_LanternSigil` on the frame of the capture - and the asset
	 * is `MD_LIGHT_FUNCTION` with its texture connected to emissive. The pool
	 * is nonetheless plain, which means the function is evaluating to one
	 * everywhere or being skipped. The leading suspicion is the one thing
	 * these stills cannot rule out from inside: `Tools/shoot_map.ps1` launches
	 * an UNCOOKED `-game` process, where a light function shader that has not
	 * been compiled yet falls back to no function rather than waiting - which
	 * looks exactly like this. The next thing to try is the editor viewport or
	 * a cook, not another material edit.
	 *
	 * A look test, not the verb. Nothing reads the mark yet, and a port that
	 * read one would be new gameplay rather than a housing.
	 */
	TAutoConsoleVariable<int32> CVarLLKLanternSigil(
		TEXT("llk.Lantern.Sigil"),
		0,
		TEXT("1 projects the order's mark through the lantern instead of a plain ")
		TEXT("pool. A look test for the Present verb; nothing reads it."),
		ECVF_Cheat);

	/**
	 * Which housing the keeper is holding, for choosing one.
	 *
	 * 0 is the hurricane lamp of rows 101-103, which `docs/THE-LANTERN.md`
	 * says the device is not. 1 is the lens head, 2 the louvred slab, 3 the
	 * caged core - three answers to the same question, which is how a sealed
	 * cell makes its four verbs legible in a hand. A cheat, and temporary:
	 * two of these get deleted the moment Chris picks one.
	 */
	TAutoConsoleVariable<int32> CVarLLKLanternForm(
		TEXT("llk.Lantern.Form"),
		0,
		TEXT("Which lantern housing to show: 0 the current lamp, 1 lens head, ")
		TEXT("2 louvred slab, 3 caged core, 4 armillary, 5 inspection wand in ")
		TEXT("primitives, 6 the same wand from authored masters. ")
		TEXT("For choosing one; the ")
		TEXT("ones that lose are going to be deleted."),
		ECVF_Cheat);

	/**
	 * Hold the flame at one moment of its life, so a still can show a moving
	 * thing.
	 *
	 * **Added 2026-12-01 because four stills of a moving flame came back
	 * pixel-identical.** The flame got a lean and a breath; four separate
	 * launches photographed from the same camera differed by not one pixel
	 * above noise inside the lamp, and the first reading of that is "the sway
	 * is not running". It was running. `Tools/shoot_map.ps1` fires its
	 * commands and its capture on the same frame of a freshly loaded map, so
	 * every launch photographs the same frame number - the presentation clock
	 * reads the same value in all of them, and a deterministic noise asked for
	 * the same time twice honestly answers the same pose.
	 *
	 * That is a property of the only camera this project has, and it means a
	 * moving thing is invisible to it. So the clock becomes an input: at zero
	 * or below the flame lives on the real presentation clock, and above it
	 * the flame is frozen at that many seconds. Four shots at four times are
	 * four frames of an animation, which is the thing that could not be seen.
	 *
	 * `llk.Lantern.FlameTime 3.4`. A cheat, like the grant below it.
	 */
	TAutoConsoleVariable<float> CVarLLKFlameTime(
		TEXT("llk.Lantern.FlameTime"),
		0.f,
		TEXT("Above zero, freezes the lamp's flame at that many seconds into its ")
		TEXT("noise, so a single still can be compared with another at a different ")
		TEXT("time. Zero or below uses the live clock."),
		ECVF_Cheat);

	/**
	 * Put a lit lantern in every keeper's hand, for looking at it.
	 *
	 * **Added 2026-12-01 because the lantern could not be photographed.** The
	 * boy starts with no lantern and it starts switched off, which is correct
	 * and is also why every still this project has ever rendered of Boswell's
	 * shows the store with no carried light in it. Chris is remote and a
	 * rendered frame is how either of us sees this game, so a lantern pass
	 * that cannot be put in a frame is a lantern pass nobody can check.
	 *
	 * `llk.Lantern.Grant [level]`, where level is an authored index -
	 * 0 Hooded, 1 Working, 2 Open. Server-side only, which is where
	 * possession and on/off are decided; on a client it does nothing and says
	 * so rather than appearing to work.
	 */
	FAutoConsoleCommandWithWorldAndArgs GLLKLanternGrant(
		TEXT("llk.Lantern.Grant"),
		TEXT("Grants and lights every keeper's lantern. Optional argument: authored "
			 "level index (0 Hooded, 1 Working, 2 Open). Cheat; for stills and walks."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(
			[](const TArray<FString>& Args, UWorld* World)
			{
				if (World == nullptr)
				{
					return;
				}

				int32 Granted = 0;
				for (TActorIterator<ALLKCharacter> It(World); It; ++It)
				{
					ULLKLanternComponent* Lantern = It->GetLantern();
					if (Lantern == nullptr || !It->HasAuthority())
					{
						continue;
					}

					Lantern->GrantLantern();
					if (Args.Num() > 0)
					{
						Lantern->SetLevelIndex(FCString::Atoi(*Args[0]));
					}
					Lantern->SetLanternOn(true);
					++Granted;
				}

				// Said out loud either way. A cheat that silently does nothing
				// on a client is how a dark screenshot gets read as a dark
				// lantern.
				UE_LOG(LogLLK, Warning,
					TEXT("llk.Lantern.Grant lit %d keeper lantern(s)%s."),
					Granted,
					Granted == 0
						? TEXT(" - no keeper with authority found, so nothing changed")
						: TEXT(""));
			}),
		ECVF_Cheat);
}

ALLKCharacter::ALLKCharacter()
{
	// Only drives the visible local lantern assembly below. Gameplay still
	// samples LanternAnchor, which remains stable beneath the camera.
	PrimaryActorTick.bCanEverTick = true;

	// Row 44: the camera is the keeper's head, not a setting on a boom. There
	// is no spring arm and no third-person branch to keep working.
	FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
	// The keeper is a boy, and his dimensions are authored in one place -
	// LLKLanternFeel - because the eye height the whole light and sight
	// system reads is DERIVED from the capsule and this camera offset. A
	// capsule set here and an eye declared there is exactly the pair that
	// header warns about.
	GetCapsuleComponent()->InitCapsuleSize(
		LLKLanternFeel::KeeperCapsuleRadiusCm,
		LLKLanternFeel::KeeperCapsuleHalfHeightCm);

	FirstPersonCamera->SetupAttachment(GetCapsuleComponent());
	FirstPersonCamera->SetRelativeLocation(
		FVector(0.f, 0.f, LLKLanternFeel::KeeperCameraRelativeZCm));
	FirstPersonCamera->bUsePawnControlRotation = true;

	// The UEFN mannequin is intentionally a co-op presentation body for now,
	// not a dishonest substitute for dedicated first-person arms. The owning
	// keeper never sees a torso clipping through their camera, while another
	// keeper can finally see an actual body carrying the shared lantern.
	//
	// This is optional presentation: movement, interaction and the gameplay
	// light field still run if the asset cannot resolve in a clean code-only
	// checkout. A proper first-person arm rig will replace only the local view.
	const ConstructorHelpers::FObjectFinder<USkeletalMesh> KeeperBody(
		TEXT("/Game/Characters/UEFN_Mannequin/Meshes/SKM_UEFN_Mannequin.SKM_UEFN_Mannequin"));
	if (KeeperBody.Succeeded())
	{
		GetMesh()->SetSkeletalMesh(KeeperBody.Object);
		// Feet on the capsule's floor, whatever the capsule is. The -89
		// here was the adult half-height plus one, and it would have left
		// a boy hanging 16cm in the air. The body is SetOwnerNoSee and
		// co-op is gone (row 89), so almost nobody will ever see it - but
		// an adult mannequin on a boy's capsule is still wrong and is
		// flagged in the proposal rather than quietly scaled here.
		GetMesh()->SetRelativeLocation(FVector(
			0.f, 0.f, -(LLKLanternFeel::KeeperCapsuleHalfHeightCm + 1.f)));
		GetMesh()->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
		GetMesh()->SetOwnerNoSee(true);
		GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	// One honest carried anchor: the mesh and the rendered cone live here, and
	// the light component reports this transform to gameplay. Cosmetic sway is
	// applied below this component, so a hand-feel pass cannot quietly move a
	// relic-read or enemy-perception source.
	LanternAnchor = CreateDefaultSubobject<USceneComponent>(TEXT("LanternAnchor"));
	LanternAnchor->SetupAttachment(FirstPersonCamera);
	// A hand lantern belongs low and to the side of the view.  The old pose was
	// almost eye-height and centred, so the temporary model read as a helmet
	// lamp while blocking the scene it was meant to illuminate.
	LanternAnchor->SetRelativeLocation(FVector(42.f, 25.f, -19.f));

	// This exists only so another keeper sees an instrument in a hand instead
	// of a light emerging from a camera. It must stay separate from
	// LanternAnchor: the latter is the stable gameplay source, and mesh pose
	// must never alter a relic read or an enemy's perception calculation.
	RemoteLanternAnchor = CreateDefaultSubobject<USceneComponent>(TEXT("RemoteLanternAnchor"));
	RemoteLanternAnchor->SetupAttachment(GetMesh(), TEXT("palm_r_Socket"));
	RemoteLanternAnchor->SetRelativeLocation(FVector(6.f, 0.f, -12.f));
	RemoteLanternAnchor->SetRelativeRotation(FRotator(0.f, 90.f, 0.f));

	// **The lamp swings here, and nothing above it moves.** 2026-12-01.
	//
	// One node between the honest anchor and everything you can see. The
	// light component writes its sway offset to this; the glass, cage, handle,
	// base and core glow are its children; so the bulb can no longer drift
	// out of the chamber it is supposed to be burning inside. See
	// `LanternSway` in the header for why that was the worst-looking thing
	// about the old lantern.
	LanternSway = CreateDefaultSubobject<USceneComponent>(TEXT("LanternSway"));
	LanternSway->SetupAttachment(LanternAnchor);

	// **Where the lamp is FRAMED, as opposed to where it honestly is.**
	//
	// The rebuilt lantern is 32 cm tall and it filled the corner of the
	// screen at the anchor's own pose. The obvious fix - nudge
	// `LanternAnchor` - is the one this architecture exists to refuse: that
	// node is what the storm, the Sweeper and every relic read resolve
	// through, and moving it to improve a composition would move the game.
	//
	// So the framing offset lives here instead, on the node that is already
	// allowed to move, and the feel filter sways around it:
	// `ULLKLanternLightComponent` captures this as its base pose. Down and
	// forward, so the lamp hangs below the sightline with the bail reaching
	// up into the lower corner rather than the hood sitting mid-frame.
	LanternSway->SetRelativeLocation(FVector(9.f, 1.f, -4.f));

	RemoteLanternSway = CreateDefaultSubobject<USceneComponent>(TEXT("RemoteLanternSway"));
	RemoteLanternSway->SetupAttachment(RemoteLanternAnchor);

	// The step cycle, below the sway so the two filters cannot overwrite each
	// other. See `LanternBob` in the header.
	LanternBob = CreateDefaultSubobject<USceneComponent>(TEXT("LanternBob"));
	LanternBob->SetupAttachment(LanternSway);

	RemoteLanternBob = CreateDefaultSubobject<USceneComponent>(TEXT("RemoteLanternBob"));
	RemoteLanternBob->SetupAttachment(RemoteLanternSway);

	Climb = CreateDefaultSubobject<ULLKClimbComponent>(TEXT("Climb"));

	Lantern = CreateDefaultSubobject<ULLKLanternComponent>(TEXT("Lantern"));

	// M1.3's placeholder, attached to the camera rather than the capsule: a
	// first-person keeper's light comes from where they are looking, and row
	// 44 makes the camera the head. Slightly below and ahead of the eye so the
	// cone is not perfectly centred on the crosshair, which reads as a held
	// object rather than as a headlamp.
	LanternLight = CreateDefaultSubobject<ULLKLanternLightComponent>(TEXT("LanternLight"));
	LanternLight->SetupAttachment(LanternBob);

	// Which node is cosmetic and which is honest, said out loud rather than
	// left to attachment order. `LanternSway` is what the feel filter moves;
	// `LanternAnchor` is what the storm, the Sweeper and relic legibility
	// read. With a moving node now in the chain, inferring the second from
	// `GetAttachParent()` would have quietly made the sway a gameplay input.
	LanternLight->SetGameplayAnchor(LanternAnchor);
	LanternLight->SetCosmeticRoot(LanternSway);

	// Inside the glass, just above the burner. The chamber runs from z -5.5
	// to +5.5 in the part table below and a flame sits low in a chimney, so
	// this is not its centre. A flame that renders outside its own glass is
	// the same mistake as one that swings out of it.
	LanternLight->SetRelativeLocation(FVector(0.f, 0.f, -2.f));

	// **A lantern hangs; it does not aim.** Chris, 2026-11-30: "the lantern is
	// the problem, take it apart."
	//
	// Until now this inherited the camera's rotation, so the light pointed
	// exactly where the keeper looked. That is a head torch. Everything else
	// about the lantern - the warm colour, the hood in the data's own
	// description, the glass and cage meshes on the character - describes a
	// carried lamp, and the one property that decides whether it reads as one
	// was the only one still saying flashlight.
	//
	// Pitched 60 degrees down. Not 90: a lamp carried at the side of the body
	// hangs plumb but is held slightly ahead, and straight down would put the
	// whole pool between the keeper's feet where his own body shadows it. At
	// 60 the pool lands a metre or two in front, the hood's edge still reaches
	// along the floor, and WHERE YOU LOOK STOPS DECIDING WHAT IS LIT - which
	// is the actual change. A bubble you carry into a room, not a beam you
	// point at it.
	//
	// Cosmetic by construction: `GetGameplayLightLocation` reads the anchor's
	// location and never this component's transform, so nothing about reach,
	// detectability, relic legibility or what the Sweeper notices moves by a
	// centimetre. Only the shape of the light does.
	LanternLight->SetRelativeRotation(FRotator(-60.f, 0.f, 0.f));

	// **The lamp, rebuilt as a lamp.** Chris, 2026-12-01: *"keep on the
	// lantern look. It's the future."*
	//
	// This was six engine primitives - a cylinder, two caps, two bars and a
	// block - and it read as what it was. It is now a railroad hurricane
	// lantern: a fuel font, a burner, a seven-segment glass chimney with a
	// four-cone flame burning inside it, a four-bar cage between two rings, a
	// flared conical hood, a vent chimney and a nine-segment wire bail.
	// Thirty-one parts. Still engine primitives and still explicitly a
	// placeholder for authored art, but a placeholder is what the player
	// looks at for months and this one is in frame every second of the game.
	//
	// Several of those parts earn their place twice over, because they block
	// light as well as describe a shape: the hood stops a hand lamp lighting
	// the ceiling, and the four cage uprights rake bars of shadow across the
	// floor as the keeper walks. That is the most recognisable thing a caged
	// lantern does, and the old assembly did none of it.
	//
	// Dimensions are centimetres against a 134 cm boy. The lamp is 11.4 cm
	// across and about 32 cm from the base of the font to the top of the
	// bail - a real railroad lantern's size, which is big in a child's hand.
	const ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(
		TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	const ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(
		TEXT("/Engine/BasicShapes/Cube.Cube"));
	const ConstructorHelpers::FObjectFinder<UStaticMesh> Cone(
		TEXT("/Engine/BasicShapes/Cone.Cone"));
	const ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(
		TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	const ConstructorHelpers::FObjectFinder<UMaterialInterface> LanternCoreMaterial(
		TEXT("/Game/LLK/Materials/MI_LLK_LanternCore_Working.MI_LLK_LanternCore_Working"));
	// The sigil plate. Optional by construction: a missing asset leaves the
	// lantern throwing a plain pool rather than failing to build a keeper.
	const ConstructorHelpers::FObjectFinder<UStaticMesh> WandBody(
		TEXT("/Game/LLK/Lantern/SM_LLK_LanternWand_Body.SM_LLK_LanternWand_Body"));
	const ConstructorHelpers::FObjectFinder<UStaticMesh> WandCell(
		TEXT("/Game/LLK/Lantern/SM_LLK_LanternWand_Cell.SM_LLK_LanternWand_Cell"));
	const ConstructorHelpers::FObjectFinder<UStaticMesh> WandBlade(
		TEXT("/Game/LLK/Lantern/SM_LLK_LanternWand_Blade.SM_LLK_LanternWand_Blade"));
	const ConstructorHelpers::FObjectFinder<UStaticMesh> WandBowl(
		TEXT("/Game/LLK/Lantern/SM_LLK_LanternWand_Bowl.SM_LLK_LanternWand_Bowl"));

	const ConstructorHelpers::FObjectFinder<UMaterialInterface> LanternSigilMaterial(
		TEXT("/Game/LLK/Materials/M_LLK_LanternSigil.M_LLK_LanternSigil"));
	if (LanternSigilMaterial.Succeeded())
	{
		LanternSigil = LanternSigilMaterial.Object;
	}

	enum class ELanternShape : uint8
	{
		// **Authored masters, not primitives.** 2026-12-01. The wand built out
		// of cubes made its three dial states unmistakable and its iris
		// unreadable: nine straight bars imply an aperture changing size and
		// cannot imply a spiral of overlapping curved leaves at the size the
		// head occupies in frame. `Tools/generate_lantern_wand.py` authors the
		// four shapes that needed to be shapes - a turned body with its
		// lattice and wheel, the sealed cell, ONE iris leaf, and the
		// reflector - and `Tools/import_lantern_wand.py` brings them in.
		//
		// The leaf is authored once and instanced nine times per stop, which
		// is how a real iris is built: the aperture is how far the ring of
		// leaves is pushed off the axis, so three states are one number
		// rather than three sets of geometry.
		WandBody,
		WandCell,
		WandBlade,
		WandBowl,
		Cylinder,
		Cube,
		// Apex up, base down. Engine's Cone is centred on its origin like the
		// other two (checked, 2026-12-01), so a cone is authored by its
		// centre and its size the same way everything else here is.
		Cone,
		// The one shape in the lamp with no straight edge on it, which is
		// what the bottom of a flame needs and a cone cannot give.
		Sphere,
	};

	struct FLanternPart
	{
		const TCHAR* Name;
		ELanternShape Shape;
		FVector CentreCm;
		// Cylinder and cone: (diameter, diameter, height). Cube: (x, y, z).
		// Engine primitives are one metre in every axis, so parts are
		// authored in centimetres and divided once, in one place. The old
		// code wrote raw scale vectors like (0.017, 0.015, 0.145) and nobody
		// could read a shape out of them.
		FVector SizeCm;
		float RollDegrees;
		// Casts a shadow from the lantern's own light.
		bool bBlocksLight;
		/**
		 * Non-zero makes this part of the flame, and says how brightly it
		 * burns relative to the material's authored `CoreEmissive` of 0.5.
		 *
		 * **The gradient is built out of geometry because it could not be
		 * built out of a shader.** A flame behind glass is bright low in the
		 * chimney and dies toward the cap; a chamber at one flat value reads
		 * as an orange tube with bars in front of it, which is exactly what
		 * the first stills of this lamp showed. The obvious fix is a vertical
		 * falloff in the material - and this build's Python exposes almost
		 * nothing on material expressions, no parameter names and no
		 * constants, so a graph written from a tool could not have been
		 * driven by the flicker at all. Stacked segments with their own
		 * instances get the same read, work with the one parameter the
		 * material actually has, and every one of them flickers.
		 *
		 * **Values above 1 are the hot core, and they only work because the
		 * glass is additive.** 2026-12-01: `M_LLK_LanternCore` was opaque,
		 * which made the chimney a wall - a wick inside it was hidden by the
		 * front of the segment around it, and no arrangement of geometry
		 * could have shown a core. `Tools/make_lantern_glass_additive.py`
		 * made it additive, which is both what a flame is physically
		 * (emission summed along the view ray) and the one blend mode that
		 * needs no sorting, so ten nested shells cannot pop between
		 * orderings as the keeper turns.
		 */
		float EmissiveScale;
		/**
		 * Non-zero makes this part a moving tongue of the flame, and its
		 * value is the tongue's phase in the noise.
		 *
		 * **One column, not a flag and a phase.** A bool saying "this moves"
		 * beside a number saying how is two fields that can disagree, and the
		 * disagreement that matters - a part marked as moving with no phase of
		 * its own - is the one that looks fine in a still: four cones sharing
		 * phase zero lean in perfect lockstep, which is a solid object tipping
		 * like a mast, not a flame. So the phase IS the flag, and a tongue
		 * cannot be enrolled without being given a life distinct from its
		 * neighbours'.
		 *
		 * The glass sleeve is deliberately zero. The chimney does not move;
		 * only what burns inside it does, and a chimney that breathed with the
		 * flame would say the glass was soft.
		 */
		float FlamePhase;
	};

	// Z 0 is the middle of the glass chamber. The light sits at z -2, just
	// above the burner, because that is where a flame is.
	static const FLanternPart Parts[] = {
		// The fuel font and its shoulder. Deliberately NOT blockers: a solid
		// disc immediately under the flame would stamp a hard black circle on
		// the floor at the keeper's feet, and the pool landing in front of him
		// is the whole reason the light is pitched down.
		{TEXT("Font"),      ELanternShape::Cylinder, FVector(0.f, 0.f, -11.0f), FVector(11.0f, 11.0f, 6.0f),  0.f, false, 0.f, 0.f},
		{TEXT("FontNeck"),  ELanternShape::Cylinder, FVector(0.f, 0.f,  -7.4f), FVector( 7.6f,  7.6f, 1.6f),  0.f, false, 0.f, 0.f},
		{TEXT("Burner"),    ELanternShape::Cylinder, FVector(0.f, 0.f,  -6.2f), FVector( 4.4f,  4.4f, 1.6f),  0.f, false, 0.f, 0.f},

		// **The chamber is one piece of glass, and the gradient moved into
		// the flame.** 2026-12-01, second pass.
		//
		// It was seven stacked cylinders carrying a brightness profile, which
		// was the right idea while the glass was opaque and the flame inside
		// it could not be seen. Additive glass changed what the seams do: a
		// cylinder's end cap is a disc, an additive disc adds wherever it is
		// drawn, and seven of them stacked drew seven bright ellipses up the
		// chimney. The lamp read as a coil of rings. There is no arrangement
		// of overlaps that hides a cap from a blend mode that cannot occlude.
		//
		// So the chimney is a single sleeve at an even brightness - which is
		// what a piece of glass IS - and the vertical falloff is now the
		// shape of the flame burning inside it, which is where the falloff
		// comes from in life. Six fewer primitives and no seams at all.
		{TEXT("Glass0"),    ELanternShape::Cylinder, FVector(0.f, 0.f,   0.0f), FVector( 8.40f, 8.40f, 11.0f), 0.f, false, 0.16f, 0.f},

		// **The flame itself, which the chimney did not have.** 2026-12-01.
		//
		// Until today the brightest thing the lamp could show was the chimney
		// wall, so the lantern was an evenly glowing tube: a lamp with no
		// wick in it, and nothing in frame to be the SOURCE of a light that
		// is supposed to be the only one the player has.
		//
		// Four cones NESTED rather than stacked, every one standing on the
		// burner at z -5.4 and each shorter and narrower than the last, with
		// a dim sphere around their feet. The sphere is there because a cone
		// has nothing but straight edges and a flame has none: four nested
		// cones alone read as a hard amber pyramid, a shape no fire makes.
		// Stacking was the first attempt and it read as a Christmas tree -
		// four hard silhouettes in a row, each one's base a visible step on
		// the one below. Nested, their edges never line up, and because the
		// glass is additive they SUM: four layers at the wick, one at the
		// tip, which is a teardrop clipping to white at the bottom and
		// falling to orange at the top. That clip is the hot core, and an oil
		// flame has one.
		//
		// Not blockers. A flame does not cast a shadow, and a shadow caster
		// four centimetres from the light it is inside would shadow the whole
		// floor the lamp is lighting.
		{TEXT("Halo0"),     ELanternShape::Sphere,   FVector(0.f, 0.f,  -2.2f), FVector( 7.40f, 7.40f, 9.0f), 0.f, false, 0.10f, 8.3f},
		{TEXT("Halo1"),     ELanternShape::Sphere,   FVector(0.f, 0.f,  -2.8f), FVector( 5.40f, 5.40f, 7.2f), 0.f, false, 0.14f, 9.7f},
		{TEXT("Halo2"),     ELanternShape::Sphere,   FVector(0.f, 0.f,  -3.4f), FVector( 3.60f, 3.60f, 5.4f), 0.f, false, 0.18f, 11.1f},
		{TEXT("Flame0"),    ELanternShape::Cone,     FVector(0.f, 0.f,  -1.9f), FVector( 3.60f, 3.60f, 7.0f), 0.f, false, 0.80f, 1.7f},
		{TEXT("Flame1"),    ELanternShape::Cone,     FVector(0.f, 0.f,  -2.4f), FVector( 2.70f, 2.70f, 6.0f), 0.f, false, 1.20f, 2.2f},
		{TEXT("Flame2"),    ELanternShape::Cone,     FVector(0.f, 0.f,  -3.0f), FVector( 1.80f, 1.80f, 4.8f), 0.f, false, 1.70f, 2.8f},
		{TEXT("Flame3"),    ELanternShape::Cone,     FVector(0.f, 0.f,  -3.6f), FVector( 1.05f, 1.05f, 3.6f), 0.f, false, 2.30f, 3.5f},

		// The cage. Four uprights on a 10 cm circle at 45, 135, 225 and 315
		// degrees - off the cardinal axes on purpose, so no bar sits exactly
		// along the keeper's line of sight and vanishes.
		{TEXT("CageNE"),    ELanternShape::Cube,     FVector( 3.5f,  3.5f, 0.0f), FVector(0.9f, 0.9f, 12.0f), 0.f, true,  0.f, 0.f},
		{TEXT("CageNW"),    ELanternShape::Cube,     FVector(-3.5f,  3.5f, 0.0f), FVector(0.9f, 0.9f, 12.0f), 0.f, true,  0.f, 0.f},
		{TEXT("CageSE"),    ELanternShape::Cube,     FVector( 3.5f, -3.5f, 0.0f), FVector(0.9f, 0.9f, 12.0f), 0.f, true,  0.f, 0.f},
		{TEXT("CageSW"),    ELanternShape::Cube,     FVector(-3.5f, -3.5f, 0.0f), FVector(0.9f, 0.9f, 12.0f), 0.f, true,  0.f, 0.f},

		// The rings the cage runs between. The lower one sits under the flame
		// and is not a blocker, for the same reason the font is not.
		{TEXT("RingLower"), ELanternShape::Cylinder, FVector(0.f, 0.f,  -5.6f), FVector(10.6f, 10.6f, 0.9f),  0.f, false, 0.f, 0.f},
		{TEXT("RingUpper"), ELanternShape::Cylinder, FVector(0.f, 0.f,   5.6f), FVector(10.6f, 10.6f, 0.9f),  0.f, true,  0.f, 0.f},

		// **The hood, now the shape a hood is.** It was a flat disc, which is
		// a lid; a hurricane lantern's hood is a flared cone, and the flare
		// is not decoration - it is what throws the light down and out rather
		// than letting it off the top. It remains the part that most changes
		// how the ROOM looks, because it is what stops a carried lamp washing
		// the ceiling of a store whose ceiling is supposed to be the darkest
		// thing in it.
		//
		// The vent stays a cylinder: a real one is a short chimney through
		// the hood's narrow top, and it reads as one poking out of the cone.
		{TEXT("Hood"),      ELanternShape::Cone,     FVector(0.f, 0.f,   8.2f), FVector(11.4f, 11.4f, 4.0f),  0.f, true,  0.f, 0.f},
		{TEXT("VentCap"),   ELanternShape::Cylinder, FVector(0.f, 0.f,   9.8f), FVector( 3.2f,  3.2f, 1.8f),  0.f, true,  0.f, 0.f},

		// **The bail, as an arc, and the sign that cost three builds.** A bail
		// is a bent wire and the bend is most of what says an object is
		// carried, so it is seven short segments on a circle: centre z 6.17,
		// radius 5.33, ends landing by the upper ring at y +-5.1 and the
		// crown passing 11.5, which is above the vent so the handle clears
		// the hood instead of growing out of it.
		//
		// It came back from the first two stills as separated spikes around
		// the hood, with gaps that the positions and lengths here cannot
		// produce - segments 4.5 cm long on a 2.2 cm step have no room to
		// leave a hole. Lengthening them did not close the gaps, which is the
		// clue: a chain that still breaks when its links are doubled is not
		// too short, it is pointing the wrong way. What settled it was
		// replacing the arc with two straight struts leaning in, which came
		// back leaning OUT. **A positive roll turns local +Z toward +Y**, the
		// opposite of the hand this table was authored with, so every segment
		// was rolled to the MIRROR of its own tangent: right at the crown,
		// where the tangent is horizontal either way, and increasingly wrong
		// toward the ends, which is exactly the pattern the stills showed.
		//
		// The rolls below are the tangent angle itself, not its negative.
		// Seven primitives for a handle is a lot, and it is the handle of the
		// object in frame every second of this game. Each is 2.8 cm on a
		// 2.2 cm step, which overlaps by a quarter: enough that a chain of
		// straight pieces reads as a curve, now that the pieces lie along it.
		{TEXT("Bail0"),     ELanternShape::Cube,     FVector(0.f, -5.067f,  7.822f), FVector(0.7f, 0.7f, 2.80f),   18.1f, false, 0.f, 0.f},
		{TEXT("Bail1"),     ELanternShape::Cube,     FVector(0.f, -3.960f,  9.738f), FVector(0.7f, 0.7f, 2.80f),   42.1f, false, 0.f, 0.f},
		{TEXT("Bail2"),     ELanternShape::Cube,     FVector(0.f, -2.167f, 11.040f), FVector(0.7f, 0.7f, 2.80f),   66.0f, false, 0.f, 0.f},
		{TEXT("Bail3"),     ELanternShape::Cube,     FVector(0.f,  0.000f, 11.500f), FVector(0.7f, 0.7f, 2.80f),   90.0f, false, 0.f, 0.f},
		{TEXT("Bail4"),     ELanternShape::Cube,     FVector(0.f,  2.167f, 11.040f), FVector(0.7f, 0.7f, 2.80f),  114.0f, false, 0.f, 0.f},
		{TEXT("Bail5"),     ELanternShape::Cube,     FVector(0.f,  3.960f,  9.738f), FVector(0.7f, 0.7f, 2.80f),  137.9f, false, 0.f, 0.f},
		{TEXT("Bail6"),     ELanternShape::Cube,     FVector(0.f,  5.067f,  7.822f), FVector(0.7f, 0.7f, 2.80f),  161.9f, false, 0.f, 0.f},
	};

	auto BuildLantern = [&](USceneComponent* Parent, bool bOnlyOwner,
		TArray<TObjectPtr<UStaticMeshComponent>>& OutParts,
		TArray<TObjectPtr<UStaticMeshComponent>>& OutGlass,
		TArray<FLLKFlameTongue>& OutFlame)
	{
		for (const FLanternPart& Part : Parts)
		{
			const FString SubobjectName = FString::Printf(
				TEXT("Lantern_%s_%s"), Part.Name, bOnlyOwner ? TEXT("Held") : TEXT("Seen"));
			UStaticMeshComponent* Piece =
				CreateDefaultSubobject<UStaticMeshComponent>(*SubobjectName);
			if (Piece == nullptr)
			{
				continue;
			}

			Piece->SetupAttachment(Parent);
			Piece->SetRelativeLocation(Part.CentreCm);
			Piece->SetRelativeRotation(FRotator(0.f, 0.f, Part.RollDegrees));
			Piece->SetRelativeScale3D(Part.SizeCm / 100.f);
			switch (Part.Shape)
			{
			case ELanternShape::Cube:  Piece->SetStaticMesh(Cube.Object);     break;
			case ELanternShape::Cone:   Piece->SetStaticMesh(Cone.Object);   break;
			case ELanternShape::Sphere: Piece->SetStaticMesh(Sphere.Object); break;
			default:                   Piece->SetStaticMesh(Cylinder.Object); break;
			}
			Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Piece->SetOnlyOwnerSee(bOnlyOwner);
			Piece->SetOwnerNoSee(!bOnlyOwner);

			// **The lamp is a silhouette, not a lit object.** 2026-12-01.
			//
			// These parts sit two to eighteen centimetres from a light.
			// Inverse square does not care that they are small: at five
			// centimetres a 15 cd source puts six thousand lux on the cage,
			// and the first still of the overhauled lantern showed a blown
			// white bar where a lamp should be - the brightest thing in a
			// frame whose whole point was darkness.
			//
			// A lighting channel no light in this game uses makes them
			// receive nothing, which is both the fix and the correct look: a
			// real lantern is a dark cage read against its own glowing
			// chamber, and the chamber is emissive, so it needs no light.
			Piece->SetLightingChannels(false, true, false);

			// Only the parts that are supposed to block light do. A hood that
			// blocks nothing is a glowing ball; a font that blocks everything
			// is a black disc underfoot.
			Piece->SetCastShadow(Part.bBlocksLight);
			if (Part.bBlocksLight)
			{
				// Centimetres from the source, where a whole-scene shadow map
				// has no resolution to spare. An inset shadow is the one
				// built for geometry this close to a light.
				Piece->bCastInsetShadow = true;
			}

			if (Part.EmissiveScale > 0.f && LanternCoreMaterial.Succeeded())
			{
				Piece->SetMaterial(0, LanternCoreMaterial.Object);
				OutGlass.Add(Piece);
			}

			// The pose is recorded here rather than read back off the
			// component later, because `MoveFlame` rebuilds the transform
			// from the authored pose every frame instead of nudging the last
			// one. See `FLLKFlameTongue`.
			if (Part.FlamePhase != 0.f)
			{
				FLLKFlameTongue Tongue;
				Tongue.Piece = Piece;
				Tongue.CentreCm = Part.CentreCm;
				Tongue.SizeCm = Part.SizeCm;
				Tongue.PhaseOffset = Part.FlamePhase;
				OutFlame.Add(Tongue);
			}

			OutParts.Add(Piece);
		}
	};

	BuildLantern(LanternBob, true, LanternParts, LanternGlass, LanternFlame);
	BuildLantern(RemoteLanternBob, false, RemoteLanternParts, RemoteLanternGlass, RemoteLanternFlame);

	// The profile, once. Both lamps are built from the same table in the same
	// order, so one array of scales indexes either set - and deriving it from
	// the table rather than restating it is what stops a sixth glass segment
	// being added with no brightness of its own.
	for (const FLanternPart& Part : Parts)
	{
		if (Part.EmissiveScale > 0.f)
		{
			LanternGlassScales.Add(Part.EmissiveScale);
		}
	}

	// ---------------------------------------------------------------------
	// **Three futuristic housings, built beside the current lamp rather than
	// over it.** Chris, 2026-12-01: *"i think we are being super literal with
	// it being a lamp. its futuristic so it needs to be futuristic, and
	// logical/functional."* Then: *"make me a pic of each one."*
	//
	// `docs/THE-LANTERN.md` already specifies the device and I had not read
	// it: a standardized Lightkeeper inspection lantern with a **sealed power
	// cell**, serviced at Lanternhold, whose core stays powered and audibly
	// humming behind a shutter that only closes visible spill. There is no
	// wick in that object. The hurricane lamp above it is wrong by fiction,
	// and it stays intact until Chris picks what replaces it - a mockup is
	// not a reason to delete the only lamp that currently works.
	//
	// Each of these has to make four verbs legible in the hand, which is what
	// the doc's control table asks of the housing and what decides the shape:
	// master power with a committed warm-up, a shutter that kills spill but
	// not the core, a three-state hood (Hooded 80 / Working 130 / Open 170),
	// and *Present* - a focused inspection beam a service port recognises.
	// All three are drawn here in **Working**, the middle state.
	//
	// Switch with `llk.Lantern.Form 1|2|3`; 0 is the lamp above.
	struct FLanternMockPart
	{
		/** 1 Lens head, 2 Louvred slab, 3 Caged core, 4 Armillary, 5 Wand. */
		int32 Form;
		/**
		 * Which dial state this part belongs to, or -1 for all of them.
		 *
		 * The wand's hood is a mechanical iris and the three authored levels
		 * are three openings, so the only way to SEE Hooded against Open is
		 * to build all three and show one. `llk.Lantern.Iris 0|1|2`.
		 */
		int32 Iris;
		const TCHAR* Name;
		ELanternShape Shape;
		FVector CentreCm;
		FVector SizeCm;
		/** Full rotation, not just roll: the louvres need a pitch and the iris a yaw. */
		FRotator Rotation;
		bool bBlocksLight;
		/** Non-zero is emitter, scaled off the material's authored CoreEmissive. */
		float EmissiveScale;
	};

	// **Created BEFORE the parts that attach to it**, which is not a style
	// point: `SetupAttachment(nullptr)` does not fail, it leaves the piece
	// unparented, and an unparented mock renders nowhere near the keeper.
	// Two stills were spent on a framing problem that was this.
	// The mocks hang off their own node so a display pose can turn them
	// without turning the light, which lives on the bob.
	LanternMockRoot = CreateDefaultSubobject<USceneComponent>(TEXT("LanternMockRoot"));
	LanternMockRoot->SetupAttachment(LanternBob);

	static const FLanternMockPart MockParts[] = {
		// ---- 1. The lens head ------------------------------------------
		//
		// A machined barrel: sealed cell in the body, emitter behind a thick
		// amber lens at the HEAD, which is at the bottom because the light
		// goes down. The bladed collar around the lens is the hood - its
		// three detents are Hooded, Working and Open - and the sprung sleeve
		// above it is the shutter, drawn retracted. Two verbs, two separate
		// mechanisms, which is what the doc means when it insists the verbs
		// are non-redundant.
		{1, -1, TEXT("A_GripL"),   ELanternShape::Cube,     FVector(0.f, -3.2f, 12.6f), FVector(0.9f, 0.9f, 4.4f),  FRotator::ZeroRotator,        false, 0.f},
		{1, -1, TEXT("A_GripR"),   ELanternShape::Cube,     FVector(0.f,  3.2f, 12.6f), FVector(0.9f, 0.9f, 4.4f),  FRotator::ZeroRotator,        false, 0.f},
		{1, -1, TEXT("A_GripBar"), ELanternShape::Cube,     FVector(0.f,  0.0f, 15.0f), FVector(0.9f, 7.3f, 0.9f),  FRotator::ZeroRotator,        false, 0.f},
		{1, -1, TEXT("A_Cap"),     ELanternShape::Cylinder, FVector(0.f,  0.0f, 10.0f), FVector(6.2f, 6.2f, 1.6f),  FRotator::ZeroRotator,        true,  0.f},
		{1, -1, TEXT("A_Cell"),    ELanternShape::Cylinder, FVector(0.f,  0.0f,  4.8f), FVector(7.2f, 7.2f, 9.0f),  FRotator::ZeroRotator,        true,  0.f},
		{1, -1, TEXT("A_Band0"),   ELanternShape::Cylinder, FVector(0.f,  0.0f,  7.0f), FVector(7.9f, 7.9f, 0.9f),  FRotator::ZeroRotator,        true,  0.f},
		{1, -1, TEXT("A_Band1"),   ELanternShape::Cylinder, FVector(0.f,  0.0f,  2.6f), FVector(7.9f, 7.9f, 0.9f),  FRotator::ZeroRotator,        true,  0.f},
		{1, -1, TEXT("A_Neck"),    ELanternShape::Cylinder, FVector(0.f,  0.0f, -0.6f), FVector(5.6f, 5.6f, 1.8f),  FRotator::ZeroRotator,        true,  0.f},
		{1, -1, TEXT("A_Sleeve"),  ELanternShape::Cylinder, FVector(0.f,  0.0f, -2.2f), FVector(11.2f, 11.2f, 2.4f), FRotator::ZeroRotator,       true,  0.f},
		{1, -1, TEXT("A_Head"),    ELanternShape::Cylinder, FVector(0.f,  0.0f, -3.9f), FVector(10.4f, 10.4f, 2.6f), FRotator::ZeroRotator,       true,  0.f},
		// **The window band, and the finding that put it there.** 2026-12-01.
		// The first still of this housing was a black stick: a sealed emitter
		// aimed at the floor is invisible from the eye that carries it, so
		// the keeper holds an unlit object over a lit pool. That is correct
		// physics and a terrible instrument - you cannot tell at a glance
		// whether your own lantern is on, and neither can anything that eats
		// light. A real inspection lamp answers it the same way: the lens
		// sits proud of its housing and the head carries a window band, so
		// the source is legible from the side without aiming it at an eye.
		{1, -1, TEXT("A_Window"),  ELanternShape::Cylinder, FVector(0.f,  0.0f, -4.4f), FVector(10.6f, 10.6f, 1.9f), FRotator::ZeroRotator,       false, 0.55f},
		{1, -1, TEXT("A_Seam"),    ELanternShape::Cylinder, FVector(0.f,  0.0f, -3.1f), FVector(11.3f, 11.3f, 0.5f), FRotator::ZeroRotator,       false, 0.90f},
		{1, -1, TEXT("A_Lens"),    ELanternShape::Cylinder, FVector(0.f,  0.0f, -6.6f), FVector(9.2f, 9.2f, 1.6f),  FRotator::ZeroRotator,        false, 1.00f},
		{1, -1, TEXT("A_Pupil"),   ELanternShape::Cylinder, FVector(0.f,  0.0f, -7.0f), FVector(5.4f, 5.4f, 1.4f),  FRotator::ZeroRotator,        false, 2.20f},
		// The iris, eight blades on a circle, each turned off its own radius
		// so they read as overlapping rather than as a sunburst of spokes.
		{1, -1, TEXT("A_Iris0"), ELanternShape::Cube, FVector( 3.90f,  0.00f, -5.7f), FVector(3.4f, 0.55f, 0.55f), FRotator(0.f,  62.f, 0.f), true, 0.f},
		{1, -1, TEXT("A_Iris1"), ELanternShape::Cube, FVector( 2.76f,  2.76f, -5.7f), FVector(3.4f, 0.55f, 0.55f), FRotator(0.f, 107.f, 0.f), true, 0.f},
		{1, -1, TEXT("A_Iris2"), ELanternShape::Cube, FVector( 0.00f,  3.90f, -5.7f), FVector(3.4f, 0.55f, 0.55f), FRotator(0.f, 152.f, 0.f), true, 0.f},
		{1, -1, TEXT("A_Iris3"), ELanternShape::Cube, FVector(-2.76f,  2.76f, -5.7f), FVector(3.4f, 0.55f, 0.55f), FRotator(0.f, 197.f, 0.f), true, 0.f},
		{1, -1, TEXT("A_Iris4"), ELanternShape::Cube, FVector(-3.90f,  0.00f, -5.7f), FVector(3.4f, 0.55f, 0.55f), FRotator(0.f, 242.f, 0.f), true, 0.f},
		{1, -1, TEXT("A_Iris5"), ELanternShape::Cube, FVector(-2.76f, -2.76f, -5.7f), FVector(3.4f, 0.55f, 0.55f), FRotator(0.f, 287.f, 0.f), true, 0.f},
		{1, -1, TEXT("A_Iris6"), ELanternShape::Cube, FVector( 0.00f, -3.90f, -5.7f), FVector(3.4f, 0.55f, 0.55f), FRotator(0.f, 332.f, 0.f), true, 0.f},
		{1, -1, TEXT("A_Iris7"), ELanternShape::Cube, FVector( 2.76f, -2.76f, -5.7f), FVector(3.4f, 0.55f, 0.55f), FRotator(0.f,  17.f, 0.f), true, 0.f},

		// ---- 2. The louvred slab ---------------------------------------
		//
		// Issued bulkhead kit: a wide amber panel behind a stack of rotating
		// louvre fins. Fin angle is the hood; fins snapped shut is the
		// shutter. The fins rake bars of shadow across the floor as the
		// keeper walks, which is the one thing the hurricane lamp's cage did
		// that was worth keeping - now for a functional reason instead of a
		// decorative one. Its weakness is honest: one mechanism serving two
		// verbs the doc wants kept distinct.
		{2, -1, TEXT("B_GripL"),   ELanternShape::Cube,     FVector(0.f, -3.0f, 13.0f), FVector(0.9f, 0.9f, 4.0f),  FRotator::ZeroRotator, false, 0.f},
		{2, -1, TEXT("B_GripR"),   ELanternShape::Cube,     FVector(0.f,  3.0f, 13.0f), FVector(0.9f, 0.9f, 4.0f),  FRotator::ZeroRotator, false, 0.f},
		{2, -1, TEXT("B_GripBar"), ELanternShape::Cube,     FVector(0.f,  0.0f, 15.2f), FVector(0.9f, 6.9f, 0.9f),  FRotator::ZeroRotator, false, 0.f},
		{2, -1, TEXT("B_Cell"),    ELanternShape::Cube,     FVector(0.f,  0.0f,  9.2f), FVector(6.4f, 4.6f, 3.4f),  FRotator::ZeroRotator, true,  0.f},
		{2, -1, TEXT("B_Body"),    ELanternShape::Cube,     FVector(0.f,  0.0f,  1.6f), FVector(10.4f, 5.4f, 11.2f), FRotator::ZeroRotator, true, 0.f},
		{2, -1, TEXT("B_CheekL"),  ELanternShape::Cube,     FVector(-4.9f, 0.0f, -5.6f), FVector(0.8f, 5.4f, 4.4f),  FRotator::ZeroRotator, true,  0.f},
		{2, -1, TEXT("B_CheekR"),  ELanternShape::Cube,     FVector( 4.9f, 0.0f, -5.6f), FVector(0.8f, 5.4f, 4.4f),  FRotator::ZeroRotator, true,  0.f},
		// The same window band as the lens head, for the same reason: the
		// first still of this slab was a black rectangle with one orange
		// sliver leaking out of it, which is less legible than the oil lamp
		// it is meant to replace. A seam of light around the housing is what
		// says "this is lit" from any side.
		{2, -1, TEXT("B_Seam"),    ELanternShape::Cube,     FVector(0.f,  0.0f, -3.2f), FVector(10.6f, 5.6f, 0.6f), FRotator::ZeroRotator, false, 0.75f},
		{2, -1, TEXT("B_Window"),  ELanternShape::Cube,     FVector(0.f,  0.0f, -4.4f), FVector(10.2f, 5.2f, 1.8f), FRotator::ZeroRotator, false, 0.45f},
		{2, -1, TEXT("B_Panel"),   ELanternShape::Cube,     FVector(0.f,  0.0f, -5.4f), FVector(9.2f, 4.4f, 1.1f),  FRotator::ZeroRotator, false, 1.00f},
		{2, -1, TEXT("B_PanelHot"),ELanternShape::Cube,     FVector(0.f,  0.0f, -5.7f), FVector(6.8f, 2.8f, 0.9f),  FRotator::ZeroRotator, false, 2.10f},
		// Five fins, pitched so they shade the panel from the side a keeper
		// is NOT standing in. Working is a little under half closed.
		{2, -1, TEXT("B_Fin0"), ELanternShape::Cube, FVector(0.f, -1.80f, -7.1f), FVector(9.6f, 2.2f, 0.5f), FRotator(0.f, 0.f, 38.f), true, 0.f},
		{2, -1, TEXT("B_Fin1"), ELanternShape::Cube, FVector(0.f, -0.90f, -7.1f), FVector(9.6f, 2.2f, 0.5f), FRotator(0.f, 0.f, 38.f), true, 0.f},
		{2, -1, TEXT("B_Fin2"), ELanternShape::Cube, FVector(0.f,  0.00f, -7.1f), FVector(9.6f, 2.2f, 0.5f), FRotator(0.f, 0.f, 38.f), true, 0.f},
		{2, -1, TEXT("B_Fin3"), ELanternShape::Cube, FVector(0.f,  0.90f, -7.1f), FVector(9.6f, 2.2f, 0.5f), FRotator(0.f, 0.f, 38.f), true, 0.f},
		{2, -1, TEXT("B_Fin4"), ELanternShape::Cube, FVector(0.f,  1.80f, -7.1f), FVector(9.6f, 2.2f, 0.5f), FRotator(0.f, 0.f, 38.f), true, 0.f},

		// ---- 3. The caged core -----------------------------------------
		//
		// `PREMISE.md`: *"a lantern is not only a thing that reveals you. It
		// is a small sun, and you are feeding them."* Taken literally - a
		// visible sphere of charged amber medium in a cradle behind a guard,
		// under a shade that rotates around it. **How much of the sphere is
		// uncovered IS the aperture**, so the keeper's detectability is
		// legible on the object itself rather than on a HUD. The shutter
		// spins the shade closed into a shell; the sphere is still lit inside
		// it, and still audible.
		{3, -1, TEXT("C_Bail0"), ELanternShape::Cube, FVector(0.f, -5.067f, 11.8f), FVector(0.7f, 0.7f, 2.80f),  FRotator(0.f, 0.f,  18.1f), false, 0.f},
		{3, -1, TEXT("C_Bail1"), ELanternShape::Cube, FVector(0.f, -3.960f, 13.7f), FVector(0.7f, 0.7f, 2.80f),  FRotator(0.f, 0.f,  42.1f), false, 0.f},
		{3, -1, TEXT("C_Bail2"), ELanternShape::Cube, FVector(0.f, -2.167f, 15.0f), FVector(0.7f, 0.7f, 2.80f),  FRotator(0.f, 0.f,  66.0f), false, 0.f},
		{3, -1, TEXT("C_Bail3"), ELanternShape::Cube, FVector(0.f,  0.000f, 15.5f), FVector(0.7f, 0.7f, 2.80f),  FRotator(0.f, 0.f,  90.0f), false, 0.f},
		{3, -1, TEXT("C_Bail4"), ELanternShape::Cube, FVector(0.f,  2.167f, 15.0f), FVector(0.7f, 0.7f, 2.80f),  FRotator(0.f, 0.f, 114.0f), false, 0.f},
		{3, -1, TEXT("C_Bail5"), ELanternShape::Cube, FVector(0.f,  3.960f, 13.7f), FVector(0.7f, 0.7f, 2.80f),  FRotator(0.f, 0.f, 137.9f), false, 0.f},
		{3, -1, TEXT("C_Bail6"), ELanternShape::Cube, FVector(0.f,  5.067f, 11.8f), FVector(0.7f, 0.7f, 2.80f),  FRotator(0.f, 0.f, 161.9f), false, 0.f},
		{3, -1, TEXT("C_Cell"),     ELanternShape::Cylinder, FVector(0.f, 0.f,  9.4f), FVector(5.6f, 5.6f, 3.8f),  FRotator::ZeroRotator, true,  0.f},
		{3, -1, TEXT("C_Shade"),    ELanternShape::Cone,     FVector(0.f, 0.f,  4.8f), FVector(12.4f, 12.4f, 5.4f), FRotator::ZeroRotator, true, 0.f},
		{3, -1, TEXT("C_ShadeRim"), ELanternShape::Cylinder, FVector(0.f, 0.f,  2.2f), FVector(12.6f, 12.6f, 0.9f), FRotator::ZeroRotator, true, 0.f},
		{3, -1, TEXT("C_GuardNE"),  ELanternShape::Cube,     FVector( 3.6f,  3.6f, -2.6f), FVector(0.8f, 0.8f, 10.2f), FRotator::ZeroRotator, true, 0.f},
		{3, -1, TEXT("C_GuardNW"),  ELanternShape::Cube,     FVector(-3.6f,  3.6f, -2.6f), FVector(0.8f, 0.8f, 10.2f), FRotator::ZeroRotator, true, 0.f},
		{3, -1, TEXT("C_GuardSE"),  ELanternShape::Cube,     FVector( 3.6f, -3.6f, -2.6f), FVector(0.8f, 0.8f, 10.2f), FRotator::ZeroRotator, true, 0.f},
		{3, -1, TEXT("C_GuardSW"),  ELanternShape::Cube,     FVector(-3.6f, -3.6f, -2.6f), FVector(0.8f, 0.8f, 10.2f), FRotator::ZeroRotator, true, 0.f},
		// The cradle is a ring and is NOT a blocker, for the reason the
		// hurricane lamp's font is not: a solid disc under the emitter stamps
		// a hard black circle on the floor at the keeper's feet, and the pool
		// landing in front of him is the whole reason light is pitched down.
		{3, -1, TEXT("C_Cradle"),   ELanternShape::Cylinder, FVector(0.f, 0.f, -7.8f), FVector(9.8f, 9.8f, 1.8f),  FRotator::ZeroRotator, false, 0.f},
		{3, -1, TEXT("C_Halo"),     ELanternShape::Sphere,   FVector(0.f, 0.f, -3.0f), FVector(8.6f, 8.6f, 8.6f),  FRotator::ZeroRotator, false, 0.35f},
		{3, -1, TEXT("C_Core"),     ELanternShape::Sphere,   FVector(0.f, 0.f, -3.0f), FVector(6.0f, 6.0f, 6.0f),  FRotator::ZeroRotator, false, 1.10f},
		{3, -1, TEXT("C_CoreHot"),  ELanternShape::Sphere,   FVector(0.f, 0.f, -3.0f), FVector(3.4f, 3.4f, 3.4f),  FRotator::ZeroRotator, false, 2.40f},
		// ---- 4. The armillary ------------------------------------------
		//
		// **The order is a lodge, and nobody had written that down.**
		// `PREMISE.md`: *"An order, not a job. Inherited. Its work, since the
		// first flood, has been keeping the records and keeping a light
		// burning."* Two halls, records that survived because the building
		// held, and a creed that is *build things that hold*. That is an
		// operative masons' lodge in everything but the name, and the lantern
		// is its working tool.
		//
		// So the caged core keeps its sphere and loses its cage. Three
		// machined rings on a gimbal - an armillary - and the reasons are not
		// only that an order would make one:
		//
		//   - **The rings ARE the aperture.** Turn them and they cover more
		//     or less of the core, so Hooded / Working / Open is a ring
		//     position and the keeper's detectability stays legible on the
		//     object rather than on a HUD. That was the caged core's one real
		//     advantage and this keeps it.
		//   - **A gimbal holds the core level while the hand swings**, which
		//     is exactly the handling-not-power upgrade axis rows 68-69
		//     locked: a better-damped gimbal is a real upgrade that adds no
		//     brightness and cannot be balanced against anything.
		//   - Rings crossed at right angles read as DECIDED. A cylinder reads
		//     as manufactured; a polyhedron or an armillary reads as made by
		//     someone who meant it.
		//
		// Drawn here fixed, in Working. The gimbal is motion and the ring
		// aperture is a mechanism; neither is built until Chris picks this.
		{4, -1, TEXT("D_Bail0"), ELanternShape::Cube, FVector(0.f, -5.067f, 11.8f), FVector(0.7f, 0.7f, 2.80f), FRotator(0.f, 0.f,  18.1f), false, 0.f},
		{4, -1, TEXT("D_Bail1"), ELanternShape::Cube, FVector(0.f, -3.960f, 13.7f), FVector(0.7f, 0.7f, 2.80f), FRotator(0.f, 0.f,  42.1f), false, 0.f},
		{4, -1, TEXT("D_Bail2"), ELanternShape::Cube, FVector(0.f, -2.167f, 15.0f), FVector(0.7f, 0.7f, 2.80f), FRotator(0.f, 0.f,  66.0f), false, 0.f},
		{4, -1, TEXT("D_Bail3"), ELanternShape::Cube, FVector(0.f,  0.000f, 15.5f), FVector(0.7f, 0.7f, 2.80f), FRotator(0.f, 0.f,  90.0f), false, 0.f},
		{4, -1, TEXT("D_Bail4"), ELanternShape::Cube, FVector(0.f,  2.167f, 15.0f), FVector(0.7f, 0.7f, 2.80f), FRotator(0.f, 0.f, 114.0f), false, 0.f},
		{4, -1, TEXT("D_Bail5"), ELanternShape::Cube, FVector(0.f,  3.960f, 13.7f), FVector(0.7f, 0.7f, 2.80f), FRotator(0.f, 0.f, 137.9f), false, 0.f},
		{4, -1, TEXT("D_Bail6"), ELanternShape::Cube, FVector(0.f,  5.067f, 11.8f), FVector(0.7f, 0.7f, 2.80f), FRotator(0.f, 0.f, 161.9f), false, 0.f},
		{4, -1, TEXT("D_Cell"),   ELanternShape::Cylinder, FVector(0.f, 0.f,  9.6f), FVector(5.6f, 5.6f, 3.8f),  FRotator::ZeroRotator, true,  0.f},
		{4, -1, TEXT("D_Yoke"),   ELanternShape::Cube,     FVector(0.f, 0.f,  6.4f), FVector(1.1f, 9.6f, 1.1f),  FRotator::ZeroRotator, true,  0.f},
		// A shallow cap rather than the caged core's full cone: the rings are
		// the thing to look at, and a deep shade buries them.
		{4, -1, TEXT("D_Cap"),    ELanternShape::Cone,     FVector(0.f, 0.f,  4.4f), FVector(9.4f, 9.4f, 2.6f),  FRotator::ZeroRotator, true,  0.f},
		{4, -1, TEXT("D_Halo"),   ELanternShape::Sphere,   FVector(0.f, 0.f, -3.0f), FVector(8.2f, 8.2f, 8.2f),  FRotator::ZeroRotator, false, 0.30f},
		{4, -1, TEXT("D_Core"),   ELanternShape::Sphere,   FVector(0.f, 0.f, -3.0f), FVector(5.6f, 5.6f, 5.6f),  FRotator::ZeroRotator, false, 1.10f},
		{4, -1, TEXT("D_CoreHot"),ELanternShape::Sphere,   FVector(0.f, 0.f, -3.0f), FVector(3.2f, 3.2f, 3.2f),  FRotator::ZeroRotator, false, 2.40f},
		{4, -1, TEXT("D_Eq0"), ELanternShape::Cube, FVector(  5.800f,   0.000f,  -3.000f), FVector(2.53f, 0.55f, 0.55f), FRotator(   0.00f,   90.00f, 0.f), true , 0.f},
		{4, -1, TEXT("D_Eq1"), ELanternShape::Cube, FVector(  5.359f,   2.220f,  -3.000f), FVector(2.53f, 0.55f, 0.55f), FRotator(   0.00f,  112.50f, 0.f), true , 0.f},
		{4, -1, TEXT("D_Eq2"), ELanternShape::Cube, FVector(  4.101f,   4.101f,  -3.000f), FVector(2.53f, 0.55f, 0.55f), FRotator(   0.00f,  135.00f, 0.f), true , 0.f},
		{4, -1, TEXT("D_Eq3"), ELanternShape::Cube, FVector(  2.220f,   5.359f,  -3.000f), FVector(2.53f, 0.55f, 0.55f), FRotator(   0.00f,  157.50f, 0.f), true , 0.f},
		{4, -1, TEXT("D_Eq4"), ELanternShape::Cube, FVector(  0.000f,   5.800f,  -3.000f), FVector(2.53f, 0.55f, 0.55f), FRotator(   0.00f,  180.00f, 0.f), true , 0.f},
		{4, -1, TEXT("D_Eq5"), ELanternShape::Cube, FVector( -2.220f,   5.359f,  -3.000f), FVector(2.53f, 0.55f, 0.55f), FRotator(   0.00f, -157.50f, 0.f), true , 0.f},
		{4, -1, TEXT("D_Eq6"), ELanternShape::Cube, FVector( -4.101f,   4.101f,  -3.000f), FVector(2.53f, 0.55f, 0.55f), FRotator(   0.00f, -135.00f, 0.f), true , 0.f},
		{4, -1, TEXT("D_Eq7"), ELanternShape::Cube, FVector( -5.359f,   2.220f,  -3.000f), FVector(2.53f, 0.55f, 0.55f), FRotator(   0.00f, -112.50f, 0.f), true , 0.f},
		{4, -1, TEXT("D_Eq8"), ELanternShape::Cube, FVector( -5.800f,   0.000f,  -3.000f), FVector(2.53f, 0.55f, 0.55f), FRotator(   0.00f,  -90.00f, 0.f), true , 0.f},
		{4, -1, TEXT("D_Eq9"), ELanternShape::Cube, FVector( -5.359f,  -2.220f,  -3.000f), FVector(2.53f, 0.55f, 0.55f), FRotator(   0.00f,  -67.50f, 0.f), true , 0.f},
		{4, -1, TEXT("D_Eq10"), ELanternShape::Cube, FVector( -4.101f,  -4.101f,  -3.000f), FVector(2.53f, 0.55f, 0.55f), FRotator(   0.00f,  -45.00f, 0.f), true , 0.f},
		{4, -1, TEXT("D_Eq11"), ELanternShape::Cube, FVector( -2.220f,  -5.359f,  -3.000f), FVector(2.53f, 0.55f, 0.55f), FRotator(   0.00f,  -22.50f, 0.f), true , 0.f},
		{4, -1, TEXT("D_Eq12"), ELanternShape::Cube, FVector( -0.000f,  -5.800f,  -3.000f), FVector(2.53f, 0.55f, 0.55f), FRotator(   0.00f,   -0.00f, 0.f), true , 0.f},
		{4, -1, TEXT("D_Eq13"), ELanternShape::Cube, FVector(  2.220f,  -5.359f,  -3.000f), FVector(2.53f, 0.55f, 0.55f), FRotator(   0.00f,   22.50f, 0.f), true , 0.f},
		{4, -1, TEXT("D_Eq14"), ELanternShape::Cube, FVector(  4.101f,  -4.101f,  -3.000f), FVector(2.53f, 0.55f, 0.55f), FRotator(   0.00f,   45.00f, 0.f), true , 0.f},
		{4, -1, TEXT("D_Eq15"), ELanternShape::Cube, FVector(  5.359f,  -2.220f,  -3.000f), FVector(2.53f, 0.55f, 0.55f), FRotator(   0.00f,   67.50f, 0.f), true , 0.f},
		{4, -1, TEXT("D_MerA0"), ELanternShape::Cube, FVector(  6.600f,   0.000f,  -3.000f), FVector(2.57f, 0.55f, 0.55f), FRotator(  90.00f,  180.00f, 0.f), true , 0.f},
		{4, -1, TEXT("D_MerA1"), ELanternShape::Cube, FVector(  6.202f,   0.000f,  -0.743f), FVector(2.57f, 0.55f, 0.55f), FRotator(  70.00f,  180.00f, 0.f), true , 0.f},
		{4, -1, TEXT("D_MerA2"), ELanternShape::Cube, FVector(  5.056f,   0.000f,   1.242f), FVector(2.57f, 0.55f, 0.55f), FRotator(  50.00f,  180.00f, 0.f), true , 0.f},
		{4, -1, TEXT("D_MerA3"), ELanternShape::Cube, FVector(  3.300f,   0.000f,   2.716f), FVector(2.57f, 0.55f, 0.55f), FRotator(  30.00f,  180.00f, 0.f), true , 0.f},
		{4, -1, TEXT("D_MerA4"), ELanternShape::Cube, FVector(  1.146f,   0.000f,   3.500f), FVector(2.57f, 0.55f, 0.55f), FRotator(  10.00f,  180.00f, 0.f), true , 0.f},
		{4, -1, TEXT("D_MerA5"), ELanternShape::Cube, FVector( -1.146f,   0.000f,   3.500f), FVector(2.57f, 0.55f, 0.55f), FRotator( -10.00f,  180.00f, 0.f), true , 0.f},
		{4, -1, TEXT("D_MerA6"), ELanternShape::Cube, FVector( -3.300f,   0.000f,   2.716f), FVector(2.57f, 0.55f, 0.55f), FRotator( -30.00f,  180.00f, 0.f), true , 0.f},
		{4, -1, TEXT("D_MerA7"), ELanternShape::Cube, FVector( -5.056f,   0.000f,   1.242f), FVector(2.57f, 0.55f, 0.55f), FRotator( -50.00f,  180.00f, 0.f), true , 0.f},
		{4, -1, TEXT("D_MerA8"), ELanternShape::Cube, FVector( -6.202f,   0.000f,  -0.743f), FVector(2.57f, 0.55f, 0.55f), FRotator( -70.00f,  180.00f, 0.f), true , 0.f},
		{4, -1, TEXT("D_MerA9"), ELanternShape::Cube, FVector( -6.600f,   0.000f,  -3.000f), FVector(2.57f, 0.55f, 0.55f), FRotator( -90.00f,  180.00f, 0.f), true , 0.f},
		{4, -1, TEXT("D_MerA10"), ELanternShape::Cube, FVector( -6.202f,   0.000f,  -5.257f), FVector(2.57f, 0.55f, 0.55f), FRotator( -70.00f,    0.00f, 0.f), true , 0.f},
		{4, -1, TEXT("D_MerA11"), ELanternShape::Cube, FVector( -5.056f,   0.000f,  -7.242f), FVector(2.57f, 0.55f, 0.55f), FRotator( -50.00f,    0.00f, 0.f), true , 0.f},
		{4, -1, TEXT("D_MerA12"), ELanternShape::Cube, FVector( -3.300f,   0.000f,  -8.716f), FVector(2.57f, 0.55f, 0.55f), FRotator( -30.00f,    0.00f, 0.f), true , 0.f},
		{4, -1, TEXT("D_MerA13"), ELanternShape::Cube, FVector( -1.146f,   0.000f,  -9.500f), FVector(2.57f, 0.55f, 0.55f), FRotator( -10.00f,    0.00f, 0.f), true , 0.f},
		{4, -1, TEXT("D_MerA14"), ELanternShape::Cube, FVector(  1.146f,   0.000f,  -9.500f), FVector(2.57f, 0.55f, 0.55f), FRotator(  10.00f,    0.00f, 0.f), true , 0.f},
		{4, -1, TEXT("D_MerA15"), ELanternShape::Cube, FVector(  3.300f,   0.000f,  -8.716f), FVector(2.57f, 0.55f, 0.55f), FRotator(  30.00f,    0.00f, 0.f), true , 0.f},
		{4, -1, TEXT("D_MerA16"), ELanternShape::Cube, FVector(  5.056f,   0.000f,  -7.242f), FVector(2.57f, 0.55f, 0.55f), FRotator(  50.00f,    0.00f, 0.f), true , 0.f},
		{4, -1, TEXT("D_MerA17"), ELanternShape::Cube, FVector(  6.202f,   0.000f,  -5.257f), FVector(2.57f, 0.55f, 0.55f), FRotator(  70.00f,    0.00f, 0.f), true , 0.f},
		{4, -1, TEXT("D_MerB0"), ELanternShape::Cube, FVector(  0.000f,   7.400f,  -3.000f), FVector(2.59f, 0.55f, 0.55f), FRotator(  90.00f,   -0.00f, 0.f), true , 0.f},
		{4, -1, TEXT("D_MerB1"), ELanternShape::Cube, FVector(  0.000f,   7.038f,  -0.713f), FVector(2.59f, 0.55f, 0.55f), FRotator(  72.00f,  -90.00f, 0.f), true , 0.f},
		{4, -1, TEXT("D_MerB2"), ELanternShape::Cube, FVector(  0.000f,   5.987f,   1.350f), FVector(2.59f, 0.55f, 0.55f), FRotator(  54.00f,  -90.00f, 0.f), true , 0.f},
		{4, -1, TEXT("D_MerB3"), ELanternShape::Cube, FVector(  0.000f,   4.350f,   2.987f), FVector(2.59f, 0.55f, 0.55f), FRotator(  36.00f,  -90.00f, 0.f), true , 0.f},
		{4, -1, TEXT("D_MerB4"), ELanternShape::Cube, FVector(  0.000f,   2.287f,   4.038f), FVector(2.59f, 0.55f, 0.55f), FRotator(  18.00f,  -90.00f, 0.f), true , 0.f},
		{4, -1, TEXT("D_MerB5"), ELanternShape::Cube, FVector(  0.000f,   0.000f,   4.400f), FVector(2.59f, 0.55f, 0.55f), FRotator(   0.00f,  -90.00f, 0.f), true , 0.f},
		{4, -1, TEXT("D_MerB6"), ELanternShape::Cube, FVector(  0.000f,  -2.287f,   4.038f), FVector(2.59f, 0.55f, 0.55f), FRotator( -18.00f,  -90.00f, 0.f), true , 0.f},
		{4, -1, TEXT("D_MerB7"), ELanternShape::Cube, FVector(  0.000f,  -4.350f,   2.987f), FVector(2.59f, 0.55f, 0.55f), FRotator( -36.00f,  -90.00f, 0.f), true , 0.f},
		{4, -1, TEXT("D_MerB8"), ELanternShape::Cube, FVector(  0.000f,  -5.987f,   1.350f), FVector(2.59f, 0.55f, 0.55f), FRotator( -54.00f,  -90.00f, 0.f), true , 0.f},
		{4, -1, TEXT("D_MerB9"), ELanternShape::Cube, FVector(  0.000f,  -7.038f,  -0.713f), FVector(2.59f, 0.55f, 0.55f), FRotator( -72.00f,  -90.00f, 0.f), true , 0.f},
		{4, -1, TEXT("D_MerB10"), ELanternShape::Cube, FVector(  0.000f,  -7.400f,  -3.000f), FVector(2.59f, 0.55f, 0.55f), FRotator( -90.00f,  -90.00f, 0.f), true , 0.f},
		{4, -1, TEXT("D_MerB11"), ELanternShape::Cube, FVector(  0.000f,  -7.038f,  -5.287f), FVector(2.59f, 0.55f, 0.55f), FRotator( -72.00f,   90.00f, 0.f), true , 0.f},
		{4, -1, TEXT("D_MerB12"), ELanternShape::Cube, FVector(  0.000f,  -5.987f,  -7.350f), FVector(2.59f, 0.55f, 0.55f), FRotator( -54.00f,   90.00f, 0.f), true , 0.f},
		{4, -1, TEXT("D_MerB13"), ELanternShape::Cube, FVector(  0.000f,  -4.350f,  -8.987f), FVector(2.59f, 0.55f, 0.55f), FRotator( -36.00f,   90.00f, 0.f), true , 0.f},
		{4, -1, TEXT("D_MerB14"), ELanternShape::Cube, FVector(  0.000f,  -2.287f, -10.038f), FVector(2.59f, 0.55f, 0.55f), FRotator( -18.00f,   90.00f, 0.f), true , 0.f},
		{4, -1, TEXT("D_MerB15"), ELanternShape::Cube, FVector(  0.000f,  -0.000f, -10.400f), FVector(2.59f, 0.55f, 0.55f), FRotator(  -0.00f,   90.00f, 0.f), true , 0.f},
		{4, -1, TEXT("D_MerB16"), ELanternShape::Cube, FVector(  0.000f,   2.287f, -10.038f), FVector(2.59f, 0.55f, 0.55f), FRotator(  18.00f,   90.00f, 0.f), true , 0.f},
		{4, -1, TEXT("D_MerB17"), ELanternShape::Cube, FVector(  0.000f,   4.350f,  -8.987f), FVector(2.59f, 0.55f, 0.55f), FRotator(  36.00f,   90.00f, 0.f), true , 0.f},
		{4, -1, TEXT("D_MerB18"), ELanternShape::Cube, FVector(  0.000f,   5.987f,  -7.350f), FVector(2.59f, 0.55f, 0.55f), FRotator(  54.00f,   90.00f, 0.f), true , 0.f},
		{4, -1, TEXT("D_MerB19"), ELanternShape::Cube, FVector(  0.000f,   7.038f,  -5.287f), FVector(2.59f, 0.55f, 0.55f), FRotator(  72.00f,   90.00f, 0.f), true , 0.f},
		// ---- 5. The inspection wand (H1) -------------------------------
		//
		// **Chris's pick, 1 Dec 2026:** *"i like a combination of somehow C, D
		// and E. mostly the wand with the iris eye."* A short gunmetal barrel
		// held like a flashlight, about 28 cm in a nine-year-old's fist: a
		// mechanical iris at the head is the hood, a sealed glass cube in a
		// riveted lattice is the cell, and a glyph wheel on the flank is the
		// three detents.
		//
		// **It solves the black-stick finding by splitting the source from
		// the aperture.** d81030d found that an emitter facing only down is
		// invisible to the eye carrying it. Here the iris shapes the forward
		// beam and the cube sits in a lattice window that faces the child, so
		// the keeper can see his own lantern is lit even when the beam points
		// away - and Hooded still shows a dim cube rather than a dead object.
		//
		// Cosmetic, like every housing here. The cube is not a second light:
		// `LanternAnchor` is still the only position the field reads.
		{5, -1, TEXT("W_Pommel"), ELanternShape::Cylinder, FVector(-13.400f,   0.000f,  -1.000f), FVector(4.60f, 4.60f, 1.30f), FRotator(  90.00f,    0.00f,    0.00f), true , 0.00f},
		{5, -1, TEXT("W_Grip"), ELanternShape::Cylinder, FVector( -9.400f,   0.000f,  -1.000f), FVector(4.20f, 4.20f, 8.00f), FRotator(  90.00f,    0.00f,    0.00f), true , 0.00f},
		{5, -1, TEXT("W_Knurl0"), ELanternShape::Cylinder, FVector(-12.000f,   0.000f,  -1.000f), FVector(4.50f, 4.50f, 0.50f), FRotator(  90.00f,    0.00f,    0.00f), true , 0.00f},
		{5, -1, TEXT("W_Knurl1"), ELanternShape::Cylinder, FVector(-10.200f,   0.000f,  -1.000f), FVector(4.50f, 4.50f, 0.50f), FRotator(  90.00f,    0.00f,    0.00f), true , 0.00f},
		{5, -1, TEXT("W_Knurl2"), ELanternShape::Cylinder, FVector( -8.400f,   0.000f,  -1.000f), FVector(4.50f, 4.50f, 0.50f), FRotator(  90.00f,    0.00f,    0.00f), true , 0.00f},
		{5, -1, TEXT("W_Knurl3"), ELanternShape::Cylinder, FVector( -6.600f,   0.000f,  -1.000f), FVector(4.50f, 4.50f, 0.50f), FRotator(  90.00f,    0.00f,    0.00f), true , 0.00f},
		{5, -1, TEXT("W_Collar"), ELanternShape::Cylinder, FVector( -5.000f,   0.000f,  -1.000f), FVector(5.20f, 5.20f, 1.10f), FRotator(  90.00f,    0.00f,    0.00f), true , 0.00f},
		{5, -1, TEXT("W_Wheel"), ELanternShape::Cylinder, FVector( -2.400f,   2.500f,  -1.000f), FVector(4.40f, 4.40f, 0.90f), FRotator(   0.00f,    0.00f,   90.00f), true , 0.00f},
		{5,  0, TEXT("W_Glyph0_0"), ELanternShape::Cube, FVector( -2.400f,   3.050f,  -2.500f), FVector(0.42f, 0.42f, 1.30f), FRotator(0.f, 0.f, -180.00f), false, 1.30f},
		{5,  1, TEXT("W_Glyph1_0"), ELanternShape::Cube, FVector( -2.864f,   3.050f,  -2.427f), FVector(0.42f, 0.42f, 1.30f), FRotator(0.f, 0.f, -198.00f), false, 1.30f},
		{5,  1, TEXT("W_Glyph1_1"), ELanternShape::Cube, FVector( -1.936f,   3.050f,  -2.427f), FVector(0.42f, 0.42f, 1.30f), FRotator(0.f, 0.f, -162.00f), false, 1.30f},
		{5,  2, TEXT("W_Glyph2_0"), ELanternShape::Cube, FVector( -3.282f,   3.050f,  -2.214f), FVector(0.42f, 0.42f, 1.30f), FRotator(0.f, 0.f, -216.00f), false, 1.30f},
		{5,  2, TEXT("W_Glyph2_1"), ELanternShape::Cube, FVector( -2.400f,   3.050f,  -2.500f), FVector(0.42f, 0.42f, 1.30f), FRotator(0.f, 0.f, -180.00f), false, 1.30f},
		{5,  2, TEXT("W_Glyph2_2"), ELanternShape::Cube, FVector( -1.518f,   3.050f,  -2.214f), FVector(0.42f, 0.42f, 1.30f), FRotator(0.f, 0.f, -144.00f), false, 1.30f},
		{5, -1, TEXT("W_Rail0"), ELanternShape::Cube, FVector(  1.600f,   3.000f,   2.000f), FVector(9.00f, 0.55f, 0.55f), FRotator(   0.00f,    0.00f,    0.00f), true , 0.00f},
		{5, -1, TEXT("W_Rail1"), ELanternShape::Cube, FVector(  1.600f,   3.000f,  -4.000f), FVector(9.00f, 0.55f, 0.55f), FRotator(   0.00f,    0.00f,    0.00f), true , 0.00f},
		{5, -1, TEXT("W_Rail2"), ELanternShape::Cube, FVector(  1.600f,  -3.000f,   2.000f), FVector(9.00f, 0.55f, 0.55f), FRotator(   0.00f,    0.00f,    0.00f), true , 0.00f},
		{5, -1, TEXT("W_Rail3"), ELanternShape::Cube, FVector(  1.600f,  -3.000f,  -4.000f), FVector(9.00f, 0.55f, 0.55f), FRotator(   0.00f,    0.00f,    0.00f), true , 0.00f},
		{5, -1, TEXT("W_Hoop0_0"), ELanternShape::Cube, FVector( -2.600f,   3.000f,  -1.000f), FVector(0.55f, 0.50f, 6.00f), FRotator(   0.00f,    0.00f,    0.00f), true , 0.00f},
		{5, -1, TEXT("W_Hoop0_1"), ELanternShape::Cube, FVector( -2.600f,  -3.000f,  -1.000f), FVector(0.55f, 0.50f, 6.00f), FRotator(   0.00f,    0.00f,    0.00f), true , 0.00f},
		{5, -1, TEXT("W_Hoop0_2"), ELanternShape::Cube, FVector( -2.600f,   0.000f,   2.000f), FVector(0.55f, 6.00f, 0.50f), FRotator(   0.00f,    0.00f,    0.00f), true , 0.00f},
		{5, -1, TEXT("W_Hoop0_3"), ELanternShape::Cube, FVector( -2.600f,   0.000f,  -4.000f), FVector(0.55f, 6.00f, 0.50f), FRotator(   0.00f,    0.00f,    0.00f), true , 0.00f},
		{5, -1, TEXT("W_Hoop1_0"), ELanternShape::Cube, FVector(  1.600f,   3.000f,  -1.000f), FVector(0.55f, 0.50f, 6.00f), FRotator(   0.00f,    0.00f,    0.00f), true , 0.00f},
		{5, -1, TEXT("W_Hoop1_1"), ELanternShape::Cube, FVector(  1.600f,  -3.000f,  -1.000f), FVector(0.55f, 0.50f, 6.00f), FRotator(   0.00f,    0.00f,    0.00f), true , 0.00f},
		{5, -1, TEXT("W_Hoop1_2"), ELanternShape::Cube, FVector(  1.600f,   0.000f,   2.000f), FVector(0.55f, 6.00f, 0.50f), FRotator(   0.00f,    0.00f,    0.00f), true , 0.00f},
		{5, -1, TEXT("W_Hoop1_3"), ELanternShape::Cube, FVector(  1.600f,   0.000f,  -4.000f), FVector(0.55f, 6.00f, 0.50f), FRotator(   0.00f,    0.00f,    0.00f), true , 0.00f},
		{5, -1, TEXT("W_Hoop2_0"), ELanternShape::Cube, FVector(  5.800f,   3.000f,  -1.000f), FVector(0.55f, 0.50f, 6.00f), FRotator(   0.00f,    0.00f,    0.00f), true , 0.00f},
		{5, -1, TEXT("W_Hoop2_1"), ELanternShape::Cube, FVector(  5.800f,  -3.000f,  -1.000f), FVector(0.55f, 0.50f, 6.00f), FRotator(   0.00f,    0.00f,    0.00f), true , 0.00f},
		{5, -1, TEXT("W_Hoop2_2"), ELanternShape::Cube, FVector(  5.800f,   0.000f,   2.000f), FVector(0.55f, 6.00f, 0.50f), FRotator(   0.00f,    0.00f,    0.00f), true , 0.00f},
		{5, -1, TEXT("W_Hoop2_3"), ELanternShape::Cube, FVector(  5.800f,   0.000f,  -4.000f), FVector(0.55f, 6.00f, 0.50f), FRotator(   0.00f,    0.00f,    0.00f), true , 0.00f},
		{5, -1, TEXT("W_Cube"), ELanternShape::Cube, FVector(  1.600f,   0.000f,  -1.000f), FVector(4.00f, 4.00f, 4.00f), FRotator(   0.00f,    0.00f,    0.00f), false, 1.15f},
		{5, -1, TEXT("W_CubeHot"), ELanternShape::Cube, FVector(  1.600f,   0.000f,  -1.000f), FVector(2.20f, 2.20f, 2.20f), FRotator(   0.00f,    0.00f,    0.00f), false, 2.60f},
		{5, -1, TEXT("W_Sleeve"), ELanternShape::Cylinder, FVector( -3.900f,   0.000f,  -1.000f), FVector(7.00f, 7.00f, 1.80f), FRotator(  90.00f,    0.00f,    0.00f), true , 0.00f},
		{5, -1, TEXT("W_Head"), ELanternShape::Cylinder, FVector(  8.000f,   0.000f,  -1.000f), FVector(8.20f, 8.20f, 2.40f), FRotator(  90.00f,    0.00f,    0.00f), true , 0.00f},
		{5, -1, TEXT("W_Rim"), ELanternShape::Cylinder, FVector(  9.300f,   0.000f,  -1.000f), FVector(8.80f, 8.80f, 0.70f), FRotator(  90.00f,    0.00f,    0.00f), true , 0.00f},
		{5,  0, TEXT("W_Blade0_0"), ELanternShape::Cube, FVector(  9.600f,   1.000f,  -1.000f), FVector(0.45f, 3.50f, 0.45f), FRotator(   0.00f,    0.00f,  142.00f), true , 0.00f},
		{5,  0, TEXT("W_Blade0_1"), ELanternShape::Cube, FVector(  9.600f,   0.766f,  -0.357f), FVector(0.45f, 3.50f, 0.45f), FRotator(   0.00f,    0.00f,  182.00f), true , 0.00f},
		{5,  0, TEXT("W_Blade0_2"), ELanternShape::Cube, FVector(  9.600f,   0.174f,  -0.015f), FVector(0.45f, 3.50f, 0.45f), FRotator(   0.00f,    0.00f,  222.00f), true , 0.00f},
		{5,  0, TEXT("W_Blade0_3"), ELanternShape::Cube, FVector(  9.600f,  -0.500f,  -0.134f), FVector(0.45f, 3.50f, 0.45f), FRotator(   0.00f,    0.00f,  262.00f), true , 0.00f},
		{5,  0, TEXT("W_Blade0_4"), ELanternShape::Cube, FVector(  9.600f,  -0.940f,  -0.658f), FVector(0.45f, 3.50f, 0.45f), FRotator(   0.00f,    0.00f,  302.00f), true , 0.00f},
		{5,  0, TEXT("W_Blade0_5"), ELanternShape::Cube, FVector(  9.600f,  -0.940f,  -1.342f), FVector(0.45f, 3.50f, 0.45f), FRotator(   0.00f,    0.00f,  342.00f), true , 0.00f},
		{5,  0, TEXT("W_Blade0_6"), ELanternShape::Cube, FVector(  9.600f,  -0.500f,  -1.866f), FVector(0.45f, 3.50f, 0.45f), FRotator(   0.00f,    0.00f,  382.00f), true , 0.00f},
		{5,  0, TEXT("W_Blade0_7"), ELanternShape::Cube, FVector(  9.600f,   0.174f,  -1.985f), FVector(0.45f, 3.50f, 0.45f), FRotator(   0.00f,    0.00f,  422.00f), true , 0.00f},
		{5,  0, TEXT("W_Blade0_8"), ELanternShape::Cube, FVector(  9.600f,   0.766f,  -1.643f), FVector(0.45f, 3.50f, 0.45f), FRotator(   0.00f,    0.00f,  462.00f), true , 0.00f},
		{5,  0, TEXT("W_Bowl0"), ELanternShape::Cone, FVector(  8.60f,   0.000f,  -1.000f), FVector(5.40f, 5.40f, 2.60f), FRotator( -90.00f,    0.00f,   0.00f), false, 0.22f},
		{5,  0, TEXT("W_Aperture0"), ELanternShape::Cylinder, FVector(  9.900f,   0.000f,  -1.000f), FVector(0.95f, 0.95f, 0.55f), FRotator(  90.00f,    0.00f,    0.00f), false, 1.60f},
		{5,  1, TEXT("W_Blade1_0"), ELanternShape::Cube, FVector(  9.600f,   2.150f,  -1.000f), FVector(0.45f, 3.50f, 0.45f), FRotator(   0.00f,    0.00f,  130.00f), true , 0.00f},
		{5,  1, TEXT("W_Blade1_1"), ELanternShape::Cube, FVector(  9.600f,   1.647f,   0.382f), FVector(0.45f, 3.50f, 0.45f), FRotator(   0.00f,    0.00f,  170.00f), true , 0.00f},
		{5,  1, TEXT("W_Blade1_2"), ELanternShape::Cube, FVector(  9.600f,   0.373f,   1.117f), FVector(0.45f, 3.50f, 0.45f), FRotator(   0.00f,    0.00f,  210.00f), true , 0.00f},
		{5,  1, TEXT("W_Blade1_3"), ELanternShape::Cube, FVector(  9.600f,  -1.075f,   0.862f), FVector(0.45f, 3.50f, 0.45f), FRotator(   0.00f,    0.00f,  250.00f), true , 0.00f},
		{5,  1, TEXT("W_Blade1_4"), ELanternShape::Cube, FVector(  9.600f,  -2.020f,  -0.265f), FVector(0.45f, 3.50f, 0.45f), FRotator(   0.00f,    0.00f,  290.00f), true , 0.00f},
		{5,  1, TEXT("W_Blade1_5"), ELanternShape::Cube, FVector(  9.600f,  -2.020f,  -1.735f), FVector(0.45f, 3.50f, 0.45f), FRotator(   0.00f,    0.00f,  330.00f), true , 0.00f},
		{5,  1, TEXT("W_Blade1_6"), ELanternShape::Cube, FVector(  9.600f,  -1.075f,  -2.862f), FVector(0.45f, 3.50f, 0.45f), FRotator(   0.00f,    0.00f,  370.00f), true , 0.00f},
		{5,  1, TEXT("W_Blade1_7"), ELanternShape::Cube, FVector(  9.600f,   0.373f,  -3.117f), FVector(0.45f, 3.50f, 0.45f), FRotator(   0.00f,    0.00f,  410.00f), true , 0.00f},
		{5,  1, TEXT("W_Blade1_8"), ELanternShape::Cube, FVector(  9.600f,   1.647f,  -2.382f), FVector(0.45f, 3.50f, 0.45f), FRotator(   0.00f,    0.00f,  450.00f), true , 0.00f},
		{5,  1, TEXT("W_Bowl1"), ELanternShape::Cone, FVector(  8.60f,   0.000f,  -1.000f), FVector(6.60f, 6.60f, 2.60f), FRotator( -90.00f,    0.00f,   0.00f), false, 0.32f},
		{5,  1, TEXT("W_Aperture1"), ELanternShape::Cylinder, FVector(  9.900f,   0.000f,  -1.000f), FVector(2.40f, 2.40f, 0.55f), FRotator(  90.00f,    0.00f,    0.00f), false, 1.20f},
		{5,  2, TEXT("W_Blade2_0"), ELanternShape::Cube, FVector(  9.600f,   3.300f,  -1.000f), FVector(0.45f, 3.50f, 0.45f), FRotator(   0.00f,    0.00f,  116.00f), true , 0.00f},
		{5,  2, TEXT("W_Blade2_1"), ELanternShape::Cube, FVector(  9.600f,   2.528f,   1.121f), FVector(0.45f, 3.50f, 0.45f), FRotator(   0.00f,    0.00f,  156.00f), true , 0.00f},
		{5,  2, TEXT("W_Blade2_2"), ELanternShape::Cube, FVector(  9.600f,   0.573f,   2.250f), FVector(0.45f, 3.50f, 0.45f), FRotator(   0.00f,    0.00f,  196.00f), true , 0.00f},
		{5,  2, TEXT("W_Blade2_3"), ELanternShape::Cube, FVector(  9.600f,  -1.650f,   1.858f), FVector(0.45f, 3.50f, 0.45f), FRotator(   0.00f,    0.00f,  236.00f), true , 0.00f},
		{5,  2, TEXT("W_Blade2_4"), ELanternShape::Cube, FVector(  9.600f,  -3.101f,   0.129f), FVector(0.45f, 3.50f, 0.45f), FRotator(   0.00f,    0.00f,  276.00f), true , 0.00f},
		{5,  2, TEXT("W_Blade2_5"), ELanternShape::Cube, FVector(  9.600f,  -3.101f,  -2.129f), FVector(0.45f, 3.50f, 0.45f), FRotator(   0.00f,    0.00f,  316.00f), true , 0.00f},
		{5,  2, TEXT("W_Blade2_6"), ELanternShape::Cube, FVector(  9.600f,  -1.650f,  -3.858f), FVector(0.45f, 3.50f, 0.45f), FRotator(   0.00f,    0.00f,  356.00f), true , 0.00f},
		{5,  2, TEXT("W_Blade2_7"), ELanternShape::Cube, FVector(  9.600f,   0.573f,  -4.250f), FVector(0.45f, 3.50f, 0.45f), FRotator(   0.00f,    0.00f,  396.00f), true , 0.00f},
		{5,  2, TEXT("W_Blade2_8"), ELanternShape::Cube, FVector(  9.600f,   2.528f,  -3.121f), FVector(0.45f, 3.50f, 0.45f), FRotator(   0.00f,    0.00f,  436.00f), true , 0.00f},
		{5,  2, TEXT("W_Bowl2"), ELanternShape::Cone, FVector(  8.60f,   0.000f,  -1.000f), FVector(7.80f, 7.80f, 2.60f), FRotator( -90.00f,    0.00f,   0.00f), false, 0.45f},
		{5,  2, TEXT("W_Aperture2"), ELanternShape::Cylinder, FVector(  9.900f,   0.000f,  -1.000f), FVector(4.20f, 4.20f, 0.55f), FRotator(  90.00f,    0.00f,    0.00f), false, 0.90f},
		// ---- 6. The inspection wand, authored ---------------------------
		//
		// The same wand as form 5, built from the masters instead of out of
		// cubes. Sizes are 100 because the OBJ is already in centimetres: the
		// part table divides by 100 on its way to a scale, so a master that
		// was modelled at true size asks for no scaling at all.
		{6, -1, TEXT("M_Body"), ELanternShape::WandBody, FVector(  0.000f,   0.000f,  -1.000f), FVector(100.0f, 100.0f, 100.0f), FRotator(   0.00f,    0.00f,    0.00f), true , 0.00f},
		{6, -1, TEXT("M_Cell"), ELanternShape::WandCell, FVector(  1.800f,   0.000f,  -1.000f), FVector(100.0f, 100.0f, 100.0f), FRotator(   0.00f,    0.00f,    0.00f), false, 1.15f},
		{6,  0, TEXT("M_Blade0_0"), ELanternShape::WandBlade, FVector(  9.100f,   0.350f,  -1.000f), FVector(100.0f, 100.0f, 100.0f), FRotator(   0.00f,    0.00f,    0.00f), true , 0.00f},
		{6,  0, TEXT("M_Blade0_1"), ELanternShape::WandBlade, FVector(  9.100f,   0.268f,  -0.775f), FVector(100.0f, 100.0f, 100.0f), FRotator(   0.00f,    0.00f,   40.00f), true , 0.00f},
		{6,  0, TEXT("M_Blade0_2"), ELanternShape::WandBlade, FVector(  9.100f,   0.061f,  -0.655f), FVector(100.0f, 100.0f, 100.0f), FRotator(   0.00f,    0.00f,   80.00f), true , 0.00f},
		{6,  0, TEXT("M_Blade0_3"), ELanternShape::WandBlade, FVector(  9.100f,  -0.175f,  -0.697f), FVector(100.0f, 100.0f, 100.0f), FRotator(   0.00f,    0.00f,  120.00f), true , 0.00f},
		{6,  0, TEXT("M_Blade0_4"), ELanternShape::WandBlade, FVector(  9.100f,  -0.329f,  -0.880f), FVector(100.0f, 100.0f, 100.0f), FRotator(   0.00f,    0.00f,  160.00f), true , 0.00f},
		{6,  0, TEXT("M_Blade0_5"), ELanternShape::WandBlade, FVector(  9.100f,  -0.329f,  -1.120f), FVector(100.0f, 100.0f, 100.0f), FRotator(   0.00f,    0.00f,  200.00f), true , 0.00f},
		{6,  0, TEXT("M_Blade0_6"), ELanternShape::WandBlade, FVector(  9.100f,  -0.175f,  -1.303f), FVector(100.0f, 100.0f, 100.0f), FRotator(   0.00f,    0.00f,  240.00f), true , 0.00f},
		{6,  0, TEXT("M_Blade0_7"), ELanternShape::WandBlade, FVector(  9.100f,   0.061f,  -1.345f), FVector(100.0f, 100.0f, 100.0f), FRotator(   0.00f,    0.00f,  280.00f), true , 0.00f},
		{6,  0, TEXT("M_Blade0_8"), ELanternShape::WandBlade, FVector(  9.100f,   0.268f,  -1.225f), FVector(100.0f, 100.0f, 100.0f), FRotator(   0.00f,    0.00f,  320.00f), true , 0.00f},
		{6,  0, TEXT("M_Bowl0"), ELanternShape::WandBowl, FVector(  8.300f,   0.000f,  -1.000f), FVector(100.0f, 100.0f, 100.0f), FRotator(   0.00f,    0.00f,    0.00f), false, 0.26f},
		{6,  1, TEXT("M_Blade1_0"), ELanternShape::WandBlade, FVector(  9.100f,   1.750f,  -1.000f), FVector(100.0f, 100.0f, 100.0f), FRotator(   0.00f,    0.00f,    0.00f), true , 0.00f},
		{6,  1, TEXT("M_Blade1_1"), ELanternShape::WandBlade, FVector(  9.100f,   1.341f,   0.125f), FVector(100.0f, 100.0f, 100.0f), FRotator(   0.00f,    0.00f,   40.00f), true , 0.00f},
		{6,  1, TEXT("M_Blade1_2"), ELanternShape::WandBlade, FVector(  9.100f,   0.304f,   0.723f), FVector(100.0f, 100.0f, 100.0f), FRotator(   0.00f,    0.00f,   80.00f), true , 0.00f},
		{6,  1, TEXT("M_Blade1_3"), ELanternShape::WandBlade, FVector(  9.100f,  -0.875f,   0.516f), FVector(100.0f, 100.0f, 100.0f), FRotator(   0.00f,    0.00f,  120.00f), true , 0.00f},
		{6,  1, TEXT("M_Blade1_4"), ELanternShape::WandBlade, FVector(  9.100f,  -1.644f,  -0.401f), FVector(100.0f, 100.0f, 100.0f), FRotator(   0.00f,    0.00f,  160.00f), true , 0.00f},
		{6,  1, TEXT("M_Blade1_5"), ELanternShape::WandBlade, FVector(  9.100f,  -1.644f,  -1.599f), FVector(100.0f, 100.0f, 100.0f), FRotator(   0.00f,    0.00f,  200.00f), true , 0.00f},
		{6,  1, TEXT("M_Blade1_6"), ELanternShape::WandBlade, FVector(  9.100f,  -0.875f,  -2.516f), FVector(100.0f, 100.0f, 100.0f), FRotator(   0.00f,    0.00f,  240.00f), true , 0.00f},
		{6,  1, TEXT("M_Blade1_7"), ELanternShape::WandBlade, FVector(  9.100f,   0.304f,  -2.723f), FVector(100.0f, 100.0f, 100.0f), FRotator(   0.00f,    0.00f,  280.00f), true , 0.00f},
		{6,  1, TEXT("M_Blade1_8"), ELanternShape::WandBlade, FVector(  9.100f,   1.341f,  -2.125f), FVector(100.0f, 100.0f, 100.0f), FRotator(   0.00f,    0.00f,  320.00f), true , 0.00f},
		{6,  1, TEXT("M_Bowl1"), ELanternShape::WandBowl, FVector(  8.300f,   0.000f,  -1.000f), FVector(100.0f, 100.0f, 100.0f), FRotator(   0.00f,    0.00f,    0.00f), false, 0.36f},
		{6,  2, TEXT("M_Blade2_0"), ELanternShape::WandBlade, FVector(  9.100f,   3.250f,  -1.000f), FVector(100.0f, 100.0f, 100.0f), FRotator(   0.00f,    0.00f,    0.00f), true , 0.00f},
		{6,  2, TEXT("M_Blade2_1"), ELanternShape::WandBlade, FVector(  9.100f,   2.490f,   1.089f), FVector(100.0f, 100.0f, 100.0f), FRotator(   0.00f,    0.00f,   40.00f), true , 0.00f},
		{6,  2, TEXT("M_Blade2_2"), ELanternShape::WandBlade, FVector(  9.100f,   0.564f,   2.201f), FVector(100.0f, 100.0f, 100.0f), FRotator(   0.00f,    0.00f,   80.00f), true , 0.00f},
		{6,  2, TEXT("M_Blade2_3"), ELanternShape::WandBlade, FVector(  9.100f,  -1.625f,   1.815f), FVector(100.0f, 100.0f, 100.0f), FRotator(   0.00f,    0.00f,  120.00f), true , 0.00f},
		{6,  2, TEXT("M_Blade2_4"), ELanternShape::WandBlade, FVector(  9.100f,  -3.054f,   0.112f), FVector(100.0f, 100.0f, 100.0f), FRotator(   0.00f,    0.00f,  160.00f), true , 0.00f},
		{6,  2, TEXT("M_Blade2_5"), ELanternShape::WandBlade, FVector(  9.100f,  -3.054f,  -2.112f), FVector(100.0f, 100.0f, 100.0f), FRotator(   0.00f,    0.00f,  200.00f), true , 0.00f},
		{6,  2, TEXT("M_Blade2_6"), ELanternShape::WandBlade, FVector(  9.100f,  -1.625f,  -3.815f), FVector(100.0f, 100.0f, 100.0f), FRotator(   0.00f,    0.00f,  240.00f), true , 0.00f},
		{6,  2, TEXT("M_Blade2_7"), ELanternShape::WandBlade, FVector(  9.100f,   0.564f,  -4.201f), FVector(100.0f, 100.0f, 100.0f), FRotator(   0.00f,    0.00f,  280.00f), true , 0.00f},
		{6,  2, TEXT("M_Blade2_8"), ELanternShape::WandBlade, FVector(  9.100f,   2.490f,  -3.089f), FVector(100.0f, 100.0f, 100.0f), FRotator(   0.00f,    0.00f,  320.00f), true , 0.00f},
		{6,  2, TEXT("M_Bowl2"), ELanternShape::WandBowl, FVector(  8.300f,   0.000f,  -1.000f), FVector(100.0f, 100.0f, 100.0f), FRotator(   0.00f,    0.00f,    0.00f), false, 0.48f},
	};

	// One assembly per form, hidden until `llk.Lantern.Form` asks for it.
	// Owner-see only: these are mockups for a camera, not something another
	// player needs to watch a keeper carry.
	for (const FLanternMockPart& Part : MockParts)
	{
		UStaticMeshComponent* Piece = CreateDefaultSubobject<UStaticMeshComponent>(
			*FString::Printf(TEXT("LanternMock_%s"), Part.Name));
		if (Piece == nullptr)
		{
			continue;
		}

		Piece->SetupAttachment(LanternMockRoot);
		Piece->SetRelativeLocation(Part.CentreCm);
		Piece->SetRelativeRotation(Part.Rotation);
		Piece->SetRelativeScale3D(Part.SizeCm / 100.f);
		switch (Part.Shape)
		{
		case ELanternShape::Cube:   Piece->SetStaticMesh(Cube.Object);     break;
		case ELanternShape::Cone:   Piece->SetStaticMesh(Cone.Object);     break;
		case ELanternShape::Sphere: Piece->SetStaticMesh(Sphere.Object);   break;
		// An authored master that failed to load leaves the piece with no
		// mesh, which draws nothing - the honest failure, rather than a
		// cylinder standing in for a wand and looking like a modelling bug.
		case ELanternShape::WandBody:
			if (WandBody.Succeeded())  { Piece->SetStaticMesh(WandBody.Object); }  break;
		case ELanternShape::WandCell:
			if (WandCell.Succeeded())  { Piece->SetStaticMesh(WandCell.Object); }  break;
		case ELanternShape::WandBlade:
			if (WandBlade.Succeeded()) { Piece->SetStaticMesh(WandBlade.Object); } break;
		case ELanternShape::WandBowl:
			if (WandBowl.Succeeded())  { Piece->SetStaticMesh(WandBowl.Object); }  break;
		default:                    Piece->SetStaticMesh(Cylinder.Object); break;
		}
		Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Piece->SetOnlyOwnerSee(true);
		Piece->SetVisibility(false);

		// The same two rules the lamp above needed: the housing receives no
		// light (a cage five centimetres from its own source blows out), and
		// only the parts meant to shade it cast.
		Piece->SetLightingChannels(false, true, false);
		Piece->SetCastShadow(Part.bBlocksLight);
		if (Part.bBlocksLight)
		{
			Piece->bCastInsetShadow = true;
		}

		if (Part.EmissiveScale > 0.f && LanternCoreMaterial.Succeeded())
		{
			Piece->SetMaterial(0, LanternCoreMaterial.Object);
			LanternMockGlass.Add(Piece);
			LanternMockGlassScales.Add(Part.EmissiveScale);
		}

		LanternMockForms.Add(Part.Form);
		LanternMockIris.Add(Part.Iris);
		LanternMockParts.Add(Piece);
	}

	LanternCoreGlow = CreateDefaultSubobject<UPointLightComponent>(TEXT("LanternCoreGlow_Temporary"));
	LanternCoreGlow->SetupAttachment(LanternBob);
	LanternCoreGlow->SetRelativeLocation(FVector(0.f, 0.f, -4.f));
	LanternCoreGlow->IntensityUnits = ELightUnits::Candelas;
	// A quarter of the spot, which is what it was before both moved: the
	// lantern's own 25 cd became 150 with the exposure pin (see
	// `_intensityRaisedNote` in data/lantern.json), so a fill left at 15
	// would have gone from a sixth of the beam to a tenth and stopped
	// reaching the floor the keeper is standing on.
	LanternCoreGlow->SetIntensity(40.f);
	LanternCoreGlow->SetAttenuationRadius(160.f);
	// The spot's warm colour, not a separate orange. Until 2026-11-28 this
	// was (1, 0.45, 0.08) against the spot's (1, 0.82, 0.56), so one lantern
	// cast two lights that visibly disagreed. BeginPlay copies the resolved
	// data colour over this; the literal is the declared fallback's.
	LanternCoreGlow->SetLightColor(FLinearColor(1.f, 0.82f, 0.56f));
	LanternCoreGlow->SetCastShadows(false);
	LanternCoreGlow->SetVisibility(false);

	RemoteLanternCoreGlow = CreateDefaultSubobject<UPointLightComponent>(TEXT("RemoteLanternCoreGlow_Temporary"));
	RemoteLanternCoreGlow->SetupAttachment(RemoteLanternBob);
	RemoteLanternCoreGlow->SetRelativeLocation(FVector(0.f, 0.f, -4.f));
	RemoteLanternCoreGlow->IntensityUnits = ELightUnits::Candelas;
	RemoteLanternCoreGlow->SetIntensity(40.f);
	RemoteLanternCoreGlow->SetAttenuationRadius(160.f);
	// The spot's warm colour, not a separate orange. Until 2026-11-28 this
	// was (1, 0.45, 0.08) against the spot's (1, 0.82, 0.56), so one lantern
	// cast two lights that visibly disagreed. BeginPlay copies the resolved
	// data colour over this; the literal is the declared fallback's.
	RemoteLanternCoreGlow->SetLightColor(FLinearColor(1.f, 0.82f, 0.56f));
	RemoteLanternCoreGlow->SetCastShadows(false);
	RemoteLanternCoreGlow->SetVisibility(false);

	// The near-field fill joins the lantern in the air. Lower than the spot's
	// 2.0 on purpose: this light exists so the keeper's own hands and the
	// first metre of floor are not pitch black, and a bright halo around a
	// fill light would read as a second, closer lamp.
	for (UPointLightComponent* Core : {LanternCoreGlow.Get(), RemoteLanternCoreGlow.Get()})
	{
		if (Core != nullptr)
		{
			Core->VolumetricScatteringIntensity = 1.f;
		}
	}

	Interactor = CreateDefaultSubobject<ULLKInteractorComponent>(TEXT("Interactor"));
	Vitals = CreateDefaultSubobject<ULLKVitalsComponent>(TEXT("Vitals"));

	// The pawn turns with the controller; the (absent) mesh does not steer it.
	bUseControllerRotationYaw = true;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;

	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		// **Set in the CONSTRUCTOR, not at BeginPlay, and that was a real bug.**
		// These first went into ResolveSpeeds, which runs at BeginPlay - so the
		// class default object still reported Unreal's stock 420 at gravity 1,
		// the editor showed values the game did not use, and
		// LLK.Movement.JumpWeight failed every assertion while the running game
		// was correct. Static tuning belongs where the component is made; only
		// data-resolved values belong in ResolveSpeeds.
		Movement->JumpZVelocity = LLKUnits::SpeedFromStuds(JumpStuds);
		Movement->GravityScale = GravityScale;

		Movement->bOrientRotationToMovement = false;
		Movement->NavAgentProps.bCanCrouch = true;
		// Crouch scales with the boy too. Unreal's stock 40 was the crouched
		// half-height the whole children's-floor cover study was measured
		// against; leaving it while the standing capsule shrank would have
		// made his crouch almost the same height as his stand, and the
		// difference between the two is the entire stealth mechanic.
		Movement->SetCrouchedHalfHeight(
			LLKLanternFeel::KeeperCrouchedHalfHeightCm);
		// Crouching must not silently un-crouch under a low ceiling into a
		// stand the player did not ask for; keep the capsule honest instead.
		Movement->bCanWalkOffLedgesWhenCrouching = true;
	}
}

void ALLKCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Every machine: a remote keeper's glow sputters with their spot too.
	MatchCoreGlowToLantern();

	// A deliberately small walk response makes the temporary hard-surface rig
	// read as carried equipment. It is presentation-only: no component in this
	// function is read by ULLKLanternLightComponent or the gameplay light field.
	if (!IsLocallyControlled())
	{
		return;
	}

	LanternPresentationSeconds += DeltaSeconds;

	// Either dial, so turning the offset shows up on the next frame rather
	// than on the next time something else happened to re-apply the policy -
	// a live dial that needs an unrelated event to take effect is a dial that
	// reads as broken.
	if (CVarLLKExposurePinned.GetValueOnGameThread() != AppliedExposurePinned
		|| !FMath::IsNearlyEqual(CVarLLKExposureOffsetStops.GetValueOnGameThread(),
								 AppliedExposureOffsetStops, 0.001f))
	{
		ApplyExposurePolicy();
	}

	// Against the keeper's OWN walk speed, not a literal. This read `/ 448.f`
	// until 2026-11-04, which was the authored walk at the time it was
	// written and became half of it the moment the retune halved the scale -
	// so a walking keeper produced 0.5 where this expects 1.0 and the
	// lantern's bob ran at half amplitude. `WalkSpeedCms` is already resolved
	// from `DA_Lantern` (or the declared fallback) at BeginPlay, so this now
	// cannot drift from the number it is a fraction of.
	const float WalkReference = FMath::Max(1.f, WalkSpeedCms);
	const float Speed01 = GetVelocity().Size2D() / WalkReference;
	const float Amount = FMath::Clamp(Speed01, 0.f, 1.f);
	const float Side = FMath::Sin(LanternPresentationSeconds * 7.f) * 1.2f * Amount;
	const float Lift = FMath::Abs(FMath::Cos(LanternPresentationSeconds * 7.f)) * 1.6f * Amount;

	// **One node, not six parts.** Until 2026-12-01 this wrote the step cycle
	// onto each mesh component's own relative location - and restated all six
	// rest poses here while doing it, a second copy of the layout authored in
	// the constructor that would have drifted the moment either moved. Worse,
	// the light was not in the list, so the lamp bobbed and its light did not.
	//
	// Moving the bob node moves the glass, the cage, the handle, the fill and
	// the beam together, so the pool on the floor rises and falls with the
	// keeper's step. The parts keep the single authored pose they were built
	// with.
	//
	// A small roll with the bob, because a hanging lamp rocks as well as
	// lifts, and a lantern that only translates reads as a prop on a rail.
	if (LanternBob != nullptr)
	{
		LanternBob->SetRelativeLocation(FVector(0.f, Side, Lift));
		LanternBob->SetRelativeRotation(FRotator(0.f, 0.f, Side * 2.5f));
	}
}

void ALLKCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	// Everyone sees everyone's sprint: co-op players read each other's state,
	// and a lantern-lit crew needs to see who is about to outrun them.
	DOREPLIFETIME(ALLKCharacter, bSprinting);

	// The owning client needs this or its own movement component disagrees
	// with the server's for the length of the stumble and gets corrected;
	// everyone else needs it because a crew reads each other's state.
	DOREPLIFETIME(ALLKCharacter, bStumbling);
	DOREPLIFETIME(ALLKCharacter, bFallen);
}

void ALLKCharacter::BeginPlay()
{
	Super::BeginPlay();
	ResolveSpeeds();

	// The light subscribes to the lantern; the lantern knows nothing about
	// the light. Done here rather than in the constructor because a CDO has
	// no delegates worth binding and because the lantern may already have
	// replicated a state in by now, which WatchLantern matches.
	if (LanternLight != nullptr && Lantern != nullptr)
	{
		// One asset, pushed down rather than set twice. The light keeps its own
		// LanternData so it can live on an actor that is not a keeper, but a
		// keeper's light must read the same data its speeds did - two soft
		// pointers a designer can set independently is a light that disagrees
		// with the movement about which file it came from.
		LanternLight->SetLanternData(LanternData);
		LanternLight->WatchLantern(Lantern);
		Lantern->OnLanternStateChanged.AddDynamic(this, &ALLKCharacter::OnLanternVisualStateChanged);
		OnLanternVisualStateChanged(Lantern->IsLanternOn(), ELLKLanternChangeReason::Replicated);

		// Possession is a separate question from on/off and gets its own
		// binding. Called once immediately for the same reason the line
		// above is: a client that joined late has already replicated a
		// state in, and the instrument must not be drawn in a hand that has
		// not picked it up yet.
		Lantern->OnLanternPossessionChanged.AddDynamic(
			this, &ALLKCharacter::OnLanternPossessionChanged);
		OnLanternPossessionChanged(Lantern->HasLantern());

		// After SetLanternData, so the glows copy the RESOLVED colour.
		if (LanternCoreGlow != nullptr)
		{
			LanternCoreGlowBaseCd = LanternCoreGlow->Intensity;
		}

		// Each glass segment gets its own instance so the sputter can reach
		// it. The authored value is read back off the material rather than
		// declared here: a literal would be a second copy of a number that
		// lives in `MI_LLK_LanternCore_Working`, and it would start
		// disagreeing the first time Chris turns that slider.
		for (int32 Set = 0; Set < 2; ++Set)
		{
			const TArray<TObjectPtr<UStaticMeshComponent>>& Pieces =
				Set == 0 ? LanternGlass : RemoteLanternGlass;
			TArray<TObjectPtr<UMaterialInstanceDynamic>>& Instances =
				Set == 0 ? LanternGlassMaterials : RemoteLanternGlassMaterials;

			Instances.Reset();
			for (const TObjectPtr<UStaticMeshComponent>& Piece : Pieces)
			{
				Instances.Add(Piece != nullptr
					? Piece->CreateAndSetMaterialInstanceDynamic(0)
					: nullptr);
			}
		}

		float Authored = 0.f;
		if (LanternGlassMaterials.Num() > 0 && LanternGlassMaterials[0] != nullptr
			&& LanternGlassMaterials[0]->GetScalarParameterValue(TEXT("CoreEmissive"), Authored)
			&& Authored > 0.f)
		{
			LanternCoreEmissiveBase = Authored;
		}
		else
		{
			// Said out loud rather than silently scaling zero, which would
			// leave the chamber dark for ever and look like the flicker had
			// broken the lamp.
			UE_LOG(LogLLK, Warning,
				TEXT("Lantern glass exposes no usable CoreEmissive; the chamber will not "
					 "flicker with the flame. Expected a scalar parameter on "
					 "MI_LLK_LanternCore_Working."));
		}

		for (int32 Index = 0; Index < LanternMockGlass.Num(); ++Index)
		{
			UStaticMeshComponent* Piece = LanternMockGlass[Index];
			UMaterialInstanceDynamic* Mock =
				Piece != nullptr ? Piece->CreateAndSetMaterialInstanceDynamic(0) : nullptr;
			if (Mock != nullptr && LanternMockGlassScales.IsValidIndex(Index))
			{
				// Set once, not driven. A mockup is a shape to look at; the
				// flicker belongs to whichever housing Chris keeps, and
				// wiring three of them to it would be building the feature
				// twice before knowing which one survives.
				Mock->SetScalarParameterValue(
					TEXT("CoreEmissive"),
					LanternCoreEmissiveBase * LanternMockGlassScales[Index]);
			}
		}

		MatchCoreGlowToLantern();
	}

	ApplyExposurePolicy();

	if (Interactor != nullptr)
	{
		// Burden, bound the same way everything else here is: the component
		// announces, the character decides what it means for movement. The
		// interactor knows nothing about speed.
		Interactor->OnCarriedCountChanged.AddDynamic(this, &ALLKCharacter::OnCarriedCountChanged);
	}

	// Once at the start, so the crouch speed and the walk speed are burdened
	// from the first frame rather than from the first time something changed.
	// `ResolveSpeeds` sets the authored numbers; this is where the haul is
	// taken off them, and a keeper who loads in already carrying - which a
	// rejoin will be - must not be fast until they pick something up.
	ApplyMovementSpeed();

	if (Vitals != nullptr)
	{
		// Speed and sprint have to react to the state, and the character owns
		// both. The component decides whether the keeper is down; what that
		// does to movement is movement's business.
		Vitals->OnDownedChanged.AddDynamic(this, &ALLKCharacter::OnDownedChanged);

		// The character does the registering, as with the lantern and the
		// storm: the vitals component stays ignorant of who is watching it.
		if (UWorld* World = GetWorld())
		{
			if (ULLKRunStateSubsystem* RunState = World->GetSubsystem<ULLKRunStateSubsystem>())
			{
				RunState->RegisterKeeper(Vitals);
			}
		}
	}

	// The character does this wiring, not the lantern component. Its header is
	// explicit that a component which knows about its listeners cannot be
	// tested without them, and this actor is the one thing that owns both the
	// lantern and a world to find the meter in.
	if (Lantern != nullptr)
	{
		if (UWorld* World = GetWorld())
		{
			if (ULLKZonePressureSubsystem* Storm = World->GetSubsystem<ULLKZonePressureSubsystem>())
			{
				Storm->RegisterLantern(Lantern);
			}
		}
	}
}

void ALLKCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Lantern != nullptr)
	{
		Lantern->OnLanternStateChanged.RemoveDynamic(this, &ALLKCharacter::OnLanternVisualStateChanged);
	}

	// The subsystem holds weak pointers and recounts rather than remembering,
	// so a missed unregister cannot accelerate the storm. Doing it anyway
	// keeps the list from growing by one entry per death across a long night.
	if (Lantern != nullptr)
	{
		if (const UWorld* World = GetWorld())
		{
			if (ULLKZonePressureSubsystem* Storm = World->GetSubsystem<ULLKZonePressureSubsystem>())
			{
				Storm->UnregisterLantern(Lantern);
			}
		}
	}

	if (Vitals != nullptr)
	{
		if (const UWorld* World = GetWorld())
		{
			if (ULLKRunStateSubsystem* RunState = World->GetSubsystem<ULLKRunStateSubsystem>())
			{
				// A keeper who leaves is not a keeper who cannot act. Without
				// this, one player quitting a four-player run would leave a
				// stale entry that never stands up and never wipes.
				RunState->UnregisterKeeper(Vitals);
			}
		}
	}

	Super::EndPlay(EndPlayReason);
}

void ALLKCharacter::OnLanternPossessionChanged(bool bHasLantern)
{
	// The carried silhouette only. The glow and the spot are governed by
	// on/off, and an unpossessed lantern cannot be on - the component
	// refuses it at ApplyState - so there is no second place here that has
	// to remember possession.
	//
	// One list, built where the parts are built. This used to name twelve
	// components by hand, which is a second inventory of the lamp kept
	// somewhere that cannot see the first: the day a part was added and not
	// added here, it would stay visible in the hand of a boy who has not
	// picked up a lantern yet, and nothing would say so.
	for (const TArray<TObjectPtr<UStaticMeshComponent>>* Set : {&LanternParts, &RemoteLanternParts})
	{
		for (const TObjectPtr<UStaticMeshComponent>& Piece : *Set)
		{
			if (Piece != nullptr)
			{
				Piece->SetVisibility(bHasLantern);
			}
		}
	}

	bCarryingLantern = bHasLantern;
	ApplyLanternForm(true);

	UE_LOG(LogLLK, Log, TEXT("Keeper %s the lantern (%d parts)."),
		bHasLantern ? TEXT("is carrying") : TEXT("is not carrying"),
		LanternParts.Num() + RemoteLanternParts.Num());
}


void ALLKCharacter::ApplyLanternForm(bool bForce)
{
	const int32 Wanted = FMath::Clamp(CVarLLKLanternForm.GetValueOnGameThread(), 0, 6);
	const int32 WantedIris = FMath::Clamp(CVarLLKLanternIris.GetValueOnGameThread(), 0, 2);
	const float WantedPose = CVarLLKLanternPose.GetValueOnGameThread();
	if (!bForce && Wanted == AppliedLanternForm && WantedIris == AppliedLanternIris
		&& FMath::IsNearlyEqual(WantedPose, AppliedLanternPose))
	{
		return;
	}
	AppliedLanternPose = WantedPose;
	AppliedLanternForm = Wanted;
	AppliedLanternIris = WantedIris;

	if (LanternMockRoot != nullptr)
	{
		const float Pose = CVarLLKLanternPose.GetValueOnGameThread();
		LanternMockRoot->SetRelativeRotation(FRotator(0.f, Pose, 0.f));
		// **Moved as well as turned, because a yaw alone loses it.** The bob
		// sits low and right, half out of frame already - that is the carried
		// pose and it is correct - so turning a 28 cm wand about it swung the
		// whole thing off the edge. Posed, the assembly is put a third of a
		// metre in front of the eye instead, which is where you would hold
		// something to look at it.
		LanternMockRoot->SetRelativeLocation(
			FMath::IsNearlyZero(Pose) ? FVector::ZeroVector : FVector(24.f, -6.f, -4.f));
	}

	// The real lamp answers to form 0 and to possession; a mockup answers to
	// its own number. Both are gated on possession, because a housing in the
	// hand of a boy who has not picked one up is the bug the single
	// inventory above exists to prevent - and a second assembly is exactly
	// the way that bug comes back.
	for (const TArray<TObjectPtr<UStaticMeshComponent>>* Set : {&LanternParts, &RemoteLanternParts})
	{
		for (const TObjectPtr<UStaticMeshComponent>& Piece : *Set)
		{
			if (Piece != nullptr)
			{
				Piece->SetVisibility(bCarryingLantern && Wanted == 0);
			}
		}
	}

	for (int32 Index = 0; Index < LanternMockParts.Num(); ++Index)
	{
		UStaticMeshComponent* Piece = LanternMockParts[Index];
		if (Piece != nullptr)
		{
			// A part belongs to a housing, and may also belong to one dial
			// state. -1 means it is part of the wand whatever the iris is
			// doing, which is everything except the blades and the opening.
			const bool bThisForm = LanternMockForms.IsValidIndex(Index)
				&& LanternMockForms[Index] == Wanted;
			const bool bThisIris = !LanternMockIris.IsValidIndex(Index)
				|| LanternMockIris[Index] < 0 || LanternMockIris[Index] == WantedIris;
			Piece->SetVisibility(bCarryingLantern && bThisForm && bThisIris);
		}
	}
}

void ALLKCharacter::MoveFlame(float SputterScaleThisFrame, float Depth)
{
	// Presentation time, not world time: the same clock the sway and the
	// sputter run on, so a paused lamp holds its pose instead of jumping to
	// wherever the noise had got to. Overridden only by the photographic
	// freeze above, which exists because a still cannot otherwise see motion.
	const float Frozen = CVarLLKFlameTime.GetValueOnGameThread();
	const float Now = Frozen > 0.f ? Frozen : LanternPresentationSeconds;
	const FLLKLanternSputterRules& Rules = LanternLight->SputterRules;

	for (const TArray<FLLKFlameTongue>* Set : {&LanternFlame, &RemoteLanternFlame})
	{
		for (const FLLKFlameTongue& Tongue : *Set)
		{
			if (Tongue.Piece == nullptr)
			{
				continue;
			}

			const LLKLanternFeel::FLLKFlameSway Sway = LLKLanternFeel::FlameSway(
				Now, SputterScaleThisFrame, Depth, Tongue.PhaseOffset, Rules);

			// **The flame is rooted at the wick, and the engine's cones are
			// not.** `BasicShapes/Cone` is centred on its origin, so rotating
			// one about its own transform swings the base as far as the tip -
			// a flame whose foot slides off the burner and back twice a
			// second, which reads as a loose part rather than as fire.
			//
			// So the lean is taken about the BASE: the pivot is half a height
			// below the authored centre, and the centre is moved to wherever
			// the rotation puts it. Exact rather than a small-angle
			// approximation, because the whole point of the sway is that it
			// stays inside an 8.4 cm chimney and an approximation that drifts
			// outward is one that puts the tip through the glass.
			const FRotator Lean(Sway.PitchDegrees, 0.f, Sway.RollDegrees);
			const float HalfHeight = 0.5f * Tongue.SizeCm.Z * Sway.HeightScale;
			const FVector Base = Tongue.CentreCm - FVector(0.f, 0.f, 0.5f * Tongue.SizeCm.Z);

			Tongue.Piece->SetRelativeRotation(Lean);
			Tongue.Piece->SetRelativeLocation(
				Base + Lean.RotateVector(FVector(0.f, 0.f, HalfHeight)));
			Tongue.Piece->SetRelativeScale3D(
				FVector(Tongue.SizeCm.X * Sway.WidthScale,
					Tongue.SizeCm.Y * Sway.WidthScale,
					Tongue.SizeCm.Z * Sway.HeightScale) / 100.f);
		}
	}
}

void ALLKCharacter::MatchCoreGlowToLantern()
{
	if (LanternLight == nullptr)
	{
		return;
	}

	// One bulb: the spot's colour and the spot's flicker. Both cosmetic - the
	// glows were never in the light field, and neither is the sputter.
	//
	// The colour is the SPUTTERED one, not the authored one. Since 2026-12-01
	// the flame cools as it dips, and a fill left on the declared warm would
	// have made one flame cast two colours that disagree exactly when the
	// flicker is most visible - which is the bug this line's predecessor
	// fixed on 2026-11-28, arriving back by another road.
	const FLinearColor Warm = LanternLight->GetCosmeticLightColor();
	const float Sputter = LanternLight->GetCosmeticSputterScale();
	const float Glow = LanternCoreGlowBaseCd * Sputter;

	// **And the flame's SHAPE, which is the part a still cannot judge.** The
	// brightness, the colour and the motion are one event - a flame
	// guttering - so they are driven from one place on one frame's numbers.
	// Split across two functions they would be three effects that happen to
	// overlap, and the frame they disagreed on would be the frame the illusion
	// failed.
	MoveFlame(Sputter, LanternLight->GetCosmeticSputterDepth());
	ApplyLanternForm(false);

	// The mark, or a plain pool. One compare a frame, and the material is
	// only written when the answer changes - a light function swap dirties
	// the light's render state, which is not a thing to do every frame on the
	// one light that is always on screen.
	const bool bWantSigil =
		LanternSigil != nullptr && CVarLLKLanternSigil.GetValueOnGameThread() != 0;
	if (bWantSigil != bSigilApplied)
	{
		bSigilApplied = bWantSigil;
		// **Scale is in world centimetres, and its default is 1024.** A mark
		// projected across ten metres is a mark nobody sees inside a three
		// metre pool: you get the middle few per cent of the plate, which is
		// a plain wash. The plate reads at roughly the size of the pool.
		LanternLight->SetLightFunctionScale(FVector(260.f, 260.f, 260.f));
		LanternLight->SetLightFunctionMaterial(bWantSigil ? LanternSigil : nullptr);
	}

	// **An unlit lantern has an unlit chamber.** The glass was driven from
	// the authored emissive and the sputter alone, neither of which knows
	// whether the lamp is burning, so a lantern switched off kept a glowing
	// chimney: the one state in which the lamp is supposed to hide the keeper
	// was the state in which it still shone. It read as correct for as long
	// as it did because the gameplay light does go out, so the store went
	// dark on cue while the object in the hand did not.
	//
	// The light's own visibility is the authority, which is what the core
	// glows below already use rather than a second copy of the on/off state.
	const float Lit = LanternLight->IsVisible() ? 1.f : 0.f;

	// **And the glass, which is the part the player is looking at.** The
	// chamber used to hold one brightness while the beam it supposedly
	// produced flickered around it. Driving it with the same number means the
	// lamp, the fill and the beam all dip together, which is what makes the
	// dip read as a flame guttering rather than as the light being switched.
	//
	// Each segment keeps its own place in the gradient while it does, so the
	// flame dims rather than flattening.
	for (int32 Set = 0; Set < 2; ++Set)
	{
		const TArray<TObjectPtr<UMaterialInstanceDynamic>>& Instances =
			Set == 0 ? LanternGlassMaterials : RemoteLanternGlassMaterials;

		for (int32 Index = 0; Index < Instances.Num(); ++Index)
		{
			UMaterialInstanceDynamic* Glass = Instances[Index];
			if (Glass == nullptr)
			{
				continue;
			}

			// `CoreEmissive` is the only parameter this material exposes -
			// probed, not assumed. A line that writes a parameter that does
			// not exist is the quietest way to look fixed.
			const float Scale = LanternGlassScales.IsValidIndex(Index)
				? LanternGlassScales[Index]
				: 1.f;
			Glass->SetScalarParameterValue(
				TEXT("CoreEmissive"), LanternCoreEmissiveBase * Scale * Sputter * Lit);
		}
	}

	for (UPointLightComponent* Core : {LanternCoreGlow.Get(), RemoteLanternCoreGlow.Get()})
	{
		if (Core == nullptr || !Core->IsVisible())
		{
			continue;
		}
		// 8-bit storage: compare loosely or this rewrites the colour every frame.
		if (!Core->GetLightColor().Equals(Warm, 0.02f))
		{
			Core->SetLightColor(Warm);
		}
		Core->SetIntensity(Glow);
	}
}

void ALLKCharacter::OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnStartCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);

	// **A snap, deliberately, not an ease.** LanternAnchor - the gameplay
	// light position - is a child of this camera, so easing the camera would
	// put a cosmetic curve into the position the light field judges for the
	// length of the ease, which is the exact bug `tests/light-authority`
	// exists for. The crouch was already a snap (the capsule centre drops at
	// once), so this only makes the snap land at the right height.
	if (FirstPersonCamera != nullptr)
	{
		FirstPersonCamera->SetRelativeLocation(
			FVector(0.f, 0.f, LLKLanternFeel::KeeperCrouchedCameraRelativeZCm));
	}
}

void ALLKCharacter::OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnEndCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);

	if (FirstPersonCamera != nullptr)
	{
		FirstPersonCamera->SetRelativeLocation(
			FVector(0.f, 0.f, LLKLanternFeel::KeeperCameraRelativeZCm));
	}
}

void ALLKCharacter::ApplyExposurePolicy()
{
	if (FirstPersonCamera == nullptr)
	{
		return;
	}

	const int32 Pinned = CVarLLKExposurePinned.GetValueOnGameThread();
	AppliedExposurePinned = Pinned;

	FPostProcessSettings& Settings = FirstPersonCamera->PostProcessSettings;

	// **The band is derived from the map's pin, not copied from it.**
	//
	// This read two authored constants until 2026-11-30, declared as "one
	// stop either side of the map's 0.5 pin" - and that sentence was the only
	// thing linking them to the pin. When the pin moved to 1.0 the band did
	// not, so the camera would have opened the frame a stop BRIGHTER than the
	// value it was meant to bracket, and nothing anywhere would have said so.
	//
	// That is the same defect one layer up from the one this whole pass was
	// about: the map's own 0.5 was a test candidate nobody could re-measure
	// because the tools pointed at a different map. A number that must agree
	// with another number, kept in two places, disagrees the first time
	// either one moves. So the pin is READ, and the band is expressed as what
	// it actually is - a number of stops away from whatever the map says.
	float Pin = 0.f;
	float PinPriority = -FLT_MAX;
	if (const UWorld* World = GetWorld())
	{
		for (TActorIterator<APostProcessVolume> It(World); It; ++It)
		{
			const APostProcessVolume* Volume = *It;
			if (Volume == nullptr || !Volume->bEnabled || !Volume->bUnbound)
			{
				continue;
			}
			const FPostProcessSettings& VolumeSettings = Volume->Settings;
			if (!VolumeSettings.bOverride_AutoExposureMinBrightness
				|| !VolumeSettings.bOverride_AutoExposureMaxBrightness)
			{
				continue;
			}
			// A pin is min == max. A volume that already carries a band is
			// not a pin and must not be bracketed again.
			if (!FMath::IsNearlyEqual(VolumeSettings.AutoExposureMinBrightness,
									  VolumeSettings.AutoExposureMaxBrightness, 0.001f))
			{
				continue;
			}
			if (Volume->Priority > PinPriority)
			{
				PinPriority = Volume->Priority;
				Pin = VolumeSettings.AutoExposureMinBrightness;
			}
		}
	}

	// Positive is darker. A legacy luminance is the brightness the camera is
	// adapted FOR, so doubling it is one stop down - which is why this
	// multiplies rather than divides, and why the help text says so in words
	// as well as in a sign.
	const float OffsetStops = CVarLLKExposureOffsetStops.GetValueOnGameThread();
	AppliedExposureOffsetStops = OffsetStops;
	Pin *= FMath::Pow(2.f, OffsetStops);

	// **The band is one-sided, and this is the whole of "still bright".**
	//
	// Chris walked the store at a map pin of 1.0 and reported it bright
	// anyway. He was right, and the pin was never reaching him: a legacy
	// luminance is the brightness the camera is ADAPTED FOR, so the band's
	// LOW end is its BRIGHT end. With a symmetric band the low end sat at
	// `Pin / 2` = 0.5 - and 0.5 is EV100 2, the exact value this whole pass
	// has been removing. In a dark room the measured luminance falls below
	// the floor, gets clamped to it, and the frame comes back at the old
	// brightness. The pin only governed scenes bright enough not to hit it,
	// which in a powered-down department store is none of them.
	//
	// Worse, the stills were taken PINNED (`shoot_map` sets
	// `llk.Exposure.Pinned 1`), so every picture sent to him was darker than
	// the store he actually walked. Measured on the same camera and shot:
	// pinned 518 KB, banded 810 KB.
	//
	// So the eye may adapt DOWN toward light and never UP into the dark. That
	// is also the honest version of the effect: walking into a lit room makes
	// you squint, and walking into a dark one does not hand you night vision.
	// The dark now renders at the pin, which is the number that was chosen
	// for it.
	const float Stops = FMath::Max(0.f, ExposureStopsDarker);
	float Low = FMath::Max(0.01f, FMath::Min(ExposureMinBrightness, ExposureMaxBrightness));
	float High = FMath::Max(Low, ExposureMaxBrightness);
	const bool bFromPin = Pin > 0.f;
	if (bFromPin)
	{
		Low = FMath::Max(0.01f, Pin);
		High = FMath::Max(Low, Pin * FMath::Pow(2.f, Stops));
	}

	Settings.bOverride_AutoExposureMethod = true;
	Settings.AutoExposureMethod = EAutoExposureMethod::AEM_Histogram;
	Settings.bOverride_AutoExposureMinBrightness = true;
	Settings.AutoExposureMinBrightness = Low;
	Settings.bOverride_AutoExposureMaxBrightness = true;
	Settings.AutoExposureMaxBrightness = High;
	Settings.bOverride_AutoExposureSpeedUp = true;
	Settings.AutoExposureSpeedUp = FMath::Max(0.01f, ExposureSpeedUp);
	Settings.bOverride_AutoExposureSpeedDown = true;
	Settings.AutoExposureSpeedDown = FMath::Max(0.01f, ExposureSpeedDown);

	// Pinned: weight 0, so the camera contributes nothing and the map's
	// unbound volume - min = max - is the whole answer, exactly as it was
	// before this override existed.
	FirstPersonCamera->PostProcessBlendWeight = Pinned != 0 ? 0.f : 1.f;

	// Which source won is in the line, for the same reason the lantern's is:
	// a copy nobody can detect is the problem, and a copy that announces
	// itself is a fallback.
	UE_LOG(LogLLK, Log,
		TEXT("ALLKCharacter: exposure %s, %s (legacy luminance %.3f-%.3f, may darken %.2f stop(s) from %s, never brighten past it, ")
		TEXT("up %.2f, down %.2f stops/s)."),
		Pinned != 0 ? TEXT("PINNED to the map's volume") : TEXT("bounded auto"),
		bFromPin ? TEXT("floored at the map's pin") : TEXT("on DECLARED FALLBACKS - no unbound pinned volume found"),
		Low, High, Stops,
		bFromPin ? *FString::Printf(TEXT("%.3f%s"), Pin,
			FMath::IsNearlyZero(OffsetStops)
				? TEXT("")
				: *FString::Printf(TEXT(" (map pin shifted %+.2f stop(s) by llk.Exposure.Offset)"),
								   OffsetStops))
				 : TEXT("nothing"),
		Settings.AutoExposureSpeedUp, Settings.AutoExposureSpeedDown);
}

void ALLKCharacter::OnLanternVisualStateChanged(bool bIsOn, ELLKLanternChangeReason Reason)
{
	// Cosmetic only. The gameplay field is still owned by LanternLight and
	// resolves through LanternAnchor; this tiny fill cannot make a relic
	// legible or change an enemy's reach.
	// Point lights do not have mesh-style owner visibility flags. Resolve this
	// locally instead so an owner gets only the first-person glow while every
	// other client sees only the hand-mounted glow on this keeper.
	const bool bOwnsThisKeeper = IsLocallyControlled();
	if (LanternCoreGlow != nullptr)
	{
		LanternCoreGlow->SetVisibility(bIsOn && bOwnsThisKeeper);
	}

	if (RemoteLanternCoreGlow != nullptr)
	{
		RemoteLanternCoreGlow->SetVisibility(bIsOn && !bOwnsThisKeeper);
	}
}

void ALLKCharacter::ResolveSpeeds()
{
	float WalkStuds = FallbackWalkStuds;
	float SprintStuds = FallbackSprintStuds;
	float CrouchStuds = FallbackCrouchStuds;
	SpeedSource = ELLKDataSource::Fallback;

	// Synchronous load is correct here and not laziness: these are three
	// floats the pawn cannot move without, and a frame of walking at the
	// wrong speed would be a frame of gameplay built on a default.
	if (const ULLKLanternData* Data = LanternData.LoadSynchronous())
	{
		WalkStuds = Data->Movement.WalkSpeed;
		SprintStuds = Data->Movement.SprintSpeed;
		CrouchStuds = Data->Movement.CrouchSpeed;
		SpeedSource = ELLKDataSource::Asset;
	}

	// Burden's own rules, from `loot.json` rather than from the lantern's
	// file, because carrying is loot's business. A missing asset leaves the
	// struct's defaults, which are zeros - burden off, which is exactly what
	// every run before M3 was playing, and the relic component already warns
	// loudly about the same asset being absent.
	if (const ULLKLootRulesData* Loot = LootRules.LoadSynchronous())
	{
		BurdenRules = Loot->Burden;
	}

	WalkSpeedCms = LLKUnits::SpeedFromStuds(WalkStuds);
	SprintSpeedCms = LLKUnits::SpeedFromStuds(SprintStuds);
	CrouchSpeedCms = LLKUnits::SpeedFromStuds(CrouchStuds);

	if (SpeedSource == ELLKDataSource::Fallback)
	{
		// Loud on purpose. `docs/DATA-PIPELINE.md` exists so gameplay reads
		// the data rather than a constant that happens to match it today, and
		// a quiet fallback is exactly how that promise stops being true.
		UE_LOG(LogLLK, Warning,
			TEXT("ALLKCharacter: no ULLKLanternData resolved - running on DECLARED FALLBACK speeds ")
			TEXT("(walk %.0f, sprint %.0f, crouch %.0f cm/s). Run Tools/import_data.py and set LanternData."),
			WalkSpeedCms, SprintSpeedCms, CrouchSpeedCms);
	}
	else
	{
		UE_LOG(LogLLK, Log,
			TEXT("ALLKCharacter: speeds from ULLKLanternData - walk %.0f, sprint %.0f, crouch %.0f cm/s."),
			WalkSpeedCms, SprintSpeedCms, CrouchSpeedCms);
	}

	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->MaxWalkSpeedCrouched = CrouchSpeedCms;

		// Re-applied here so an instance override still lands, and logged so
		// the numbers Chris is reacting to are in the file he sends me.
		Movement->JumpZVelocity = LLKUnits::SpeedFromStuds(JumpStuds);
		Movement->GravityScale = GravityScale;

		UE_LOG(LogLLK, Log,
			TEXT("ALLKCharacter: jump %.0f cm/s at gravity x%.2f - %.0fcm apex over %.2fs."),
			Movement->JumpZVelocity, GravityScale, GetJumpApexCm(), GetJumpAirtimeSeconds());
	}
	ApplyMovementSpeed();
}

float ALLKCharacter::GetJumpVelocity() const
{
	return LLKUnits::SpeedFromStuds(JumpStuds);
}

float ALLKCharacter::GetJumpApexCm() const
{
	// Read from the movement component where possible rather than recomputed,
	// so this reports what the keeper actually does and not what the
	// properties say they should. The two differ the moment anything else
	// touches gravity.
	const UCharacterMovementComponent* Movement = GetCharacterMovement();
	const float Gravity = Movement != nullptr
		? FMath::Abs(Movement->GetGravityZ()) : 980.f * GravityScale;
	const float Velocity = Movement != nullptr ? Movement->JumpZVelocity : GetJumpVelocity();

	if (Gravity <= 0.f)
	{
		return 0.f;
	}
	return (Velocity * Velocity) / (2.f * Gravity);
}

float ALLKCharacter::GetJumpAirtimeSeconds() const
{
	const UCharacterMovementComponent* Movement = GetCharacterMovement();
	const float Gravity = Movement != nullptr
		? FMath::Abs(Movement->GetGravityZ()) : 980.f * GravityScale;
	const float Velocity = Movement != nullptr ? Movement->JumpZVelocity : GetJumpVelocity();

	if (Gravity <= 0.f)
	{
		return 0.f;
	}
	return (2.f * Velocity) / Gravity;
}

bool ALLKCharacter::IsDowned() const
{
	return Vitals != nullptr && Vitals->IsDowned();
}

float ALLKCharacter::GetBurdenMultiplier() const
{
	// The points are relics carried. Chris's note in `loot.json` is narrower
	// than the key names: *"Only relics impose a small movement penalty;
	// supplies, components, and restoration crates do not."* The interactor's
	// count is a count of relics taken, so it is already the right number.
	const int32 Points = Interactor != nullptr ? Interactor->GetCarriedCount() : 0;
	return LLKBurden::SpeedMultiplier(Points, BurdenRules);
}

float ALLKCharacter::GetStumbleMultiplier() const
{
	return bStumbling ? FallbackStumbleMultiplier : 1.f;
}

void ALLKCharacter::ApplyStumble()
{
	// Server-authoritative, like every other thing that decides a speed. The
	// client learns through OnRep_Stumbling so its own movement component
	// agrees rather than being corrected.
	if (!HasAuthority())
	{
		return;
	}

	// A downed keeper does not stumble. The downed branch of
	// ApplyMovementSpeed already owns that speed outright, so a stumble set
	// here would be invisible until they stood up and then apply to someone
	// who was never clipped.
	if (IsDowned())
	{
		return;
	}

	bStumbling = true;
	ApplyMovementSpeed();

	// SetTimer replaces an existing handle, so a second contact inside the
	// window restarts it rather than stacking. Stacking would make three
	// quick contacts a near-stop, which is the knockdown's job and already
	// authored as `hitsToKnockDown`.
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			StumbleTimer, this, &ALLKCharacter::EndStumble, FallbackStumbleSeconds, false);
	}
}

void ALLKCharacter::EndStumble()
{
	bStumbling = false;
	ApplyMovementSpeed();
}

void ALLKCharacter::OnRep_Stumbling()
{
	ApplyMovementSpeed();
}

void ALLKCharacter::ApplyFall()
{
	if (!HasAuthority() || IsDowned())
	{
		return;
	}

	// A fall replaces the second-rung stumble instead of inheriting it. When
	// the keeper stands, they stand at their ordinary authored speed.
	bFallen = true;
	bStumbling = false;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(StumbleTimer);
		World->GetTimerManager().SetTimer(
			FallTimer, this, &ALLKCharacter::EndFall, FallbackFallSeconds, false);
	}
	ApplyMovementSpeed();
}

void ALLKCharacter::EndFall()
{
	bFallen = false;
	ApplyMovementSpeed();
}

void ALLKCharacter::OnRep_Fallen()
{
	ApplyMovementSpeed();
}

void ALLKCharacter::OnCarriedCountChanged(int32 CarriedCount)
{
	// The haul changed, so the speed has. Event-driven rather than polled:
	// this happens a handful of times in a run, and `ApplyMovementSpeed` is
	// the one place a speed is ever set.
	ApplyMovementSpeed();
}

void ALLKCharacter::ApplyMovementSpeed()
{
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		// Applied to every speed rather than to walking alone, so a burdened
		// keeper cannot sprint away from a cost they accepted - and applied
		// here, in the single function that assigns a speed, so there is no
		// path to a movement value that forgot about the haul.
		// Stumble composes with burden rather than replacing it, for the same
		// reason burden applies to every speed: a keeper must not be able to
		// sprint out of a cost they took. Being clipped while carrying a full
		// haul is both costs, and that is the honest sum.
		const float Burden = GetBurdenMultiplier() * GetStumbleMultiplier();
		Movement->MaxWalkSpeedCrouched = CrouchSpeedCms * Burden;

		if (IsDowned() || bFallen)
		{
			// `downedWalkSpeed: 0` converted through LLKUnits like every other
			// speed. At zero this is a keeper who cannot crawl, which is the
			// authored value and the thing that pins a carried crate to a
			// body (row 59).
			Movement->MaxWalkSpeed = IsDowned()
				? LLKUnits::SpeedFromStuds(Vitals->GetDownedWalkStuds())
				: 0.f;
			return;
		}

		Movement->MaxWalkSpeed = (bSprinting ? SprintSpeedCms : WalkSpeedCms) * Burden;
	}
}

void ALLKCharacter::OnDownedChanged(bool bIsDowned, ELLKDownedReason Reason)
{
	if (bIsDowned && bSprinting)
	{
		// Sprint is a replicated intent and it does not survive the floor.
		// Left set, a keeper revived later would stand up already sprinting
		// without having asked to.
		bSprinting = false;
	}

	if (bIsDowned && bIsCrouched)
	{
		// ACharacter's own crouch, released so the capsule is not left short
		// under a keeper who is no longer choosing anything.
		UnCrouch();
	}

	ApplyMovementSpeed();
}

void ALLKCharacter::LLKDown()
{
	ServerSetDownedForDebug(true);
}

void ALLKCharacter::LLKUp()
{
	ServerSetDownedForDebug(false);
}

void ALLKCharacter::ServerSetDownedForDebug_Implementation(bool bDown)
{
	if (Vitals == nullptr)
	{
		return;
	}

	if (bDown)
	{
		Vitals->GoDown(ELLKDownedReason::Debug);
	}
	else
	{
		Vitals->StandUp(ELLKDownedReason::Debug);
	}
}

void ALLKCharacter::MoveInput(const FVector2D& Axis)
{
	if (Controller == nullptr)
	{
		return;
	}

	// Gated here rather than relying on a zero speed alone. MaxWalkSpeed of
	// zero stops the keeper travelling, but AddMovementInput still turns the
	// capsule and still reads as the game accepting input it is going to
	// ignore - which feels like a bug rather than like being pinned.
	if (IsDowned())
	{
		return;
	}

	// Yaw only: pitch must never tilt the floor the keeper walks on.
	const FRotator YawOnly(0.f, Controller->GetControlRotation().Yaw, 0.f);
	if (!FMath::IsNearlyZero(Axis.X))
	{
		AddMovementInput(FRotationMatrix(YawOnly).GetUnitAxis(EAxis::X), Axis.X);
	}
	if (!FMath::IsNearlyZero(Axis.Y))
	{
		AddMovementInput(FRotationMatrix(YawOnly).GetUnitAxis(EAxis::Y), Axis.Y);
	}
}

void ALLKCharacter::LookInput(const FVector2D& Axis)
{
	AddControllerYawInput(Axis.X);
	AddControllerPitchInput(Axis.Y);
}

void ALLKCharacter::SetSprinting(bool bWantsToSprint)
{
	if (bWantsToSprint && IsDowned())
	{
		return;
	}

	// The client asks. It does not decide, and it does not set its own speed
	// first and tell the server afterwards - that is the shape that makes a
	// speed hack a one-line change.
	if (!HasAuthority())
	{
		ServerSetSprinting(bWantsToSprint);
		return;
	}

	if (bSprinting != bWantsToSprint)
	{
		bSprinting = bWantsToSprint;
		ApplyMovementSpeed();
	}
}

void ALLKCharacter::ServerSetSprinting_Implementation(bool bWantsToSprint)
{
	SetSprinting(bWantsToSprint);
}

void ALLKCharacter::OnRep_Sprinting()
{
	ApplyMovementSpeed();
}

void ALLKCharacter::SetCrouching(bool bWantsToCrouch)
{
	if (IsDowned())
	{
		return;
	}

	// ACharacter's crouch is already server-authoritative and replicated via
	// bIsCrouched. Building a second crouch beside it would mean two sources
	// of truth for one piece of state, which is the bug this project keeps
	// finding in its own paper trail.
	if (bWantsToCrouch)
	{
		Crouch();
	}
	else
	{
		UnCrouch();
	}
}

// ------------------------------------------------------------------- input
//
// Assets win whenever they exist. The code path below is a stopgap so the
// keeper can be walked tonight without anybody writing into `Content/`, and
// it is built to be deleted: when M1.6's Input Actions land, they resolve,
// `InputSource` reports `MappingContextAsset`, and none of this runs.

FLLKInputBindings ALLKCharacter::BuildTransientBindings(UObject* Outer)
{
	FLLKInputBindings Bindings;

	const auto MakeAction = [Outer](const TCHAR* Name, EInputActionValueType Type)
	{
		UInputAction* Action = NewObject<UInputAction>(Outer, Name);
		Action->ValueType = Type;
		return Action;
	};

	Bindings.Move = MakeAction(TEXT("IA_LLK_Move_Transient"), EInputActionValueType::Axis2D);
	Bindings.Look = MakeAction(TEXT("IA_LLK_Look_Transient"), EInputActionValueType::Axis2D);
	Bindings.Sprint = MakeAction(TEXT("IA_LLK_Sprint_Transient"), EInputActionValueType::Boolean);
	Bindings.CrouchToggle = MakeAction(TEXT("IA_LLK_Crouch_Transient"), EInputActionValueType::Boolean);
	Bindings.Jump = MakeAction(TEXT("IA_LLK_Jump_Transient"), EInputActionValueType::Boolean);
	Bindings.LanternToggle = MakeAction(TEXT("IA_LLK_Lantern_Transient"), EInputActionValueType::Boolean);
	Bindings.Interact = MakeAction(TEXT("IA_LLK_Interact_Transient"), EInputActionValueType::Boolean);

	Bindings.Context = NewObject<UInputMappingContext>(Outer, TEXT("IMC_LLK_Transient"));

	// A key press gives 1.0 on X. Forward is X, right is Y - the same axes
	// ALLKCharacter::MoveInput expects - so S negates X, and A/D swizzle into
	// Y with A negated.
	const auto Negate = [Outer](bool bX, bool bY)
	{
		UInputModifierNegate* Modifier = NewObject<UInputModifierNegate>(Outer);
		Modifier->bX = bX;
		Modifier->bY = bY;
		Modifier->bZ = false;
		return Modifier;
	};
	const auto Swizzle = [Outer]()
	{
		UInputModifierSwizzleAxis* Modifier = NewObject<UInputModifierSwizzleAxis>(Outer);
		Modifier->Order = EInputAxisSwizzle::YXZ;
		return Modifier;
	};

	Bindings.Context->MapKey(Bindings.Move, EKeys::W);
	Bindings.Context->MapKey(Bindings.Move, EKeys::S).Modifiers.Add(Negate(true, false));

	FEnhancedActionKeyMapping& Right = Bindings.Context->MapKey(Bindings.Move, EKeys::D);
	Right.Modifiers.Add(Swizzle());

	FEnhancedActionKeyMapping& Left = Bindings.Context->MapKey(Bindings.Move, EKeys::A);
	Left.Modifiers.Add(Swizzle());
	// Swizzle runs first, moving the key value from X onto Y. Negating X
	// after that made A numerically identical to D.
	Left.Modifiers.Add(Negate(false, true));

	// Mouse2D is (dX, dY). Pitch is negated so that pushing the mouse forward
	// looks up, which is the convention every other game has already taught
	// the player.
	FEnhancedActionKeyMapping& Look = Bindings.Context->MapKey(Bindings.Look, EKeys::Mouse2D);
	Look.Modifiers.Add(Negate(false, true));

	Bindings.Context->MapKey(Bindings.Sprint, EKeys::LeftShift);
	Bindings.Context->MapKey(Bindings.CrouchToggle, EKeys::LeftControl);
	Bindings.Context->MapKey(Bindings.Jump, EKeys::SpaceBar);
	// F, because every game the player has already played put the flashlight
	// there. The lantern is the one key in this scheme that is not a movement
	// verb, and it is the one the whole game is named after.
	Bindings.Context->MapKey(Bindings.LanternToggle, EKeys::F);
	// E, because every game the player has already played put "use the thing
	// in front of you" there. Chris's reference was Arc Raiders, which does
	// the same.
	Bindings.Context->MapKey(Bindings.Interact, EKeys::E);

	return Bindings;
}

void ALLKCharacter::BuildLanternDialBindings(UObject* Outer, TObjectPtr<UInputAction>& OutAction,
	TObjectPtr<UInputMappingContext>& OutContext)
{
	UInputAction* Action = NewObject<UInputAction>(Outer, TEXT("IA_LLK_LanternDial_Transient"));
	Action->ValueType = EInputActionValueType::Axis1D;

	UInputMappingContext* Context = NewObject<UInputMappingContext>(Outer, TEXT("IMC_LLK_LanternDial_Transient"));

	// Wheel up is brighter. One notch is one level; the handler only reads
	// the sign, so a fast spin is one step per frame rather than a jump.
	Context->MapKey(Action, EKeys::MouseWheelAxis);

	// Q dimmer, R brighter, for a trackpad and for a player whose wheel is
	// a weapon swap in every other game. Q is negated to read as -1.
	FEnhancedActionKeyMapping& Dimmer = Context->MapKey(Action, EKeys::Q);
	UInputModifierNegate* Negate = NewObject<UInputModifierNegate>(Outer);
	Negate->bX = true;
	Negate->bY = false;
	Negate->bZ = false;
	Dimmer.Modifiers.Add(Negate);
	Context->MapKey(Action, EKeys::R);

	OutAction = Action;
	OutContext = Context;
}

void ALLKCharacter::ResolveInputBindings()
{
	FLLKInputBindings FromAssets;
	FromAssets.Context = MappingContextAsset.LoadSynchronous();
	FromAssets.Move = MoveActionAsset.LoadSynchronous();
	FromAssets.Look = LookActionAsset.LoadSynchronous();
	FromAssets.Sprint = SprintActionAsset.LoadSynchronous();
	FromAssets.CrouchToggle = CrouchActionAsset.LoadSynchronous();
	FromAssets.Jump = JumpActionAsset.LoadSynchronous();
	FromAssets.LanternToggle = LanternActionAsset.LoadSynchronous();
	FromAssets.Interact = InteractActionAsset.LoadSynchronous();

	if (FromAssets.IsComplete())
	{
		ActiveBindings = FromAssets;
		InputSource = ELLKInputSource::MappingContextAsset;
		UE_LOG(LogLLK, Log, TEXT("ALLKCharacter: input from Input Action assets."));
		return;
	}

	ActiveBindings = BuildTransientBindings(this);
	InputSource = ELLKInputSource::TransientFallback;
	UE_LOG(LogLLK, Warning,
		TEXT("ALLKCharacter: no complete Input Action asset set - running on the TRANSIENT in-code ")
		TEXT("fallback (WASD, mouse, shift, ctrl, space, F, E). Nothing is rebindable until M1.6's ")
		TEXT("assets exist - and the authored set now needs a SEVENTH action, IA_LLK_Interact."));
}

void ALLKCharacter::ApplyMappingContext()
{
	if (!ActiveBindings.IsComplete())
	{
		return;
	}

	const APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (PlayerController == nullptr)
	{
		return;
	}

	if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
			ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
	{
		Subsystem->AddMappingContext(ActiveBindings.Context, 0);

		// The dial rides on top of whichever set resolved, at a higher
		// priority so Q and R are its own even if an authored context ever
		// maps them.
		if (LanternDialContext != nullptr)
		{
			Subsystem->AddMappingContext(LanternDialContext, 1);
		}
	}
}

void ALLKCharacter::PawnClientRestart()
{
	Super::PawnClientRestart();

	if (InputSource == ELLKInputSource::Unresolved)
	{
		ResolveInputBindings();
	}
	if (LanternDialAction == nullptr)
	{
		BuildLanternDialBindings(this, LanternDialAction, LanternDialContext);
	}
	ApplyMappingContext();
}

void ALLKCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (InputSource == ELLKInputSource::Unresolved)
	{
		ResolveInputBindings();
	}
	if (LanternDialAction == nullptr)
	{
		BuildLanternDialBindings(this, LanternDialAction, LanternDialContext);
	}

	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (Input == nullptr || !ActiveBindings.IsComplete())
	{
		// Loud rather than a dead keeper nobody can explain.
		UE_LOG(LogLLK, Error,
			TEXT("ALLKCharacter: no UEnhancedInputComponent or incomplete bindings - the keeper will not move."));
		return;
	}

	Input->BindAction(ActiveBindings.Move, ETriggerEvent::Triggered, this, &ALLKCharacter::OnMoveInput);
	Input->BindAction(ActiveBindings.Look, ETriggerEvent::Triggered, this, &ALLKCharacter::OnLookInput);
	Input->BindAction(ActiveBindings.Sprint, ETriggerEvent::Started, this, &ALLKCharacter::OnSprintStarted);
	Input->BindAction(ActiveBindings.Sprint, ETriggerEvent::Completed, this, &ALLKCharacter::OnSprintStopped);
	Input->BindAction(ActiveBindings.CrouchToggle, ETriggerEvent::Started, this, &ALLKCharacter::OnCrouchStarted);
	Input->BindAction(ActiveBindings.CrouchToggle, ETriggerEvent::Completed, this, &ALLKCharacter::OnCrouchStopped);
	Input->BindAction(ActiveBindings.Jump, ETriggerEvent::Started, this, &ALLKCharacter::OnJumpStarted);
	Input->BindAction(ActiveBindings.Jump, ETriggerEvent::Completed, this, &ALLKCharacter::OnJumpStopped);
	// Started only. A lantern you have to hold down to keep lit would make
	// row 5's trade a matter of finger stamina instead of a decision.
	Input->BindAction(ActiveBindings.LanternToggle, ETriggerEvent::Started, this, &ALLKCharacter::OnLanternToggled);
	// Started, so a held key is one step and a wheel notch is one step.
	Input->BindAction(LanternDialAction, ETriggerEvent::Started, this, &ALLKCharacter::OnLanternDial);
	Input->BindAction(ActiveBindings.Interact, ETriggerEvent::Started, this, &ALLKCharacter::OnInteract);
	// Released as well as pressed, because a revive is a HOLD: letting go has
	// to cancel it, which is what makes reviving a commitment of attention
	// rather than a tap.
	Input->BindAction(ActiveBindings.Interact, ETriggerEvent::Completed, this, &ALLKCharacter::OnInteractReleased);
}

void ALLKCharacter::OnMoveInput(const FInputActionValue& Value)
{
	MoveInput(Value.Get<FVector2D>());
}

void ALLKCharacter::OnLookInput(const FInputActionValue& Value)
{
	LookInput(Value.Get<FVector2D>());
}

void ALLKCharacter::OnSprintStarted()
{
	SetSprinting(true);
}

void ALLKCharacter::OnSprintStopped()
{
	SetSprinting(false);
}

void ALLKCharacter::OnCrouchStarted()
{
	SetCrouching(true);
}

void ALLKCharacter::OnCrouchStopped()
{
	SetCrouching(false);
}

bool ALLKCharacter::GetCurrentNoise(LLKHearing::FLLKNoise& OutNoise) const
{
	// **The loudest thing the keeper is doing, not the sum of them.** A
	// scramble and a step are one body making one sound; adding them would
	// make a climbing keeper louder than a sprinting one for no reason a
	// player could hear.
	//
	// `Size2D` and not `Size`: vertical motion is a fall or a jump, neither
	// of which this models, and a keeper dropping down a stairwell must not
	// broadcast a sprint.
	LLKHearing::FLLKNoise Moving = LLKHearing::NoiseFromMovement(
		GetActorLocation(), GetVelocity().Size2D());

	// The climb reports its own sound because it has to: the mantle moves the
	// capsule with SetActorLocation, so the velocity above is zero for the
	// whole climb and the most exposed second in the chapter would be the
	// quietest thing in it.
	LLKHearing::FLLKNoise Climbing;
	const bool bClimbing = Climb != nullptr && Climb->GetCurrentNoise(Climbing);

	if (bClimbing && Climbing.RadiusStuds > Moving.RadiusStuds)
	{
		OutNoise = Climbing;
		return true;
	}

	if (Moving.RadiusStuds <= 0.f)
	{
		// Standing still is silence, and it is reported as "no noise" rather
		// than a zero-radius one so a listener can never select it.
		return false;
	}

	OutNoise = Moving;
	return true;
}

void ALLKCharacter::OnJumpStarted()
{
	if (IsDowned())
	{
		return;
	}

	// **A mantle first, and a jump when there is nothing to mantle.** One key
	// doing the obvious thing in both cases, which also means no new input
	// action, no new asset and nothing in `Config/` - this stays entirely in
	// the runtime lane. `TryClimb` is cheap when there is no ledge: it runs
	// one downward trace in front of the keeper and sends no RPC.
	if (Climb != nullptr && Climb->TryClimb())
	{
		return;
	}

	// ACharacter's own jump: already server-authoritative through the movement
	// component, and nothing here needs to second-guess it.
	Jump();
}

void ALLKCharacter::OnJumpStopped()
{
	StopJumping();
}

void ALLKCharacter::OnInteract()
{
	// **No longer gated on being downed, and that is M2.2's doing.** A keeper
	// on the floor still cannot take things off shelves - the interactor
	// refuses that - but they CAN spend their own anchor revive, which is the
	// one action a contained keeper has. The gate moved from "a downed keeper
	// does nothing" to "a downed keeper may do exactly one thing", and it
	// lives in the interactor where it can tell the two apart.
	if (Interactor != nullptr)
	{
		Interactor->BeginInteract();
	}
}

void ALLKCharacter::OnInteractReleased()
{
	if (Interactor != nullptr)
	{
		Interactor->EndInteract();
	}
}

void ALLKCharacter::OnLanternDial(const FInputActionValue& Value)
{
	const float Direction = Value.Get<float>();
	if (Lantern == nullptr || FMath::IsNearlyZero(Direction))
	{
		return;
	}

	// Asks, exactly like the toggle. The server clamps to the authored
	// levels and replicates; the light applies what it hears. The dial turns
	// whether or not the lantern is lit, so a keeper can hood it before
	// switching it on.
	Lantern->StepLevel(Direction > 0.f ? 1 : -1);
}

void ALLKCharacter::OnLanternToggled()
{
	if (Lantern != nullptr)
	{
		// Asks. The server decides and replicates, and the placeholder light
		// turns on because it heard the broadcast - not because this key was
		// pressed on this machine.
		Lantern->ToggleLantern();
	}
}
