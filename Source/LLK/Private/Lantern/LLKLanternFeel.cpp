#include "Lantern/LLKLanternFeel.h"

namespace LLKLanternFeel
{
	// The adult the keeper used to be, kept as the reference the capsule is
	// scaled from rather than deleted: capsule 88 half-height, 34 radius,
	// crouched 40, camera +64, eye 152. Those were Unreal's defaults plus one
	// authored camera offset, and every cover fixture on the children's floor
	// was measured against them.
	//
	// **134 cm is a true nine-year-old** - Chris's call, 2026-11-28, which
	// locks DECISIONS row 90. One number; everything else follows.
	const float KeeperHeightCm = 134.f;
	const float KeeperScale = KeeperHeightCm / 176.f;

	// The body is still the adult capsule scaled, so the proportions that
	// worked for cover and crouch are kept and only the size moves.
	const float KeeperCapsuleHalfHeightCm = 88.f * KeeperScale;
	const float KeeperCapsuleRadiusCm = 34.f * KeeperScale;
	const float KeeperCrouchedHalfHeightCm = 40.f * KeeperScale;

	// **The eye is NOT scaled from the adult camera, and that was the bug.**
	// Scaling the adult's +64 put the eye at (88 + 64) / 176 = 86.4% of
	// stature - a figure with a forehead a fifth of his height. A child's
	// eye sits at about 0.93 of stature
	// (`docs/FINDINGS-AT-NINE-YOU-CANNOT-SEE-OVER-THE-RACKS.md`), so the
	// 145 cm keeper's real eye was 135, not 125, and a 134 cm keeper's is
	// 124.6. Chris, 2026-11-28: fix the formula, not just the height.
	const float KeeperEyeFractionOfStature = 0.93f;

	// The camera is what the eye ratio leaves after the capsule: the eye
	// from the feet, less the half-height the capsule centre already sits
	// at. Derived, so the eye below and the camera the character builds are
	// the same number by construction.
	const float KeeperCameraRelativeZCm =
		KeeperHeightCm * KeeperEyeFractionOfStature - KeeperCapsuleHalfHeightCm;

	// Crouched, the same ratio applied to the crouched capsule. Before
	// 2026-11-28 the camera kept its standing offset when the capsule
	// shrank, which put a crouched keeper's eye 20 cm above the top of his
	// own crouched capsule - he could see over cover that hid his body.
	const float KeeperCrouchedCameraRelativeZCm =
		2.f * KeeperCrouchedHalfHeightCm * KeeperEyeFractionOfStature
		- KeeperCrouchedHalfHeightCm;

	// DERIVED, not authored. The old comment on this constant warned that two
	// copies of it "stop agreeing the day a capsule changes, and the one that
	// would be noticed last is the one that decides what enemies hunt." The
	// capsule has now changed twice, so the warning is answered by
	// construction: there is no literal here at all.
	const float KeeperEyeHeightCm =
		KeeperCapsuleHalfHeightCm + KeeperCameraRelativeZCm;

	namespace
	{
		/** A finite number, or the fallback. Hitches and NaNs arrive eventually. */
		float Finite(float Value, float Fallback = 0.f)
		{
			return FMath::IsFinite(Value) ? Value : Fallback;
		}

		/**
		 * Frame-rate independent exponential approach.
		 *
		 * `PerSecond` is the fraction of the remaining distance closed in one
		 * second, so 0.88 means 88% per second at any frame rate. Written out
		 * rather than lerped by `Delta * Rate`, which is the version that
		 * behaves differently at 30 and 144fps and is the reason feel tuned on
		 * one machine stops feeling the same on another.
		 */
		float ApproachAlpha(float PerSecond, float DeltaSeconds)
		{
			const float Clamped = FMath::Clamp(Finite(PerSecond), 0.f, 1.f);
			if (Clamped <= 0.f || DeltaSeconds <= 0.f)
			{
				return 0.f;
			}
			if (Clamped >= 1.f)
			{
				// "All of it in a second" is still a rate, and at a 2-second
				// frame it must not overshoot into instability.
				return FMath::Min(1.f, DeltaSeconds);
			}
			return 1.f - FMath::Pow(1.f - Clamped, DeltaSeconds);
		}
	}

	FVector GameplayLightPosition(const FVector& CapsuleLocation, float EyeHeightCm)
	{
		// Two inputs, both honest, neither cosmetic. This is the whole of
		// guarantee 3 and it is deliberately this boring: there is no
		// parameter here that a sway could be passed through.
		return CapsuleLocation + FVector(0.f, 0.f, Finite(EyeHeightCm));
	}

	FVector KeeperEyeWorldPosition(const FVector& CapsuleLocation, bool bCrouched)
	{
		if (bCrouched)
		{
			// The crouched capsule's centre with the crouched camera's
			// offset - the pair the character actually builds when crouched.
			return CapsuleLocation
				+ FVector(0.f, 0.f, Finite(KeeperCrouchedCameraRelativeZCm));
		}

		// The camera's authored offset from the capsule centre - NOT
		// KeeperEyeHeightCm, which is measured from the feet and would add
		// the half-height a second time. The header carries the measurement
		// that found this.
		return CapsuleLocation
			+ FVector(0.f, 0.f, Finite(KeeperCameraRelativeZCm));
	}

	float SputterDepth(float ChargeFraction, const FLLKLanternSputterRules& Rules)
	{
		const float Full = FMath::Clamp(Finite(Rules.DepthAtFullCharge), 0.f, 1.f);
		const float Empty = FMath::Clamp(Finite(Rules.DepthAtEmpty), 0.f, 1.f);
		const float Threshold = FMath::Clamp(Finite(Rules.LowChargeThreshold), 0.f, 1.f);
		const float Charge = FMath::Clamp(Finite(ChargeFraction, 1.f), 0.f, 1.f);

		// Full-charge depth above the threshold, deepening linearly to the
		// empty depth below it. A threshold of 0 means "never deepens".
		const float Low = Threshold > KINDA_SMALL_NUMBER
			? FMath::Clamp(1.f - Charge / Threshold, 0.f, 1.f)
			: 0.f;
		return FMath::Lerp(Full, FMath::Max(Full, Empty), Low);
	}

	// How far into its own available dip this frame actually is. Measured
	// against the depth in play rather than against 1, because a full lantern
	// only ever dips a seventh of the way to black, and anything scaled by
	// that fraction of black would never arrive.
	float DipFraction(float SputterScaleThisFrame, float Depth)
	{
		const float Safe = FMath::Clamp(Finite(Depth), 0.f, 1.f);
		if (Safe <= KINDA_SMALL_NUMBER)
		{
			return 0.f;
		}
		return FMath::Clamp(
			(1.f - FMath::Clamp(Finite(SputterScaleThisFrame, 1.f), 0.f, 1.f)) / Safe, 0.f, 1.f);
	}

	FLLKFlameSway FlameSway(
		float TimeSeconds, float SputterScaleThisFrame, float Depth, float PhaseOffset,
		const FLLKLanternSputterRules& Rules)
	{
		FLLKFlameSway Out;

		const float Lean = FMath::Clamp(Finite(Rules.FlameSwayDegrees), 0.f, 30.f);
		const float Stretch = FMath::Clamp(Finite(Rules.FlameStretch), 0.f, 0.9f);
		if (Lean <= KINDA_SMALL_NUMBER && Stretch <= KINDA_SMALL_NUMBER)
		{
			return Out;
		}

		// **A guttering flame thrashes.** The dip is already carrying the
		// brightness and the colour; letting it carry the motion too is what
		// makes the three read as one event instead of three effects. Half
		// again at the floor of the dip - enough to see, not enough to make a
		// steady flame look calm by comparison.
		const float Gust = 1.f + 0.5f * DipFraction(SputterScaleThisFrame, Depth);

		// Three incommensurate rates off one clock. Perlin rather than sine
		// because a sine's turning points are evenly spaced and the eye finds
		// that rhythm within about two seconds; and 1.0 / 1.43 / 2.17 rather
		// than 1 / 2 / 3 because harmonics re-synchronise and a flame that
		// returns to the same pose on a beat is a flame on a loop.
		const float T = Finite(TimeSeconds) * FMath::Max(0.f, Finite(Rules.FlameHertz))
			+ Finite(PhaseOffset);

		Out.PitchDegrees = Lean * Gust * FMath::PerlinNoise1D(T);
		Out.RollDegrees = Lean * Gust * FMath::PerlinNoise1D(T * 1.43f + 37.f);

		// Height around 1, and the width that holds the cone's volume: a
		// tongue that stretches thins. 1/sqrt is exact for a cone scaled
		// equally in both horizontal axes, so this is not an approximation of
		// the look - it IS constant volume, which is why it reads as burning
		// gas rather than as a mesh being scaled.
		Out.HeightScale = FMath::Max(
			0.05f, 1.f + Stretch * Gust * FMath::PerlinNoise1D(T * 2.17f + 71.f));
		Out.WidthScale = FMath::InvSqrt(Out.HeightScale);

		return Out;
	}

	FLinearColor CooledFlameColor(
		const FLinearColor& Warm, float SputterScaleThisFrame, float Depth,
		const FLLKLanternSputterRules& Rules)
	{
		const float Safe = FMath::Clamp(Finite(Depth), 0.f, 1.f);
		const float Cooling = FMath::Clamp(Finite(Rules.CoolingAtFullDip), 0.f, 1.f);
		if (Safe <= KINDA_SMALL_NUMBER || Cooling <= KINDA_SMALL_NUMBER)
		{
			return Warm;
		}

		const float Cool = Cooling * DipFraction(SputterScaleThisFrame, Safe);

		// Red is what survives a cooling flame; blue goes first and green
		// follows it at about half the rate. Not a physical black-body curve -
		// the authored colour is not on one, and bending it onto one would
		// throw away the colour Chris picked. This moves it along the line it
		// is already on, toward ember.
		return FLinearColor(
			Warm.R,
			Warm.G * (1.f - 0.6f * Cool),
			Warm.B * (1.f - Cool),
			Warm.A);
	}

	float SputterScale(float TimeSeconds, float ChargeFraction, const FLLKLanternSputterRules& Rules)
	{
		const float Full = FMath::Clamp(Finite(Rules.DepthAtFullCharge), 0.f, 1.f);
		const float Empty = FMath::Clamp(Finite(Rules.DepthAtEmpty), 0.f, 1.f);
		const float Depth = SputterDepth(ChargeFraction, Rules);

		// Two octaves of 1-D Perlin, so a low lantern stutters irregularly
		// instead of strobing at one frequency. PerlinNoise1D is roughly
		// -1..1; mapped to 0..1 and clamped because "roughly" is not a bound.
		const float T = Finite(TimeSeconds) * FMath::Max(0.f, Finite(Rules.Hertz));
		const float Noise = 0.65f * FMath::PerlinNoise1D(T) + 0.35f * FMath::PerlinNoise1D(T * 3.7f + 11.f);
		const float Dip = FMath::Clamp(0.5f + 0.5f * Noise, 0.f, 1.f);

		return FMath::Clamp(1.f - Depth * Dip, 1.f - FMath::Max(Full, Empty), 1.f);
	}

	FVector ClampedOffset(
		const FVector& DesiredOffsetCm, float FreeDistanceCm, const FLLKLanternFeelRules& Rules)
	{
		const float Ceiling = FMath::Max(0.f, Finite(Rules.MaxOffsetCm));

		FVector Desired(
			Finite(DesiredOffsetCm.X), Finite(DesiredOffsetCm.Y), Finite(DesiredOffsetCm.Z));

		// The hard rail first, so everything below works on a bounded vector.
		if (Desired.SizeSquared() > Ceiling * Ceiling)
		{
			Desired = Desired.GetSafeNormal() * Ceiling;
		}

		if (FreeDistanceCm < 0.f)
		{
			// Nobody traced. Collapse to the anchor rather than trusting the
			// offset: an unmeasured frame shows the player the truth instead
			// of a guess, which is the same direction ELLKVisibility::Unknown
			// resolves in and for the same reason.
			return FVector::ZeroVector;
		}

		const float Clearance = FMath::Max(0.f, Finite(Rules.WallClearanceCm));
		const float Allowed = FMath::Max(0.f, Finite(FreeDistanceCm) - Clearance);
		const float Length = Desired.Size();

		if (Length <= Allowed || Length <= KINDA_SMALL_NUMBER)
		{
			return Desired;
		}

		// Shortened along its own direction rather than stopped dead, so a
		// cone pressed against a shelf eases back instead of snapping to the
		// anchor. The direction is what the player reads as a held object.
		return Desired.GetSafeNormal() * Allowed;
	}

	FLLKLanternFeelState AdvanceFeel(
		const FLLKLanternFeelState& State,
		const FLLKLanternFeelInput& Input,
		const FLLKLanternFeelRules& Rules)
	{
		FLLKLanternFeelState Next = State;

		const float Delta = FMath::Max(0.f, Finite(Input.DeltaSeconds));
		if (Delta <= 0.f)
		{
			// A zero or negative frame advances nothing. It still runs the
			// clamp below, so a state that arrived out of bounds comes back
			// in bounds rather than being preserved.
			Next.OffsetCm = ClampedOffset(State.OffsetCm, Input.FreeDistanceCm, Rules);
			return Next;
		}

		const float Speed = FMath::Max(0.f, Finite(Input.SpeedCm));

		// ---- the trail: the cone lags the look ---------------------------
		//
		// Computed as a lag ANGLE rather than as a remembered rotation, so
		// nothing here can be mistaken for the look itself. Guarantee 1 is in
		// the signature - Input.Look is const and no rotation is returned for
		// the camera - and this keeps it true in the body as well.
		const float TrailAlpha = ApproachAlpha(Rules.TrailPerSecond, Delta);
		const float MaxTrail = FMath::Max(0.f, Finite(Rules.MaxTrailDegrees));

		const FRotator LookDelta = (Input.Look - State.TrailDegrees).GetNormalized();
		FRotator Trail = State.TrailDegrees + LookDelta * TrailAlpha;

		// Expressed and clamped relative to the live look, so the cone can
		// never be further behind than MaxTrailDegrees however long the frame.
		FRotator Lag = (Input.Look - Trail).GetNormalized();
		Lag.Pitch = FMath::Clamp(Lag.Pitch, -MaxTrail, MaxTrail);
		Lag.Yaw = FMath::Clamp(Lag.Yaw, -MaxTrail, MaxTrail);
		Lag.Roll = FMath::Clamp(Lag.Roll, -MaxTrail, MaxTrail);
		Next.TrailDegrees = (Input.Look - Lag).GetNormalized();

		// ---- the sway: evidence of a hand --------------------------------
		//
		// Phase advances with distance travelled rather than with time, so a
		// standing keeper's lantern is still and a walking keeper's keeps step
		// with their feet. A time-driven sway on a stationary player is the
		// thing that reads as a wobbling camera rather than as a body.
		const float Hertz = FMath::Max(0.1f, Finite(Rules.SwayHertz, 1.6f));
		// The denominator is an INPUT, not a literal. See
		// `FLLKLanternFeelInput::ReferenceWalkSpeedCm` for why: the literal
		// that used to live here was the authored walk speed, and it stopped
		// being so without anything noticing.
		const float WalkSpeedCm = Input.ReferenceWalkSpeedCm;
		const float SpeedFraction = WalkSpeedCm > 0.f
			? FMath::Clamp(Speed / WalkSpeedCm, 0.f, 2.f)
			: 1.f;
		Next.SwayPhase = FMath::Fmod(
			State.SwayPhase + Delta * Hertz * SpeedFraction * 2.f * PI, 2.f * PI);

		const float Amplitude = FMath::Max(0.f,
			Finite(Input.bSprinting ? Rules.SprintSwayCm : Rules.WalkSwayCm))
			* FMath::Min(1.f, SpeedFraction);

		// A figure-of-eight: horizontal at the sway rate, vertical at twice
		// it, which is what a carried object does because the body rises once
		// per step and shifts side to side once per pair of steps.
		const FVector Sway(
			0.f,
			FMath::Sin(Next.SwayPhase) * Amplitude,
			FMath::Sin(Next.SwayPhase * 2.f) * Amplitude * 0.5f);

		// ---- the landing kick -------------------------------------------
		const float Impact = FMath::Max(0.f, Finite(Input.LandingImpactSpeed));
		if (Impact > 0.f)
		{
			const float FullAt = FMath::Max(1.f, Finite(Rules.FullKickImpactSpeed, 600.f));
			const float Kick = FMath::Min(1.f, Impact / FullAt)
				* FMath::Max(0.f, Finite(Rules.MaxLandingKickCm));

			// The hardest of the recent impacts wins rather than the sum, so a
			// stair descent does not accumulate into a dive.
			Next.KickCm = FMath::Max(Next.KickCm, Kick);
		}

		Next.KickCm *= 1.f - ApproachAlpha(Rules.KickRecoveryPerSecond, Delta);
		if (Next.KickCm < 0.01f)
		{
			Next.KickCm = 0.f;
		}

		// ---- and the one bounded result ---------------------------------
		const FVector Desired = Sway - FVector(0.f, 0.f, Next.KickCm);
		Next.OffsetCm = ClampedOffset(Desired, Input.FreeDistanceCm, Rules);
		return Next;
	}
}
