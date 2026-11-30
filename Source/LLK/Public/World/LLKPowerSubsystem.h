// Whether Boswell's has its mains on, and what changes when it does.
//
// Chris, 2026-11-22, after seeing the store lit for the first time: *"What
// would it look like with only emergency lights on. That's the vibe we want.
// Only later can we turn the power on to see everything. So we need both...
// I envision being able to turn on the power at some point that we will need
// to. Even if it is a revisit after later progress."*
//
// So the lighting is not a setting, it is a **state the building is in**, and
// moving it is `ROADMAP.md` chapter goal 5 in its most literal form: *"find a
// story clue, change part of the building, and reach Sayers."* Everything
// before this changed the player (a verb) or an object (a fixture on a rail).
// This changes the building.
//
// **Emergency is the default and always will be.** A chapter that opens with
// the lights on has spent its best moment before the player has done
// anything. `BSW_EMERGENCY_FILL_*` is authored on; `BSW_MAINS_*` is authored
// off; this subsystem only ever moves the second group.
//
// **Found by tag, not by name or by pointer.** `AActor::Tags` carrying
// `LLK_Mains` is what makes the map and the runtime agree without either
// holding a list the other can invalidate - a renamed light stops being a
// mains light, which is correct, and a new one becomes one by being tagged,
// which is also correct. The alternative, a hand-maintained array on a
// manager actor, is a second place for the map to be wrong.
//
// **It is the loudest thing in the game.** A building coming back to life is
// not quiet, and `LLKHearing` is what makes that cost real rather than
// stated: every machine on the floor hears it. Restoring power should be a
// decision a player makes knowing it announces them, which is the same
// economy as the pushable and the climb, one step larger.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"

#include "LLKPowerSubsystem.generated.h"

class AActor;
class ULightComponent;

/** The mains changed state. Broadcast on the server after the lights move. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FLLKPowerChanged, bool, bPowerOn);

UCLASS()
class LLK_API ULLKPowerSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** The tag a light must carry to be part of the mains. */
	static const FName MainsTag;

	/** The tag the always-on emergency layer carries. Read for reporting only. */
	static const FName EmergencyTag;

	/**
	 * The tag a mains light's visible HOUSING carries.
	 *
	 * Chris, 2026-11-22: *"It kind of looks like lights are coming from
	 * nowhere... It has to be believable, like a fixture or something, to
	 * show that it is coming from where it's coming from."* So every light
	 * now has geometry, and the mains housings have to go dark with their
	 * lights - **a fixture that glows while its light is off is worse than no
	 * fixture at all**, because it tells the player the power is on and the
	 * room disagrees with it.
	 */
	static const FName MainsFixtureTag;

	/** Emissive strength a lit mains housing shows. 0 when the power is off. */
	static constexpr float MainsFixtureEmissive = 6.f;

	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

	/** Is the building's mains supply on. False at the start of every chapter. */
	UFUNCTION(BlueprintPure, Category = "LLK|Power")
	bool IsPowerOn() const { return bPowerOn; }

	/**
	 * Turn the mains on or off, and move every tagged light to match.
	 *
	 * Returns whether anything changed, so a caller can tell "I switched the
	 * power on" from "it was already on" without asking twice and risking a
	 * different answer between the two calls.
	 */
	UFUNCTION(BlueprintCallable, Category = "LLK|Power")
	bool SetPowerOn(bool bOn);

	/** How many mains lights this map has. Zero is a map nobody can light. */
	UFUNCTION(BlueprintPure, Category = "LLK|Power")
	int32 GetMainsLightCount() const { return MainsCount; }

	/** Fires on the server after the lights have moved, never before. */
	UPROPERTY(BlueprintAssignable, Category = "LLK|Power")
	FLLKPowerChanged OnPowerChanged;

	/**
	 * How far the building is heard waking up, in studs.
	 *
	 * **Deliberately the largest noise in the game**, above a pushed fixture's
	 * 16 and well above the Sweeper's 38-stud lit sight, because a whole
	 * floor's lighting striking at once is not a local event - it is the
	 * building itself, and every machine in it should come. Restoring power
	 * has to be a decision rather than a free upgrade, and this is the price.
	 */
	static constexpr float PowerOnNoiseStuds = 70.f;

	// ---- circuits, and the storm's hand on them (2026-11-28) -------------
	//
	// **A circuit is a tag, on top of the mains tag that already exists.** A
	// light tagged `LLK_Mains` and `LLK_Circuit_Escalators` is on the
	// Escalators circuit; a mains light with no circuit tag is on `Mains`.
	// Nothing about the breaker changes: it still switches every mains
	// light, whatever its circuit. Circuits exist so the lightning can drive
	// them unevenly - a surge that lights one bank and not another.

	/** The prefix that names a circuit. `LLK_Circuit_<Name>`. */
	static const FString CircuitTagPrefix;

	/** The circuit an untagged mains light is on. */
	static const FName DefaultCircuit;

	/** The circuit a light actor is on, or `DefaultCircuit`. Pure tag read. */
	static FName CircuitOf(const AActor* Actor);

	/** Every circuit with at least one mains light, `DefaultCircuit` included if used. */
	TArray<FName> GetCircuits() const;

	/**
	 * The lightning's per-circuit drive, applied on top of the breaker.
	 *
	 * A drive is a fraction of each light's authored intensity. With the
	 * mains OFF, a circuit with a drive above 0 is briefly lit at that
	 * fraction - the flash and the surge powering dead wiring. With the
	 * mains ON, a drive below 1 dims it - a brownout. A circuit absent from
	 * the map is not driven. `ClearStormDrive` hands every light back to
	 * the breaker exactly.
	 */
	void SetStormDrive(const TMap<FName, float>& DriveByCircuit);
	void ClearStormDrive();

	UFUNCTION(BlueprintPure, Category = "LLK|Power")
	bool IsStormDriving() const { return bStormDriving; }

private:
	bool bPowerOn = false;
	int32 MainsCount = 0;
	int32 EmergencyCount = 0;

	/** Applies `bPowerOn` to every tagged light. The only writer of visibility. */
	void ApplyToLights();

	/** A mains light, its circuit, and the intensity it was authored at. */
	struct FMainsLight
	{
		TWeakObjectPtr<ULightComponent> Component;
		FName Circuit;
		float AuthoredIntensity = 0.f;
	};

	/** Captured once at begin play, so a storm drive never compounds. */
	TArray<FMainsLight> MainsLights;

	TMap<FName, float> StormDrive;
	bool bStormDriving = false;

	/** Lights or darkens the housings, so the geometry agrees with the light. */
	void ApplyToFixtures();
};
