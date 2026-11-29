#include "World/LLKStoreElevator.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

ALLKStoreElevator::ALLKStoreElevator()
{
	bReplicates = true;
	CabTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("CabTrigger"));
	SetRootComponent(CabTrigger);
	CabTrigger->SetBoxExtent(FVector(95.f, 95.f, 115.f));
	CabTrigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	CabTrigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	CabTrigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	CabTrigger->SetGenerateOverlapEvents(true);

	CabVisual = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CabVisual"));
	CabVisual->SetupAttachment(CabTrigger);
	CabVisual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (Cube.Succeeded())
	{
		CabVisual->SetStaticMesh(Cube.Object);
		CabVisual->SetRelativeScale3D(FVector(0.9f, 0.9f, 0.04f));
	}
}

void ALLKStoreElevator::BeginPlay()
{
	Super::BeginPlay();
	// Deliberately no OnComponentBeginOverlap binding. The trigger is the cab
	// volume the prompt is offered inside, not the thing that rides you.
	if (LowerStop.IsNearlyZero())
	{
		LowerStop = GetActorLocation();
	}
}

bool ALLKStoreElevator::CanUse(const APawn* Pawn) const
{
	return HasAuthority() && !bTravelling && Pawn != nullptr && Pawn->GetWorld() == GetWorld();
}

FVector LLKElevator::CalledStop(const FVector& Keeper, const FVector& Lower,
	const FVector& Upper)
{
	// Whichever stop you are not already at. A tie goes up, because the tie
	// is the midpoint of the shaft and the chapter's route is upward.
	return FVector::DistSquared(Keeper, Lower) <= FVector::DistSquared(Keeper, Upper)
		? Upper : Lower;
}

FVector ALLKStoreElevator::GetCalledStop(const APawn* Keeper) const
{
	// Measured from the keeper rather than from this actor, so that the two
	// call pads cannot disagree about which way a ride from here goes.
	return Keeper == nullptr
		? LowerStop
		: LLKElevator::CalledStop(Keeper->GetActorLocation(), LowerStop, UpperStop);
}

bool ALLKStoreElevator::CanFocus(const APawn* Keeper) const
{
	if (Keeper == nullptr || Keeper->GetWorld() != GetWorld() || bTravelling)
	{
		return false;
	}
	if (CabTrigger == nullptr)
	{
		return false;
	}
	// Inside the cab. `IsOverlappingActor` would answer the same question, but
	// only once physics has registered the pair; a point test answers it on
	// the frame the keeper arrives, which is the frame the prompt is drawn.
	const FVector Local =
		GetActorTransform().InverseTransformPosition(Keeper->GetActorLocation());
	const FVector Extent = CabTrigger->GetUnscaledBoxExtent();
	return FMath::Abs(Local.X) <= Extent.X
		&& FMath::Abs(Local.Y) <= Extent.Y
		&& FMath::Abs(Local.Z) <= Extent.Z;
}

FText ALLKStoreElevator::FocusVerb() const
{
	return NSLOCTEXT("LLK", "RideElevator", "Ride");
}

void ALLKStoreElevator::BeginInteract(APawn* Keeper)
{
	if (!CanUse(Keeper) || !CanFocus(Keeper))
	{
		return;
	}

	Passenger = Keeper;
	PendingStop = GetCalledStop(Keeper);
	bTravelling = true;
	// The ride commits you, and that is the point of taking it during a
	// chase. It is now something you chose, which it was not before.
	Keeper->DisableInput(nullptr);
	GetWorldTimerManager().SetTimer(TravelTimer, this, &ALLKStoreElevator::CompleteTravel,
		TravelSeconds, false);
}

void ALLKStoreElevator::CompleteTravel()
{
	APawn* Pawn = Passenger.Get();
	if (Pawn != nullptr)
	{
		Pawn->SetActorLocation(PendingStop, false, nullptr, ETeleportType::TeleportPhysics);
		Pawn->EnableInput(nullptr);
	}
	Passenger.Reset();
	bTravelling = false;
}

void ALLKStoreElevator::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALLKStoreElevator, bTravelling);
}
