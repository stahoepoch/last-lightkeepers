"""Make the dark dark and give the lantern air to shine through.

Chris, 2026-12-01: *"The light and everything with the lantern. Even how it
looks, it's overhaul time."* Before that, 2026-11-30: *"the darkness in
general in boswells is still bright."*

`Tools/audit_boswells_dark_and_air.py` answered why, and the answer is not a
light fixture. The store is genuinely dim: 133 emergency fittings at 1.31 to
3.00 candelas, 244 cd in total, every one of 122 mains fittings hidden, and
after the circuit pass there is no stray interior light left at all - the only
untagged lights still burning are eight car-park lamps and a wall pack
outside the building. **The store is nearly black and the camera is printing
it bright.**

Three changes, and each one is a thing that was never set rather than a number
being nudged.


1. THE PIN GOES TO THE VALUE THAT WAS MEASURED
----------------------------------------------
`BSW_EXPOSURE_LOCK` pins exposure at legacy luminance 1.0, which with
`ExtendDefaultLuminanceRange=0` is EV100 3 - and because the keeper's band is
floored at the pin, EV100 3 is the brightest the image can ever get. The
light lab measured EV100 5 (legacy 4.0) as this project's optimum in commit
`023f675`. `Tools/lock_boswells_exposure.py` then rejected it in its own
header, on the grounds that 4.0 "made this much larger sales floor nearly
black", and swept for something brighter.

That rejection was correct at the time and is not any more, and the reason is
the whole point of this pass: **the lantern was not usable.** A near-black
store is unplayable when the carried light is a 36-degree torch pointing
wherever the camera looks, so the camera had to light the room instead. With
the lantern pitched down, hooded wide, and now visible in the air, the store
does not need the camera to light it. So the pin goes back to the number an
instrument produced rather than the number a bounded sweep settled for.

Two stops is a large move and it is meant to be. `llk.Exposure.Offset -1`
brings a stop of it back live, without a rebuild, if it is too much.


2. THE AIR
----------
`VolumetricScatteringIntensity` appeared nowhere in this project's source, and
`enable_volumetric_fog` is off on `BSW_EXT_FOG`, so no light in this game has
a body. You saw the disc a lantern lit and never the lantern's light. That is
the difference between a carried flame and a flashlight texture, and it is
also why the dark read as a black wall two metres off instead of as depth -
with no participating medium there is nothing between the keeper and the far
wall to be dark.

Turning it on is most of the look. The settings here are chosen so the haze
is only ever visible where a light shines through it: static-lighting
scattering off, the sky light taken out of the volumetrics entirely, emissive
left black. A fog that glows on its own is a grey filter over the frame, which
would undo change 1 in the same commit that made it.


3. THE SKY LIGHT STOPS LIGHTING THE INSIDE OF A SEALED BUILDING
---------------------------------------------------------------
`BSW_EXT_SKYLIGHT` is a real-time captured sky light at 0.4 with a black
lower hemisphere colour but `lower_hemisphere_is_black` unset, so the black is
authored and ignored. It is the exterior's light and it should stay; it should
not be bouncing up off the sales floor.

Run after any tool that saves the map, and before `Tools/build_navigation.ps1`
(X11). Idempotent.
"""

import os

import unreal

MAP = "/Game/LLK_Boswells_OpeningPass"

# The lab's measured optimum, overridable for a walk without an edit.
EXPOSURE = float(os.environ.get("BOSWELLS_EXPOSURE", "4.0"))
if not 0.125 <= EXPOSURE <= 16.0:
    raise RuntimeError("exposure %r outside the sane legacy range" % EXPOSURE)

world = unreal.EditorLoadingAndSavingUtils.load_map(MAP)
if not world or world.get_name() != "LLK_Boswells_OpeningPass":
    raise RuntimeError("DARKAIR map unavailable - refusing to write to whatever did load")

actors = unreal.get_editor_subsystem(
    unreal.EditorActorSubsystem).get_all_level_actors()

changed = 0


# ------------------------------------------------------------------- 1. the pin
volumes = [a for a in actors if isinstance(a, unreal.PostProcessVolume)]
if not volumes:
    raise RuntimeError("DARKAIR no PostProcessVolume - the pin this tool moves does not exist")

for volume in volumes:
    settings = volume.get_editor_property("settings")
    # min == max is the lock. The keeper's own policy reads this pin and opens
    # a one-sided band upward from it, so this value is the BRIGHTEST the
    # image can render - which is why it, and not any light, decides whether
    # a dark store looks dark.
    settings.set_editor_property("override_auto_exposure_min_brightness", True)
    settings.set_editor_property("override_auto_exposure_max_brightness", True)
    settings.set_editor_property("auto_exposure_min_brightness", EXPOSURE)
    settings.set_editor_property("auto_exposure_max_brightness", EXPOSURE)
    # One number explains the image. A bias on top of a pin is a second
    # exposure control that does not appear in the pin.
    settings.set_editor_property("override_auto_exposure_bias", True)
    settings.set_editor_property("auto_exposure_bias", 0.0)
    volume.set_editor_property("settings", settings)
    changed += 1
    print("DARKAIR PIN %s -> %.3f legacy luminance (EV100 %.2f)"
          % (volume.get_actor_label(), EXPOSURE,
             __import__("math").log2(EXPOSURE / 0.125)))


# ------------------------------------------------------------------- 2. the air
fogs = [a for a in actors if isinstance(a, unreal.ExponentialHeightFog)]
if not fogs:
    raise RuntimeError("DARKAIR no ExponentialHeightFog - there is nothing to turn volumetric")

for actor in fogs:
    comp = actor.get_component_by_class(unreal.ExponentialHeightFogComponent)
    if comp is None:
        continue

    # The switch this whole section exists for.
    comp.set_editor_property("enable_volumetric_fog", True)

    # Where the haze is allowed to come from. Each of these is a way for fog
    # to be bright on its own, and fog that is bright on its own is a grey
    # wash that would cancel the pin change above.
    #
    # Static lighting does not light this store anyway - every fitting is
    # movable - so this term can only ever have added an unlit floor.
    comp.set_editor_property("volumetric_fog_static_lighting_scattering_intensity", 0.0)
    comp.set_editor_property("volumetric_fog_emissive", unreal.LinearColor(0.0, 0.0, 0.0, 0.0))

    # Mostly forward scattering. 0.2 was already authored and is kept: it puts
    # the brightest haze between the keeper and the lantern's own beam, which
    # is where a held light's glow belongs, rather than spreading it evenly
    # and lighting the room from the air.
    comp.set_editor_property("volumetric_fog_scattering_distribution", 0.2)

    # The store is about 90 m across and the fog's useful range only has to
    # cover what a keeper can see down an aisle. 6000 cm was authored for the
    # exterior; it is kept, because a shorter distance makes the far end of
    # the sales floor pop from hazed to clear as the keeper walks.
    comp.set_editor_property("volumetric_fog_distance", 6000.0)

    # **How much air there actually is, and the one knob that is not shared
    # with the exterior.** `fog_density` 0.012 is the storm's look outside and
    # changing it would change the car park; `volumetric_fog_extinction_scale`
    # multiplies only the volumetric half. At the authored 1.0 the first
    # stills showed no haze at all indoors - a department store is tens of
    # metres across, not the kilometres an exponential height fog is tuned
    # for, so at that density nothing accumulates across a room. 8.0 was
    # chosen from stills: at 1 nothing showed, at 20 the haze lifted the blacks
    # and fogged the far end of the floor. This is the value to turn if the
    # store reads too clear or too smoky.
    comp.set_editor_property("volumetric_fog_extinction_scale",
                             float(os.environ.get("BOSWELLS_FOG_SCALE", "8.0")))

    # Grey rather than white. A white albedo scatters the lantern's warmth out
    # of its own halo and the beam reads as a torch's white cone again; this
    # keeps the haze dim enough that the light's colour survives it.
    comp.set_editor_property("volumetric_fog_albedo", unreal.Color(140, 140, 140, 255))

    changed += 1
    print("DARKAIR AIR %s volumetric on, static scattering 0, albedo 140 grey"
          % actor.get_actor_label())


# ------------------------------------------------------------------- 3. the sky
for actor in [a for a in actors if isinstance(a, unreal.SkyLight)]:
    comp = actor.get_component_by_class(unreal.SkyLightComponent)
    if comp is None:
        continue

    # The authored black lower hemisphere was being ignored because the flag
    # that honours it was never set. With it on, the sky light stops arriving
    # at upward-facing surfaces from below - no bounce up off the sales floor,
    # no ambient filling the undersides of the racking.
    comp.set_editor_property("lower_hemisphere_is_black", True)

    # And it stays out of the air. A sky light in the volumetrics is a uniform
    # glow in every cubic metre of the building, which is the brightest
    # possible version of the thing this pass is removing. The moon keeps its
    # scattering, so the windows and the car park still read.
    comp.set_editor_property("volumetric_scattering_intensity", 0.0)

    changed += 1
    print("DARKAIR SKY %s lower hemisphere black, out of the volumetrics"
          % actor.get_actor_label())


# ----------------------------------------------------------------- verification
# Read back from the actors rather than trusting the writes, because every
# failure this project has had in this area logged success.
for volume in volumes:
    settings = volume.get_editor_property("settings")
    lo = settings.get_editor_property("auto_exposure_min_brightness")
    hi = settings.get_editor_property("auto_exposure_max_brightness")
    if abs(lo - EXPOSURE) > 1e-4 or abs(hi - EXPOSURE) > 1e-4:
        raise RuntimeError("DARKAIR pin did not take: %s / %s" % (lo, hi))

for actor in fogs:
    comp = actor.get_component_by_class(unreal.ExponentialHeightFogComponent)
    if comp is not None and not comp.get_editor_property("enable_volumetric_fog"):
        raise RuntimeError("DARKAIR volumetric fog did not take on %s" % actor.get_actor_label())

unreal.EditorLoadingAndSavingUtils.save_map(world, MAP)
print("DARKAIR SAVED %d changes" % changed)
print("DARKAIR DONE")
