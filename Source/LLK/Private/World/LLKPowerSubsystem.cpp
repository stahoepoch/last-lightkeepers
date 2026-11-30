#include "World/LLKPowerSubsystem.h"

#include "Components/LightComponent.h"
#include "Components/MeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/Light.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "LLK.h"

const FName ULLKPowerSubsystem::MainsTag(TEXT("LLK_Mains"));
const FName ULLKPowerSubsystem::EmergencyTag(TEXT("LLK_Emergency"));
const FName ULLKPowerSubsystem::MainsFixtureTag(TEXT("LLK_MainsFixture"));
const FString ULLKPowerSubsystem::CircuitTagPrefix(TEXT("LLK_Circuit_"));
const FName ULLKPowerSubsystem::DefaultCircuit(TEXT("Mains"));

FName ULLKPowerSubsystem::CircuitOf(const AActor* Actor)
{
	if (Actor != nullptr)
	{
		for (const FName& Tag : Actor->Tags)
		{
			const FString Text = Tag.ToString();
			if (Text.StartsWith(CircuitTagPrefix) && Text.Len() > CircuitTagPrefix.Len())
			{
				return FName(*Text.RightChop(CircuitTagPrefix.Len()));
			}
		}
	}
	return DefaultCircuit;
}

TArray<FName> ULLKPowerSubsystem::GetCircuits() const
{
	TArray<FName> Circuits;
	for (const FMainsLight& Light : MainsLights)
	{
		Circuits.AddUnique(Light.Circuit);
	}
	return Circuits;
}

void ULLKPowerSubsystem::SetStormDrive(const TMap<FName, float>& DriveByCircuit)
{
	if (bStormDriving && StormDrive.OrderIndependentCompareEqual(DriveByCircuit))
	{
		return;
	}
	StormDrive = DriveByCircuit;
	bStormDriving = true;
	ApplyToLights();
}

void ULLKPowerSubsystem::ClearStormDrive()
{
	if (!bStormDriving)
	{
		return;
	}
	StormDrive.Reset();
	bStormDriving = false;
	ApplyToLights();
}

void ULLKPowerSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	MainsCount = 0;
	EmergencyCount = 0;
	MainsLights.Reset();
	StormDrive.Reset();
	bStormDriving = false;
	for (TActorIterator<ALight> It(&InWorld); It; ++It)
	{
		const ALight* Light = *It;
		if (Light == nullptr)
		{
			continue;
		}
		if (Light->ActorHasTag(MainsTag))
		{
			++MainsCount;
			if (ULightComponent* Component = Light->GetLightComponent())
			{
				FMainsLight Entry;
				Entry.Component = Component;
				Entry.Circuit = CircuitOf(Light);
				Entry.AuthoredIntensity = Component->Intensity;
				MainsLights.Add(Entry);
			}
		}
		else if (Light->ActorHasTag(EmergencyTag))
		{
			++EmergencyCount;
		}
	}

	// Emergency is the state every chapter opens in, and it is asserted here
	// rather than assumed: a map saved with the mains visible would otherwise
	// start lit and nothing would say so.
	bPowerOn = false;
	ApplyToLights();
	ApplyToFixtures();

	// **Affirmative, for the fourth time in three days, and this one earns it
	// most.** A map with no mains lights at all and a map with the power
	// correctly off look exactly the same at boot - black departments either
	// way - so "nothing complained" would be worthless. This says what the
	// building has and which state it is in.
	if (MainsCount > 0)
	{
		UE_LOG(LogLLK, Display,
			TEXT("Boswell's is on emergency power: %d emergency light(s) lit, "
				 "%d mains light(s) dark and waiting for someone to throw the "
				 "breaker. Switching them on is heard %.0f studs away."),
			EmergencyCount, MainsCount, PowerOnNoiseStuds);
	}
	else
	{
		UE_LOG(LogLLK, Warning,
			TEXT("%s has NO mains lighting: no light in it is tagged %s, so the "
				 "power can never be turned on here and restoring it would "
				 "change nothing a player could see. Tag the mains layer."),
			*InWorld.GetMapName(), *MainsTag.ToString());
	}
}

bool ULLKPowerSubsystem::SetPowerOn(const bool bOn)
{
	if (bOn == bPowerOn)
	{
		return false;
	}

	bPowerOn = bOn;
	ApplyToLights();
	ApplyToFixtures();

	UE_LOG(LogLLK, Log,
		TEXT("The mains are %s. %d light(s) moved."),
		bPowerOn ? TEXT("ON - Boswell's is lit") : TEXT("off again"), MainsCount);

	OnPowerChanged.Broadcast(bPowerOn);
	return true;
}

void ULLKPowerSubsystem::ApplyToLights()
{
	// Every mains light captured at begin play, rather than a fresh actor
	// sweep: the storm calls this several times a second while it flickers,
	// and the authored intensity has to be the one from before any drive.
	for (const FMainsLight& Light : MainsLights)
	{
		ULightComponent* Component = Light.Component.Get();
		if (Component == nullptr)
		{
			continue;
		}

		const float* Drive = bStormDriving ? StormDrive.Find(Light.Circuit) : nullptr;
		if (Drive == nullptr)
		{
			// The breaker alone - exactly what this did before circuits.
			Component->SetVisibility(bPowerOn);
			if (!FMath::IsNearlyEqual(Component->Intensity, Light.AuthoredIntensity))
			{
				Component->SetIntensity(Light.AuthoredIntensity);
			}
			continue;
		}

		// Mains off: the storm can only add (flash, surge). Mains on: it can
		// only take away (brownout). It never makes a lit store brighter than
		// it was authored, and never lights a dead one past authored.
		const float Fraction = FMath::Clamp(*Drive, 0.f, 1.f);
		const bool bLit = Fraction > KINDA_SMALL_NUMBER;
		Component->SetVisibility(bLit);
		Component->SetIntensity(Light.AuthoredIntensity * (bLit ? Fraction : 1.f));
	}
}

void ULLKPowerSubsystem::ApplyToFixtures()
{
	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return;
	}

	int32 Lit = 0;
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* Actor = *It;
		if (Actor == nullptr || !Actor->ActorHasTag(MainsFixtureTag))
		{
			continue;
		}

		for (UActorComponent* Component : Actor->GetComponents())
		{
			UMeshComponent* Mesh = Cast<UMeshComponent>(Component);
			if (Mesh == nullptr)
			{
				continue;
			}

			// A dynamic instance per housing, created on first use and kept
			// by the component. Setting the parameter on the shared asset
			// would change every fixture in every level at once, including
			// ones a future map wants dark.
			UMaterialInstanceDynamic* Dynamic =
				Mesh->CreateAndSetMaterialInstanceDynamic(0);
			if (Dynamic != nullptr)
			{
				Dynamic->SetScalarParameterValue(
					TEXT("Emissive"), bPowerOn ? MainsFixtureEmissive : 0.f);
				++Lit;
			}
		}
	}

	UE_LOG(LogLLK, Verbose, TEXT("%d mains housing(s) set %s."),
		Lit, bPowerOn ? TEXT("lit") : TEXT("dark"));
}

// ---------------------------------------------------------------------------
// `LLK.Power 0|1` - flip the mains from the console.
//
// For looking at the two states without having to walk to the breaker, which
// is how both of this chapter's lighting screenshots were taken. It is a
// developer instrument and NOT the mechanic: the breaker is the mechanic, and
// this deliberately does not emit the noise the breaker does, so nobody can
// use it to test the cost and conclude there isn't one.
// ---------------------------------------------------------------------------
static FAutoConsoleCommandWithWorldAndArgs GLLKPowerCommand(
	TEXT("LLK.Power"),
	TEXT("LLK.Power 0|1 - switch Boswell's mains off or on. Developer tool: "
		 "makes no noise, unlike the breaker."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(
		[](const TArray<FString>& Args, UWorld* World)
		{
			if (World == nullptr)
			{
				return;
			}

			ULLKPowerSubsystem* Power = World->GetSubsystem<ULLKPowerSubsystem>();
			if (Power == nullptr)
			{
				UE_LOG(LogLLK, Warning, TEXT("LLK.Power: no power subsystem in this world."));
				return;
			}

			if (Args.Num() == 0)
			{
				UE_LOG(LogLLK, Display,
					TEXT("LLK.Power: mains are %s, %d light(s) on the circuit."),
					Power->IsPowerOn() ? TEXT("ON") : TEXT("off"),
					Power->GetMainsLightCount());
				return;
			}

			const bool bOn = Args[0] != TEXT("0");
			const bool bChanged = Power->SetPowerOn(bOn);
			UE_LOG(LogLLK, Display,
				TEXT("LLK.Power: mains now %s%s."),
				Power->IsPowerOn() ? TEXT("ON") : TEXT("off"),
				bChanged ? TEXT("") : TEXT(" (already were)"));
		}));
