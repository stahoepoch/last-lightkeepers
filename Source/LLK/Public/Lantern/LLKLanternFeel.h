// How the lantern moves, and the one thing that must never move with it.
//
// Chris, 2026-10-29, having found the constraint before anybody made it feel
// good and behave wrong: *"The current ULLKLanternLightComponent is both the
// visible spotlight and the source used for storm/relic/enemy light-field
// positions. So a cosmetic sway cannot simply move that component locally: it
// would make the player see one light position while the server judges
// another."*
//
// He is exactly right, and the coupling is one line:
// `ULLKZonePressureSubsystem::GetLitLightSources` reads
// `Light->GetComponentLocation()`. That position feeds `LLKLightField`, which
// feeds the storm's accrual, `FindBrightestPosition` - which is what the
// Warden converges on - and relic legibility. Sway the component and all three
// start judging a position the keeper never occupied.
//
// **So the split is: one honest anchor, and all cosmetic motion downstream of
// it.** The anchor is derived, not stored: the capsule's location plus the
// authored eye height. Nothing cosmetic can reach it, because nothing cosmetic
// is upstream of it - not the sway, and not the landing dip, which is the same
// trap one component along. A dip applied to the camera would move a light
// parented to the camera, so the anchor is taken from the capsule instead and
// the camera is free to move as much as it likes.
//
// **Three guarantees, which are Chris's and are tested in
// `LLK.Lantern.Feel`:**
//
//   1. Camera look is immediate. No filter, no lag, no smoothing on input.
//      The lantern trails the look; the look never trails anything.
//   2. The visible lantern never crosses blocking geometry. The offset is
//      clamped against the free distance from the eye, so the cone can be
//      pressed back by a shelf but cannot be pushed through one.
//   3. Cosmetic sway cannot change storm, relic or enemy logic. Guaranteed by
//      construction rather than by care: the gameplay anchor is a function of
//      the capsule and an authored constant, and takes no sway state as input.
//
// **This file is pure.** Offsets in, offsets out, no `UWorld` and no
// component - the same division `LLKMapReadiness` uses, and for the same
// reason: the judgement is worth testing without a level, and the gathering is
// three lines that cannot be got wrong in an interesting way. The trace that
// produces `FreeDistanceCm` happens in the component; the decision about what
// to do with it happens here.

#pragma once

#include "CoreMinimal.h"
#include "LLKLanternFeel.generated.h"

/**
 * How much the visible lantern is allowed to lag, sway and kick.
 *
 * Authored rather than constant, and **not** in `data/lantern.json`: every
 * number in there is portable and shared with enemy logic, and none of these
 * is. A sway amplitude cannot be read by `tests/balance.test.mjs` against
 * anything, because it has no consequence to be balanced against - which is
 * the test for whether a number belongs in `data/`. These are Chris's to tune
 * by eye in the editor, which is what `EditAnywhere` is for.
 */
USTRUCT(BlueprintType)
struct FLLKLanternFeelRules
{
	GENERATED_BODY()

	/**
	 * How far behind the look the cone trails, as a fraction per second.
	 *
	 * Interpreted as an exponential approach, so it is frame-rate
	 * independent: at 0.85 the lantern closes 85% of the remaining angle each
	 * second. **Zero means no trail at all**, which is the honest way to
	 * switch this off - and 1 is not "instant", it is "all of it in a
	 * second", so values near 1 still read as a held object.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LLK|Feel", meta = (ClampMin = "0", ClampMax = "1"))
	float TrailPerSecond = 0.88f;

	/** The most the cone may ever lag the look, in degrees. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LLK|Feel", meta = (ClampMin = "0", ClampMax = "45"))
	float MaxTrailDegrees = 9.f;

	/**
	 * Sway amplitude at a walk, in centimetres.
	 *
	 * Small on purpose. The lantern is held, not swung: this is the evidence
	 * of a hand, not a pendulum. Row 64's restraint about pressures that are
	 * only leashes applies to feel too - a sway big enough to notice as an
	 * effect is a sway big enough to fight.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LLK|Feel", meta = (ClampMin = "0"))
	float WalkSwayCm = 2.4f;

	/** Sway amplitude at a sprint. Larger, because the arm is working harder. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LLK|Feel", meta = (ClampMin = "0"))
	float SprintSwayCm = 5.2f;

	/** Sway cycles per second at a walk. A footfall rhythm, not a wobble. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LLK|Feel", meta = (ClampMin = "0.1"))
	float SwayHertz = 1.6f;

	/** How far the lantern drops on the hardest landing, in centimetres. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LLK|Feel", meta = (ClampMin = "0"))
	float MaxLandingKickCm = 7.f;

	/**
	 * The impact speed that produces the full kick, in cm/s.
	 *
	 * The jump apex is 56cm, so a plain jump lands at roughly 330cm/s. Set
	 * above that, so stepping off a service ledge is felt and a standing jump
	 * is barely anything - the contrast the floor plan's two heights exist to
	 * teach (`LLKStoreFloorPlan.h`).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LLK|Feel", meta = (ClampMin = "1"))
	float FullKickImpactSpeed = 600.f;

	/** How quickly a landing kick recovers, as a fraction per second. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LLK|Feel", meta = (ClampMin = "0", ClampMax = "1"))
	float KickRecoveryPerSecond = 0.94f;

	/**
	 * The hard ceiling on total cosmetic offset, in centimetres.
	 *
	 * **The one number that is a safety rail rather than a taste.** Sway plus
	 * kick plus trail can compound, and a cone that can be thrown far enough
	 * reintroduces exactly the problem this file exists to prevent: the player
	 * seeing light somewhere the gameplay anchor is not. The anchor never
	 * moves, so this does not create a correctness bug - it creates a visible
	 * lie, which is worse to debug. Clamped, and a test asserts the clamp
	 * holds under absurd inputs.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LLK|Feel", meta = (ClampMin = "0", ClampMax = "40"))
	float MaxOffsetCm = 12.f;

	/**
	 * How far short of a wall the cone is held, in centimetres.
	 *
	 * The visible lantern is a light now and a mesh later (Chris: *"the
	 * eventual lantern mesh attaches to that same visual transform"*), so the
	 * clamp leaves room for an object rather than for a point.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LLK|Feel", meta = (ClampMin = "0"))
	float WallClearanceCm = 6.f;
};

/**
 * What the lantern's cosmetic transform is doing right now.
 *
 * Carried between frames and advanced by `AdvanceFeel`. Deliberately a plain
 * struct with no behaviour: it is the filter's memory, and a filter whose
 * memory can be inspected is a filter whose misbehaviour can be asserted.
 */
USTRUCT(BlueprintType)
struct FLLKLanternFeelState
{
	GENERATED_BODY()

	/** Offset from the honest anchor, in the keeper's local space, in cm. */
	UPROPERTY(BlueprintReadOnly, Category = "LLK|Feel")
	FVector OffsetCm = FVector::ZeroVector;

	/** How far the cone currently lags the look. */
	UPROPERTY(BlueprintReadOnly, Category = "LLK|Feel")
	FRotator TrailDegrees = FRotator::ZeroRotator;

	/** Current landing kick, in cm, recovering toward zero. */
	UPROPERTY(BlueprintReadOnly, Category = "LLK|Feel")
	float KickCm = 0.f;

	/** Sway phase in radians, advanced by speed rather than by time alone. */
	UPROPERTY(BlueprintReadOnly, Category = "LLK|Feel")
	float SwayPhase = 0.f;
};

/** What the filter is told each frame. */
USTRUCT(BlueprintType)
struct FLLKLanternFeelInput
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "LLK|Feel")
	float DeltaSeconds = 0.f;

	/**
	 * Where the keeper is looking, right now, unfiltered.
	 *
	 * **Read, never written.** Guarantee 1: the lantern trails the look and
	 * the look trails nothing. `AdvanceFeel` takes this by const reference and
	 * returns no rotation for the camera, so there is no signature through
	 * which input lag could be introduced.
	 */
	UPROPERTY(BlueprintReadWrite, Category = "LLK|Feel")
	FRotator Look = FRotator::ZeroRotator;

	/** Horizontal speed in cm/s. Drives sway amplitude and phase rate. */
	UPROPERTY(BlueprintReadWrite, Category = "LLK|Feel")
	float SpeedCm = 0.f;

	/** True while sprinting, which widens the sway rather than just speeding it. */
	UPROPERTY(BlueprintReadWrite, Category = "LLK|Feel")
	bool bSprinting = false;

	/**
	 * The keeper's authored walk speed in cm/s - the denominator `SpeedCm` is
	 * read as a fraction of.
	 *
	 * **An input rather than a constant, because it is gameplay data and this
	 * layer is pure.** It was `const float WalkSpeedCm = 448.f` inside
	 * `Advance()` until 2026-11-04, with a comment citing
	 * `data/lantern.json movement.walkSpeed` as its source - true when
	 * written, and false the moment the retune halved the walk to 224. The
	 * sway then ran at half phase rate AND half amplitude for a walking
	 * keeper, which presents as "the lantern stopped feeling like a carried
	 * object" and is not a symptom anyone would trace to a literal.
	 *
	 * Zero or negative means nobody supplied it. The sway then holds at full
	 * fraction rather than silently halving, so a missing wire reads as a
	 * lantern swaying while you stand still - wrong in a way you notice
	 * immediately, which is the point. Compare `ELLKVisibility::Unknown`:
	 * an unanswered question must not default to the plausible answer.
	 */
	UPROPERTY(BlueprintReadWrite, Category = "LLK|Feel")
	float ReferenceWalkSpeedCm = 0.f;

	/**
	 * Downward speed at the instant of landing, in cm/s. Zero on every other
	 * frame.
	 */
	UPROPERTY(BlueprintReadWrite, Category = "LLK|Feel")
	float LandingImpactSpeed = 0.f;

	/**
	 * How far the lantern's desired position can go before it hits something,
	 * measured from the eye, in cm. Negative means nobody traced.
	 *
	 * **Negative rather than zero for "unmeasured", because zero is a real
	 * answer** - a keeper pressed against a shelf genuinely has no room. The
	 * same distinction `ELLKVisibility::Unknown` draws, for the same reason:
	 * an unanswered question that defaults to the permissive answer is how
	 * the cone ends up inside a wall on the one machine where the trace
	 * failed.
	 */
	UPROPERTY(BlueprintReadWrite, Category = "LLK|Feel")
	float FreeDistanceCm = -1.f;
};

/**
 * The lantern's visual sputter: the bulb stuttering, not the light failing.
 *
 * **Cosmetic, and only cosmetic.** Chris, 2026-11-28: the lantern gets a
 * sputter that scales with low charge, and perception uses the smoothed
 * value, not the flicker. So this drives `SetIntensity` on the visible
 * spot and the core glow and nothing else. The gameplay field reads
 * `GetResolvedRules().Intensity`, the active level's reach and its
 * authored detectability - none of which this touches - and
 * `tests/light-authority.test.mjs` asserts that.
 *
 * **Charge is infinite today** (`charge.secondsOfLightPerFullCharge: 0`,
 * Chris's call 2026-10-20), so the sputter runs at its full-charge depth:
 * a faint, slow breathing rather than a stutter. The low-charge depth is
 * wired and dormant until a charge model exists.
 */
USTRUCT(BlueprintType)
struct FLLKLanternSputterRules
{
	GENERATED_BODY()

	/**
	 * Fraction of intensity a full lantern's flicker may remove.
	 *
	 * **0.04 -> 0.14 on 2026-12-01.** Four per cent is below what a person
	 * can see. The noise underneath was already good - two octaves of Perlin,
	 * so it wanders instead of strobing - and all of it was being spent
	 * moving a light by a twenty-fifth of a stop, which is to say the lantern
	 * held perfectly steady and read as a texture rather than a flame.
	 *
	 * Fourteen per cent is about a fifth of a stop at the bottom of the dip.
	 * It is visible on the floor, it makes the cage shadows breathe, and it
	 * is still nowhere near the failing-bulb stutter `DepthAtEmpty` is for.
	 *
	 * Cosmetic in the strongest sense this project has: `TickSputter` scales
	 * the component's visible intensity and never `ResolvedRules`, and it is
	 * `ResolvedRules` that `GetLitLightSources` reports. The flicker cannot
	 * reach relic legibility, the Warden or a Sweeper.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LLK|Sputter", meta = (ClampMin = "0", ClampMax = "1"))
	float DepthAtFullCharge = 0.14f;

	/** Fraction an empty lantern's may remove. Reads as a failing bulb. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LLK|Sputter", meta = (ClampMin = "0", ClampMax = "1"))
	float DepthAtEmpty = 0.6f;

	/** Below this charge the sputter starts deepening; above it, full-charge depth. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LLK|Sputter", meta = (ClampMin = "0", ClampMax = "1"))
	float LowChargeThreshold = 0.25f;

	/** How fast the noise moves. Low, so a full lantern breathes rather than buzzes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LLK|Sputter", meta = (ClampMin = "0"))
	float Hertz = 2.3f;

	/**
	 * How far toward ember the flame falls at the bottom of its dip.
	 *
	 * **A flame that dips gets redder, and this lantern's did not.** 2026-12-01.
	 * The sputter moved one number - intensity - so the lamp read as a bulb on
	 * a failing dimmer: the same colour, less of it. A real flame guttering is
	 * a flame getting COLDER, and a colder flame is a redder one; that colour
	 * shift is most of what makes an open flame legible as an open flame at a
	 * distance where you cannot see it move.
	 *
	 * Zero means the colour holds still, which is what it did before. At 0.35
	 * the deepest dip of a full lantern takes the authored (1, 0.82, 0.56) to
	 * about (1, 0.65, 0.36) - a third of the way to ember, and arrived at by
	 * the same route as the depth above: anything smaller was not visible in a
	 * still.
	 *
	 * Cosmetic by the same contract as the depth. `ResolvedRules.WarmColor` is
	 * never written, and `WarmColor` is what the data, the tests and anything
	 * reading the lantern's declared colour see.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LLK|Sputter", meta = (ClampMin = "0", ClampMax = "1"))
	float CoolingAtFullDip = 0.35f;

	/**
	 * How far the flame's tip may lean from upright, in degrees.
	 *
	 * **A flame moves, and this one did not.** 2026-12-01, the second pass.
	 * The lamp got a hot core and a colour that cools as it dips, and both are
	 * visible in a still - which is exactly the trap: in MOTION it was still
	 * four rigid cones changing brightness together, which is a bulb behind
	 * orange glass. Shape is most of how a flame is recognised. A candle in
	 * the dark is identifiable from across a room with no colour information
	 * at all, purely from the way the tongue moves.
	 *
	 * **Four and a half degrees, after seven came back as two flames.** The
	 * tongues are nested cones a centimetre or so apart in radius, so a lean
	 * that moves each tip half a centimetre moves ADJACENT tips a centimetre
	 * apart when their phases disagree - and a still at that moment shows two
	 * separate triangles side by side, which is unmistakably two flames. The
	 * phases in the part table were pulled together at the same time, from
	 * 1.4 apart to about 0.6, so the tongues now bend as one body with the
	 * inner ones lagging. That lag is what a flame does; opposed leans are
	 * what nothing does.
	 *
	 * What sells it is not the amplitude. It is that the cones lean by
	 * different amounts at the same moment, so the silhouette changes rather
	 * than the whole flame tipping like a mast.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LLK|Sputter", meta = (ClampMin = "0", ClampMax = "30"))
	float FlameSwayDegrees = 4.5f;

	/**
	 * How much of its height the flame may gain or lose as it breathes.
	 *
	 * Width follows height the way a flame's does: a tongue that stretches
	 * also thins. `FlameSway` makes that exact rather than approximate - the
	 * width is the inverse square root of the height scale, which holds the
	 * cone's volume constant - so the flame never reads as a shape being
	 * scaled, which is what a uniform pulse looks like.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LLK|Sputter", meta = (ClampMin = "0", ClampMax = "0.9"))
	float FlameStretch = 0.18f;

	/**
	 * How fast the flame's SHAPE moves, in cycles per second.
	 *
	 * Deliberately faster than `Hertz`, which is the brightness. A flame's
	 * light breathes slowly - that is a whole body of burning gas changing
	 * output - while its tongue flickers several times a second. Driving both
	 * from one rate is what makes a flicker effect read as an effect: every
	 * channel moving on the same clock is a tell nobody can name and everybody
	 * notices.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LLK|Sputter", meta = (ClampMin = "0"))
	float FlameHertz = 1.9f;
};

namespace LLKLanternFeel
{
	/**
	 * A keeper's eye, 152cm above the floor.
	 *
	 * The capsule's origin sits at its half-height of 88cm and the camera is
	 * authored 64cm above that (`LLKCharacter.cpp`:
	 * `SetRelativeLocation(FVector(0, 0, 64))`). An actor's location for a
	 * character IS that capsule origin, so adding this to
	 * `GetActorLocation()` lands on the eye.
	 *
	 * **The single authority, because it was briefly two.**
	 * `LLKMapReadiness` needed it for its sightline sweep and declared its
	 * own 152; this file needs it for the gameplay light anchor. Two copies
	 * of a number derived from two engine defaults is two copies that stop
	 * agreeing the day a capsule changes, and the one that would be noticed
	 * last is the one that decides what enemies hunt. So it lives here, next
	 * to the thing most likely to break it, and
	 * `tests/map-readiness.test.mjs` asserts that nobody re-declares it.
	 */
	/**
	 * The keeper's body, and the one place it is authored.
	 *
	 * **He is a boy.** `DECISIONS.md` row 89: *"one player, one lantern, and
	 * the boy is alone."* Until 2026-11-15 the capsule was Unreal's default
	 * 88cm half-height with the camera 64 above it - a 176cm adult - which
	 * Chris found by standing in the children's department: *"if you put
	 * yourself at the height of the counters and the clothes racks, the
	 * person towers over it."* He was right, and the furniture was not the
	 * problem. Every garment rack in that department is 145-166cm and the
	 * adult eye was 152, so he looked straight out over the tops of all of
	 * them and nothing on the floor was a wall.
	 *
	 * **The capsule is one scale factor applied to those old defaults**,
	 * so the proportions that worked are preserved and only the size moves.
	 * `KeeperHeightCm` is the single number to change; the rest follow, and
	 * the eye is COMPUTED rather than re-authored, because the header below
	 * used to warn that two copies of it "stop agreeing the day a capsule
	 * changes" - and the capsule has now changed.
	 *
	 * **The eye is a ratio of stature, not a scaled adult camera.** Chris,
	 * 2026-11-28: the keeper is a true nine-year-old, 134 cm, eye about 124.
	 * Scaling the adult camera put the eye at 86% of stature; a child's is
	 * about 93%, so `KeeperEyeFractionOfStature` sets the eye and the camera
	 * offset is what it leaves above the capsule centre. Standing: half
	 * height 67.0, camera +57.6, eye 124.6. Crouched: half height 30.5,
	 * camera +26.2, eye 56.6.
	 */
	LLK_API extern const float KeeperScale;
	LLK_API extern const float KeeperHeightCm;
	LLK_API extern const float KeeperCapsuleHalfHeightCm;
	LLK_API extern const float KeeperCapsuleRadiusCm;
	LLK_API extern const float KeeperCrouchedHalfHeightCm;
	LLK_API extern const float KeeperEyeFractionOfStature;
	LLK_API extern const float KeeperCameraRelativeZCm;
	LLK_API extern const float KeeperCrouchedCameraRelativeZCm;

	LLK_API extern const float KeeperEyeHeightCm;

	/**
	 * The honest gameplay position of a keeper's light.
	 *
	 * **Guarantee 3, by construction.** A function of the capsule's location
	 * and an authored eye height, and of nothing else - it takes no feel
	 * state, no camera, and no sway, so there is no argument through which a
	 * cosmetic value could reach it. `GetLitLightSources` reads this, so the
	 * storm, the light field, the Warden's convergence and relic legibility
	 * all judge the position the keeper actually occupies.
	 *
	 * Deliberately NOT the camera's location. The camera is where the landing
	 * dip and the view feel live, and a light parented to it would inherit
	 * every one of them - which is the same bug as the sway, one component
	 * along and harder to see.
	 */
	LLK_API FVector GameplayLightPosition(const FVector& CapsuleLocation, float EyeHeightCm);

	/**
	 * Where the keeper is actually looking from, in world space.
	 *
	 * **Why this exists, measured on 2026-11-15.** Three call sites had
	 * written `GameplayLightPosition(GetActorLocation(), KeeperEyeHeightCm)`,
	 * which double-counts the capsule. `GetActorLocation` on a character is
	 * the capsule's CENTRE - already `KeeperCapsuleHalfHeightCm` off the
	 * floor - while `KeeperEyeHeightCm` is measured from the FEET. Adding
	 * them puts the eye at 197.7 cm for a 145 cm boy: 72.5 cm above the top
	 * of his own head, and 72.5 cm above the camera the character actually
	 * builds.
	 *
	 * It was not a rounding error. The lantern pickup's interaction point in
	 * the opening sits 9 cm off the tile, so the vertical gap alone came to
	 * 189 cm against a 150 cm reach - the pickup could not be resolved from
	 * anywhere in the building, standing, crouched or on top of the counter.
	 *
	 * So: the camera's authored relative height, added to the capsule, and
	 * nothing else. Crouched, pass `bCrouched`: the capsule's centre moves
	 * AND the camera offset shrinks. It reads the authored
	 * CONSTANT rather than the camera component's world transform, so no
	 * sway, dip or feel value can reach a gameplay decision through it -
	 * the same reason `GameplayLightPosition` refuses the camera.
	 *
	 * Measured from the floor this returns exactly `KeeperEyeHeightCm`, and
	 * `LLK.Lantern.Feel` asserts that, which is what makes the two
	 * constants' relationship a thing that cannot drift again.
	 *
	 * `bCrouched` (2026-11-28): a crouched capsule's centre is lower AND its
	 * camera offset is smaller, because the character now moves its camera
	 * to `KeeperCrouchedCameraRelativeZCm` while crouched. Callers that know
	 * the keeper is crouched pass it; the default is the standing eye, which
	 * is what every caller assumed before.
	 */
	LLK_API FVector KeeperEyeWorldPosition(const FVector& CapsuleLocation, bool bCrouched = false);

	/**
	 * The sputter's multiplier on the VISIBLE intensity, in (0, 1].
	 *
	 * Pure: time, charge and rules in, a scale out. Never below
	 * `1 - DepthAtEmpty`, never above 1, finite for any input. Cosmetic by
	 * contract - see `FLLKLanternSputterRules`.
	 */
	LLK_API float SputterScale(float TimeSeconds, float ChargeFraction, const FLLKLanternSputterRules& Rules);

	/**
	 * The depth `SputterScale` is working with at this charge, in [0, 1].
	 *
	 * Exposed because the colour shift has to know how deep THIS dip could
	 * have gone to know how deep it actually went. Deriving it a second time
	 * beside the caller would be two copies of the charge ramp, and the day
	 * one moved the flame would change colour on a schedule of its own.
	 */
	LLK_API float SputterDepth(float ChargeFraction, const FLLKLanternSputterRules& Rules);

	/**
	 * The flame's colour at this point in its dip: warm at the top, ember at
	 * the bottom.
	 *
	 * Pure, and cosmetic by contract - see `CoolingAtFullDip`. `Depth` is
	 * `SputterDepth` for the same frame; a depth of zero returns `Warm`
	 * untouched rather than dividing by it.
	 */
	LLK_API FLinearColor CooledFlameColor(
		const FLinearColor& Warm, float SputterScaleThisFrame, float Depth,
		const FLLKLanternSputterRules& Rules);

	/**
	 * How far into this frame's dip the sputter is, in [0, 1].
	 *
	 * Zero at the top of the breath, one at the floor of a dip as deep as
	 * this charge allows. Exposed because two things now want it - the colour
	 * cooling and the flame's sway, which thrashes hardest while the flame is
	 * guttering - and a second derivation beside either caller is a second
	 * copy of the ramp that would start disagreeing.
	 */
	LLK_API float DipFraction(float SputterScaleThisFrame, float Depth);

	/** What one tongue of the flame is doing this frame. */
	struct FLLKFlameSway
	{
		/** Multiplier on the part's authored height. Around 1. */
		float HeightScale = 1.f;
		/** Multiplier on its authored width; holds the cone's volume. */
		float WidthScale = 1.f;
		/** Lean toward the keeper and away, in degrees. */
		float PitchDegrees = 0.f;
		/** Lean across him, in degrees. */
		float RollDegrees = 0.f;
	};

	/**
	 * The flame's shape this frame: a tongue that leans and breathes.
	 *
	 * Pure - time, the frame's sputter, its depth, a per-part phase and the
	 * rules in; a transform out. `PhaseOffset` is what makes four nested
	 * cones a flame rather than a telescope: give each one a different offset
	 * and they lean out of step, so the silhouette changes shape instead of
	 * tipping as a unit.
	 *
	 * Cosmetic by the same contract as the depth and the colour. It moves
	 * static meshes attached to the lantern bob, and nothing that reads a
	 * light position, a reach or a detectability can see it.
	 */
	LLK_API FLLKFlameSway FlameSway(
		float TimeSeconds, float SputterScaleThisFrame, float Depth, float PhaseOffset,
		const FLLKLanternSputterRules& Rules);

	/**
	 * Advances the cosmetic filter by one frame.
	 *
	 * Pure: state and input in, new state out. Every output is bounded by
	 * `Rules.MaxOffsetCm`, including under inputs no frame would produce - a
	 * negative delta, a NaN speed, an absurd impact - because a feel filter
	 * that can be made to explode by a hitch is a feel filter that will be.
	 */
	LLK_API FLLKLanternFeelState AdvanceFeel(
		const FLLKLanternFeelState& State,
		const FLLKLanternFeelInput& Input,
		const FLLKLanternFeelRules& Rules);

	/**
	 * The offset the cone may actually take, given what the trace found.
	 *
	 * **Guarantee 2.** With a measured free distance the offset is shortened
	 * to stop `WallClearanceCm` short of whatever is there; with none
	 * measured (`FreeDistanceCm` negative) the offset collapses to zero,
	 * which puts the visible cone exactly on the honest anchor. That is the
	 * conservative direction: an unmeasured frame shows the player the truth
	 * rather than a guess.
	 */
	LLK_API FVector ClampedOffset(
		const FVector& DesiredOffsetCm, float FreeDistanceCm, const FLLKLanternFeelRules& Rules);
}
