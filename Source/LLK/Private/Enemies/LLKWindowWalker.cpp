#include "Enemies/LLKWindowWalker.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

#include "Characters/LLKVitalsComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Data/LLKEnemyDef.h"
#include "Enemies/LLKEnemyRosterSubsystem.h"
#include "Enemies/LLKPerception.h"
#include "Enemies/LLKVisibility.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "LLK.h"
#include "LLKUnits.h"
#include "Run/LLKRunStateSubsystem.h"
#include "Storm/LLKLightField.h"
#include "Storm/LLKZonePressureSubsystem.h"

ALLKWindowWalker::ALLKWindowWalker()
{
	PrimaryActorTick.bCanEverTick = true;

	bReplicates = true;
	SetReplicateMovement(true);

	// The same reason `ALLKSweeper` does this: a figure that walks into a
	// keeper must not trap them in an aisle by blocking the Pawn channel.
	// The capsule still blocks WorldStatic, so it cannot walk through racks -
	// which is the floor plan's half of the authored "break sight".
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);

	Form = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DisplayForm"));
	Form->SetupAttachment(GetCapsuleComponent());
	Form->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// **NoCollision is not enough.** Navigation relevance is independent of
	// collision enablement, and `ALLKSweeper`'s constructor records an
	// evening lost to exactly this: a decorative mesh still carves the
	// navmesh, so a dynamic-generation level gets a nav hole centred on the
	// pawn that then follows it around. This pawn does not path, so it would
	// not have noticed - but every Sweeper sharing the floor would have.
	Form->SetCanEverAffectNavigation(false);

	// Heard as far as it wakes. See the header for why this is 32 and not the
	// Sweeper's 38: a body cracking is a local sound.
	CueAttenuation = CreateDefaultSubobject<USoundAttenuation>(
		TEXT("WindowWalkerCueAttenuation"));
	CueAttenuation->Attenuation.bAttenuate = true;
	CueAttenuation->Attenuation.bSpatialize = true;
	CueAttenuation->Attenuation.DistanceAlgorithm =
		EAttenuationDistanceModel::Logarithmic;
	CueAttenuation->Attenuation.AttenuationShape = EAttenuationShape::Sphere;
	CueAttenuation->Attenuation.AttenuationShapeExtents =
		FVector(LLKUnits::DistanceFromStuds(32.f), 0.f, 0.f);
	CueAttenuation->Attenuation.FalloffDistance =
		LLKUnits::DistanceFromStuds(12.f);

	// There is no fallback ping here, and that is deliberate. The Sweeper
	// keeps one because it had nothing else for months; this family's cue
	// exists, and a missing reference should be a silent, findable hole
	// rather than a tone that makes the encounter look finished.
	const ConstructorHelpers::FObjectFinder<USoundBase> WakeCue(
		TEXT("/Game/Audio/WindowWalker/window-walker-wake-v1."
			"window-walker-wake-v1"));
	if (WakeCue.Succeeded())
	{
		WakeCueSound = WakeCue.Object;
	}
}

void ALLKWindowWalker::MulticastPlayWakeCue_Implementation(
	const FVector_NetQuantize CueLocation)
{
	if (WakeCueSound == nullptr || CueAttenuation == nullptr)
	{
		return;
	}
	UGameplayStatics::PlaySoundAtLocation(
		this, WakeCueSound, CueLocation, GetActorRotation(), 1.f, 1.f,
		0.f, CueAttenuation, nullptr, this);
}

bool ALLKWindowWalker::HasEnemyAuthority() const
{
	return HasAuthority();
}

void ALLKWindowWalker::BeginPlay()
{
	Super::BeginPlay();

	// The master is 177 cm tall with its floor on its own origin, and
	// `ACharacter`'s capsule is centred. Read the half-height rather than
	// typing 88, so a level author who scales one of these keeps its feet on
	// the ground.
	if (Form != nullptr)
	{
		if (const UCapsuleComponent* Body = GetCapsuleComponent())
		{
			Form->SetRelativeLocation(
				FVector(0.f, 0.f, -Body->GetScaledCapsuleHalfHeight()));
		}

		if (UStaticMesh* LoadedForm = FormMesh.LoadSynchronous())
		{
			Form->SetStaticMesh(LoadedForm);
		}
		else if (!bWarnedAboutNoForm)
		{
			bWarnedAboutNoForm = true;
			// Named, because an invisible WindowWalker standing among
			// twenty-seven visible display forms is the one failure that
			// would read as the feature working.
			UE_LOG(LogLLK, Warning,
				TEXT("%s: the display-form mesh %s did not load. It will walk invisibly."),
				*GetName(), *FormMesh.ToString());
		}
	}

	if (const UWorld* World = GetWorld())
	{
		if (const ULLKEnemyRosterSubsystem* Roster =
				World->GetSubsystem<ULLKEnemyRosterSubsystem>())
		{
			if (const FLLKEnemyDef* Found =
					Roster->FindFamily(ELLKEnemyFamily::WindowWalkers))
			{
				Def = *Found;
				bHasDef = true;
			}
		}
	}

	if (!bHasDef)
	{
		// Loud, for the same reason the Sweeper's is: with no row it has no
		// wake range, no sight range and no telegraph, so it stands still
		// forever - which is indistinguishable from this family working.
		UE_LOG(LogLLK, Warning,
			TEXT("%s: no WindowWalkers row in the enemy roster. It will never wake. ")
			TEXT("Run Tools/import_data.py."),
			*GetName());
		return;
	}

	// The one movement value this class sets, converted at the boundary
	// (row 61). `moveSpeed: 4` after Chris's 2026-11-04 halving.
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->MaxWalkSpeed = LLKUnits::SpeedFromStuds(Def.MoveSpeed);
	}

	// Affirmative rather than the absence of a warning, which is the lesson
	// the navmesh taught this project twice: a silent log proves nothing.
	UE_LOG(LogLLK, Display,
		TEXT("%s is a WindowWalker: wakes at %.0f studs in light, holds to %.0f, ")
		TEXT("announces for %.1fs, then walks at %.0f cm/s. It cannot touch you."),
		*GetName(), Def.WakeRange.Get(0.f), Def.SightRange.Get(0.f),
		Def.AudioTelegraphSeconds, LLKUnits::SpeedFromStuds(Def.MoveSpeed));
}

ULLKVitalsComponent* ALLKWindowWalker::FindNearestKeeper(float& OutDistanceStuds) const
{
	OutDistanceStuds = 0.f;

	const UWorld* World = GetWorld();
	const ULLKRunStateSubsystem* Run = World != nullptr
		? World->GetSubsystem<ULLKRunStateSubsystem>() : nullptr;
	if (Run == nullptr)
	{
		return nullptr;
	}

	// The run's own roll, not an actor iterator - the same argument
	// `ALLKSweeper::FindNearestKeeper` makes: a second definition of who is
	// in the run disagrees with the first the moment somebody leaves.
	ULLKVitalsComponent* Nearest = nullptr;
	float NearestSquared = TNumericLimits<float>::Max();

	for (ULLKVitalsComponent* Keeper : Run->GetKeepers())
	{
		const AActor* KeeperOwner = Keeper != nullptr ? Keeper->GetOwner() : nullptr;
		if (KeeperOwner == nullptr)
		{
			continue;
		}

		const float DistanceSquared =
			FVector::DistSquared(KeeperOwner->GetActorLocation(), GetActorLocation());
		if (DistanceSquared < NearestSquared)
		{
			NearestSquared = DistanceSquared;
			Nearest = Keeper;
		}
	}

	if (Nearest != nullptr)
	{
		OutDistanceStuds = FMath::Sqrt(NearestSquared) / LLKUnits::StudsToCm;
	}
	return Nearest;
}

FLLKWindowWalkerSenses ALLKWindowWalker::Observe(const float DeltaSeconds)
{
	FLLKWindowWalkerSenses Senses;
	Senses.DeltaSeconds = DeltaSeconds;

	const UWorld* World = GetWorld();
	if (World == nullptr || !bHasDef)
	{
		return Senses;
	}

	float DistanceStuds = 0.f;
	ULLKVitalsComponent* Keeper = FindNearestKeeper(DistanceStuds);
	const AActor* KeeperActor = Keeper != nullptr ? Keeper->GetOwner() : nullptr;
	if (KeeperActor == nullptr || Keeper->IsDowned())
	{
		// A downed keeper is not a target, for row 9's reason: they have
		// their own fate, and a figure standing over a body with nothing it
		// can do to them would be a chase with no end condition. This family
		// has no contact rule at all, so that would be permanent.
		Target = nullptr;
		return Senses;
	}

	Target = Keeper;
	Senses.LightPosition = KeeperActor->GetActorLocation();

	// **Detectability at the keeper, not "is their lantern on".** The light
	// field is the one definition of how marked a spot is. This family's
	// `wakeRequiresActiveLantern` is read by `LLKPerception`, not here - so
	// a keeper standing in somebody else's light wakes these exactly as
	// their own would.
	float Detectability = 0.f;
	if (const ULLKZonePressureSubsystem* Pressure =
			World->GetSubsystem<ULLKZonePressureSubsystem>())
	{
		Detectability = LLKLightField::DetectabilityAt(
			Pressure->GetLitLightSources(), Senses.LightPosition);
	}

	FLLKPerceiver Perceiver;
	Perceiver.Position = GetActorLocation();
	Perceiver.Facing = GetActorForwardVector();

	// Looks out of its own head, for the reason
	// `docs/FINDINGS-AT-NINE-YOU-CANNOT-SEE-OVER-THE-RACKS.md` gives: a
	// trace from the capsule centre starts at a display form's waist, and
	// Boswell's apparel floor is nothing but waist-high racks. These stand
	// among them, so it matters more here than anywhere.
	if (const UCapsuleComponent* Body = GetCapsuleComponent())
	{
		constexpr float EyeInsetCm = 8.f;
		const float Rise = FMath::Max(0.f, Body->GetScaledCapsuleHalfHeight() - EyeInsetCm);
		Perceiver.EyePosition = Perceiver.Position + FVector(0.f, 0.f, Rise);
	}

	FLLKPerceivedKeeper Perceived;
	Perceived.Position = Senses.LightPosition;
	Perceived.Detectability = Detectability;

	const FLLKWorldVisibility Visibility(World, this);

	// **The wake, at `wakeRange`.** Straight through the shared function, so
	// the lantern gate and the trace are the roster's rules and not a copy.
	Senses.Wake = LLKPerception::Notice(Def, Perceiver, Perceived, &Visibility);

	// **The hold, at `sightRange`, through the same function.** The family's
	// own 36 is moved into the slot the `Wake` sense reads, which is how two
	// ranges are expressed without a second distance check existing anywhere.
	// Everything else about the question - the lantern gate, the trace - is
	// identical by construction rather than by maintenance.
	FLLKEnemyDef Reaching = Def;
	if (Def.SightRange.IsSet())
	{
		Reaching.WakeRange = *Def.SightRange;
	}
	Senses.Hold = LLKPerception::Notice(Reaching, Perceiver, Perceived, &Visibility);

	return Senses;
}

void ALLKWindowWalker::StepToward(const FVector& Destination)
{
	FVector Direction = Destination - GetActorLocation();
	Direction.Z = 0.f;
	if (Direction.SizeSquared() <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	Direction.Normalize();
	AddMovementInput(Direction, 1.f);

	// Faces where it is going. Nothing in this family's perception reads
	// facing - the wake is omnidirectional - but a display form gliding
	// sideways reads as a bug rather than as a threat, and row 16's point is
	// that an enemy is legible before it arrives.
	SetActorRotation(FRotationMatrix::MakeFromX(Direction).Rotator());
}

void ALLKWindowWalker::Act(const FLLKWindowWalkerStep& Step)
{
	Mind = Step.Mind;

	if (Step.bTelegraphStarted)
	{
		UE_LOG(LogLLK, Verbose, TEXT("%s woke and is announcing itself."), *GetName());
		OnTelegraph.Broadcast(GetActorLocation());
		// The announcement itself, not just the seam for one. Row 16 and the
		// accessibility rule at the top of `data/enemies.json`.
		MulticastPlayWakeCue(GetActorLocation());
	}

	if (Step.bStilled)
	{
		UE_LOG(LogLLK, Verbose, TEXT("%s lost the light and stopped."), *GetName());
		OnStilled.Broadcast(GetActorLocation());
		// **Still silent, and this is the remaining hole.** The header calls
		// this the important cue - it is the player's only confirmation that
		// hooding the lantern worked - and there is no asset for it.
		// `make_cues.py` renders seven cues and none of them is a machine
		// becoming furniture again. Pitching the wake cue down would be the
		// one thing that script refuses on principle ("pitch-shifting one
		// sample does not satisfy that"), so this waits for a real render
		// rather than faking one.
	}

	if (Step.Move == ELLKWindowWalkerMove::Light)
	{
		StepToward(Mind.LightPosition);
	}
}

void ALLKWindowWalker::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Server only. A client's copy moves because movement replicates, not
	// because it decided anything - a figure that decided locally could
	// disagree with the server about whether it had woken.
	if (!HasEnemyAuthority())
	{
		return;
	}

	if (!bHasDef)
	{
		if (!bWarnedAboutNoDef)
		{
			bWarnedAboutNoDef = true;
			UE_LOG(LogLLK, Warning,
				TEXT("%s has no roster row and will stand still for the whole level."),
				*GetName());
		}
		return;
	}

	Act(LLKWindowWalkerBrain::Advance(Mind, Observe(DeltaSeconds), Def));
}
