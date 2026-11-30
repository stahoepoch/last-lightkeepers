"""Make the powered-down store dark, and close the attic the third floor sits in.

Chris walked the store on 2026-11-30 and said two things:

  "its still bright as all hell, and doesn't feel emergency at all, i've said
   this like 20 times, and each time it still stays the same?"

  "i walked it, it is exposed to the whole ceiling area then"

Both were measured before this file changed anything. The brightness has
THREE causes stacked on each other, and the first one cancels the other two,
which is why twenty rounds of dimming lights changed nothing a player could
see.

**1. The camera is locked four stops open.** `BSW_EXPOSURE_LOCK` is an
unbound PostProcessVolume with `auto_exposure_min_brightness` ==
`auto_exposure_max_brightness` == 0.5. With
`r.DefaultFeature.AutoExposure.ExtendDefaultLuminanceRange=0` that is LEGACY
LUMINANCE, so 0.5 is EV100 2 - and the light lab's own measured optimum,
recorded in `docs/LIGHTLAB-PROTOCOL.md` and commit 023f675, was EV100 5.
Three stops. `auto_exposure_bias` is 1.0 with its override OFF, so the
project default bias opens it further.

Where 0.5 came from: `Tools/lock_boswells_exposure.py`, whose own docstring
says *"the default 0.5 is the current candidate"* - a bounded value for a
camera sweep, saved into a map and never re-measured. And it could not have
been re-measured, because **that tool and `audit_boswells_exposure.py` are
both hard-wired to `/Game/LLK_Boswells_ApparelPass`**, which is not the map
Chris plays. Every exposure measurement this project has made was made in a
map nobody walks. Failure shape (b): a correct measurement of the wrong
thing.

Because min == max, the exposure is a LOCK. A lock is right for horror - real
auto-exposure is what makes a dark game look grey when you stare into a
corner - so this file keeps the lock and fixes the number. The value comes in
through BOSWELLS_EXPOSURE so the same tool can shoot a ladder of stills and
let Chris pick, rather than this file guessing a fourth time.

**2. Five mains-brightness lights are on no circuit at all.**
`ULLKPowerSubsystem::ApplyToLights` iterates actors tagged `LLK_Mains` and
toggles their component visibility. All 113 mains lights are correctly hidden.
But `LLK_DOCK_CHAPTER_EAST_SERVICE` (26 cd), `_WEST_SERVICE` (29 cd),
`_DOCK_APPROACH` (25 cd), `_STAFF_ENTRY` (24 cd) and `_DOCK_WITNESS` (28 cd)
carry neither tag, so the power system cannot see them: they are mains-bright
lights burning inside a store whose power is off. `BSW_CAPTURE_WITNESS_POOL`
(6 cd) is a capture-rig light left on the sales floor. Each has an emergency
light within 1-8 m, so every one of these spaces stays lit when they go dark.

The true exteriors - lot lamps, wallpacks, the moon, the skylight - are left
alone on purpose. A parking lot lamp does not run off the store's mains, and
making the lot dark would be a different decision than the one Chris asked
for.

**3. Ten emergency lights are at 8.0 cd.** The emergency circuit runs
1.31-3.0 cd everywhere else. `GALLERIA_NEAR_ROUTE_LIGHT_*` sit at 8.0 -
nearly three times the top of the band and a third of mains brightness. This
is a recurrence of exactly what commit 030d1c5 fixed ("Forty-one lights are
wearing the emergency tag and six times its brightness"). They are in the
mall galleria rather than the store, so they are brought to 3.0, the top of
the band, rather than down to a room value.

**And the attic.** The ceiling cap this week laid over the whole 87 x 54 m
footprint turned the space between it (z1056) and the roof (z1487) into one
continuous 431 cm attic, and the office suite is a 202 m2 island in the middle
of it. Measured from the keeper's eye at the top of the new stair: 8416 cm of
clear line east, to `BSW_EXT_WALL_E_B`. Eighty-four metres. From the corridor's
east end, 4630 cm south. The landing to the elevator crosses 1020 cm of open
attic behind a 110 cm parapet - which a 134 cm child can see straight over, and
`BSW_THIRD_FLOOR_BACKER_E` is a standable floor on the other side of it.

So the parapets become walls. Full height, z1142 to the roof at 1487, on every
open face of the landing and the stair head. The route up and across becomes a
corridor with a roof over it, which is what a department store's office route
actually is, and the attic stops being a room the keeper can see or stand in.

Idempotent: everything this file adds is prefixed and cleared first.

    Tools/run_editor_python.ps1 -Script ...fix_boswells_dark_store.py -AllowUnsafeMapSave

Run `Tools/build_navigation.ps1` after the LAST map-saving run (X11).
"""

import math
import os

import unreal

MAP = "/Game/LLK_Boswells_OpeningPass"
TAG = "DARK_STORE"
PREFIX = "BSW_ATTIC_CLOSE_"

MAINS_TAG = "LLK_Mains"
EMERGENCY_TAG = "LLK_Emergency"

# The exposure lock, in LEGACY LUMINANCE, because
# r.DefaultFeature.AutoExposure.ExtendDefaultLuminanceRange is 0 (pinned in
# DefaultEngine.ini, and that comment explains why the unit matters).
#   legacy L = 0.125 * 2^EV100     EV100 = log2(L / 0.125)
#   0.5 -> EV100 2  (what the map had: a test candidate)
#   1.0 -> EV100 3
#   2.0 -> EV100 4
#   4.0 -> EV100 5  (the light lab's measured optimum, commit 023f675)
EXPOSURE = float(os.environ.get("BOSWELLS_EXPOSURE", "2.0"))
if not 0.125 <= EXPOSURE <= 16.0:
    raise RuntimeError("exposure %r outside the sane legacy range" % EXPOSURE)

# Lights that are inside the building or on its threshold, at mains
# brightness, and answer to nothing. Named rather than matched by a pattern:
# a prefix match would have swept up the lot lamps and the wallpacks, which
# are outdoors and must stay lit.
TO_MAINS = (
    "LLK_DOCK_CHAPTER_DOCK_APPROACH",
    "LLK_DOCK_CHAPTER_DOCK_WITNESS",
    "LLK_DOCK_CHAPTER_EAST_SERVICE",
    "LLK_DOCK_CHAPTER_WEST_SERVICE",
    "LLK_DOCK_CHAPTER_STAFF_ENTRY",
    "LLK_DOCK_CHAPTER_STAFF_TURN",
    "LLK_DOCK_CHAPTER_FAR_INSIDE_POOL",
    "LLK_DOCK_CHAPTER_FAR_THRESHOLD_POOL",
    "BSW_CAPTURE_WITNESS_POOL",
)

EMERGENCY_BAND_TOP = 3.0

SLAB_Z1 = 1142.0
ROOF_UNDER = 1487.0
WALL_T = 14.0

MATERIAL = "/Game/LLK/Boswells/Architecture/MI_LLK_Office_Wall.MI_LLK_Office_Wall"
CUBE = "/Engine/BasicShapes/Cube.Cube"


def say(message):
    unreal.log(TAG + " " + message)


def require(condition, message):
    if not condition:
        raise RuntimeError(TAG + " " + message)


world = unreal.EditorLoadingAndSavingUtils.load_map(MAP)
require(world and world.get_name() == "LLK_Boswells_OpeningPass", "wrong map")
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
level = actors.get_all_level_actors()
say("loaded %s with %d actors" % (MAP, len(level)))

# Cleared BEFORE anything is measured, so a re-run measures the world without
# the previous run's walls in it. The third-floor tool learned this the hard
# way: it was only idempotent after its own checks.
removed = 0
for actor in list(level):
    if actor.get_actor_label().startswith(PREFIX):
        actors.destroy_actor(actor)
        removed += 1
if removed:
    say("cleared %d actor(s) from a previous run" % removed)
    level = actors.get_all_level_actors()

by_label = {}
for actor in level:
    by_label.setdefault(actor.get_actor_label(), actor)


# ----------------------------------------------------------- 1. the exposure

volumes = [a for a in level if isinstance(a, unreal.PostProcessVolume)]
require(len(volumes) == 1,
        "expected exactly one post-process volume, found %d - competing "
        "volumes make the lock unreadable" % len(volumes))
volume = volumes[0]
settings = volume.get_editor_property("settings")
was = float(settings.get_editor_property("auto_exposure_min_brightness"))

for name, value in (
        ("override_auto_exposure_method", True),
        ("auto_exposure_method", unreal.AutoExposureMethod.AEM_HISTOGRAM),
        ("override_auto_exposure_min_brightness", True),
        ("override_auto_exposure_max_brightness", True),
        ("auto_exposure_min_brightness", EXPOSURE),
        ("auto_exposure_max_brightness", EXPOSURE),
        # The bias was 1.0 with its override OFF, so the volume was not
        # applying it and the project default opened the frame a further
        # stop. Overridden at 0 so the lock is the whole of the exposure and
        # one number explains the image.
        ("override_auto_exposure_bias", True),
        ("auto_exposure_bias", 0.0)):
    settings.set_editor_property(name, value)
volume.set_editor_property("settings", settings)
volume.set_editor_property("unbound", True)
volume.set_editor_property("enabled", True)
say("exposure lock %.3f -> %.3f legacy (EV100 %.2f -> %.2f), bias 1.0 -> 0.0 overridden"
    % (was, EXPOSURE, math.log(was / 0.125, 2.0), math.log(EXPOSURE / 0.125, 2.0)))


# ------------------------------------------------------------- 2. the circuits

on_circuit = 0
for label in TO_MAINS:
    actor = by_label.get(label)
    if actor is None:
        say("NOTE %s is not in this map; nothing to put on a circuit" % label)
        continue
    require(isinstance(actor, unreal.Light), "%s is not a Light" % label)
    require(not actor.actor_has_tag(EMERGENCY_TAG),
            "%s is on the emergency circuit; moving it to mains would turn off "
            "a light that is meant to survive a power cut" % label)
    tags = list(actor.get_editor_property("tags"))
    if MAINS_TAG not in [str(t) for t in tags]:
        tags.append(unreal.Name(MAINS_TAG))
        actor.set_editor_property("tags", tags)
    # The authored component visibility IS the power state: ApplyToLights
    # calls SetVisibility on it and nothing else writes it. A light tagged
    # mains and left visible would come up lit in a map whose power is off.
    actor.light_component.set_visibility(False)
    on_circuit += 1
say("put %d light(s) on the mains circuit and hid them" % on_circuit)

# **The third floor's emergency lights were white, and its walls were cream.**
# The first still of the finished corridor came back reading as a lit office
# rather than a powered-down one, at an exposure three stops darker than the
# map had. Two reasons, both authored by last pass's tool and neither of them
# the exposure:
#
#   - its emergency lights carry no colour, so they render warm white, while
#     every other emergency light in the store is (150, 178, 232) - the cold
#     blue that says "this fitting is on a battery" without a word of text.
#   - `MI_LLK_Office_Wall` is 0.56 albedo. Under Lumen a 0.56 wall is a
#     reflector: three of them around a 2.2 cd fitting bounce more light into
#     the corridor than the fitting emits into it.
#
# Both are the same mistake as the exposure in miniature - a number chosen for
# a lit room and never re-read in a dark one.
EMERGENCY_COLOUR = unreal.LinearColor(150 / 255.0, 178 / 255.0, 232 / 255.0, 1.0)
recoloured = 0
for actor in level:
    if not isinstance(actor, unreal.Light):
        continue
    if not actor.get_actor_label().startswith("BSW_THIRD_FLOOR_EMERGENCY"):
        continue
    actor.light_component.set_light_color(EMERGENCY_COLOUR)
    recoloured += 1
say("gave %d third-floor emergency light(s) the cold emergency colour" % recoloured)

for path, albedo in (
        ("/Game/LLK/Boswells/Architecture/MI_LLK_Office_Wall.MI_LLK_Office_Wall",
         (0.17, 0.165, 0.15)),
        ("/Game/LLK/Boswells/Architecture/MI_LLK_Office_Ceiling.MI_LLK_Office_Ceiling",
         (0.22, 0.215, 0.20))):
    asset = unreal.load_asset(path)
    if asset is None:
        say("NOTE no material at %s" % path)
        continue
    unreal.MaterialEditingLibrary.set_material_instance_vector_parameter_value(
        asset, "BaseColour", unreal.LinearColor(albedo[0], albedo[1], albedo[2], 1.0))
    unreal.EditorAssetLibrary.save_loaded_asset(asset, False)
    say("set %s albedo to %.2f" % (asset.get_name(), albedo[0]))

trimmed = []
for actor in level:
    if not isinstance(actor, unreal.Light):
        continue
    if not actor.actor_has_tag(EMERGENCY_TAG):
        continue
    comp = actor.light_component
    intensity = float(comp.get_editor_property("intensity"))
    if intensity > EMERGENCY_BAND_TOP + 0.05:
        comp.set_intensity(EMERGENCY_BAND_TOP)
        trimmed.append((actor.get_actor_label(), intensity))
say("brought %d emergency light(s) down into the band (top %.1f cd)"
    % (len(trimmed), EMERGENCY_BAND_TOP))
for label, old in sorted(trimmed)[:12]:
    say("   %-46s %.2f -> %.2f cd" % (label, old, EMERGENCY_BAND_TOP))


# --------------------------------------------------------------- 3. the attic

mesh = unreal.load_asset(CUBE)
material = unreal.load_asset(MATERIAL)
require(mesh is not None, "no cube mesh at %s" % CUBE)
require(material is not None, "no wall material at %s" % MATERIAL)


def box(label, x0, x1, y0, y1, z0, z1):
    """One axis-aligned block, placed by its bounds like the rest of the map."""
    require(x1 > x0 and y1 > y0 and z1 > z0,
            "degenerate box %s (%.0f..%.0f, %.0f..%.0f, %.0f..%.0f)"
            % (label, x0, x1, y0, y1, z0, z1))
    actor = actors.spawn_actor_from_class(
        unreal.StaticMeshActor,
        unreal.Vector((x0 + x1) * 0.5, (y0 + y1) * 0.5, (z0 + z1) * 0.5))
    actor.set_actor_label(PREFIX + label)
    actor.set_folder_path("Boswells/ThirdFloor")
    comp = actor.static_mesh_component
    comp.set_static_mesh(mesh)
    comp.set_material(0, material)
    actor.set_actor_scale3d(unreal.Vector(
        (x1 - x0) / 100.0, (y1 - y0) / 100.0, (z1 - z0) / 100.0))
    comp.set_mobility(unreal.ComponentMobility.STATIC)
    comp.set_collision_enabled(unreal.CollisionEnabled.QUERY_AND_PHYSICS)
    return actor


# The parapets become walls. Their footprints are read off the actors that are
# already there rather than retyped, so the walls cannot drift away from the
# floor they stand on.
PARAPETS = ("BSW_THIRD_FLOOR_LANDING_PARAPET_E",
            "BSW_THIRD_FLOOR_LANDING_PARAPET_N",
            "BSW_THIRD_FLOOR_LANDING_PARAPET_S",
            "BSW_THIRD_FLOOR_LANDING_PARAPET_W",
            "BSW_THIRD_FLOOR_LANDING_RAIL_E",
            "BSW_THIRD_FLOOR_LANDING_RAIL_W")

raised = 0
for label in PARAPETS:
    actor = by_label.get(label)
    if actor is None:
        say("NOTE no %s to raise" % label)
        continue
    centre, extent = actor.get_actor_bounds(False)
    x0, x1 = centre.x - extent.x, centre.x + extent.x
    y0, y1 = centre.y - extent.y, centre.y + extent.y
    top = centre.z + extent.z
    if top >= ROOF_UNDER - 1.0:
        continue
    box(label.replace("BSW_THIRD_FLOOR_", "") + "_UPPER",
        x0, x1, y0, y1, top, ROOF_UNDER)
    raised += 1
say("raised %d parapet(s) to the roof underside at z %.0f" % (raised, ROOF_UNDER))

# The landing needs a roof as well as walls, or it is a walled trench with
# 345 cm of attic over it and the keeper still sees the roof structure of the
# whole store. A lid at the same height as the suite's own ceiling makes the
# route and the suite one enclosed volume.
LANDINGS = ("BSW_THIRD_FLOOR_LANDING_S", "BSW_THIRD_FLOOR_LANDING_E",
            "BSW_THIRD_FLOOR_STAIR_LANDING")
lids = 0
for label in LANDINGS:
    actor = by_label.get(label)
    if actor is None:
        say("NOTE no %s to roof over" % label)
        continue
    centre, extent = actor.get_actor_bounds(False)
    box(label.replace("BSW_THIRD_FLOOR_", "") + "_LID",
        centre.x - extent.x, centre.x + extent.x,
        centre.y - extent.y, centre.y + extent.y,
        ROOF_UNDER - WALL_T, ROOF_UNDER)
    lids += 1
say("roofed %d landing section(s)" % lids)

# The stair head's open east face is the 84 m view. The rails stop at z1252;
# above them the attic runs clear to the far exterior wall. The rail raise
# above closes the flight, and this closes the gap between the top of the
# flight and the suite's south wall, which no rail covers.
# **The elevator shaft is not a wall, and it looks exactly like one.**
# Standing on the landing's east run and looking north, a ray went 9 m to
# `ROUTE_NORTH_WALL_W` - straight through `BSW_REALITY_ELEVATOR_SHAFT`, a
# 7 x 7 m block the eye reads as solid masonry. It was built by
# `repair_boswells_store_infrastructure.py` with `solid=False`, the same
# omission that left the office slab above it with nothing to stand on.
#
# So this is not a cosmetic leak: the keeper can walk through the shaft, and
# the one piece of the route that is supposed to force the long way round the
# landing does not force anything.
shaft = by_label.get("BSW_REALITY_ELEVATOR_SHAFT")
if shaft is None:
    say("NOTE no elevator shaft in this map")
else:
    # The profile as well as the enable flag. `set_collision_enabled` alone
    # left the block transparent to an ECC_VISIBILITY trace, because the
    # actor was spawned on a profile whose channel responses are Ignore -
    # enabling query collision on a profile that blocks nothing is a
    # collision setting that reads as fixed and changes no answer.
    shaft.static_mesh_component.set_collision_profile_name("BlockAll")
    shaft.static_mesh_component.set_collision_enabled(
        unreal.CollisionEnabled.QUERY_AND_PHYSICS)
    say("gave the elevator shaft BlockAll collision; it was walk-through")

# The landing's north edge, where the shaft is the only thing standing in it.
# Built regardless of whether the shaft now blocks, because an architectural
# wall is what encloses a corridor - leaning on a 7 m block's collision for
# the enclosure would make the route depend on a property nobody can see.
landing_s = by_label.get("BSW_THIRD_FLOOR_LANDING_S")
if landing_s is not None:
    centre, extent = landing_s.get_actor_bounds(False)
    lx1 = centre.x + extent.x
    ly1 = centre.y + extent.y
    # **Starts at the slab's east end, not at the landing's west end.** West
    # of x -1500 the landing's north edge IS the office suite's south wall,
    # and that wall carries the 160 cm doorway the whole route arrives
    # through. A wall across the landing's full width would have sealed the
    # offices off from their own stair, which is the mirror image of the
    # defect this file is closing.
    slab = by_label.get("BSW_REALITY_OFFICE_LEVEL")
    slab_east = (slab.get_actor_bounds(False)[0].x
                 + slab.get_actor_bounds(False)[1].x) if slab else -1500.0
    box("LANDING_WALL_N", slab_east, lx1, ly1 - WALL_T, ly1,
        SLAB_Z1, ROOF_UNDER)
    say("walled the landing's north edge east of the slab, x %.0f..%.0f at y %.0f"
        % (slab_east, lx1, ly1))

stair_landing = by_label.get("BSW_THIRD_FLOOR_STAIR_LANDING")
if stair_landing is not None:
    centre, extent = stair_landing.get_actor_bounds(False)
    sx0, sx1 = centre.x - extent.x, centre.x + extent.x
    sy0, sy1 = centre.y - extent.y, centre.y + extent.y
    # East and west of the stair landing, from its floor to the roof, for the
    # part of its run the rails do not reach.
    box("STAIR_HEAD_E", sx1 - WALL_T, sx1, sy0, sy1, SLAB_Z1, ROOF_UNDER)
    box("STAIR_HEAD_W", sx0, sx0 + WALL_T, sy0, sy1, SLAB_Z1, ROOF_UNDER)
    say("closed the stair head's east and west faces, x %.0f and %.0f"
        % (sx1, sx0))

if not unreal.EditorLoadingAndSavingUtils.save_map(world, MAP):
    raise RuntimeError(TAG + " map save failed")
say("saved")

# ------------------------------------------------------------ verification

world = unreal.EditorLoadingAndSavingUtils.load_map(MAP)
level = actors.get_all_level_actors()


def trace(start, end):
    hit = unreal.SystemLibrary.line_trace_single(
        world, start, end, unreal.TraceTypeQuery.ECC_VISIBILITY,
        False, [], unreal.DrawDebugTrace.NONE, True)
    if hit is None:
        return None, None
    data = hit.to_tuple()
    actor = data[9]
    return (data[4] - start).length(), (actor.get_actor_label() if actor else "?")


EYE = 124.0

# **The test is what the ray LANDS ON, not how far it went.** The first
# version of this check failed the suite's own corridor for being 26 m long,
# which is simply how long the corridor is: the slab is 27 m wide and the
# corridor runs its whole length, wall to wall, which is a corridor and not a
# defect. A distance threshold cannot tell "I can see the far end of my own
# corridor" from "I can see 84 m across the attic", because the honest
# difference between them is whether the thing at the end belongs to this
# floor. So the envelope is named, and a ray that terminates on a member of it
# passes at any distance while one that escapes it fails at any distance.
ENVELOPE = ("BSW_THIRD_FLOOR_", "BSW_ATTIC_CLOSE_", "BSW_REALITY_OFFICE_LEVEL",
            "BSW_REALITY_ELEVATOR_SHAFT", "BSW_REALITY_ELEVATOR_DOOR_OFFICE",
            "BSW_REALITY_PILLAR")
STANDS = {
    "stair head": (-4086.0, 1600.0),
    "landing mid": (-4086.0, 1760.0),
    "landing east run": (-900.0, 1800.0),
    "corridor west": (-4100.0, 1950.0),
    "corridor east": (-1600.0, 1950.0),
}
failures = []
for name, (sx, sy) in STANDS.items():
    down, floor_label = trace(unreal.Vector(sx, sy, SLAB_Z1 + 60.0),
                              unreal.Vector(sx, sy, SLAB_Z1 - 100.0))
    if down is None:
        failures.append("%s has no floor under it" % name)
        continue
    base = SLAB_Z1 + 60.0 - down
    for label, (dx, dy) in (("east", (1, 0)), ("west", (-1, 0)),
                            ("north", (0, 1)), ("south", (0, -1))):
        start = unreal.Vector(sx, sy, base + EYE)
        d, what = trace(start, unreal.Vector(
            sx + dx * 9000.0, sy + dy * 9000.0, base + EYE))
        if d is None:
            failures.append("%s looks %s into 90 m of nothing" % (name, label))
        elif not what.startswith(ENVELOPE):
            failures.append(
                "%s looks %s out of the third floor: %.0f m to %s, which is "
                "not part of this floor's envelope"
                % (name, label, d / 100.0, what))
    up, lid = trace(unreal.Vector(sx, sy, base + 10.0),
                    unreal.Vector(sx, sy, ROOF_UNDER + 300.0))
    if up is None:
        failures.append("%s has nothing overhead at all" % name)
    say("CHECK %-18s floor %.0f (%s), ceiling %s above"
        % (name, base, floor_label, "%.0f" % up if up else "NONE"))

lit = [a for a in level
       if isinstance(a, unreal.Light)
       and a.light_component.is_visible()
       and float(a.light_component.get_editor_property("intensity")) > EMERGENCY_BAND_TOP + 0.05
       and not a.get_actor_label().startswith("BSW_EXT_")
       and not a.get_actor_label().startswith("BSW_LOT_")]
for actor in lit:
    failures.append("%s is lit at %.1f cd inside a powered-down store"
                    % (actor.get_actor_label(),
                       float(actor.light_component.get_editor_property("intensity"))))

for problem in failures:
    say("FAIL " + problem)
require(not failures, "%d check(s) failed; see the FAIL lines above" % len(failures))
say("DONE exposure %.3f legacy (EV100 %.2f), %d actors"
    % (EXPOSURE, math.log(EXPOSURE / 0.125, 2.0), len(level)))
