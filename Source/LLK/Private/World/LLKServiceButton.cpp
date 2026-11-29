#include "World/LLKServiceButton.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Lantern/LLKLanternFeel.h"
#include "LLK.h"
#include "LLKUnits.h"
#include "Net/UnrealNetwork.h"

ALLKServiceButton::ALLKServiceButton()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;

	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	SetRootComponent(Body);
	Body->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Body->SetCollisionObjectType(ECC_WorldStatic);
}

void ALLKServiceButton::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Server owns time. A client counting its own cooldown would disagree
	// with the server about whether the prompt is available, which is the
	// bug class `bRingingReplicated` exists to avoid.
	if (!HasAuthority())
	{
		return;
	}

	const bool bWasRinging = Call.IsRinging();
	LLKServiceCall::Advance(Call, DeltaSeconds);
	if (bWasRinging && !Call.IsRinging())
	{
		UE_LOG(LogLLK, Verbose, TEXT("%s stopped ringing; %.0fs until it can again."),
			*GetName(), Call.CooldownSeconds);
	}
	bRingingReplicated = Call.IsRinging();
}

FVector ALLKServiceButton::GetButtonPoint() const
{
	// World up, not the actor's own, for the reason the breaker gives: a
	// button rotated to sit on a counter must still present itself at the
	// authored height.
	return GetActorLocation()
		+ FVector(0.f, 0.f, LLKUnits::DistanceFromStuds(ButtonHeightStuds));
}

bool ALLKServiceButton::CanFocus(const APawn* Keeper) const
{
	if (Keeper == nullptr || Keeper->GetWorld() != GetWorld())
	{
		return false;
	}

	// **It keeps prompting while it is ringing or cooling down**, which is the
	// opposite of the breaker's choice, and the reason is that the states mean
	// different things. A thrown breaker is finished forever, so prompting at
	// it would teach a player that prompts are unreliable. A bell on cooldown
	// is *temporarily* unavailable, and a player who cannot see that it is
	// still a bell has to work out from silence whether they mis-aimed, broke
	// it, or need to wait. The verb says which.
	const FVector Eye =
		LLKLanternFeel::KeeperEyeWorldPosition(Keeper->GetActorLocation());
	const FVector ToButton = GetButtonPoint() - Eye;
	const float Distance = ToButton.Size();
	if (Distance < KINDA_SMALL_NUMBER || Distance > ReachCm)
	{
		return false;
	}

	return FVector::DotProduct(
		Keeper->GetBaseAimRotation().Vector(), ToButton / Distance) >= MinAimDot;
}

FText ALLKServiceButton::FocusVerb() const
{
	// Three verbs for three states, because the prompt is the only place the
	// cooldown is legible. There is no HUD element for a bell.
	if (Call.IsRinging())
	{
		return NSLOCTEXT("LLK", "ServiceRinging", "Ringing");
	}
	if (!Call.IsReady())
	{
		return NSLOCTEXT("LLK", "ServiceWaiting", "Wait");
	}
	return NSLOCTEXT("LLK", "ServiceRing", "Ring for service");
}

void ALLKServiceButton::BeginInteract(APawn* Keeper)
{
	if (!HasAuthority() || !CanFocus(Keeper))
	{
		return;
	}

	if (!LLKServiceCall::Press(Call))
	{
		// Pressed while ringing or cooling down. Deliberately silent: the
		// prompt already said "Wait", and a refusal sound here would be a
		// second noise the machines could hear, which would make a failed
		// press cost the same as a successful one.
		return;
	}

	bRingingReplicated = true;
	UE_LOG(LogLLK, Log,
		TEXT("%s rang for service: %.0f studs for %.0fs. Everything that hears it ")
		TEXT("walks to the bell, not to the keeper."),
		*GetName(), LLKServiceCall::CallNoiseStuds, LLKServiceCall::RingSeconds);
	OnRang.Broadcast(GetActorLocation());
}

bool ALLKServiceButton::GetCurrentNoise(LLKHearing::FLLKNoise& OutNoise) const
{
	if (!Call.IsRinging())
	{
		return false;
	}

	// **The bell's own position, which is the whole mechanic.** A listener
	// that hears this walks here - `LLKSweeperBrain` sets its last-known
	// position to the noise and goes to look - so the player's lure works by
	// the player not being here. Reporting the keeper's position instead
	// would turn a decoy into an alarm.
	OutNoise.Position = GetActorLocation();
	OutNoise.RadiusStuds = LLKServiceCall::CallNoiseStuds;
	return true;
}

void ALLKServiceButton::GetLifetimeReplicatedProps(
	TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALLKServiceButton, bRingingReplicated);
}
