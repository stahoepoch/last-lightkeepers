#include "Lantern/LLKLanternPickup.h"

#include "Characters/LLKCharacter.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "LLK.h"
#include "Lantern/LLKLanternComponent.h"
#include "Lantern/LLKLanternWandVisual.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

TArray<TWeakObjectPtr<ALLKLanternPickup>> ALLKLanternPickup::LivePickups;

ALLKLanternPickup::ALLKLanternPickup()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	SetRootComponent(Body);

	// No collision response of its own. Whatever route ends up taking this
	// lantern - a prompt, a trigger, a scripted beat - will do its own
	// query, and a pickup that also blocks the player is a pickup you can
	// get stuck on in a doorway.
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	WandVisual = CreateDefaultSubobject<USceneComponent>(TEXT("WandVisual"));
	WandVisual->SetupAttachment(Body);
	// The old prop was a scaled, tipped cylinder. Keep its map anchor but give
	// the model its own full-size floor pose.
	WandVisual->SetAbsolute(false, true, true);

	static const ConstructorHelpers::FObjectFinder<UStaticMesh> HousingMesh(LLKLanternWandVisual::BodyAsset);
	static const ConstructorHelpers::FObjectFinder<UStaticMesh> CellMesh(LLKLanternWandVisual::CellAsset);
	static const ConstructorHelpers::FObjectFinder<UStaticMesh> BladeMesh(LLKLanternWandVisual::BladeAsset);
	static const ConstructorHelpers::FObjectFinder<UStaticMesh> BowlMesh(LLKLanternWandVisual::BowlAsset);
	static const ConstructorHelpers::FObjectFinder<UMaterialInterface> Core(LLKLanternWandVisual::CoreMaterial);
	const auto AddPart = [this](FName Name, UStaticMesh* Mesh, const FVector& Location)
	{
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(WandVisual);
		Part->SetStaticMesh(Mesh);
		Part->SetRelativeLocation(Location);
		Part->SetCollisionProfileName(TEXT("NoCollision"));
		Part->SetCanEverAffectNavigation(false);
		return Part;
	};

	WandHousing = AddPart(TEXT("WandHousing"), HousingMesh.Object, FVector(0., 0., -1.));
	WandCell = AddPart(TEXT("WandCell"), CellMesh.Object, FVector(1.8, 0., -1.));
	WandBowl = AddPart(TEXT("WandBowl"), BowlMesh.Object, FVector(8.3, 0., -1.));
	for (UStaticMeshComponent* Part : {WandCell.Get(), WandBowl.Get()})
	{
		if (Core.Succeeded())
		{
			Part->bDisallowNanite = true;
			Part->SetMaterial(0, Core.Object);
		}
		Part->SetCastShadow(false);
	}
	// The same nine leaves and working aperture as the held model.
	for (int32 Index = 0; Index < 9; ++Index)
	{
		const FRotator Rotation(0., 0., 40. * Index);
		const FVector Offset = Rotation.RotateVector(FVector(0., 1.75, 0.));
		UStaticMeshComponent* Blade = AddPart(*FString::Printf(TEXT("WandBlade_%d"), Index),
			BladeMesh.Object, FVector(9.1, 0., -1.) + Offset);
		Blade->SetRelativeRotation(Rotation);
	}

	// A cell on standby, not a lamp left burning.
	//
	// This component overrides an earlier decision that the pickup must emit
	// nothing at all, on the grounds that "a lantern that lit the room before
	// it was picked up would answer the question the opening is built to ask".
	// That objection is right about the room and wrong about the object: a
	// sealed cell with no standby trace is not findable in an unlit store, and
	// the opening cannot ask its question about a lantern the player never
	// locates. So the spill is deliberately too small to light anything -
	// 0.4 candela dying inside a metre - and it is a landmark, not
	// illumination. GetLitLightSources never sees it; the gameplay light field
	// reads only the held wand's LanternAnchor.
	//
	// The colour is data/lantern.json's authored warmColor and not an invented
	// one. That file gives the reason: warm "because every other light in this
	// game is the storm, and the keeper's lantern should read as the one human
	// thing in the building". An ember orange would also undo
	// docs/THE-LANTERN.md - this device is a sealed inspection cell, and a
	// flame colour on it is the oil-lamp reading coming back in through a
	// prop light.
	PickupGlow = CreateDefaultSubobject<UPointLightComponent>(TEXT("PickupGlow"));
	PickupGlow->SetupAttachment(WandVisual);
	PickupGlow->SetRelativeLocation(FVector(1.8, 0., 11.));
	PickupGlow->SetMobility(EComponentMobility::Movable);
	PickupGlow->IntensityUnits = ELightUnits::Candelas;
	PickupGlow->SetIntensity(.4f);
	PickupGlow->SetLightColor(FLinearColor(1.f, .82f, .56f));
	PickupGlow->SetAttenuationRadius(95.f);
	PickupGlow->SetSourceRadius(3.f);
	PickupGlow->SetIndirectLightingIntensity(0.f);
	PickupGlow->SetCastShadows(false);
}

void ALLKLanternPickup::GetLifetimeReplicatedProps(
	TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALLKLanternPickup, bTaken);
}

void ALLKLanternPickup::BeginPlay()
{
	Super::BeginPlay();
	if (WandHousing->GetStaticMesh())
	{
		const FVector Anchor = Body->GetStaticMesh() ? Body->Bounds.Origin : GetActorLocation();
		WandVisual->SetWorldRotation(FRotator(0., GetActorRotation().Yaw, -20.));
		WandVisual->SetWorldLocation(Anchor);
		FVector Adjustment = Anchor - WandHousing->Bounds.Origin;
		FHitResult Floor;
		const FCollisionQueryParams Params(SCENE_QUERY_STAT(LLKWandFloor), false, this);
		if (GetWorld()->LineTraceSingleByChannel(Floor, Anchor + FVector(0., 0., 16.),
			Anchor - FVector(0., 0., 52.), ECC_Visibility, Params))
		{
			const double Bottom = WandHousing->Bounds.Origin.Z - WandHousing->Bounds.BoxExtent.Z;
			Adjustment.Z = Floor.ImpactPoint.Z + 1. - Bottom;
		}
		WandVisual->AddWorldOffset(Adjustment);

		for (UStaticMeshComponent* Part : {WandCell.Get(), WandBowl.Get()})
		{
			if (UMaterialInstanceDynamic* Glow = Part->CreateDynamicMaterialInstance(0))
			{
				float Emissive = 0.f;
				if (Glow->GetScalarParameterValue(TEXT("CoreEmissive"), Emissive))
				{
					Glow->SetScalarParameterValue(TEXT("CoreEmissive"),
						Emissive * (Part == WandCell ? .28f : .12f));
				}
			}
		}
	}
	UpdatePickupPresentation();
	LivePickups.AddUnique(this);
}

void ALLKLanternPickup::EndPlay(const EEndPlayReason::Type Reason)
{
	LivePickups.Remove(this);
	Super::EndPlay(Reason);
}

TArray<ALLKLanternPickup*> ALLKLanternPickup::GetLivePickups(const UWorld* World)
{
	TArray<ALLKLanternPickup*> Out;
	if (World == nullptr)
	{
		return Out;
	}

	// Compacted as it goes. A stale weak entry is harmless to skip, and
	// leaving it would make this list grow by one every time a level
	// reloads without anything noticing.
	for (int32 Index = LivePickups.Num() - 1; Index >= 0; --Index)
	{
		ALLKLanternPickup* Pickup = LivePickups[Index].Get();
		if (Pickup == nullptr)
		{
			LivePickups.RemoveAt(Index);
			continue;
		}
		if (Pickup->GetWorld() == World)
		{
			Out.Add(Pickup);
		}
	}
	return Out;
}

FVector ALLKLanternPickup::GetInteractionPoint() const
{
	if (HasActorBegunPlay() && WandHousing->GetStaticMesh())
	{
		return WandHousing->Bounds.Origin;
	}
	if (Body != nullptr)
	{
		return Body->Bounds.Origin;
	}
	return GetActorLocation();
}

bool ALLKLanternPickup::GrantTo(ALLKCharacter* Keeper)
{
	if (!HasAuthority())
	{
		// Deliberately not routed to the server from here. Who may take the
		// lantern is a decision for whatever calls this, and a pickup that
		// silently forwards a client's request is a pickup any client can
		// fire. The caller has authority or it does not.
		UE_LOG(LogLLK, Warning,
			TEXT("LanternPickup: GrantTo called without authority; ignored."));
		return false;
	}

	if (bTaken || IsHidden())
	{
		return false;
	}

	if (Keeper == nullptr)
	{
		UE_LOG(LogLLK, Warning, TEXT("LanternPickup: no keeper to grant to."));
		return false;
	}

	ULLKLanternComponent* Lantern = Keeper->FindComponentByClass<ULLKLanternComponent>();
	if (Lantern == nullptr)
	{
		UE_LOG(LogLLK, Warning,
			TEXT("LanternPickup: %s has no lantern component, so there is "
				 "nothing to give it to."), *Keeper->GetName());
		return false;
	}

	if (Lantern->HasLantern())
	{
		// One instrument. Not an error, and not a success either - this is
		// the case the return value exists for.
		return false;
	}

	Lantern->GrantLantern();

	bTaken = true;
	OnRep_Taken();

	UE_LOG(LogLLK, Log, TEXT("LanternPickup: %s took the lantern."),
		*Keeper->GetName());
	return true;
}

void ALLKLanternPickup::OnRep_Taken()
{
	// Hidden rather than destroyed. The opening may want the lantern to stop
	// being on the floor without the actor leaving the level - a beat that
	// returns to the same spot, a shot that frames where it was - and an
	// actor that destroyed itself cannot do either.
	UpdatePickupPresentation();
}

void ALLKLanternPickup::SetActorHiddenInGame(bool bNewHidden)
{
	const bool bChanged = IsHidden() != bNewHidden;
	Super::SetActorHiddenInGame(bNewHidden);
	if (bChanged)
	{
		UpdatePickupPresentation();
	}
}

void ALLKLanternPickup::UpdatePickupPresentation()
{
	const bool bShowWand = !bTaken && !IsHidden() && WandHousing->GetStaticMesh();
	Body->SetVisibility(!bTaken && !WandHousing->GetStaticMesh());
	// Propagating, so PickupGlow follows the housing it belongs to. This is
	// the only place the standby spill is turned on or off: taken, hidden or
	// missing its mesh, the pickup goes dark in the same statement that takes
	// the wand away. A second switch somewhere else is how you get a glow
	// hanging in the air over a lantern that is already in the keeper's hand.
	WandVisual->SetVisibility(bShowWand, true);
}
