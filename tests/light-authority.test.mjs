// One position decides what the game does about light. This guards which one.
//
// Chris, 2026-10-29, finding the constraint before it shipped: the lantern
// light component is both the visible cone and the position
// `ULLKZonePressureSubsystem::GetLitLightSources` reports into
// `LLKLightField`. That position decides storm accrual, relic legibility, and
// what the Warden converges on - so once the cone sways for feel, reading the
// component's transform means the player sees one light position while the
// server judges another.
//
// `LLK.Lantern.Feel` asserts that `GameplayLightPosition` is pure: no feel
// state can reach it. **That is not enough, and this file exists because of
// the gap.** A pure anchor nobody calls is worth nothing: changing one line in
// the storm subsystem back to `GetComponentLocation()` would pass all 25
// in-engine tests, because no test asserts which position the subsystem
// actually asks for. This does.
//
// Same technique as the threshold-effect guard in `escalation.test.mjs`, and
// for the same reason: the regression is one word in one line, and the thing
// that would catch it is a grep rather than a behaviour.
//
//   node tests/light-authority.test.mjs

import { readFileSync, readdirSync } from "node:fs";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";

const root = join(dirname(fileURLToPath(import.meta.url)), "..");
const read = (...p) => readFileSync(join(root, ...p), "utf8");

let failures = 0;
let checks = 0;
const check = (name, condition, detail) => {
  checks += 1;
  if (condition) console.log(`  ok   ${name}`);
  else {
    failures += 1;
    console.log(`  FAIL ${name}${detail ? ` — ${detail}` : ""}`);
  }
};

const storm = read("Source", "LLK", "Private", "Storm", "LLKZonePressureSubsystem.cpp");
const feelHeader = read("Source", "LLK", "Public", "Lantern", "LLKLanternFeel.h");
const feelImpl = read("Source", "LLK", "Private", "Lantern", "LLKLanternFeel.cpp");
const lightImpl = read("Source", "LLK", "Private", "Lantern", "LLKLanternLightComponent.cpp");
const interactor = read("Source", "LLK", "Private", "Loot", "LLKInteractorComponent.cpp");

// ---- 1. the storm asks for the honest anchor ---------------------------
check(
  "GetLitLightSources reads the gameplay anchor",
  storm.includes("Light->GetGameplayLightLocation()"),
  "this is the position the light field, the Warden and relic legibility all judge",
);
check(
  "and does NOT read the component's own transform",
  !storm.includes("Light->GetComponentLocation()"),
  "the component's transform is the cosmetic one; reading it here is the bug this file exists for",
);

// ---- 2. nobody else reads the cone's transform as a position ----------
//
// The one legitimate use is the owner-null fallback inside the light
// component itself, which is documented there as the case that should never
// be reached in a running game.
const sourceFiles = [];
const walk = (dir) => {
  for (const entry of readdirSync(dir, { withFileTypes: true })) {
    const p = join(dir, entry.name);
    if (entry.isDirectory()) walk(p);
    else if (/\.(cpp|h)$/.test(entry.name)) {
      sourceFiles.push({ rel: p.slice(root.length + 1).replace(/\\/g, "/"), src: readFileSync(p, "utf8") });
    }
  }
};
walk(join(root, "Source", "LLK"));

const allowed = new Set([
  "Source/LLK/Private/Lantern/LLKLanternLightComponent.cpp",
]);

// Comments stripped first. The headers in this project explain the bug they
// are avoiding by quoting the bad line, and a guard that cannot tell prose
// from code reports the explanation as the offence.
const stripComments = (src) =>
  src.replace(/\/\*[\s\S]*?\*\//g, "").replace(/\/\/.*/g, "");

for (const { rel, src } of sourceFiles) {
  if (allowed.has(rel) || rel.includes("/Tests/")) continue;
  check(
    `${rel} does not treat a lantern light's transform as a position`,
    !/Light(ern)?[A-Za-z]*->GetComponentLocation\(\)/.test(stripComments(src)),
    "only LLKLanternLightComponent may read its own transform, and only for the owner-null case",
  );
}

// ---- 3. the anchor's signature is the guarantee ----------------------
const anchorDecl = feelHeader.match(/GameplayLightPosition\(([^)]*)\)/)?.[1] ?? "";
check(
  "GameplayLightPosition is declared at all",
  anchorDecl.length > 0,
);
check(
  "and takes no feel, sway, offset or state argument",
  !/feel|sway|offset|state/i.test(anchorDecl),
  `signature is (${anchorDecl}) — guarantee 3 is that no cosmetic value can be passed in`,
);
check(
  "and its body reads nothing but its two arguments",
  /return CapsuleLocation \+ FVector\(0\.f, 0\.f, Finite\(EyeHeightCm\)\);/.test(feelImpl),
  "a derived anchor that starts consulting state is an anchor that can disagree with itself",
);

// ---- 4. every cosmetic offset goes through the clamp -----------------
check(
  "AdvanceFeel returns its offset through ClampedOffset",
  (feelImpl.match(/ClampedOffset\(/g) ?? []).length >= 2,
  "an unclamped path is a cone that can be thrown through a wall",
);
check(
  "the clamp collapses to zero when nothing was measured",
  /FreeDistanceCm < 0\.f/.test(feelImpl) && /return FVector::ZeroVector;/.test(feelImpl),
  "an unmeasured frame must show the truth, not a guess",
);
check(
  "and the hard rail is applied before anything else",
  feelImpl.indexOf("Rules.MaxOffsetCm") < feelImpl.indexOf("FreeDistanceCm < 0.f"),
  "clamping to MaxOffsetCm after the wall test would let an absurd offset skip the rail",
);

// ---- 5. the cosmetic state stays out of gameplay files --------------
for (const file of ["Storm/LLKZonePressureSubsystem.cpp", "Loot/LLKRelicComponent.cpp"]) {
  check(
    `${file} never reads the cosmetic feel state`,
    !read("Source", "LLK", "Private", ...file.split("/")).includes("FeelState"),
    "guarantee 3 is that sway cannot change storm, relic or enemy logic",
  );
}

// ---- 6. the sway moves the whole lamp, and never the camera ----------
//
// **AMENDED 2026-12-01.** This asserted `SetRelativeLocation(BaseRelative...)`
// on the light component itself and `BaseRelativeLocation = GetRelativeLocation()`
// beside it. Both were true and the result looked wrong: the sway moved the
// BULB while the glass, cage, handle and fill light hung off the keeper's
// anchor and stayed nailed to the screen, so walking slid the flame out of
// its own chamber. Chris, on the lantern: *"Even how it looks, it's overhaul
// time."*
//
// The sway now moves a node that parents the light and the mesh together, so
// the assertion moves with it. The guarantee being protected is unchanged and
// is the one below: whatever this writes, it is not the camera and it is not
// the gameplay anchor.
check(
  "the sway is written to the node that carries the whole lamp",
  lightImpl.includes("Target->SetRelativeLocation(BaseRelativeLocation + FeelState.OffsetCm)"),
  "the mesh and the beam have to move together or the flame leaves its glass",
);
check(
  "and the authored base is captured from that same node, once",
  lightImpl.includes("BaseRelativeLocation = Target->GetRelativeLocation();"),
  "an offset added to its own result is a drift, and a base read off a " +
    "different node than the one being written slides the lamp out of the hand",
);
check(
  "nothing in the light component writes to a camera",
  !/Camera[A-Za-z]*->Set/.test(lightImpl),
  "guarantee 1: the cone trails the look and the look trails nothing",
);

// ---- 7. every source in the field uses the gameplay reach -----------
//
// **Added 2026-11-04, with the one-word fix these checks demand.**
//
// Row 80 moved `GetLitLightSources` off `Light->AttenuationRadius` and onto
// `GetGameplayRadiusCm()`, because the attenuation radius is a value a lantern
// level crossfade is allowed to lerp - Chris's rule is that transitions lerp
// visually while gameplay resolves to the named state. Sections 1 and 2 above
// guard the POSITION seam at that call site. Nothing guarded the RADIUS seam,
// and nothing guarded the second place in the project a source is built.
//
// `LLKInteractorComponent` builds the Anchor Revive's distress pulse, which
// enters the field at `Detectability` 1.0 to wake the room. It read
// `Light->AttenuationRadius` until this section landed.
// `LLKLanternLevelTest.cpp:287-292` establishes that the attenuation radius
// can sit at a QUARTER of the gameplay reach, so a revive landing mid-crossfade
// could under-reach by 4x - which inverts row 9's whole point, that a solo
// player gets back up but wakes the room.
//
// Two properties worth keeping if these are ever reworked:
//
//   - They passed on the call site row 80 had already fixed and failed on the
//     one it missed, so the set is break-tested by construction rather than by
//     assertion. Observed red before the fix: `90 checks, 2 failed`.
//   - Every one matches an ASSIGNMENT, `/RadiusCm\s*=\s*Light->AttenuationRadius/`,
//     never a substring. A substring test fails on the comment that explains
//     the fix - the first version of the storm check did exactly that, which is
//     the same false-positive class this file exists to catch in the game.

check(
  "GetLitLightSources reads the gameplay reach, not the attenuation radius",
  storm.includes("Light->GetGameplayRadiusCm()")
    && !/RadiusCm\s*=\s*Light->AttenuationRadius/.test(storm),
  "the attenuation radius is what a visual crossfade moves. Matched as an "
    + "ASSIGNMENT, not a mention: the comment above that line names the value it "
    + "stopped reading, and a substring test would fail on the comment that "
    + "explains the fix",
);

check(
  "the distress pulse reads the gameplay reach too",
  !/RadiusCm\s*=\s*Light->AttenuationRadius/.test(interactor),
  "a revive mid-crossfade would wake the room by however far the visual lerp "
    + "had got, which is row 9's price going unpaid only sometimes - the "
    + "hardest version of this to ever notice from play",
);
check(
  "and it reads the gameplay radius explicitly",
  interactor.includes("Light->GetGameplayRadiusCm()"),
  "the comment above that line already says the reach is the keeper's own "
    + "lantern's. GetGameplayRadiusCm is what that sentence means",
);

// ---- lightning: the one amendment, held to its limits -------------------
//
// Chris, 2026-11-28: "lightning flashes DO make the player visible to
// enemies." That amends the locked rule in docs/FIXTURE-LIGHT-CONTRACT.md
// ("only the keeper's lantern joins LLKLightField"), and only narrowly. Each
// limit is one line that a later edit could quietly widen, so each is a grep.
{
  const contract = read("docs", "FIXTURE-LIGHT-CONTRACT.md");
  const flashBlock = (storm.match(/IsFlashWindow\(\)\)[\s\S]*?Sources\.Add\(Flash\);/) || [""])[0];

  check(
    "the light field adds lightning only inside the flash window",
    /Lightning != nullptr && Lightning->IsFlashWindow\(\)/.test(storm) && flashBlock.length > 0,
    "the surge, the stutter and the brownout are fixture light. Only the flash makes a keeper visible",
  );
  check(
    "and a flash source is detectability only: intensity 0",
    /Flash\.Intensity\s*=\s*0\.f;/.test(flashBlock),
    "the brightness sums skip a zero-intensity source, which is what keeps a "
      + "flash from making relics legible or giving the Warden a brightest position",
  );
  check(
    "and its detectability is the authored, clamped flash value",
    /Flash\.Detectability\s*=\s*FMath::Clamp\(StormRules\.FlashDetectability, 0\.f, 1\.f\);/.test(flashBlock),
  );
  check(
    "and nothing else in the light field is a fixture",
    !/ALight|TActorIterator<ALight>|LLK_Mains|LLK_StormFlash/.test(storm),
    "a mains fixture in GetLitLightSources would be the lure the contract forbids",
  );
  check(
    "the contract records the amendment, scoped to flashes",
    /AMENDED 2026-11-28/.test(contract) && /flash window/i.test(contract)
      && /detectability only/i.test(contract),
    "a locked rule changed in code but not in its document is two rules",
  );
}

// ---- the dial and the sputter: perception reads the smoothed value -----
//
// Chris, 2026-11-28: "perception uses the smoothed value, not each flicker
// frame." The sputter writes the component's VISIBLE intensity every frame;
// the field must keep reading the authored, resolved one.
{
  check(
    "GetLitLightSources reads the resolved intensity, not the flickering one",
    /Source\.Intensity\s*=\s*Light->GetResolvedRules\(\)\.Intensity;/.test(storm)
      && !/Source\.Intensity\s*=\s*Light->Intensity/.test(storm),
    "Light->Intensity is what the sputter moves every frame",
  );
  check(
    "and detectability comes from the active authored level",
    /Source\.Detectability\s*=\s*Light->GetActiveLevel\(\)\.Detectability;/.test(storm),
    "brighter is more visible because each level authors its own detectability, never because of a candela",
  );
  check(
    "the sputter scales the visible intensity and never writes the rules",
    /SetIntensity\(ResolvedRules\.Intensity \* SputterScaleThisFrame\)/.test(lightImpl)
      && !/ResolvedRules\.Intensity\s*\*?=(?!=)/.test(lightImpl.replace(/SetIntensity\([^)]*\)/g, "")),
    "a sputter that wrote ResolvedRules.Intensity would reach relic legibility through GetLitLightSources",
  );
  check(
    "and the sputter is a pure function of time, charge and rules",
    /LLK_API float SputterScale\(float TimeSeconds, float ChargeFraction, const FLLKLanternSputterRules& Rules\);/.test(feelHeader),
  );
}

// ---- the camera's exposure band brackets the MAP's pin ----------------
//
// **Added 2026-11-30, after the defect it guards had already shipped twice.**
//
// The map pins exposure with an unbound PostProcessVolume whose min == max.
// The keeper camera widens that into a band so the eyes adapt. Those two
// numbers must agree, and for two days the only thing making them agree was a
// comment: `ExposureMinBrightness = 0.25f` with a note saying it was "one stop
// either side of the map's 0.5 pin". When the pin moved to 1.0 the band did
// not, so the camera would have opened a stop BRIGHTER than the value it
// exists to bracket - which is the same class of failure that had Chris
// asking about the lighting twenty times: a number that must track another
// number, kept somewhere that cannot see it.
//
// A behaviour test cannot catch this; the wrong band renders perfectly. What
// catches it is that the pin is READ.
{
  const character = read("Source", "LLK", "Private", "Characters", "LLKCharacter.cpp");
  const characterHeader = read("Source", "LLK", "Public", "Characters", "LLKCharacter.h");
  const policy = (character.match(/void ALLKCharacter::ApplyExposurePolicy\(\)[\s\S]*?\n}/) || [""])[0];

  check(
    "ApplyExposurePolicy reads the map's post-process volumes",
    /TActorIterator<APostProcessVolume>/.test(policy),
    "the band must be derived from the pin it brackets, not typed beside it",
  );
  check(
    "and it only brackets a volume that is actually a pin",
    /bUnbound/.test(policy)
      && /IsNearlyEqual\(VolumeSettings\.AutoExposureMinBrightness/.test(policy.replace(/\s+/g, " ").replace(/IsNearlyEqual\( /g, "IsNearlyEqual(")),
    "a volume that already carries a band is not a pin and must not be widened again",
  );
  check(
    "and the band is expressed in stops from it",
    /ExposureStopsDarker/.test(policy) && /Pin \* FMath::Pow\(2\.f, Stops\)/.test(policy),
    "stops are what the relationship actually is; two luminances are a copy of it",
  );
  // **The band may not brighten past the pin.** A legacy luminance is the
  // brightness the camera is adapted FOR, so the LOW end is the BRIGHT end.
  // While the band was symmetric its low end sat at Pin/2 - and in a dark
  // store the measured luminance always clamps to the low end, so the pin
  // never reached the player and the dark rendered a stop brighter than
  // whatever the map said. Chris walked it and said "still bright", which is
  // the only reason this was found. A symmetric band would be silent again.
  check(
    "the dark can never render brighter than the map's pin",
    /Low = FMath::Max\(0\.01f, Pin\);/.test(policy)
      && !/Pin \/ FMath::Pow/.test(policy),
    "dividing the pin puts the band's bright end below it, which is exactly " +
      "the value this whole pass removed. The eye may adapt down toward " +
      "light and must never adapt up into the dark",
  );
  check(
    "the absolute values survive only as declared fallbacks",
    /Declared fallback/.test(characterHeader),
    "the lantern's pattern: a copy that announces itself is a fallback, a copy nobody can detect is the bug",
  );
  check(
    "and the log line says which source won",
    /DECLARED FALLBACKS - no unbound pinned volume found/.test(policy),
    "otherwise a map with no pin silently runs on numbers nobody chose for it",
  );
}

// ---------------------------------------------------------------------------
// The carried lamp and the honest position (2026-12-01)
//
// The look fix above was structural, and it put MOVING nodes between the
// keeper and the light. That made `GetGameplayLightLocation`'s old definition
// of honest - "my attach parent" - into a cosmetic one.
//
// **That is the failure this block exists for and it is silent.** A gameplay
// light position that drifts with a walk cycle renders perfectly. Relic
// legibility, storm accrual and the Warden's convergence point would all
// wobble a few centimetres with every step and nothing would log a word. So
// the anchor is now handed in by name, and these checks are that it stays
// handed in and stays distinct from the node that moves.
{
  const character = read("Source", "LLK", "Private", "Characters", "LLKCharacter.cpp");
  const honest = (lightImpl.match(/FVector ULLKLanternLightComponent::GetGameplayLightLocation\(\) const[\s\S]*?\n}/) || [""])[0];

  check(
    "the gameplay light position consults the NAMED anchor first",
    /GameplayAnchor\.Get\(\)/.test(honest),
    "with a sway node in the chain, GetAttachParent() is a cosmetic component",
  );
  check(
    "the keeper hands the light both nodes explicitly",
    /SetGameplayAnchor\(LanternAnchor\)/.test(character)
      && /SetCosmeticRoot\(LanternSway\)/.test(character),
    "which node is honest and which moves must be stated, not inferred from attachment order",
  );
  // The anchor is POSED once, in the constructor, and never written again.
  // Counting rather than forbidding, because the authored pose is legitimate
  // and a check that banned it outright would have to be deleted on the first
  // day somebody moved the lantern in the hand - and a deleted check protects
  // nothing. A second write is the bug: it would mean a per-frame or
  // per-event term had reached the one transform the storm, the Sweeper and
  // every relic read resolve through.
  // The lookbehind matters: `RemoteLanternAnchor` is a different node, posed
  // twice and purely presentational, and without it this counts three.
  const anchorWrites = (character.match(/(?<![A-Za-z])LanternAnchor->Set(RelativeLocation|RelativeRotation|WorldLocation|RelativeTransform)/g) || []).length;
  check(
    "and the honest one is posed once and never moved again",
    anchorWrites === 1,
    `LanternAnchor is written ${anchorWrites} times; one authored pose is the ` +
      "only legitimate count. Cosmetic motion belongs on LanternSway or LanternBob",
  );
  check(
    "the step cycle moves one node, not six mesh parts",
    /LanternBob->SetRelativeLocation/.test(character)
      && !/SetPresentationLocation\(LanternGlass/.test(character),
    "the light was not one of the six, so the lamp bobbed and its light held still",
  );
  check(
    "the mesh and the beam share a parent",
    /BuildLantern\(LanternBob, true, LanternParts, LanternGlass, LanternFlame\)/.test(character)
      && /LanternLight->SetupAttachment\(LanternBob\)/.test(character),
    "a lamp whose light does not travel with it reads as a projected texture",
  );
  // **One inventory of the lamp, not two.** The assembly used to be twelve
  // named components and `OnLanternPossessionChanged` restated all twelve by
  // hand. A part added to one list and not the other would stay visible in
  // the hand of a boy who has not picked up a lantern yet, and nothing would
  // say so. The same shape of bug applies to the glass gradient, whose
  // per-segment brightness is derived from the part table rather than
  // restated beside it.
  check(
    "the possession toggle reads the list the parts were built into",
    /for \(const TArray<TObjectPtr<UStaticMeshComponent>>\* Set : \{&LanternParts, &RemoteLanternParts\}\)/.test(character)
      && !/LanternCageLeft|LanternCageRight|LanternHandle/.test(character),
    "a second hand-written inventory of the lamp is one that falls behind it",
  );
  check(
    "the glass gradient comes from the part table, not from a second list",
    /LanternGlassScales\.Add\(Part\.EmissiveScale\)/.test(character),
    "otherwise a segment can be added with no brightness of its own and simply go dark",
  );
  check(
    "the lamp's own mesh receives no light",
    /SetLightingChannels\(false, true, false\)/.test(character),
    "at five centimetres a fill light puts six thousand lux on the cage; unlit, " +
      "it is a dark cage read against its own emissive chamber, which is what a lantern is",
  );
  // **A light with no body.** `VolumetricScatteringIntensity` was set nowhere
  // in this project, so you saw the disc the lantern lit and never the
  // lantern's light. It needs volumetric fog on the map to show, which
  // `Tools/overhaul_boswells_dark_and_air.py` turns on.
  check(
    "the lantern is visible in the air, not only on the floor",
    /VolumetricScatteringIntensity = /.test(lightImpl),
    "a carried flame you cannot see between the glass and the floor is a flashlight texture",
  );
  // Some parts block light and some deliberately do not, which is the whole
  // content of the claim: a hood that blocks nothing is a glowing ball, and a
  // fuel font that blocks everything stamps a black disc at the keeper's feet.
  // Counting both answers in the table is what says the distinction is being
  // made rather than a flag being set everywhere.
  {
    // Sliced rather than matched: the table is multi-line and a regex
    // for its closing brace is one newline escape away from being a
    // syntax error in this file.
    const tableStart = character.indexOf("static const FLanternPart Parts[] = {");
    const table = tableStart < 0
      ? ""
      : character.slice(tableStart, character.indexOf("auto BuildLantern", tableStart));
    const blockers = (table.match(/,\s*true,\s*0\.f,\s*0\.f\}/g) || []).length;
    const passers = (table.match(/,\s*false,\s*[01]/g) || []).length;
    check(
      "and the cage blocks its own light while the font does not",
      /Piece->SetCastShadow\(Part\.bBlocksLight\);/.test(character)
        && /bCastInsetShadow = true/.test(character)
        && blockers >= 4 && passers >= 4,
      `${blockers} parts block light and ${passers} pass it. A hooded lamp whose ` +
        "hood blocks nothing is a glowing ball, and the hood is also what stops a " +
        "hand lamp lighting the store's ceiling",
    );
  }
  check(
    "the glass dims when the flame does",
    /SetScalarParameterValue\(\s*TEXT\("CoreEmissive"\)/.test(character),
    "a chamber that holds one brightness while its own beam flickers reads as a texture",
  );
  // **A dip is a flame getting colder, not a bulb getting dimmer.** 2026-12-01.
  // The sputter moved one number until this pass, so the lantern held exactly
  // its authored colour through a flicker - which is what a dimmer does.
  check(
    "the flicker moves the colour as well as the intensity",
    /CooledFlameColor\(/.test(lightImpl) && /SetLightColor\(Cooled\)/.test(lightImpl),
    "a light that dips without reddening reads as a bulb on a failing dimmer",
  );
  check(
    "and the cooled colour is cosmetic, like the dip it comes from",
    !/ResolvedRules\.WarmColor\s*=/.test(lightImpl)
      && /GetCosmeticLightColor/.test(character),
    "WarmColor is the lantern's DECLARED colour, which the data and these tests " +
      "read; a flicker that wrote it would make a cosmetic filter a source of truth, " +
      "and a keeper's fill left on the declared colour makes one flame cast two",
  );
  // **An unlit lantern has an unlit chamber.** The glass was driven from the
  // authored emissive and the sputter alone, neither of which knows whether
  // the lamp is burning, so a lantern switched off kept a glowing chimney:
  // the one state meant to hide the keeper was the state in which it shone.
  check(
    "the chamber goes dark when the flame is out",
    /const float Lit = LanternLight->IsVisible\(\) \? 1\.f : 0\.f;/.test(character)
      && /CoreEmissive"\), LanternCoreEmissiveBase \* Scale \* Sputter \* Lit\)/.test(character),
    "a lamp that keeps glowing after the keeper puts it out is a lamp that cannot hide him",
  );
  // The flame burns brighter than the glass around it, which is a claim that
  // only means anything while `M_LLK_LanternCore` is additive: an opaque
  // chimney hides whatever is inside it, however bright.
  {
    const tableStart = character.indexOf("static const FLanternPart Parts[] = {");
    const table = tableStart < 0
      ? ""
      : character.slice(tableStart, character.indexOf("auto BuildLantern", tableStart));
    const hot = (table.match(/,\s*false,\s*[1-9]\d*\.\d+f,/g) || []).length;
    check(
      "the lamp has a flame in it, and the glass it has to shine through",
      hot >= 2 && readdirSync(join(root, "Tools")).includes("make_lantern_glass_additive.py"),
      `${hot} parts burn above the authored emissive. A chimney at one value is a ` +
        "tube with bars in front of it; a core brighter than its own glass needs the " +
        "glass to be a blend mode that adds rather than a wall that hides",
    );
  }
}

// **A flame is a shape, and the shape has to move.** 2026-12-01, second pass.
// The lamp passed every check above while being, in motion, four rigid cones
// changing brightness in unison - which is a bulb behind orange glass. None of
// those checks could have caught it, because every one of them reads a single
// frame.
{
  const character = read("Source", "LLK", "Private", "Characters", "LLKCharacter.cpp");
  const tableStart = character.indexOf("static const FLanternPart Parts[] = {");
  const table = tableStart < 0
    ? ""
    : character.slice(tableStart, character.indexOf("auto BuildLantern", tableStart));

  check(
    "the flame moves, and moves with the dip that dims it",
    /FlameSway\(/.test(feelImpl) && /FlameSway\(/.test(feelHeader)
      && /MoveFlame\(Sputter, LanternLight->GetCosmeticSputterDepth\(\)\)/.test(character),
    "brightness, colour and motion are one event - a flame guttering. Driven from " +
      "three places they are three effects that happen to overlap, and the frame " +
      "they disagree on is the frame the illusion fails",
  );

  // The phase column is the whole reason the flame is a flame: four tongues on
  // one phase lean in lockstep, which is a mast tipping.
  const phases = new Set(
    (table.match(/,\s*(?:[1-9]\d*\.\d+)f\},/g) || []).map((m) => m.trim()),
  );
  check(
    "and every tongue of it has a life of its own",
    phases.size >= 4,
    `${phases.size} distinct flame phases in the part table. Tongues sharing a phase ` +
      "lean in perfect step, which reads as one solid object tipping rather than as " +
      "a flame changing shape",
  );

  check(
    "the sway is rebuilt from the authored pose, never nudged from the last frame",
    /Tongue\.CentreCm/.test(character)
      && !/Piece->GetRelativeRotation\(\)/.test(character)
      && !/Piece->GetRelativeLocation\(\)/.test(character),
    "an incremental sway accumulates its own rounding, and a flame that drifts out " +
      "of its chimney over ten minutes is a bug nobody finds in a playtest and " +
      "everybody sees in a capture",
  );

  // The engine's cone is centred on its origin, so a lean taken about the
  // component's own transform swings the foot of the flame off the burner.
  check(
    "and it leans about the wick rather than about the middle of the flame",
    /Lean\.RotateVector\(FVector\(0\.f, 0\.f, HalfHeight\)\)/.test(character),
    "a flame whose base slides off the burner and back twice a second reads as a " +
      "loose part, not as fire",
  );

  check(
    "the flame's motion cannot reach anything that judges light",
    !/FlameSway|MoveFlame/.test(storm)
      && !/ResolvedRules\.(?:Intensity|WarmColor|ReachCm)\s*=/.test(character),
    "the sway moves static meshes on the lantern bob. LanternAnchor is upstream of " +
      "all of it, and LanternAnchor is the only position GetLitLightSources reads",
  );

  // A moving thing is invisible to a camera that can only photograph one
  // frame of a freshly loaded map, which is the only camera this project has.
  check(
    "and a still can be made to show it",
    /llk\.Lantern\.FlameTime/.test(character),
    "four launches of shoot_map photograph the same frame number, so four stills of " +
      "a deterministic flame came back pixel-identical. Freezing the clock at a " +
      "chosen second is what turns four shots into four frames of an animation",
  );
}

console.log(`\n${checks} checks, ${failures} failed`);
process.exit(failures === 0 ? 0 : 1);
