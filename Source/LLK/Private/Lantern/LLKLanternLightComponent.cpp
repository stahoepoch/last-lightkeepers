#include "Lantern/LLKLanternLightComponent.h"

#include "Components/CapsuleComponent.h"
#include "Engine/Scene.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Characters/LLKCharacter.h"
#include "LLK.h"
#include "LLKUnits.h"

ULLKLanternLightComponent::ULLKLanternLightComponent()
{
	// Ticks for the cosmetic transform only. **Nothing gameplay reads is
	// computed here**, which is what makes a tick acceptable at all in a class
	// whose header calls itself a listener: a tick that could change what the
	// storm sees would be a second writer of a replicated fact.
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;

	// Starts dark, matching ULLKLanternComponent's own default. Row 5 makes
	// being seen a decision, and a light that is on until told otherwise would
	// make the first second of every run a decision nobody got to make.
	SetVisibility(false);

	// Movable: the keeper carries it. Anything else bakes a light into a
	// lighting build that the player then walks away from.
	SetMobility(EComponentMobility::Movable);

	// **Pinned, because the unit is what makes the number mean anything.**
	// ULocalLightComponent defaults to Unitless with Intensity 5000, so an
	// authored 6 was not a dim lantern - it was 6 on a scale whose normal
	// value is five thousand, which is invisible rather than subtle. Assigned
	// directly rather than through SetIntensityUnits because that setter
	// refuses changes outside dynamic-data-allowed contexts, and a constructor
	// is one of them.
	//
	// It is pinned in code rather than authored in `data/` on purpose: the
	// unit is Unreal's concept, not a portable one, and leaving it to the
	// project default would mean `intensity` silently changing meaning if
	// somebody flipped a project setting.
	IntensityUnits = ELightUnits::Candelas;

	// **A lantern is a glowing object, not a point.** 2026-11-30.
	//
	// A zero source radius casts razor-edged shadows, which is what a laser
	// pointer does and what a flame in a glass box emphatically does not. Six
	// centimetres is roughly the mantle inside the cage mesh the character
	// already carries, and it buys the thing that actually reads as lantern
	// light: shadow edges that soften with distance, so a rack two metres
	// away throws a soft bar and the same rack at eight throws nothing
	// legible at all.
	//
	// Cosmetic. It changes no reach and no detectability - those are authored
	// in `data/lantern.json` and resolved through `ResolvedRules`.
	SourceRadius = 6.f;
	SoftSourceRadius = 10.f;

	// **The light has to be visible in the air, not just on the floor.**
	// 2026-12-01.
	//
	// Until now nothing in this project set `VolumetricScatteringIntensity` on
	// anything, so no light in the game had a body. You saw the lit disc the
	// lantern made and never the lantern's light, which is precisely the
	// difference between a carried flame and a flashlight texture projected on
	// the ground. It is also why the dark read as a black wall two metres away
	// instead of as depth: with no participating medium there is nothing
	// between the keeper and the far end of the store to be dark.
	//
	// 6.0, not the default 1.0, and the number came from stills rather than
	// from taste. At 1 and 2 the air was on and completely invisible: a
	// department store is tens of metres across, not the kilometres an
	// exponential height fog is tuned for, so almost nothing accumulates
	// across a room at a storm's density. At 12 the lantern hazed its own
	// pool and lifted the blacks it was supposed to be the only exception to.
	//
	// Only the lantern's own contribution is scaled, so this cannot brighten
	// the room generally - it decides how much of this light you see hanging
	// in the air around it, which is the whole difference between a carried
	// flame and a projected disc.
	//
	// Needs volumetric fog on the map's height fog to show at all, which
	// `Tools/overhaul_boswells_dark_and_air.py` turns on. Harmless without it.
	VolumetricScatteringIntensity = 6.f;

	// So the shelves carve the beam instead of the haze passing through them.
	// A volumetric shaft that ignores geometry is a fog machine; one that is
	// interrupted by a rack is a lantern behind a rack.
	bCastVolumetricShadow = true;

	// Inverse-square falloff is left ON deliberately, and this comment is
	// here because turning it off is the obvious way to shape a pool and
	// would re-break the worst bug this class ever had. `IntensityUnits =
	// Candelas` only means anything under inverse-square; without it the
	// intensity goes back to a unitless scale whose normal value is five
	// thousand, which is how an authored 6 once rendered as nothing at all
	// while every log line said the lantern was on. The pool is shaped with
	// the hood and the reach, not by changing what the numbers mean.

	// The declared fallbacks, mirroring `data/lantern.json`'s `light` block.
	// Set here rather than as member initialisers so there is exactly one
	// place to compare against the JSON when either moves.
	FallbackRules.RadiusStuds = 30.f;
	FallbackRules.ConeAngleDegrees = 110.f;
	FallbackRules.Intensity = 150.f;
	FallbackRules.WarmColor.R = 1.f;
	FallbackRules.WarmColor.G = 0.82f;
	FallbackRules.WarmColor.B = 0.56f;
	FallbackRules.bCastsShadows = true;
}

USceneComponent* ULLKLanternLightComponent::SwayTarget() const
{
	if (USceneComponent* Root = CosmeticRoot.Get())
	{
		return Root;
	}
	return const_cast<ULLKLanternLightComponent*>(this);
}

void ULLKLanternLightComponent::SetCosmeticRoot(USceneComponent* InRoot)
{
	CosmeticRoot = InRoot;
	// Re-capture, because the base pose being remembered is the whole reason
	// the sway does not accumulate into a drift. Setting a root after
	// BeginPlay without this would start the new target from the old target's
	// zero and slide the lantern out of the keeper's hand over a minute.
	if (const USceneComponent* Target = SwayTarget())
	{
		BaseRelativeLocation = Target->GetRelativeLocation();
	}
}

void ULLKLanternLightComponent::SetGameplayAnchor(USceneComponent* InAnchor)
{
	GameplayAnchor = InAnchor;
}

FVector ULLKLanternLightComponent::GetGameplayLightLocation() const
{
	// Named, not inferred. With a cosmetic sway node now sitting between the
	// keeper and this component, "my attach parent" is no longer a safe
	// definition of "where I honestly am" - see `SetGameplayAnchor`.
	if (const USceneComponent* Named = GameplayAnchor.Get())
	{
		return Named->GetComponentLocation();
	}

	if (const USceneComponent* Anchor = GetAttachParent())
	{
		// The parent is the keeper's stable hand-space anchor. Feel writes this
		// component's relative offset only, so it cannot leak into gameplay.
		return Anchor->GetComponentLocation();
	}

	const AActor* Owner = GetOwner();
	if (Owner == nullptr)
	{
		// A component with no owner is not in a world, so there is no honest
		// anchor to derive. Returning the component's own location is the only
		// answer available and it is noted rather than hidden: if this is ever
		// reached in a running game, the cosmetic position has become the
		// gameplay position and that is the bug this method exists to prevent.
		return GetComponentLocation();
	}

	// The keeper's eye from the capsule CENTRE. This passed
	// `GameplayLightPosition(GetActorLocation(), KeeperEyeHeightCm)` until
	// 2026-11-28 - the same feet-relative-height-on-a-centre double count
	// LLKLanternFeel.h records fixing at three other call sites on
	// 2026-11-15. Reached only by a light with no attach parent, which no
	// keeper builds, so it never decided anything; fixed so it cannot.
	return LLKLanternFeel::KeeperEyeWorldPosition(Owner->GetActorLocation());
}

void ULLKLanternLightComponent::TickFeel(float DeltaSeconds)
{
	FLLKLanternFeelInput Input;
	Input.DeltaSeconds = DeltaSeconds;

	const AActor* Owner = GetOwner();
	if (Owner == nullptr)
	{
		return;
	}

	// The look, read and never written. Guarantee 1: the cone trails the
	// camera and the camera trails nothing, so this is an input only.
	Input.Look = GetComponentRotation();

	const FVector Velocity = Owner->GetVelocity();
	Input.SpeedCm = FVector(Velocity.X, Velocity.Y, 0.f).Size();

	if (const ACharacter* Character = Cast<ACharacter>(Owner))
	{
		if (const UCharacterMovementComponent* Movement = Character->GetCharacterMovement())
		{
			// **Was `Input.SpeedCm > SpeedFromStuds(18.f)` until 2026-11-04,
			// and that threshold had become unreachable.** 18 studs is 504
			// cm/s: it sat between the old walk of 16 and sprint of 23, so it
			// worked as a midpoint. The retune halved sprint to 11.5 studs
			// (322 cm/s), which put the entire speed range BELOW the
			// threshold - so `bSprinting` was false forever and
			// `Rules.SprintSwayCm` became dead. A wider sway that can never
			// occur is worse than no sprint sway at all, because the tuning
			// value is still there inviting someone to tune it.
			//
			// Asking the keeper instead of inferring from speed: it is the
			// same fact without a scale in it, so no rescale can reach it.
			// Threshold inference also lied in both directions - downhill
			// momentum read as sprinting, and sprinting into a wall did not.
			if (const ALLKCharacter* Keeper = Cast<ALLKCharacter>(Character))
			{
				Input.bSprinting = Keeper->IsSprinting();
				Input.ReferenceWalkSpeedCm = Keeper->GetWalkSpeed();
			}

			// A landing is an edge, not a state: airborne last frame and not
			// this one. Read here rather than from ACharacter::Landed so this
			// component needs no hook in a class it does not own.
			const bool bFalling = Movement->IsFalling();
			if (bWasFalling && !bFalling)
			{
				Input.LandingImpactSpeed = FMath::Abs(LastFallSpeed);
			}
			if (bFalling)
			{
				LastFallSpeed = Velocity.Z;
			}
			bWasFalling = bFalling;
		}
	}

	// Guarantee 2, measured here and decided in LLKLanternFeel. A sphere
	// trace from the honest anchor toward where the cone wants to be, so the
	// clamp knows how much room there actually is. Negative means unmeasured,
	// which collapses the offset to zero rather than guessing.
	Input.FreeDistanceCm = -1.f;
	if (const UWorld* World = GetWorld())
	{
		const FVector Anchor = GetGameplayLightLocation();
		const FVector Desired = Anchor + GetComponentTransform().TransformVector(FeelState.OffsetCm);

		FCollisionQueryParams Params(SCENE_QUERY_STAT(LLKLanternFeel), /*bTraceComplex=*/false);
		Params.AddIgnoredActor(Owner);

		FHitResult Hit;
		const bool bHit = World->SweepSingleByChannel(
			Hit, Anchor, Desired, FQuat::Identity, ECC_Visibility,
			FCollisionShape::MakeSphere(4.f), Params);

		Input.FreeDistanceCm = bHit
			? Hit.Distance
			: FMath::Max(0.f, FeelRules.MaxOffsetCm);
	}

	FeelState = LLKLanternFeel::AdvanceFeel(FeelState, Input, FeelRules);

	// Applied to the cosmetic root's relative transform - the whole lamp, mesh
	// and bulb together - or to this component when no root was handed in.
	// Cosmetic by construction either way: `GetGameplayLightLocation` reads
	// the named gameplay anchor, which is above both.
	if (USceneComponent* Target = SwayTarget())
	{
		Target->SetRelativeLocation(BaseRelativeLocation + FeelState.OffsetCm);
	}
}

void ULLKLanternLightComponent::TickComponent(
	float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	TickFeel(DeltaTime);
	TickSputter(DeltaTime);
}

void ULLKLanternLightComponent::TickSputter(float DeltaSeconds)
{
	if (!IsVisible())
	{
		SputterScaleThisFrame = 1.f;
		CosmeticColorThisFrame = ResolvedRules.WarmColor.ToLinearColor();
		return;
	}

	SputterSeconds += FMath::Max(0.f, DeltaSeconds);

	// **Charge is infinite in the data today**, and there is no charge model
	// in C++ at all, so this is the full-charge sputter. When a charge
	// exists, pass its fraction here and nothing else needs to change.
	constexpr float ChargeFraction = 1.f;
	SputterScaleThisFrame = LLKLanternFeel::SputterScale(SputterSeconds, ChargeFraction, SputterRules);
	SputterDepthThisFrame = LLKLanternFeel::SputterDepth(ChargeFraction, SputterRules);

	// The VISIBLE intensity only. `ResolvedRules.Intensity` is untouched, and
	// that - not the component's `Intensity` - is what `GetLitLightSources`
	// reports, so the flicker cannot reach relic legibility, the Warden or a
	// Sweeper.
	SetIntensity(ResolvedRules.Intensity * SputterScaleThisFrame);

	// **And the visible COLOUR, for the same reason and under the same
	// contract.** 2026-12-01. The sputter moved one number until today, so a
	// dip was the same light with less of it - which is a dimmer, not a
	// flame. A guttering flame is a cooling flame, and a cooling flame goes
	// red; see `FLLKLanternSputterRules::CoolingAtFullDip`.
	//
	// `ResolvedRules.WarmColor` is the authored colour and stays the
	// authored colour. This writes the component's render state only, which
	// no gameplay read touches - the same line `SetIntensity` above walks.
	const FLinearColor Cooled = LLKLanternFeel::CooledFlameColor(
		ResolvedRules.WarmColor.ToLinearColor(), SputterScaleThisFrame,
		SputterDepthThisFrame, SputterRules);
	// Compared loosely before writing: a colour is stored 8-bit per channel,
	// so a shift smaller than a step is a render-state dirty for nothing,
	// every frame, on the one light that is always on screen.
	if (!CosmeticColorThisFrame.Equals(Cooled, 0.004f))
	{
		CosmeticColorThisFrame = Cooled;
		SetLightColor(Cooled);
	}
}

void ULLKLanternLightComponent::BeginPlay()
{
	Super::BeginPlay();

	// Captured once, because the sway writes the relative location every frame
	// and an offset added to its own result is a drift. From whichever node
	// the sway will actually move, so a cosmetic root set in a constructor is
	// measured from its own authored pose rather than this component's.
	if (const USceneComponent* Target = SwayTarget())
	{
		BaseRelativeLocation = Target->GetRelativeLocation();
	}
	ResolveAndApplyLight();
}

void ULLKLanternLightComponent::SetLanternData(const TSoftObjectPtr<ULLKLanternData>& InData)
{
	// Unchanged pointer, nothing to do. Without this the owner's push right
	// after BeginPlay re-resolved the same asset and logged the same warning
	// twice, which is how a duplicate line in Chris's log pointed at a
	// redundant load nobody had noticed.
	if (LanternData == InData && LightSource != ELLKDataSource::Unresolved)
	{
		return;
	}

	LanternData = InData;
	ResolveAndApplyLight();
}

void ULLKLanternLightComponent::ResolveAndApplyLight()
{
	ResolvedRules = FallbackRules;
	LightSource = ELLKDataSource::Fallback;

	// Synchronous, and for the same reason the character's speeds are: these
	// are the numbers the light cannot exist without, and a frame rendered at
	// the wrong reach is a frame of gameplay built on a default.
	if (const ULLKLanternData* Data = LanternData.LoadSynchronous())
	{
		// **Validated, not trusted.** An asset generated before the `light`
		// block existed resolves fine and hands back zeros, which is how this
		// shone nothing while logging "light from ULLKLanternData". Resolving
		// is not the same as being current.
		if (Data->Light.DescribesARealLight())
		{
			ResolvedRules = Data->Light;
			LightSource = ELLKDataSource::Asset;
		}
		else
		{
			UE_LOG(LogLLK, Error,
				TEXT("ULLKLanternLightComponent: %s resolved but its `light` block is empty ")
				TEXT("(radius %.0f, cone %.0f, intensity %.0f). The asset predates the light ")
				TEXT("block in data/lantern.json and needs regenerating - run the import ")
				TEXT("commandlet. Using declared fallbacks so the lantern still works."),
				*Data->GetName(), Data->Light.RadiusStuds, Data->Light.ConeAngleDegrees,
				Data->Light.Intensity);
		}
	}

	// The level comes from the data by NAME, so reordering `levels` in the
	// JSON cannot change what a lantern switches on to. Clamped by
	// DefaultLevelIndex, which returns 0 rather than INDEX_NONE for a name
	// nobody authored - a light with no level would be a light with no reach.
	ActiveLevelIndex = ResolvedRules.DefaultLevelIndex();
	ApplyActiveLevel();

	SetIntensity(ResolvedRules.Intensity);
	// Seeded as well as applied, because `TickSputter` compares against this
	// before writing: left at white, the first frame's cooled colour would
	// test "unchanged" against a colour the light never had.
	CosmeticColorThisFrame = ResolvedRules.WarmColor.ToLinearColor();
	SetLightColor(CosmeticColorThisFrame);
	SetCastShadows(ResolvedRules.bCastsShadows);

	if (LightSource == ELLKDataSource::Fallback)
	{
		UE_LOG(LogLLK, Warning,
			TEXT("ULLKLanternLightComponent: no ULLKLanternData resolved - running on DECLARED FALLBACK light ")
			TEXT("(radius %.0f studs / %.0f cm, cone %.0f deg, intensity %.1f, shadows %s). ")
			TEXT("Run Tools/import_data.py and set LanternData."),
			GetRadiusStuds(), GetGameplayRadiusCm(),
			GetActiveLevel().ConeAngleDegrees, ResolvedRules.Intensity,
			ResolvedRules.bCastsShadows ? TEXT("on") : TEXT("off"));
	}
	else
	{
		// The level count is in the log on purpose. `light.levels` does not
		// exist in `data/lantern.json` yet, so a current asset reports ONE
		// level - which is the line that tells whoever reads it that the
		// importer has not been taught the key rather than that the dial is
		// broken. See docs/HANDOFF-CODEX-LANTERN-LEVELS.md.
		const FLLKLanternLightLevel Level = GetActiveLevel();
		UE_LOG(LogLLK, Log,
			TEXT("ULLKLanternLightComponent: light from ULLKLanternData - level %s (%d of %d), ")
			TEXT("radius %.0f studs / %.0f cm, cone %.0f deg, intensity %.1f, detectability %.2f."),
			*Level.Name.ToString(), ActiveLevelIndex + 1, GetLevelCount(),
			Level.RadiusStuds, GetGameplayRadiusCm(),
			Level.ConeAngleDegrees, ResolvedRules.Intensity, Level.Detectability);
	}
}

void ULLKLanternLightComponent::ApplyActiveLevel()
{
	const FLLKLanternLightLevel Level = GetActiveLevel();

	// The one conversion, through the one authority (row 61). A raw radius in
	// centimetres here would make this the second place spatial values are
	// authored, which is precisely what LLKUnits.h exists to prevent.
	//
	// Applied instantly. Chris's rule is that gameplay resolves to the named
	// state while the LOOK lerps, so a future crossfade belongs in TickFeel
	// alongside the sway - never here, and never where
	// GetGameplayRadiusCm could read it.
	SetAttenuationRadius(LLKUnits::DistanceFromStuds(Level.RadiusStuds));

	// `coneAngleDegrees` IS THE FULL BEAM. Unreal's setter takes a half
	// angle, measured from the light's axis, so the authored number is
	// halved on the way in.
	//
	// It was passed straight through until 2026-11-15, which meant the
	// authored 110 asked for a 220-degree cone and the engine clamped it to
	// 88.9 - `SpotLightComponent.cpp:39` - giving a 177.8-degree wash. The
	// data file's own note says the cone should leave "darkness outside the
	// keeper's chosen direction"; there was no such direction. See
	// docs/FINDINGS-LANTERN-CONE-IS-A-HEMISPHERE.md.
	//
	// The inner angle is derived from the HALVED outer, not from the
	// authored full beam. Halving only the outer would quietly double the
	// inner-to-outer ratio and trade one wrong beam shape for another - the
	// bright core would grow to half the beam instead of a quarter of it.
	const float OuterHalfAngleDegrees = Level.ConeAngleDegrees * 0.5f;
	SetOuterConeAngle(OuterHalfAngleDegrees);
	SetInnerConeAngle(OuterHalfAngleDegrees * InnerConeFraction);

	// Say so if the renderer is about to disagree with the author. The clamp
	// is silent, and a silent clamp on the number that decides what the
	// player can see is the whole reason this comment exists.
	const float EffectiveOuter = GetEffectiveOuterConeDegrees();
	if (!FMath::IsNearlyEqual(EffectiveOuter, OuterHalfAngleDegrees, 0.05f))
	{
		UE_LOG(LogLLK, Warning,
			TEXT("Lantern cone: authored full beam %.1f asks for a %.1f "
				 "half-angle, and the renderer clamps it to %.1f. The light "
				 "you see is a %.1f degree cone, not the authored %.1f."),
			Level.ConeAngleDegrees, OuterHalfAngleDegrees, EffectiveOuter,
			EffectiveOuter * 2.f, Level.ConeAngleDegrees);
	}
}

float ULLKLanternLightComponent::GetEffectiveOuterConeDegrees() const
{
	// What the RENDERER uses, not what was authored. The engine's own clamp
	// is asked the question rather than a copy of it being maintained here -
	// a second clamp in this file would be one more number that stops
	// agreeing the day Epic changes theirs.
	//
	// **The INSTANCE overload, which is the one that links.**
	// `SpotLightComponent.h:48` declares a static
	// `GetClampedConeAngles(inner, outer)` with no ENGINE_API on it, so it
	// is visible to the compiler and absent from the engine DLL - this file
	// compiled against it and the module failed at link. Line 49's
	// `ENGINE_API FVector2f GetClampedConeAngles() const` is exported, and
	// since this component IS a USpotLightComponent it already has the two
	// angles to clamp.
	const FVector2f Clamped = GetClampedConeAngles();
	return FMath::RadiansToDegrees(Clamped.Y);
}

bool ULLKLanternLightComponent::SetActiveLevelIndex(int32 Index)
{
	const int32 Clamped = FMath::Clamp(Index, 0, GetLevelCount() - 1);
	if (Clamped == ActiveLevelIndex)
	{
		return false;
	}

	ActiveLevelIndex = Clamped;
	ApplyActiveLevel();

	const FLLKLanternLightLevel Level = GetActiveLevel();
	UE_LOG(LogLLK, Log,
		TEXT("ULLKLanternLightComponent: level %s - reach %.0f studs, cone %.0f deg, ")
		TEXT("detectability %.2f."),
		*Level.Name.ToString(), Level.RadiusStuds, Level.ConeAngleDegrees, Level.Detectability);
	return true;
}

void ULLKLanternLightComponent::WatchLantern(ULLKLanternComponent* InLantern)
{
	if (InLantern == nullptr)
	{
		return;
	}

	if (ULLKLanternComponent* Previous = WatchedLantern.Get())
	{
		Previous->OnLanternStateChanged.RemoveDynamic(this, &ULLKLanternLightComponent::OnLanternStateChanged);
		Previous->OnLanternLevelChanged.RemoveDynamic(this, &ULLKLanternLightComponent::OnLanternLevelChanged);
	}

	WatchedLantern = InLantern;
	InLantern->OnLanternStateChanged.AddDynamic(this, &ULLKLanternLightComponent::OnLanternStateChanged);
	InLantern->OnLanternLevelChanged.AddDynamic(this, &ULLKLanternLightComponent::OnLanternLevelChanged);

	// Match the current state rather than waiting for the next change. A
	// lantern that replicated in as already-lit before this component existed
	// would otherwise stay dark until the keeper toggled it twice.
	ApplyVisibleState(InLantern->IsLanternOn());

	// The lantern owns the level. A resolved one is pushed down now, so a
	// late joiner's light matches what has already replicated; INDEX_NONE
	// leaves the data's default in place.
	if (InLantern->GetLevelIndex() != INDEX_NONE)
	{
		SetActiveLevelIndex(InLantern->GetLevelIndex());
	}
}

void ULLKLanternLightComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (ULLKLanternComponent* Watched = WatchedLantern.Get())
	{
		Watched->OnLanternStateChanged.RemoveDynamic(this, &ULLKLanternLightComponent::OnLanternStateChanged);
		Watched->OnLanternLevelChanged.RemoveDynamic(this, &ULLKLanternLightComponent::OnLanternLevelChanged);
	}
	WatchedLantern.Reset();

	Super::EndPlay(EndPlayReason);
}

void ULLKLanternLightComponent::OnLanternStateChanged(bool bIsOn, ELLKLanternChangeReason Reason)
{
	// The reason is ignored here on purpose: a lantern forced off by a
	// knockdown and one the keeper switched off look identical. If they should
	// ever differ - a dying flicker, say - that is M1.3's real art, not this.
	ApplyVisibleState(bIsOn);
}

void ULLKLanternLightComponent::OnLanternLevelChanged(int32 LevelIndex)
{
	SetActiveLevelIndex(LevelIndex);
}

void ULLKLanternLightComponent::ApplyVisibleState(bool bIsOn)
{
	SetVisibility(bIsOn);
}
