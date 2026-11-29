// The ticking shell around `LLKLightning`: it owns the clock, drives the
// power subsystem's circuits, lights `LLK_StormFlash` fixtures, and answers
// the one question perception asks - "is this a flash window?".
//
// **Server-side truth, local visuals, and that is a known gap.** Perception
// runs on the authority, so the flash's gameplay consequence is correct in
// any session. The circuit visuals are applied on whichever machine strikes;
// in a listen-server game a client does not yet see a server's strike. That
// wants a replicated strike event (GameState multicast) in the next pass.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Storm/LLKLightning.h"
#include "LLKLightningSubsystem.generated.h"

class ULightComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FLLKStormPowerStateChanged, ELLKStormPowerState, State);

UCLASS()
class LLK_API ULLKLightningSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Exterior flash fixtures (sky fill through the windows). Intensity 0 at rest. */
	static const FName StormFlashTag;

	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	UFUNCTION(BlueprintCallable, Category = "LLK|Lightning")
	void Strike();

	UFUNCTION(BlueprintCallable, Category = "LLK|Lightning")
	void StartBrownout();

	UFUNCTION(BlueprintCallable, Category = "LLK|Lightning")
	void SetAutoStrikes(bool bEnabled);

	UFUNCTION(BlueprintPure, Category = "LLK|Lightning")
	ELLKStormPowerState GetState() const { return Clock.State; }

	/** True only during a flash: the window in which keepers count as lit. */
	UFUNCTION(BlueprintPure, Category = "LLK|Lightning")
	bool IsFlashWindow() const { return LLKLightning::IsFlashWindow(Clock); }

	const FLLKLightningRules& GetRules() const { return Rules; }

	UPROPERTY(BlueprintAssignable, Category = "LLK|Lightning")
	FLLKStormPowerStateChanged OnStormPowerStateChanged;

private:
	FLLKLightningRules Rules;
	FLLKLightningClock Clock;
	ELLKStormPowerState LastAppliedState = ELLKStormPowerState::Dark;

	struct FFlashLight
	{
		TWeakObjectPtr<ULightComponent> Component;
		float RestIntensity = 0.f;
		bool bRestVisible = false;
	};
	TArray<FFlashLight> FlashLights;
	bool bFlashLightsLit = false;

	float DrawGap() const;
	void ApplyToWorld();
};
