#include "Storm/LLKLightningSubsystem.h"

#include "Components/LightComponent.h"
#include "Engine/Light.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "LLK.h"
#include "World/LLKPowerSubsystem.h"

const FName ULLKLightningSubsystem::StormFlashTag(TEXT("LLK_StormFlash"));

bool ULLKLightningSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	// Game worlds only. An editor world with a storm in it would flicker the
	// level Chris is lighting by hand.
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void ULLKLightningSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	Clock = FLLKLightningClock();
	LastAppliedState = ELLKStormPowerState::Dark;
	FlashLights.Reset();
	bFlashLightsLit = false;

	for (TActorIterator<ALight> It(&InWorld); It; ++It)
	{
		const ALight* Light = *It;
		if (Light == nullptr || !Light->ActorHasTag(StormFlashTag))
		{
			continue;
		}
		if (ULightComponent* Component = Light->GetLightComponent())
		{
			FFlashLight Entry;
			Entry.Component = Component;
			Entry.RestIntensity = Component->Intensity;
			Entry.bRestVisible = Component->IsVisible();
			FlashLights.Add(Entry);
		}
	}

	UE_LOG(LogLLK, Log,
		TEXT("Lightning: ready, auto strikes %s, %d flash fixture(s) tagged %s. ")
		TEXT("LLK.Lightning.Strike to test one."),
		Rules.bAutoStrikes ? TEXT("ON") : TEXT("off"), FlashLights.Num(), *StormFlashTag.ToString());
}

TStatId ULLKLightningSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(ULLKLightningSubsystem, STATGROUP_Tickables);
}

float ULLKLightningSubsystem::DrawGap() const
{
	const float Low = FMath::Max(1.f, Rules.MinSecondsBetweenStrikes);
	const float High = FMath::Max(Low, Rules.MaxSecondsBetweenStrikes);
	return FMath::FRandRange(Low, High);
}

void ULLKLightningSubsystem::Strike()
{
	Clock = LLKLightning::Strike(Clock);
	ApplyToWorld();
}

void ULLKLightningSubsystem::StartBrownout()
{
	Clock = LLKLightning::Brownout(Clock);
	ApplyToWorld();
}

void ULLKLightningSubsystem::SetAutoStrikes(bool bEnabled)
{
	Rules.bAutoStrikes = bEnabled;
	Clock.SecondsToNextStrike = 0.f;
}

void ULLKLightningSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	const FLLKLightningClock Before = Clock;
	Clock = LLKLightning::Advance(Clock, DeltaTime, Rules, DrawGap());

	// Re-applied on a state change, and every frame of the stutter, which is
	// the only state whose drive moves within itself. Everything else is a
	// step, and a step only needs writing once.
	if (Clock.State != Before.State || Clock.State == ELLKStormPowerState::Intermittent)
	{
		ApplyToWorld();
	}
}

void ULLKLightningSubsystem::ApplyToWorld()
{
	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return;
	}

	if (ULLKPowerSubsystem* Power = World->GetSubsystem<ULLKPowerSubsystem>())
	{
		const bool bBrownoutOnDeadMains =
			Clock.State == ELLKStormPowerState::Brownout && !Power->IsPowerOn();
		if (Clock.State == ELLKStormPowerState::Dark || bBrownoutOnDeadMains)
		{
			// The breaker alone. A brownout on mains that are already off
			// has nothing to sag, and must not light them at its fraction.
			Power->ClearStormDrive();
		}
		else
		{
			TMap<FName, float> Drive;
			const TArray<FName> Circuits = Power->GetCircuits();
			for (int32 Index = 0; Index < Circuits.Num(); ++Index)
			{
				Drive.Add(Circuits[Index], LLKLightning::CircuitDrive(Clock, Index, Rules));
			}
			Power->SetStormDrive(Drive);
		}
	}

	const bool bFlash = LLKLightning::IsFlashWindow(Clock);
	if (bFlash != bFlashLightsLit)
	{
		bFlashLightsLit = bFlash;
		for (const FFlashLight& Entry : FlashLights)
		{
			if (ULightComponent* Component = Entry.Component.Get())
			{
				Component->SetIntensity(bFlash ? Rules.FlashLightIntensityCd : Entry.RestIntensity);
				Component->SetVisibility(bFlash || Entry.bRestVisible);
			}
		}
	}

	if (Clock.State != LastAppliedState)
	{
		LastAppliedState = Clock.State;
		UE_LOG(LogLLK, Log, TEXT("Lightning: %s (strike %d)%s."),
			LLKLightning::NameOf(Clock.State), Clock.Strikes,
			bFlash ? TEXT(" - keepers are visible for the flash") : TEXT(""));
		OnStormPowerStateChanged.Broadcast(Clock.State);
	}
}

static FAutoConsoleCommandWithWorldAndArgs GLLKLightningCommand(
	TEXT("LLK.Lightning"),
	TEXT("LLK.Lightning [Strike|Brownout|Auto 0|1] - drive the storm's power states. ")
	TEXT("No argument prints the state. Developer tool."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(
		[](const TArray<FString>& Args, UWorld* World)
		{
			ULLKLightningSubsystem* Lightning = World != nullptr ? World->GetSubsystem<ULLKLightningSubsystem>() : nullptr;
			if (Lightning == nullptr)
			{
				UE_LOG(LogLLK, Warning, TEXT("LLK.Lightning: no lightning subsystem in this world (game worlds only)."));
				return;
			}
			if (Args.Num() == 0)
			{
				UE_LOG(LogLLK, Display, TEXT("LLK.Lightning: %s."), LLKLightning::NameOf(Lightning->GetState()));
				return;
			}
			if (Args[0].Equals(TEXT("Strike"), ESearchCase::IgnoreCase))
			{
				Lightning->Strike();
			}
			else if (Args[0].Equals(TEXT("Brownout"), ESearchCase::IgnoreCase))
			{
				Lightning->StartBrownout();
			}
			else if (Args[0].Equals(TEXT("Auto"), ESearchCase::IgnoreCase))
			{
				const bool bOn = Args.Num() < 2 || Args[1] != TEXT("0");
				Lightning->SetAutoStrikes(bOn);
				UE_LOG(LogLLK, Display, TEXT("LLK.Lightning: auto strikes %s."), bOn ? TEXT("ON") : TEXT("off"));
			}
			else
			{
				UE_LOG(LogLLK, Warning, TEXT("LLK.Lightning: unknown argument '%s'."), *Args[0]);
			}
		}));
