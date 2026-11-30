#include "World/LLKDockShutter.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Lantern/LLKLanternFeel.h"
#include "LLK.h"
#include "LLKUnits.h"
#include "Net/UnrealNetwork.h"
#include "World/LLKPowerSubsystem.h"

ALLKDockShutter::ALLKDockShutter()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;

	Curtain = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Curtain"));
	SetRootComponent(Curtain);
	Curtain->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Curtain->SetCollisionObjectType(ECC_WorldStatic);
}

void ALLKDockShutter::GetLifetimeReplicatedProps(
	TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALLKDockShutter, bOpenRep);
	DOREPLIFETIME(ALLKDockShutter, OpenFractionRep);
}

void ALLKDockShutter::BeginPlay()
{
	Super::BeginPlay();

	ClosedCurtainLocation = GetActorLocation();

	const UWorld* World = GetWorld();
	const ULLKPowerSubsystem* Power =
		World != nullptr ? World->GetSubsystem<ULLKPowerSubsystem>() : nullptr;

	// Logged loudly on purpose. A shutter in a map with no power subsystem is
	// a door that can never open, which is worse than the walk-out it replaced
	// - and that is exactly the kind of thing a clean log has hidden here
	// before.
	if (Power == nullptr)
	{
		UE_LOG(LogLLK, Warning,
			TEXT("%s is the way out of the store and there is no power "
				 "subsystem in this world, so it can never be opened."),
			*GetName());
		return;
	}

	UE_LOG(LogLLK, Display,
		TEXT("%s is the way out: shut, needs the mains (%d mains lights in "
			 "this map, currently %s), handle at %.0f cm, %.0f s to lift, "
			 "heard %.0f studs."),
		*GetName(), Power->GetMainsLightCount(),
		Power->IsPowerOn() ? TEXT("on") : TEXT("off"),
		LLKUnits::DistanceFromStuds(HandleHeightStuds),
		LLKShutter::RaiseSeconds, LLKShutter::OpenNoiseStuds);
}

bool ALLKDockShutter::HasPower() const
{
	const UWorld* World = GetWorld();
	const ULLKPowerSubsystem* Power =
		World != nullptr ? World->GetSubsystem<ULLKPowerSubsystem>() : nullptr;
	return Power != nullptr && Power->IsPowerOn();
}

FVector ALLKDockShutter::GetHandlePoint() const
{
	// World up, for the reason the breaker gives: a shutter rotated to face
	// into the bay still presents its chain at the authored height.
	return ClosedCurtainLocation.IsNearlyZero()
		? GetActorLocation()
			+ FVector(0.f, 0.f, LLKUnits::DistanceFromStuds(HandleHeightStuds))
		: ClosedCurtainLocation
			+ FVector(0.f, 0.f, LLKUnits::DistanceFromStuds(HandleHeightStuds));
}

LLKShutter::ELLKRefusal ALLKDockShutter::GetRefusalForTest() const
{
	return LLKShutter::WouldRefuse(Shutter, HasPower());
}

bool ALLKDockShutter::CanFocus(const APawn* Keeper) const
{
	// Unlike the breaker, an OPEN shutter still answers the reach question -
	// it just has nothing to offer. Focus is dropped only once it is fully up,
	// because a prompt on a door that is already a hole is noise; while it is
	// lifting, the prompt stays so the keeper can see the thing they started.
	if (Shutter.bOpen || Keeper == nullptr || Keeper->GetWorld() != GetWorld())
	{
		return false;
	}

	const FVector Eye =
		LLKLanternFeel::KeeperEyeWorldPosition(Keeper->GetActorLocation());
	const FVector ToHandle = GetHandlePoint() - Eye;
	const float Distance = ToHandle.Size();
	if (Distance < KINDA_SMALL_NUMBER || Distance > ReachCm)
	{
		return false;
	}

	return FVector::DotProduct(
		Keeper->GetBaseAimRotation().Vector(), ToHandle / Distance) >= MinAimDot;
}

FText ALLKDockShutter::FocusVerb() const
{
	// The refusal is the chapter's goal, so it is spoken rather than hidden.
	// See the header: a prompt that vanishes teaches nothing.
	switch (LLKShutter::WouldRefuse(Shutter, HasPower()))
	{
	case LLKShutter::ELLKRefusal::NoPower:
		return NSLOCTEXT("LLK", "ShutterDead", "The shutter motor is dead");
	case LLKShutter::ELLKRefusal::AlreadyMoving:
		return NSLOCTEXT("LLK", "ShutterRising", "The shutter is rising");
	default:
		return NSLOCTEXT("LLK", "OpenShutter", "Open the dock shutter");
	}
}

void ALLKDockShutter::BeginInteract(APawn* Keeper)
{
	if (!HasAuthority())
	{
		return;
	}

	const bool bPowered = HasPower();
	if (!LLKShutter::Pull(Shutter, bPowered))
	{
		// A refused pull is silent in the world - it does not wake anything,
		// because rattling a dead shutter is the one action in the chapter a
		// player will take a dozen times while they work out what it wants.
		UE_LOG(LogLLK, Verbose,
			TEXT("%s refused: %s."), *GetName(),
			bPowered ? TEXT("already moving") : TEXT("no mains"));
		return;
	}

	UE_LOG(LogLLK, Log,
		TEXT("%s pulled by %s with the mains on. %.0f s to lift, heard %.0f "
			 "studs while the motor runs."),
		*GetName(), Keeper != nullptr ? *Keeper->GetName() : TEXT("nobody"),
		LLKShutter::RaiseSeconds, LLKShutter::OpenNoiseStuds);
}

void ALLKDockShutter::EndInteract(APawn* Keeper)
{
	// Deliberately empty. The lift is not a hold: letting go of E does not
	// stop a motor, and the interface requires an answer rather than silence.
}

void ALLKDockShutter::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!HasAuthority())
	{
		return;
	}

	const bool bWasOpen = Shutter.bOpen;
	LLKShutter::Advance(Shutter, DeltaSeconds);

	const float Fraction = LLKShutter::OpenFraction(Shutter);
	bOpenRep = Shutter.bOpen;
	OpenFractionRep = Fraction;

	if (!ClosedCurtainLocation.IsNearlyZero() || Shutter.IsMoving())
	{
		SetActorLocation(ClosedCurtainLocation
			+ FVector(0.f, 0.f, TravelCm * Fraction));
	}

	if (Shutter.bOpen && !bWasOpen)
	{
		UE_LOG(LogLLK, Log,
			TEXT("%s is open. The store has a way out for the first time."),
			*GetName());
	}
}

bool ALLKDockShutter::GetCurrentNoise(LLKHearing::FLLKNoise& OutNoise) const
{
	// Only while the motor runs. An open shutter is a hole, and a hole is not
	// a sound - the alternative, a shutter that keeps calling machines to the
	// dock forever, would make opening the exit the worst move in the game.
	if (!Shutter.IsRaising())
	{
		return false;
	}

	OutNoise.Position = GetActorLocation();
	OutNoise.RadiusStuds = LLKShutter::OpenNoiseStuds;
	return true;
}
