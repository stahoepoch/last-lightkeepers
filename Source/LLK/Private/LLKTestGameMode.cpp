#include "LLKTestGameMode.h"

#include "Characters/LLKCharacter.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Components/BoxComponent.h"
#include "Enemies/LLKHearing.h"
#include "Characters/LLKClimbComponent.h"
#include "Engine/Light.h"
#include "Characters/LLKClimbFeel.h"
#include "World/LLKPushFeel.h"
#include "World/LLKPushableFixture.h"
#include "Enemies/LLKSweeper.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/WorldSettings.h"
#include "Run/LLKExtractionZone.h"
#include "LLK.h"
#include "LLKGameState.h"
#include "Storm/LLKZonePressureSubsystem.h"
#include "Storm/LLKZonePressureSubsystem.h"
#include "LLKUnits.h"
#include "Lantern/LLKLanternFeel.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Lantern/LLKLanternPickup.h"
#include "Enemies/LLKSweeper.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "NavigationSystem.h"
#include "NavigationData.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "Loot/LLKInteractorComponent.h"
#include "TimerManager.h"
#include "Harness/LLKMapReadiness.h"
#include "Enemies/LLKWindowWalker.h"
#include "Enemies/LLKEnemyRosterSubsystem.h"
#include "Enemies/LLKPerception.h"
#include "Enemies/LLKVisibility.h"
#include "Data/LLKEnemyDef.h"
#include "Harness/LLKStoreFloorBuilder.h"
#include "UI/LLKDebugHUD.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// A WorldSettings actor is part of the map package, not a World Partition
	// external actor.  It is therefore available during InitGame, before any
	// streamed actor can answer a content-based question.  The harness is
	// deliberately opt-in: a map must carry this tag to receive runtime
	// scaffolding.


	/**
	 * Pass two, as one line in the console.
	 *
	 * Off by default because Chris's test order depends on it: pass one reads
	 * the zone and readout with nothing hunting, and an idle Sweeper would
	 * still chase a keeper inside 12 studs. `LLK.Harness.Sweeper 1` then makes
	 * the same harness pass two without a second map.
	 */
	static TAutoConsoleVariable<int32> CVarHarnessSweeper(
		TEXT("LLK.Harness.Sweeper"),
		0,
		TEXT("Spawn one Sweeper and a patrol route in the harness world. 0 = off (default)."),
		ECVF_Default);

	/**
	 * Engine primitives only. These live in the engine install, not in
	 * `Content/`, so using them adds nothing to the project and leaves
	 * nothing behind. If a future engine moves them, the harness degrades to
	 * invisible-but-solid rather than failing - which is why every use below
	 * is null-checked instead of assumed.
	 */
	UStaticMesh* LoadEngineCube()
	{
		return LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	}

	AStaticMeshActor* SpawnBlock(UWorld* World, UStaticMesh* Mesh, const FVector& Location, const FVector& Scale)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AStaticMeshActor* Actor = World->SpawnActor<AStaticMeshActor>(Location, FRotator::ZeroRotator, Params);
		if (Actor == nullptr)
		{
			return nullptr;
		}

		// Movable: these are spawned into a running world and will never be
		// part of a built lighting scenario. Static would log a warning and
		// render unlit.
		Actor->SetMobility(EComponentMobility::Movable);
		if (UStaticMeshComponent* MeshComponent = Actor->GetStaticMeshComponent())
		{
			if (Mesh != nullptr)
			{
				MeshComponent->SetStaticMesh(Mesh);
			}
			MeshComponent->SetWorldScale3D(Scale);
			// Collision regardless of whether the mesh loaded. An invisible
			// floor is a bad harness; a floor you fall through is no harness.
			MeshComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			MeshComponent->SetCollisionProfileName(TEXT("BlockAll"));
		}
		return Actor;
	}

	bool WorldAlreadyHasTag(const UWorld* World, const FName& Tag)
	{
		if (World == nullptr)
		{
			return false;
		}

		for (TActorIterator<AActor> It(World); It; ++It)
		{
			if (It->ActorHasTag(Tag))
			{
				return true;
			}
		}
		return false;
	}
}

ALLKTestGameMode::ALLKTestGameMode()
{
	DefaultPawnClass = ALLKCharacter::StaticClass();

	// M1.7. Set here rather than left to the project's default HUD class,
	// because the whole point of the harness is that pressing Play needs no
	// setup - and a storm meter nobody can see is why the lantern read as a
	// cool light rather than a decision. Turn it off with `LLK.ShowStormHUD 0`.
	HUDClass = ALLKDebugHUD::StaticClass();

	// Without this the storm never reaches a client and the HUD draws
	// nothing there - which looks exactly like a night that does not
	// escalate. M1.9 is a two-machine test, so the harness has to be the
	// shape that test needs rather than the shape standalone play tolerates.
	GameStateClass = ALLKGameState::StaticClass();
}

bool ALLKTestGameMode::WorldAlreadyHas(TSubclassOf<AActor> ActorClass) const
{
	const UWorld* World = GetWorld();
	if (World == nullptr || ActorClass == nullptr)
	{
		return false;
	}

	for (TActorIterator<AActor> It(World, ActorClass); It; ++It)
	{
		return true;
	}
	return false;
}

void ALLKTestGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);

	// Before login, so the PlayerStart below exists in time to be chosen.
	BuildHarnessWorld();
}

void ALLKTestGameMode::BuildHarnessWorld()
{
	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return;
	}

	// Do not ask whether an authored map already has a floor, zone, patrol, or
	// relic here.  On a World Partition map those actors may not have streamed
	// during InitGame yet, which makes every one of those questions answer
	// false and produces a second, server-only store.  Map intent is stable at
	// this point: only an explicit WorldSettings tag enables the harness.
	const AWorldSettings* WorldSettings = World->GetWorldSettings();
	if (WorldSettings == nullptr || !WorldSettings->ActorHasTag(LLKMapReadiness::HarnessMapTag))
	{
		UE_LOG(LogLLK, Log,
			TEXT("LLKTestGameMode: no LLK.Harness tag on WorldSettings; skipping runtime harness."));
		return;
	}

	FVector HarnessOrigin = FVector::ZeroVector;
	bool bHasExistingGround = false;
	for (TActorIterator<APlayerStart> It(World); It; ++It)
	{
		HarnessOrigin = It->GetActorLocation();

		FHitResult GroundHit;
		const FVector TraceStart = HarnessOrigin + FVector(0.f, 0.f, 10000.f);
		const FVector TraceEnd = HarnessOrigin - FVector(0.f, 0.f, 10000.f);
		bHasExistingGround = World->LineTraceSingleByChannel(
			GroundHit, TraceStart, TraceEnd, ECC_WorldStatic);
		break;
	}

	UStaticMesh* Cube = LoadEngineCube();
	if (Cube == nullptr)
	{
		UE_LOG(LogLLK, Warning,
			TEXT("LLKTestGameMode: /Engine/BasicShapes/Cube not found. The floor will be solid but invisible."));
	}

	// --- the floor -----------------------------------------------------
	// A starter map already has terrain. Adding a cube at the same elevation
	// makes the two surfaces fight for every pixel, which reads as a broken
	// texture. Build a floor only for genuinely blank maps.
	//
	// The engine cube is 100cm, so scale is extent/50. Its top surface sits at
	// the harness origin and the generated PlayerStart goes above it.
	const float Thickness = 50.f;
	if (!bHasExistingGround)
	{
		SpawnBlock(World, Cube,
			HarnessOrigin - FVector(0.f, 0.f, Thickness * 0.5f),
			FVector(FloorHalfExtent * 2.f / 100.f, FloorHalfExtent * 2.f / 100.f, Thickness / 100.f));
	}

	// **The pillar ring is gone.** It existed because a flat untextured plane
	// gives a first-person camera no motion cue, and M0.8's only question was
	// "did the keeper move?". A shop answers that better: walls at a known
	// distance, counters at hip height, columns to pass. A ring of pillars
	// standing outside the store would now be clutter around the thing it was
	// a stand-in for.

	// The ground floor, from the plan. Everything it spawns is an engine
	// primitive placed at runtime, so this still writes nothing to Content/
	// and still deletes itself when the authored store arrives.
	const LLKStoreFloor::FBuildResult Floor =
		LLKStoreFloor::BuildGroundFloor(World, Cube, HarnessOrigin, StoreFloorPlan);
	EnemySpawnPoints = Floor.EnemySpawnPoints;

	// --- light, and nothing persistent ---------------------------------
	// See the header. Two spawned actors in a running world; no project
	// lighting value is read or written, and DONTFUCKUPTHELIGHTS.md is
	// untouched by design.
	// **Dim on purpose, since 2026-10-29.** The first version lit this box
	// like an afternoon, and Chris went looking for shadows to see the lantern
	// in - which is the wrong way round for a game whose whole trade is
	// whether to turn a light on. A harness bright enough to make the floor
	// visible is also bright enough to make the lantern pointless, and the
	// lantern is the thing being tested.
	//
	// So: enough to read the floor and the pillars as shapes, not enough to
	// work by. Both values are properties rather than constants because "how
	// dark is dark" is the single hardest thing to settle by argument.
	if (!WorldAlreadyHas(ADirectionalLight::StaticClass()))
	{
		if (ADirectionalLight* Sun = World->SpawnActor<ADirectionalLight>(
				FVector(0.f, 0.f, 1000.f), FRotator(-46.f, -30.f, 0.f)))
		{
			Sun->SetMobility(EComponentMobility::Movable);
			if (UDirectionalLightComponent* Component = Cast<UDirectionalLightComponent>(Sun->GetLightComponent()))
			{
				// Kept so M2.3 can dim it when the night escalates. Weak, and
				// every use is null-checked, so a map that brought its own sun
				// simply gets no storm response rather than a crash.
				HarnessSun = Component;
				Component->SetIntensity(HarnessSunIntensity);
				// Cool and blue: the storm outside, so the keeper's warm
				// lantern reads as the one human light in the shot. The same
				// contrast M1.5's grey box will need and Chris owns there.
				Component->SetLightColor(FLinearColor(0.55f, 0.66f, 1.f));
			}
		}
	}
	if (!WorldAlreadyHas(ASkyLight::StaticClass()))
	{
		if (ASkyLight* Sky = World->SpawnActor<ASkyLight>())
		{
			if (USkyLightComponent* Component = Sky->GetLightComponent())
			{
				HarnessSky = Component;
				// ASkyLight has no SetMobility; the component carries it.
				Component->SetMobility(EComponentMobility::Movable);
				Component->SetIntensity(HarnessSkyIntensity);
				Component->SetLightColor(FLinearColor(0.4f, 0.45f, 0.55f));
			}
		}
	}

	// --- where the keeper starts ----------------------------------------
	// Only if the open map has none. A second PlayerStart would make the
	// spawn point depend on iteration order, which is the kind of thing that
	// looks like a bug in the character.
	if (!WorldAlreadyHas(APlayerStart::StaticClass()))
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		// Just inside the sealed street doors, facing into the shop, which is
		// where the builder put it. Spawning at the origin would drop the
		// keeper in the middle of the cosmetics counters.
		World->SpawnActor<APlayerStart>(Floor.SpawnPoint, FRotator::ZeroRotator, Params);
	}

	// --- the dock, so the loop can be played rather than only tested -----
	//
	// **Added 2026-10-30 because the alternative was Chris placing cubes.**
	// Everything in M3 - the zone, the hold, the five readout lines,
	// hold-to-call, burden - had never run, and the only thing standing in the
	// way was one actor with one FName typed into it. The harness already
	// builds a floor, a spawn and a light rig at runtime; this is the same
	// trick applied to the one piece of geometry extraction needs.
	//
	// `Floor.ExtractionPoint` is where the builder already decided the way out
	// is - *"the way you came in is the way out"* - so the dock is at the
	// sealed street doors rather than somewhere this function invented. Nothing
	// is written to `Content/`: a spawned actor in a running world, deleted
	// with the rest of the harness the day the authored store arrives.
	if (!WorldAlreadyHas(ALLKExtractionZone::StaticClass()))
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		// Raised by the box's own half-height so the volume sits ON the floor
		// rather than half inside it, which is the first thing anybody placing
		// one by hand gets wrong.
		const float LiftCm = LLKUnits::DistanceFromStuds(4.f);
		if (ALLKExtractionZone* Dock = World->SpawnActor<ALLKExtractionZone>(
				Floor.ExtractionPoint + FVector(0.f, 0.f, LiftCm), FRotator::ZeroRotator, Params))
		{
			// `LoadingDock` because that is what `data/loot.json` authors, and
			// the zone reports an id nothing authored by name at BeginPlay.
			// The reliable exit, 20-second hold, payout 1.0.
			Dock->ExtractionPointId = TEXT("LoadingDock");

			// A bay mouth rather than a room: wide enough to stand in with a
			// crewmate, shallow enough that stepping out of it is a decision.
			// The real extents come with the authored dock.
			if (UBoxComponent* Trigger = Dock->GetTrigger())
			{
				Trigger->SetBoxExtent(FVector(
					LLKUnits::DistanceFromStuds(7.f),
					LLKUnits::DistanceFromStuds(7.f),
					LiftCm));
			}

			UE_LOG(LogLLK, Log,
				TEXT("LLKTestGameMode: extraction zone for LoadingDock at the street doors. ")
				TEXT("Walk in and hold the interact key."));
		}
	}

	// --- pass two, behind one console variable ---------------------------
	//
	// Chris's test order, 2026-10-30: *"Bare extraction first - one clean
	// call, pause, return, and secure. Then add the Sweeper to that exact same
	// dock bay immediately."* So the Sweeper is OFF by default and the same
	// harness becomes pass two with `LLK.Harness.Sweeper 1` - no second map,
	// which was the other half of his instruction: *"Don't make separate test
	// maps."*
	//
	// **It needs a navmesh to walk**, and this floor is spawned at runtime, so
	// a built navmesh cannot exist for it. Until `RuntimeGeneration=Dynamic`
	// is set - `Config/DefaultEngine.ini`, Codex's lane - a harness Sweeper
	// will notice, telegraph and stand still. That is still pass two's first
	// half: the announcement is the thing row 16 exists for.
	if (CVarHarnessSweeper.GetValueOnGameThread() != 0 && !EnemySpawnPoints.IsEmpty())
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		if (World->SpawnActor<ALLKSweeper>(
				EnemySpawnPoints[0] + FVector(0.f, 0.f, LLKUnits::DistanceFromStuds(4.f)),
				FRotator::ZeroRotator, Params) != nullptr)
		{
			UE_LOG(LogLLK, Log,
				TEXT("LLKTestGameMode: one Sweeper at the service route. It notices a dark keeper ")
				TEXT("at 12 studs and a lit one at 38."));
		}

		// Patrol points at the builder's own enemy spawns, tagged for the pawn
		// to find. The pawn invents no route (row 78), so this is the harness
		// authoring one - and it is the authored positions rather than
		// generated ones, which is row 63's rule about machines appearing
		// somewhere a player can learn.
		if (!WorldAlreadyHasTag(World, ALLKSweeper::PatrolPointTag))
		{
			for (const FVector& Point : EnemySpawnPoints)
			{
				if (AActor* Marker = World->SpawnActor<AActor>(Point, FRotator::ZeroRotator, Params))
				{
					Marker->Tags.Add(ALLKSweeper::PatrolPointTag);
				}
			}
		}
	}

	UE_LOG(LogLLK, Log,
		TEXT("LLKTestGameMode: harness world built - %.0fm slab under a %.0f x %.0f stud store, ")
		TEXT("%d enemy spawn point(s), sun %.2f / sky %.2f. Disposable; the authored store "
			"replaces all of it."),
		FloorHalfExtent * 2.f / 100.f,
		StoreFloorPlan.DepthStuds, StoreFloorPlan.WidthStuds,
		EnemySpawnPoints.Num(), HarnessSunIntensity, HarnessSkyIntensity);
}

void ALLKTestGameMode::BeginPlay()
{
	Super::BeginPlay();

	UWorld* World = GetWorld();

	// **Next tick, not now, and scheduled above the early return below.**
	//
	// Two reasons, both load-bearing. The registry fills from each pickup's
	// BeginPlay, and actor BeginPlay order inside
	// AWorldSettings::NotifyBeginPlay is not specified - this GameMode is in
	// that same pass, so counting here could report zero in a map that has
	// one. A diagnostic that can be wrong about the one thing it exists to
	// report is worse than none at all; a frame of delay cannot be.
	//
	// And the Storm lookup below returns out of BeginPlay in any world
	// without that subsystem, so anything scheduled after it is not
	// scheduled in every world.
	if (World != nullptr)
	{
		World->GetTimerManager().SetTimerForNextTick(
			FTimerDelegate::CreateUObject(
				this, &ALLKTestGameMode::ReportLanternPickups));
		World->GetTimerManager().SetTimerForNextTick(
			FTimerDelegate::CreateUObject(
				this, &ALLKTestGameMode::ReportThreatReachability));
		World->GetTimerManager().SetTimerForNextTick(
			FTimerDelegate::CreateUObject(
				this, &ALLKTestGameMode::ReportWindowWalkers));
		// Next tick like its siblings, not inline: level actors are not all
		// spawned yet at this point, and an inline count would report zero
		// pushables in a map that has them.
		World->GetTimerManager().SetTimerForNextTick(
			FTimerDelegate::CreateUObject(
				this, &ALLKTestGameMode::ReportPushables));
		World->GetTimerManager().SetTimerForNextTick(
			FTimerDelegate::CreateUObject(
				this, &ALLKTestGameMode::ReportClimbReach));
		World->GetTimerManager().SetTimerForNextTick(
			FTimerDelegate::CreateUObject(
				this, &ALLKTestGameMode::ReportLightsWithoutFixtures));
		World->GetTimerManager().SetTimerForNextTick(
			FTimerDelegate::CreateUObject(
				this, &ALLKTestGameMode::ReportFloorWithoutCeiling));
	}

	// Bound here rather than in InitGame, where the harness world is built:
	// the subsystem exists by then, but binding before the lights have been
	// spawned means a crossing during startup would drive nothing.
	ULLKZonePressureSubsystem* Storm =
		World != nullptr ? World->GetSubsystem<ULLKZonePressureSubsystem>() : nullptr;
	if (Storm == nullptr)
	{
		// No subsystem in this world. Not a warning - ShouldCreateSubsystem
		// gates deliberately, and a GameMode exists on the server only.
		return;
	}

	Storm->OnThresholdCrossed.AddDynamic(this, &ALLKTestGameMode::HandleThresholdCrossed);
	Storm->OnWardenConverged.AddDynamic(this, &ALLKTestGameMode::HandleWardenConverged);

	// Applied once at the start too, so a world that somehow begins mid-night
	// does not look calm until the next crossing.
	ApplyStormStage();
}

void ALLKTestGameMode::ReportLanternPickups()
{
	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return;
	}

	// The same registry the interactor reads, so this cannot disagree with
	// what E can actually find. Asking a second source would make this a
	// report about a different world than the one being played.
	const TArray<ALLKLanternPickup*> Pickups =
		ALLKLanternPickup::GetLivePickups(World);
	const FString MapName = World->GetMapName();

	if (Pickups.Num() == 0)
	{
		// **A Warning on purpose, and unconditional on purpose.** Several
		// maps legitimately have no lantern - the harness floor, the route
		// and apparel passes - so this will speak in all of them. That is
		// the cost of it speaking in the one where somebody is standing
		// still pressing a key that cannot work. It does not name the map
		// that does have the lantern: a map name spelled into a log string
		// is a thing that goes stale silently, which is the exact failure
		// shape this project keeps finding in its own checks.
		UE_LOG(LogLLK, Warning,
			TEXT("No lantern pickup in %s. The keeper starts empty-handed, so "
				 "E will never offer one and F will refuse - this map has "
				 "nothing to find. If you expected a lantern here, it is "
				 "either a different map or it was never saved into this one."),
			*MapName);
		return;
	}

	// The keeper's own reach, read off the component that enforces it. A
	// number repeated here would be a number that goes stale the first time
	// somebody tunes the real one, and this check exists precisely to catch
	// a reach that cannot work.
	const APawn* Keeper = World->GetFirstPlayerController() != nullptr
		? World->GetFirstPlayerController()->GetPawn()
		: nullptr;
	const ULLKInteractorComponent* Interactor = Keeper != nullptr
		? Keeper->FindComponentByClass<ULLKInteractorComponent>()
		: nullptr;

	for (const ALLKLanternPickup* Pickup : Pickups)
	{
		// The interaction point, not the actor location - that is the point
		// the reach and the sight line are measured to, so it is the one
		// worth reading next to a complaint about not being able to take it.
		const FVector At = Pickup->GetInteractionPoint();
		UE_LOG(LogLLK, Log,
			TEXT("Lantern pickup in %s: %s, reached at (%.0f, %.0f, %.0f)%s."),
			*MapName, *Pickup->GetName(), At.X, At.Y, At.Z,
			Pickup->IsTaken() ? TEXT(" - already taken") : TEXT(""));

		if (Interactor == nullptr)
		{
			continue;
		}

		// **The check that would have caught the double-counted eye at
		// frame one.** Reach is measured eye-to-lantern, so the vertical
		// gap is a floor on the distance: no amount of walking closer can
		// get under it. If that gap alone exceeds the reach, the pickup is
		// unreachable from every position in the level and no amount of
		// playing will find that out - which is exactly what happened on
		// 2026-11-15, when the eye sat 189 cm above a lantern a 150 cm
		// reach was supposed to span.
		const FVector Eye =
			LLKLanternFeel::KeeperEyeWorldPosition(Keeper->GetActorLocation());
		const float VerticalGap = FMath::Abs(Eye.Z - At.Z);
		if (VerticalGap >= Interactor->LanternReachCm)
		{
			UE_LOG(LogLLK, Warning,
				TEXT("  and it cannot be reached from anywhere: the keeper's "
					 "eye is %.0f cm above it and the reach is %.0f cm. Reach "
					 "is measured eye-to-lantern, so the height difference is "
					 "a floor on the distance - walking closer cannot help."),
				VerticalGap, Interactor->LanternReachCm);
		}
	}
}

void ALLKTestGameMode::ReportLightsWithoutFixtures()
{
	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return;
	}

	// Chris, 2026-11-22: "It kind of looks like lights are coming from
	// nowhere... It has to be believable, like a fixture or something, to
	// show that it is coming from where it's coming from. Otherwise, we're
	// just making stuff up and it's not going to be real."
	//
	// **A rule, enforced at boot, rather than a cleanup done once.** 104 of
	// 174 lights in this map had no geometry when he asked, and 46 of those
	// had been added that same day by a tool that placed illumination and no
	// source. Nothing would have reported it; the next dressing pass would
	// have done it again.
	constexpr float NearCm = 260.f;

	// **A ceiling is not a fixture, and leaving that out would have turned
	// this check green by accident.** Once the lights were re-hung under the
	// ceilings they belong to - 26 cm below, which is where a fitting hangs -
	// every light in the map had a very large mesh very close by. A nearness
	// test that counted it would have reported every light fitted on a map
	// where none of them had a fitting, which is a worse state than the one
	// this was written to catch: a silent check that cannot fail.
	constexpr float BigSurfaceCm = 300.f;

	TArray<FVector> MeshPositions;
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* Actor = *It;
		if (Actor == nullptr)
		{
			continue;
		}

		FVector Origin;
		FVector BoxExtent;
		Actor->GetActorBounds(false, Origin, BoxExtent);
		if (BoxExtent.X > BigSurfaceCm || BoxExtent.Y > BigSurfaceCm)
		{
			continue;
		}

		TArray<UStaticMeshComponent*> Meshes;
		Actor->GetComponents<UStaticMeshComponent>(Meshes);
		for (const UStaticMeshComponent* Mesh : Meshes)
		{
			if (Mesh != nullptr && Mesh->GetStaticMesh() != nullptr)
			{
				MeshPositions.Add(Actor->GetActorLocation());
				break;
			}
		}
	}

	int32 Naked = 0;
	int32 Total = 0;
	FString FirstFew;
	for (TActorIterator<ALight> It(World); It; ++It)
	{
		const ALight* Light = *It;
		if (Light == nullptr)
		{
			continue;
		}
		++Total;

		const FVector Here = Light->GetActorLocation();
		const bool bHasFixture = MeshPositions.ContainsByPredicate(
			[&Here, NearCm](const FVector& Where)
			{
				return FVector::DistSquared(Here, Where) <= NearCm * NearCm;
			});

		if (!bHasFixture)
		{
			++Naked;
			if (Naked <= 4)
			{
				FirstFew += (FirstFew.IsEmpty() ? TEXT("") : TEXT(", "))
					+ Light->GetName();
			}
		}
	}

	if (Naked == 0)
	{
		UE_LOG(LogLLK, Display,
			TEXT("Every one of %d light(s) in %s has a fixture within %.0f cm, "
				 "so nothing in this map is lit from nowhere."),
			Total, *World->GetMapName(), NearCm);
		return;
	}

	UE_LOG(LogLLK, Warning,
		TEXT("%d of %d light(s) in %s have NO geometry within %.0f cm - they "
			 "are illumination with no visible source, which reads as a "
			 "rendering fault rather than a building. First: %s. Run "
			 "Tools/fixture_boswells_lights.py."),
		Naked, Total, *World->GetMapName(), NearCm, *FirstFew);
}

void ALLKTestGameMode::ReportFloorWithoutCeiling()
{
	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return;
	}

	// Chris, 2026-11-22, on the opening map: "The ceiling beams."
	//
	// There were no beams. `BSW_LOWER_CEILING_WEST_FIELD` and `..._EAST_FIELD`
	// roofed the wings and stopped at x = -900 and x = 900, so the 18 m main
	// aisle - which is the chapter's route - had nothing overhead at all, and
	// the two lit fields ending at that gap are what read as blades.
	//
	// **The absence is the thing to measure.** Every other check this class
	// owns counts actors, and no count of actors can notice a hole. So this
	// traces upward from the navigable floor and reports where the trace
	// escapes. It is deliberately not a search for `BSW_LOWER_CEILING_`: that
	// would have passed, happily, on a map whose ceiling covered a third of
	// its floor.
	//
	// **What it reports is a hole in a ceiling, not the absence of a
	// building.** The first version counted every open sample and announced
	// 513 of 690, which is true and useless: most of them are the dock
	// approach at y = -35,000, which is outdoors and supposed to be. A sample
	// only means something is wrong when the floor beside it IS roofed -
	// that is a room with a gap in its lid, which is exactly what the aisle
	// was, and exactly what open sky is not.
	constexpr float SampleStepCm = 600.f;   // one sample per 6 m of floor
	constexpr float StartHeightCm = 200.f;  // above the keeper, below a ceiling
	constexpr float ReachCm = 2500.f;       // 25 m: higher than any roof here

	// The navigable bounds, rather than every actor's: the question is where
	// a keeper can stand, and roofing a crawlspace nobody enters is not it.
	FBox Navigable(ForceInit);
	for (TActorIterator<ANavMeshBoundsVolume> It(World); It; ++It)
	{
		const ANavMeshBoundsVolume* Volume = *It;
		if (Volume != nullptr)
		{
			Navigable += Volume->GetComponentsBoundingBox(true);
		}
	}

	if (!Navigable.IsValid)
	{
		// Silent. A map with no nav bounds has already been reported on by
		// the navmesh checks, and a second voice saying the same thing in
		// different words is how a log stops being read.
		return;
	}

	UNavigationSystemV1* Nav = UNavigationSystemV1::GetCurrent(World);
	if (Nav == nullptr)
	{
		return;
	}

	// Three states per cell, kept as a grid so the second pass can ask what
	// is NEXT TO an open cell. That neighbour question is the whole check:
	// open beside open is a yard, open beside roofed is a hole.
	enum class ECell : uint8 { NoFloor, Roofed, Open };
	const int32 CountX = FMath::Max(1,
		FMath::CeilToInt(Navigable.GetSize().X / SampleStepCm) + 1);
	const int32 CountY = FMath::Max(1,
		FMath::CeilToInt(Navigable.GetSize().Y / SampleStepCm) + 1);
	TArray<ECell> Cells;
	Cells.Init(ECell::NoFloor, CountX * CountY);

	int32 Sampled = 0;
	int32 Open = 0;
	for (int32 IX = 0; IX < CountX; ++IX)
	{
		for (int32 IY = 0; IY < CountY; ++IY)
		{
			const float X = Navigable.Min.X + IX * SampleStepCm;
			const float Y = Navigable.Min.Y + IY * SampleStepCm;
			// Only sample where a keeper can actually stand, and ask the
			// navmesh rather than a downward trace. **A trace down from the
			// top of the bounds finds the ceiling, not the floor** - it would
			// then trace up from just above the roof, find nothing, and
			// report that a fully roofed building has no ceiling anywhere.
			// The navmesh is the one source that means "stood on".
			FNavLocation OnFloor;
			if (!Nav->ProjectPointToNavigation(
					FVector(X, Y, Navigable.Min.Z + 0.5 * Navigable.GetSize().Z),
					OnFloor,
					FVector(SampleStepCm, SampleStepCm, Navigable.GetSize().Z)))
			{
				continue;
			}

			++Sampled;
			const FVector From = OnFloor.Location + FVector(0.f, 0.f, StartHeightCm);
			FHitResult Above;
			const bool bRoofed = World->LineTraceSingleByChannel(
				Above, From, From + FVector(0.f, 0.f, ReachCm), ECC_Visibility);

			Cells[IX * CountY + IY] = bRoofed ? ECell::Roofed : ECell::Open;
			Open += bRoofed ? 0 : 1;
		}
	}

	if (Sampled == 0)
	{
		return;
	}

	// The second pass. An open cell with a roofed cell beside it is standing
	// in a room whose ceiling stops; an open cell surrounded by open ones is
	// standing outside, which is not a defect and never was.
	auto At = [&Cells, CountX, CountY](int32 IX, int32 IY)
	{
		return (IX < 0 || IY < 0 || IX >= CountX || IY >= CountY)
			? ECell::NoFloor : Cells[IX * CountY + IY];
	};

	int32 Holes = 0;
	FString FirstFew;
	// Where they are, not just the first four. 105 holes reported as four
	// coordinates reads as "somewhere over there"; a box says in one glance
	// whether a ceiling stops in the middle of a room or merely runs out at
	// the building's edge, and those are different jobs.
	FBox HoleBounds(ForceInit);
	for (int32 IX = 0; IX < CountX; ++IX)
	{
		for (int32 IY = 0; IY < CountY; ++IY)
		{
			if (At(IX, IY) != ECell::Open)
			{
				continue;
			}
			if (At(IX - 1, IY) != ECell::Roofed && At(IX + 1, IY) != ECell::Roofed
				&& At(IX, IY - 1) != ECell::Roofed && At(IX, IY + 1) != ECell::Roofed)
			{
				continue;
			}

			++Holes;
			const FVector Where(Navigable.Min.X + IX * SampleStepCm,
								Navigable.Min.Y + IY * SampleStepCm, 0.f);
			HoleBounds += Where;
			if (Holes <= 4)
			{
				FirstFew += FString::Printf(
					TEXT("%s(%.0f, %.0f)"),
					FirstFew.IsEmpty() ? TEXT("") : TEXT(", "),
					Where.X, Where.Y);
			}
		}
	}

	if (Holes == 0)
	{
		UE_LOG(LogLLK, Display,
			TEXT("No roofed room in %s has a hole in its ceiling: of %d floor "
				 "sample(s), %d are open overhead and every one of those is "
				 "open ground, not a gap beside a ceiling."),
			*World->GetMapName(), Sampled, Open);
		return;
	}

	UE_LOG(LogLLK, Warning,
		TEXT("%d floor sample(s) in %s stand under NOTHING while the floor "
			 "beside them is roofed - a room whose ceiling stops. A player "
			 "there looks up into void, and the lit ceiling ending at the gap "
			 "reads as a blade rather than as a building. (%d of %d samples "
			 "are open overhead in all; the rest of those are open ground.) "
			 "They lie within x %.0f..%.0f, y %.0f..%.0f. First: %s. Run "
			 "Tools/ceiling_boswells_aisle_soffit.py."),
		Holes, *World->GetMapName(), Open, Sampled,
		HoleBounds.Min.X, HoleBounds.Max.X, HoleBounds.Min.Y, HoleBounds.Max.Y,
		*FirstFew);
}

void ALLKTestGameMode::ReportClimbReach()
{
	// Affirmative, like the motor and the ears, and for the same reason: a
	// keeper who never pressed jump at a counter and a keeper who cannot
	// climb at all produce the same empty log. This states the reach and
	// what it sorts, so a playtest can tell at a glance whether the store
	// in front of them is supposed to be climbable.
	const FLLKStoreFloorPlan Plan;
	const float Ceiling = LLKClimbFeel::MaxLedgeHeightCm();
	const float CounterCm = LLKUnits::DistanceFromStuds(Plan.CounterHeightStuds);
	const float ShelfCm = LLKUnits::DistanceFromStuds(Plan.ShelfHeightStuds);

	UE_LOG(LogLLK, Display,
		TEXT("The keeper can climb onto anything up to %.0f cm, reaching %.0f cm "
			 "in front. A %.0f cm counter is climbable, a %.0f cm shelf is not - "
			 "push something to its foot and climb that. %.0f studs loud while "
			 "scrambling."),
		Ceiling, ULLKClimbComponent::ForwardReachCm(), CounterCm, ShelfCm,
		LLKClimbFeel::ClimbNoiseStuds);

	// The one arrangement that would make the verb pointless, said out loud
	// rather than left to be discovered in play.
	if (CounterCm > Ceiling)
	{
		UE_LOG(LogLLK, Warning,
			TEXT("But a counter at %.0f cm is ABOVE the %.0f cm climb ceiling, so "
				 "there is nothing in a standard Boswell's fixture set this keeper "
				 "can get onto. Either the fixtures rose or the keeper shrank."),
			CounterCm, Ceiling);
	}
}

void ALLKTestGameMode::ReportPushables()
{
	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return;
	}

	int32 Found = 0;
	for (TActorIterator<ALLKPushableFixture> It(World); It; ++It)
	{
		const ALLKPushableFixture* Fixture = *It;
		if (Fixture == nullptr)
		{
			continue;
		}

		++Found;
		// Read off the actor rather than restated from the class defaults,
		// so an instance somebody retuned in the level reports its own
		// numbers and not the ones this file remembers.
		UE_LOG(LogLLK, Display,
			TEXT("%s is pushable: %.1f studs of rail, %.1f s end to end, and "
				 "%.0f studs loud while it moves (a sprint is 12.5, and this "
				 "machine's lit sight is 38)."),
			*Fixture->GetName(), Fixture->TravelStuds,
			LLKPushFeel::PushSpeedStuds > 0.f
				? Fixture->TravelStuds / LLKPushFeel::PushSpeedStuds : -1.f,
			LLKPushFeel::PushNoiseStuds);
	}

	if (Found == 0)
	{
		// **A Warning, and the point of the whole report.** The runtime, the
		// interface, the noise and both test layers can all be correct while
		// no level contains a single pushable - and that is this project's
		// recurring defect exactly: a correct system over an absent thing,
		// with a clean log. Nothing else in the build would say so.
		UE_LOG(LogLLK, Warning,
			TEXT("No pushable fixture in %s. The push verb exists in code and "
				 "there is nothing in this map to use it on, so no player can "
				 "discover it here. Place an ALLKPushableFixture and author "
				 "its LocalPushAxis and TravelStuds."),
			*World->GetMapName());
	}
}

void ALLKTestGameMode::ReportThreatReachability()
{
	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return;
	}

	const APlayerController* PC = World->GetFirstPlayerController();
	const APawn* Keeper = PC != nullptr ? PC->GetPawn() : nullptr;
	if (Keeper == nullptr)
	{
		// No keeper yet is not a finding. Reporting one would make every
		// menu map and every dedicated-server boot look broken.
		return;
	}

	int32 Machines = 0;
	for (TActorIterator<ALLKSweeper> It(World); It; ++It)
	{
		++Machines;
	}
	if (Machines == 0)
	{
		UE_LOG(LogLLK, Log,
			TEXT("No machine in %s. Nothing in this map can threaten the "
				 "keeper, which is correct for a quiet map and wrong for a "
				 "chapter."), *World->GetMapName());
		return;
	}

	// **The instrument, before any verdict.** Without a navigation system
	// there is no path to find and no finding to report: every machine would
	// look unreachable for one reason that has nothing to do with any of
	// them. This project has twice reported a map defect that was a broken
	// query, so the distinction gets its own branch.
	const UNavigationSystemV1* Nav = UNavigationSystemV1::GetCurrent(World);
	if (Nav == nullptr)
	{
		UE_LOG(LogLLK, Warning,
			TEXT("%d machine(s) in %s and NO NAVIGATION SYSTEM, so none of "
				 "them can pursue anything. This is not a report that they "
				 "cannot reach the keeper - it is a report that nothing can "
				 "be asked."), Machines, *World->GetMapName());
		return;
	}

	const FVector KeeperAt = Keeper->GetActorLocation();

	for (TActorIterator<ALLKSweeper> It(World); It; ++It)
	{
		const ALLKSweeper* Machine = *It;
		if (Machine == nullptr)
		{
			continue;
		}

		const FVector MachineAt = Machine->GetActorLocation();
		const float Straight = FVector::Dist(MachineAt, KeeperAt);

		// **What this machine can HEAR from where it stands, reported before
		// the path, because hearing does not need one.** A machine with no
		// navmesh between it and the keeper can still be sent looking by a
		// sound, and the whole point of the sense is that it operates on the
		// keeper's gait rather than on the geometry.
		//
		// Reported affirmatively, and it is the navmesh lesson for the second
		// time: a keeper standing still is correctly silent, so a Sweeper with
		// working ears and a Sweeper with none produce the same empty log in
		// every automated boot - nobody moves in an unattended one. "Nothing
		// complained" is not evidence a sense exists.
		//
		// It reports the THRESHOLD rather than the model: the speed a keeper at
		// this distance would have to exceed to be heard from here, against
		// the gaits in `data/lantern.json` - crouch 3, walk 5, sprint 12.5.
		// One number, and a playtest can tell at a glance whether this machine
		// is reachable by a run, by a walk, or not at all.
		const float AudibleAboveStuds =
			Straight / LLKUnits::StudsToCm / LLKHearing::SecondsOfTravel;
		UE_LOG(LogLLK, Display,
			TEXT("%s has ears: from %.1f studs away it hears a keeper moving faster ")
			TEXT("than %.1f studs/s (crouch 3, walk 5, sprint 12.5). Standing still ")
			TEXT("is silent at any distance."),
			*Machine->GetName(), Straight / LLKUnits::StudsToCm, AudibleAboveStuds);

		// Its real speed, off the component that moves it, rather than a
		// number repeated here that would go stale the first time the roster
		// is retuned.
		float SpeedCms = 0.f;
		if (const UCharacterMovementComponent* Movement = Machine->GetCharacterMovement())
		{
			SpeedCms = Movement->MaxWalkSpeed;
		}

		double PathLength = 0.0;
		const ENavigationQueryResult::Type Result =
			UNavigationSystemV1::GetPathLength(World, MachineAt, KeeperAt, PathLength);

		switch (Result)
		{
		case ENavigationQueryResult::Success:
		{
			const float Detour = Straight > 1.f
				? static_cast<float>(PathLength) / Straight : 1.f;
			const float Seconds = SpeedCms > 1.f
				? static_cast<float>(PathLength) / SpeedCms : -1.f;
			UE_LOG(LogLLK, Log,
				TEXT("%s can reach the keeper: %.0f cm of path over %.0f cm "
					 "straight (%.2fx), %.1f s at %.0f cm/s."),
				*Machine->GetName(), PathLength, Straight, Detour, Seconds,
				SpeedCms);
			break;
		}
		case ENavigationQueryResult::Fail:
			// The one case that is about the map.
			UE_LOG(LogLLK, Warning,
				TEXT("%s CANNOT REACH THE KEEPER. %.0f cm apart in a straight "
					 "line and no path between them, so it can telegraph and "
					 "pursue forever without ever arriving. Check the navmesh "
					 "between them."),
				*Machine->GetName(), Straight);
			break;
		case ENavigationQueryResult::Error:
		case ENavigationQueryResult::Invalid:
		default:
		{
			// **An Error is a question, not an answer**, and left as one it
			// is the least useful line a log can carry: it names a failure
			// without naming a cause, which is how the unreachable crate
			// survived for a day. So the three things that produce it get
			// asked directly, and whichever is true gets said.
			// **IsNavigationBuilt is not the authority here, and trusting it
			// cost a wrong headline on 2026-11-21.** It reported YES for a
			// RecastNavMesh whose bounds were (0,0,0)-(0,0,0): it answers
			// "nothing is pending", not "tiles exist", and an unbuilt navmesh
			// has nothing pending precisely because nobody ever asked for it.
			// The fact that decides this is whether any navigation data has
			// non-empty bounds.
			const bool bNothingPending =
				Nav->IsNavigationBuilt(World->GetWorldSettings());

			int32 NavDataActors = 0;
			int32 NavDataWithTiles = 0;
			for (TActorIterator<ANavigationData> NavIt(World); NavIt; ++NavIt)
			{
				++NavDataActors;
				const FBox NavBounds = NavIt->GetBounds();
				if (NavBounds.IsValid != 0 && NavBounds.GetVolume() > 0.0)
				{
					++NavDataWithTiles;
				}
			}

			FNavLocation MachineOnMesh;
			const bool bMachineOnMesh = Nav->ProjectPointToNavigation(
				MachineAt, MachineOnMesh, FVector(400.f, 400.f, 600.f));
			FNavLocation KeeperOnMesh;
			const bool bKeeperOnMesh = Nav->ProjectPointToNavigation(
				KeeperAt, KeeperOnMesh, FVector(400.f, 400.f, 600.f));

			UE_LOG(LogLLK, Warning,
				TEXT("%s: path query returned %d, which is neither success nor "
					 "failure. Why: %d of %d navigation data actor(s) carry "
					 "any built tiles, machine projects onto the mesh %s, "
					 "keeper projects %s. %s"),
				*Machine->GetName(), static_cast<int32>(Result),
				NavDataWithTiles, NavDataActors,
				bMachineOnMesh ? TEXT("YES") : TEXT("NO"),
				bKeeperOnMesh ? TEXT("YES") : TEXT("NO"),
				(NavDataActors == 0)
					? TEXT("With no navigation data in the world nothing can "
						   "path at all, and the machine's pursuit is inert.")
					: (NavDataWithTiles == 0
						? TEXT("THE NAVMESH HAS NO BUILT TILES, so nothing in "
							   "this map can path anywhere and every machine "
							   "here can notice and telegraph and then never "
							   "arrive. Build paths and save the map.")
						: TEXT("Tiles exist somewhere, so the failure is about "
							   "these two positions rather than the map as a "
							   "whole.")));

			// **Where the mesh actually is.** "It does not project" is true
			// and unactionable; the bounds against the positions tell whoever
			// owns the map which volume to move and how far. Logged only on
			// the failing branch, so a healthy map stays quiet.
			if (!bMachineOnMesh || !bKeeperOnMesh)
			{
				UE_LOG(LogLLK, Warning,
					TEXT("  IsNavigationBuilt says %s, which is why it is not "
						 "the test used above"),
					bNothingPending ? TEXT("nothing pending") : TEXT("pending work"));
				UE_LOG(LogLLK, Warning,
					TEXT("  machine at (%.0f, %.0f, %.0f), keeper at "
						 "(%.0f, %.0f, %.0f)"),
					MachineAt.X, MachineAt.Y, MachineAt.Z,
					KeeperAt.X, KeeperAt.Y, KeeperAt.Z);

				for (TActorIterator<ANavigationData> NavIt(World); NavIt; ++NavIt)
				{
					const FBox Bounds = NavIt->GetBounds();
					UE_LOG(LogLLK, Warning,
						TEXT("  nav data %s covers (%.0f, %.0f, %.0f) to "
							 "(%.0f, %.0f, %.0f)%s"),
						*NavIt->GetName(),
						Bounds.Min.X, Bounds.Min.Y, Bounds.Min.Z,
						Bounds.Max.X, Bounds.Max.Y, Bounds.Max.Z,
						Bounds.IsValid == 0 ? TEXT(" - EMPTY BOUNDS") : TEXT(""));
				}

				int32 Volumes = 0;
				for (TActorIterator<ANavMeshBoundsVolume> VolIt(World); VolIt; ++VolIt)
				{
					++Volumes;
					FVector Origin = FVector::ZeroVector;
					FVector Extent = FVector::ZeroVector;
					VolIt->GetActorBounds(false, Origin, Extent);
					UE_LOG(LogLLK, Warning,
						TEXT("  bounds volume %s centred (%.0f, %.0f, %.0f) "
							 "extent (%.0f, %.0f, %.0f) - keeper is %s it"),
						*VolIt->GetName(), Origin.X, Origin.Y, Origin.Z,
						Extent.X, Extent.Y, Extent.Z,
						FBox(Origin - Extent, Origin + Extent).IsInside(KeeperAt)
							? TEXT("INSIDE") : TEXT("OUTSIDE"));
				}
				if (Volumes == 0)
				{
					UE_LOG(LogLLK, Warning,
						TEXT("  and there is no NavMeshBoundsVolume in the "
							 "level, so nothing tells Recast where to build."));
				}
			}
			break;
		}
		}
	}
}

void ALLKTestGameMode::HandleThresholdCrossed(FName ThresholdId, float Pressure)
{
	UE_LOG(LogLLK, Log,
		TEXT("LLKTestGameMode: the storm answers %s at charge %.0f - the harness sky darkens."),
		*ThresholdId.ToString(), Pressure);
	ApplyStormStage();
}

void ALLKTestGameMode::HandleWardenConverged()
{
	UE_LOG(LogLLK, Log, TEXT("LLKTestGameMode: the Warden converges - the harness sky turns."));
	ApplyStormStage();
}

void ALLKTestGameMode::ApplyStormStage()
{
	const UWorld* World = GetWorld();
	const ULLKZonePressureSubsystem* Storm =
		World != nullptr ? World->GetSubsystem<ULLKZonePressureSubsystem>() : nullptr;
	if (Storm == nullptr)
	{
		return;
	}

	// Reads the derived stage, never the charge. The point of M2.3 is that
	// "how far into the night are we" has exactly one answer, and everything
	// that reacts asks the same question of it rather than picking its own
	// number out of the meter.
	const FLLKNightStage Stage = Storm->GetNightStage();

	// Multiplicative per stage, so the floor never reaches pure black: a
	// harness nobody can see teaches nothing, and the lantern still has to be
	// the thing that reveals the shop.
	float Dim = FMath::Pow(1.f - StormDimPerStage, static_cast<float>(Stage.Index));

	const float Through = Stage.Count > 0
		? static_cast<float>(Stage.Index) / static_cast<float>(Stage.Count)
		: 0.f;
	FLinearColor SkyColour =
		FMath::Lerp(FLinearColor(0.4f, 0.45f, 0.55f), StormSkyColour, Through);

	if (Stage.bWardenConverged)
	{
		// Row 7: the closing act, not a third patrol state - so it reads as a
		// different thing rather than one more step of the same dimming.
		Dim = FMath::Min(Dim, 1.f - WardenDim);
		SkyColour = WardenSkyColour;
	}

	if (UDirectionalLightComponent* Sun = HarnessSun.Get())
	{
		Sun->SetIntensity(HarnessSunIntensity * Dim);
	}
	if (USkyLightComponent* Sky = HarnessSky.Get())
	{
		Sky->SetIntensity(HarnessSkyIntensity * Dim);
		Sky->SetLightColor(SkyColour);
	}
}

void ALLKTestGameMode::ReportWindowWalkers()
{
	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return;
	}

	const APlayerController* PC = World->GetFirstPlayerController();
	const APawn* Keeper = PC != nullptr ? PC->GetPawn() : nullptr;
	if (Keeper == nullptr)
	{
		// Not a finding, for the same reason `ReportThreatReachability`
		// gives: every menu map and dedicated-server boot would look broken.
		return;
	}

	TArray<ALLKWindowWalker*> Walkers;
	for (TActorIterator<ALLKWindowWalker> It(World); It; ++It)
	{
		Walkers.Add(*It);
	}
	if (Walkers.Num() == 0)
	{
		return;
	}

	const ULLKEnemyRosterSubsystem* Roster =
		World->GetSubsystem<ULLKEnemyRosterSubsystem>();
	const FLLKEnemyDef* Def = Roster != nullptr
		? Roster->FindFamily(ELLKEnemyFamily::WindowWalkers) : nullptr;
	if (Def == nullptr)
	{
		// **The instrument before the verdict**, the rule this project keeps
		// relearning: with no row every figure is inert for a reason that has
		// nothing to do with where it stands, and reporting them as out of
		// range would be a measurement of the wrong thing.
		UE_LOG(LogLLK, Warning,
			TEXT("%d WindowWalker(s) in %s and NO WindowWalkers row in the "
				 "roster. None of them can wake. This is not a report about "
				 "range - nothing can be asked. Run Tools/import_data.py."),
			Walkers.Num(), *World->GetMapName());
		return;
	}

	const FVector KeeperAt = Keeper->GetActorLocation();
	const FLLKWorldVisibility Visibility(World, Keeper);

	// Detectability 1: a full lantern, raised where the keeper is standing.
	// The worst case on purpose, so the answer is about the floor plan and
	// the authored ranges rather than about how bright it happens to be at
	// the spawn point on this particular boot.
	FLLKPerceivedKeeper Lit;
	Lit.Position = KeeperAt;
	Lit.Detectability = 1.f;

	int32 WouldWake = 0;
	int32 BlockedByGeometry = 0;
	float NearestCm = TNumericLimits<float>::Max();

	for (const ALLKWindowWalker* Walker : Walkers)
	{
		const FVector At = Walker->GetActorLocation();
		const float Cm = FVector::Dist(At, KeeperAt);
		NearestCm = FMath::Min(NearestCm, Cm);

		FLLKPerceiver Perceiver;
		Perceiver.Position = At;
		Perceiver.Facing = Walker->GetActorForwardVector();

		const FLLKNotice Notice =
			LLKPerception::Notice(*Def, Perceiver, Lit, &Visibility);
		if (Notice.bNoticed)
		{
			++WouldWake;
		}
		else if (Notice.Sense != ELLKNoticeSense::None)
		{
			// In range, and something is in the way. Counted separately
			// because "the authored range does not reach" and "a rack is
			// between them" are different facts about the floor, and the
			// second one is the authored counterplay working.
			++BlockedByGeometry;
		}
	}

	UE_LOG(LogLLK, Log,
		TEXT("%d WindowWalker(s) in %s. Nearest is %.0f cm from the keeper; ")
		TEXT("wakeRange %.0f studs is %.0f cm. With a full lantern raised at ")
		TEXT("the keeper's position, %d would wake and %d are in range but ")
		TEXT("behind something. They need no navmesh."),
		Walkers.Num(), *World->GetMapName(), NearestCm,
		Def->WakeRange.Get(0.f),
		LLKUnits::DistanceFromStuds(Def->WakeRange.Get(0.f)),
		WouldWake, BlockedByGeometry);

	if (WouldWake == 0 && BlockedByGeometry == 0)
	{
		UE_LOG(LogLLK, Log,
			TEXT("No WindowWalker is within wakeRange of where the keeper "
				 "starts. That is a placement fact, not a defect: these are "
				 "furniture until the keeper walks into the department "
				 "carrying a light."));
	}
}
