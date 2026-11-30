"""Cap the atrium, and put a floor of offices on the ceiling that was already there.

Chris, 2026-11-30, asked whether to put the generator in receiving or build
this first, answered: **"Third floor"**. His instruction, in full:

> *"The ceiling on the third floor needs to be dropped down where the
> chandelier is so that that's all one level and then that spot above it would
> actually be the third floor. So the second floor ceiling is going to be all
> level and then there'll be just a tiny third floor. It's just going to be
> the offices up there and that'll allow us to get power to turn on the
> elevator to go to the basement, I guess, to turn on the generator to go back
> up. Or the way to the basement through the offices, you can get a key to
> walk down the stairs."*

## Nothing here is a typed height

Every number below was read off `LLK_Boswells_OpeningPass` by
`Tools/audit_boswells_third_floor_site.py` and
`Tools/audit_boswells_atrium_well_edges.py`:

| Thing | Measured |
| --- | --- |
| Upper deck top | z **662** |
| Upper ceiling, 402 tiles on a 300 cm grid | z **1050..1056** |
| Roof underside, `ANCHOR_FULL_ROOF` | z **1487** |
| The atrium hole in that ceiling | exactly **x -450..450, y -900..900**, 18 tiles |
| Chandelier | z 1107..1456, **348 cm** tall, hanging through the hole |
| Under the chandelier's own footprint | `ANCHOR_FULL_FLOOR_LOWER` at z 0 - a void, not a deck |

`docs/PROPOSAL-THE-STORE-IS-NOT-A-LOCK.md` S6 claimed 402 cm of clear office
height off saved bounds. The trace says **401**, at six separate points. That
is the one number this file did not have to guess, and it is why the office
storey costs no raised roof and no moved deck: it sits on a ceiling the store
has had since 2026-11-22.

## What "all one level" actually required

Only the atrium hole. The second-floor ceiling is otherwise flat at 1050 over
every department, which is exactly the reading Chris had from the floor: you
look up through one hole at a chandelier hanging four metres above the ceiling
beside you.

**So the chandelier is re-hung, not shortened.** Hung from the new cap its
foot sits at 702. A child's eye on the deck is at 786, so over a deck that
would be a lamp in the face - but the audit traced straight down through the
chandelier's footprint and found the lower floor at z 0. It hangs over the
void the escalators climb through, 7 m of clear air beneath it, and the
movement is idempotent: the delta is computed from where the family actually
is, so a second run moves it nothing.

## The stair, and why it is a shaft rather than an opening

The offices are no use if only the elevator reaches them, because the elevator
is downstream of the power the offices are supposed to switch on. So there is
a staff stair from the upper deck at 662 to the office floor at 1086 - 424 cm,
24 risers at 17.7 - and it starts on the **west deck**, where
`BSW_OPENING_SERVICE_BELL` already stands at (-2150, -500, 734). That is
Chris's link D arriving at his link E without a new route being invented.

It punches the second-floor ceiling, so six tiles come out and a collar goes
back in around the shaft. The shaft is walled 662..1392 and lidded, which
means the one route between the second floor and the offices is an enclosed
run with two ways to read it: a 724 cm volume at the bottom where it cuts the
ceiling plane, and 300 cm of headroom at the top.

`build_galleria_upper_level.py` learned the rest of this the hard way and its
lesson is kept: **the route between two levels must not be the darkest thing
on either of them.** The shaft gets its own lights.

## Corrected before it shipped: the third floor was already in the map

The first version of this file built its own office floor at 1086, on top of
the 1050 ceiling, and its pre-flight check refused to save: *"the roof over
the suite is at 1120, not the 1487 this file is built against."* Something was
already there.

`Tools/repair_boswells_store_infrastructure.py`, lines 91-95:

    # The upper services edge is now a real third, office-only level: it is
    # not a third mall floor.  The shaft offers three plainly modeled stops.
    box("OFFICE_LEVEL", -4200, -1500, 1850, 2600, 1120, 1142, "carpet", ...)
    box("ELEVATOR_SHAFT", -1200, -500, 1860, 2560, 0, 1488, "teal", ...)
    for label, z in (("LOWER", 24), ("UPPER", 686), ("OFFICE", 1144)):
        box("ELEVATOR_DOOR_" + label, -520, -480, 2040, 2380, z, z + 250, ...)

**Chris's "just a tiny third floor, just the offices up there" has existed as
a carpeted slab and a named elevator stop for weeks.** 27 x 7.5 m, 202 m2,
floor top at 1142, 345 cm clear under the roof. And nothing in the building
reaches it:

* no stair, no ramp, nothing - the slab is a floating platform with four
  unguarded edges;
* `ALLKStoreElevator` carries exactly two stops, `LowerStop` at 0 and
  `UpperStop` at 660, and `LLKElevator::CalledStop` is a two-stop rule. The
  OFFICE door at 1144 is **geometry the C++ cannot reach**;
* that door was built `solid=False`, so it has no collision either;
* and the slab stops at x -1500 while the shaft runs x -1200..-500, so even a
  three-stop elevator would open onto a 300 cm gap and then a solid shaft.

That is the **sixth** instance of this project's failure shape (e) - *a
finished thing the floor never asks a question of* - and the third this week,
after `ELLKSweeperState::Stock` and `ULLKPowerSubsystem`. So this file does
not build a floor. **It builds the way onto the floor that is there**, walls
it into rooms, and puts a landing in front of the elevator door that has been
pointing at thin air.

The elevator is NOT given a third stop here. Its replacement behaviour is
unspecified, the basement does not exist, and AGENTS.md is explicit about not
restoring or extending a mechanic because a data field for it exists.

## What it does not build

No key, no basement door, no generator, no desks, no papers, nothing to pick
up and nothing interactive at all. The offices are an empty shell with light
in them. Which is honest: this is the floor, not the puzzle, and
`AGENTS.md` is explicit that a thing built before its behaviour is specified
is the failure this project keeps repeating. The rooms are sized and placed so
that the generator decision, the basement stair and the key have somewhere to
be, and the next pass says what they are.

Idempotent: everything is `BSW_THIRD_FLOOR_*` and is destroyed first.
Run with Tools/run_editor_python.ps1 -AllowUnsafeMapSave, editor closed.
"""

import unreal


MAP = "/Game/LLK_Boswells_OpeningPass"
PREFIX = "BSW_THIRD_FLOOR_"
TAG = "THIRD_FLOOR"
CUBE = "/Engine/BasicShapes/Cube.Cube"
MATERIAL_DIR = "/Game/LLK/Boswells/Architecture"
FIXTURE_PARENT = MATERIAL_DIR + "/M_LLK_LightFixture"

CEILING_PREFIX = "BSW_UPPER_CEILING_"
CHANDELIER_PREFIX = "BSW_ATRIUM_CHANDELIER"

# ---- measured, not chosen -------------------------------------------------
DECK_Z = 662.0
CEIL_Z0, CEIL_Z1 = 1050.0, 1056.0
ROOF_UNDER = 1487.0
TILE = 300.0
TILE_X0, TILE_Y0 = -4350.0, -2700.0      # the grid's own origin, from labels
STORE_X, STORE_Y = 4350.0, 2700.0

# ---- the office storey, which is already in the map ----------------------
OFFICE_SLAB = "BSW_REALITY_OFFICE_LEVEL"
ELEVATOR_SHAFT = "BSW_REALITY_ELEVATOR_SHAFT"
ELEVATOR_DOOR = "BSW_REALITY_ELEVATOR_DOOR_OFFICE"
SLAB_Z0, SLAB_Z1 = 1120.0, 1142.0        # verified against the actor
DOOR_W, DOOR_H = 160.0, 210.0
WALL_T = 14.0
PARAPET_H = 110.0
SUITE_X0 = SUITE_X1 = SUITE_Y0 = SUITE_Y1 = None   # read off the slab

# ---- the stair ----------------------------------------------------------
# The shaft's x is SEARCHED, not chosen: the first attempt put it at -3300
# and the pre-flight check refused it, because
# BSW_DEPARTMENT_14_BED_VIGNETTE_FRAME is standing there at z 682. Picking
# another number by hand is how a stair ends up through a display bed in a
# render nobody runs. These are the bounds the search may use, set by what
# the suite needs either side of the corridor.
# A NARROW staff stair, and the width is measured rather than preferred.
# A probe for a clear 348 cm column anywhere on the upper deck beside or under
# the slab came back with nothing: the upper stock racking stands on a 500 cm
# pitch (164-170 cm wide, y 662..1738) with a home display vignette in every
# aisle (x +-95 of each 500, y 1558..1742), so the widest free column in the
# whole band is 158 cm. The one that runs the full length of the flight is
# **x -4158..-4014, 144 cm**, between `BSW_REALITY_PILLAR` and the first stock
# run - which is where a department store would put a staff stair anyway.
#
# 116 cm between walls, 92 between handrails. A nine-year-old needs 50.
SHAFT_W = 116.0
TREAD_D = 30.0
RAIL_H = 110.0
TREADS = 27
RISER = (SLAB_Z1 - DECK_Z) / TREADS                  # 480 / 27 = 17.78
SHAFT_SEARCH_X0, SHAFT_SEARCH_X1 = -4144.0, -1700.0

# The flight stops where the service core's own ceiling starts. That lid is a
# single actor 6600 cm long, so punching it would mean destroying and
# rebuilding the whole service hall's roof to make a 144 cm hole. Instead the
# stair tops out at 1142 south of it and the keeper crosses a short landing
# OVER it into the offices - which is also what the building would do.
CORE_CEILING = "BSW_SERVICE_CORE_SERVICE_CEILING"
SHAFT_Y1 = 1540.0                                    # the core ceiling's edge
SHAFT_Y0 = SHAFT_Y1 - TREADS * TREAD_D               # 730, on the west deck

# ---- light, to this project's own bands ---------------------------------
MAINS_TAG = "LLK_Mains"
EMERGENCY_TAG = "LLK_Emergency"
# light_boswells_power_states.py: mains 26 cd / 2600 cm / (255,248,236);
# emergency 1.0..3.0 / 4200 / (150,178,232). These rooms are the deepest
# interior in the building, so the emergency values sit at the dim end and
# the corridor is given the brighter one because a spine you can follow is
# the difference between dark and lost. UNJUDGED: nobody has stood in here.
MAINS_CD = 26.0
MAINS_RADIUS = 1400.0
MAINS_COLOUR = unreal.Color(255, 248, 236, 255)
EMERGENCY_ROOM_CD = 1.4
EMERGENCY_SPINE_CD = 2.2
EMERGENCY_RADIUS = 1600.0
EMERGENCY_COLOUR = unreal.Color(150, 178, 232, 255)
DROP_CM = 26.0

NEW_MATERIALS = {
    "MI_LLK_Office_Wall":    (0.56, 0.54, 0.48),
    "MI_LLK_Office_Ceiling": (0.78, 0.77, 0.73),
}


def require(condition, message):
    if not condition:
        raise RuntimeError(TAG + " " + message)


def say(message):
    unreal.log(TAG + " " + message)


world = unreal.EditorLoadingAndSavingUtils.load_map(MAP)
require(world is not None and world.get_name() == "LLK_Boswells_OpeningPass",
        "wrong map")
actors_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
cube = unreal.EditorAssetLibrary.load_asset(CUBE)
require(isinstance(cube, unreal.StaticMesh), "engine cube missing")

level = actors_sub.get_all_level_actors()
say("actors before %d" % len(level))

# Cleared BEFORE the pre-flight checks, not after them. The first re-run
# searched for a clear column for the stairwell while the PREVIOUS run's
# stairwell was standing in it, picked a different column 140 cm east, and
# then reported the office floor obstructed - by its own partition walls. A
# tool that is only idempotent after its own checks is not idempotent.
gone = 0
for actor in list(level):
    if actor.get_actor_label().startswith(PREFIX):
        if actors_sub.destroy_actor(actor):
            gone += 1
say("cleared %d actor(s) from a previous run" % gone)
level = actors_sub.get_all_level_actors()


def trace(x, y, z_from, z_to):
    result = unreal.SystemLibrary.line_trace_single(
        world, unreal.Vector(x, y, z_from), unreal.Vector(x, y, z_to),
        unreal.TraceTypeQuery.ECC_VISIBILITY, False, [],
        unreal.DrawDebugTrace.NONE, True)
    if result is None:
        return None, "OPEN"
    tup = result.to_tuple()
    return tup[4].z, (tup[9].get_actor_label() if tup[9] else "?")


# ======================================================== check before building

# The shaft footprint has to be empty from the deck to the ceiling, or the
# stair is built through a fixture. Checked BEFORE anything is spawned, so a
# refusal leaves the map exactly as it was.
def obstructions(x0, x1):
    """Everything standing between the deck and the ceiling in a column."""
    found = []
    x = x0 + 20.0
    while x < x1:
        y = SHAFT_Y0 + 20.0
        while y < SHAFT_Y1:
            z, label = trace(x, y, DECK_Z + 20.0, CEIL_Z0 - 20.0)
            if z is not None and not label.startswith(CEILING_PREFIX):
                found.append((x, y, z, label))
            y += 60.0
        x += 60.0
    return found


SHAFT_X0 = None
candidate = SHAFT_SEARCH_X0
while candidate <= SHAFT_SEARCH_X1:
    hits = obstructions(candidate - WALL_T, candidate + SHAFT_W + WALL_T)
    if not hits:
        SHAFT_X0 = candidate
        break
    names = sorted({item[3] for item in hits})
    say("x %.0f refused: %d probe point(s) occupied by %s"
        % (candidate, len(hits), ", ".join(names[:3])))
    candidate += 20.0
require(SHAFT_X0 is not None,
        "no clear %.0f cm column for the stairwell anywhere in x %.0f..%.0f "
        "on the upper deck; something has to be moved before the offices "
        "can be reached on foot" % (SHAFT_W, SHAFT_SEARCH_X0, SHAFT_SEARCH_X1))
SHAFT_X1 = SHAFT_X0 + SHAFT_W
say("the stairwell goes at x %.0f..%.0f, y %.0f..%.0f - clear from the deck "
    "to the ceiling" % (SHAFT_X0, SHAFT_X1, SHAFT_Y0, SHAFT_Y1))

# And the stair's foot has to stand on the upper deck.
foot_z, foot_label = trace((SHAFT_X0 + SHAFT_X1) / 2.0, SHAFT_Y0 + 60.0,
                           DECK_Z + 150.0, DECK_Z - 200.0)
require(foot_z is not None and abs(foot_z - DECK_Z) < 30.0,
        "the stair's foot stands on %s at z %s, not the upper deck at %.0f"
        % (foot_label, "nothing" if foot_z is None else "%.0f" % foot_z, DECK_Z))
say("the stair's foot stands on %s at z %.0f" % (foot_label, foot_z))

# The office level is not built here - it is found, and refused if it is not
# the thing this file was measured against.
def one(label):
    found = [a for a in level if a.get_actor_label() == label]
    require(len(found) == 1,
            "%s is in the level %d times, not once" % (label, len(found)))
    centre, extent = found[0].get_actor_bounds(False)
    return (centre.x - extent.x, centre.x + extent.x,
            centre.y - extent.y, centre.y + extent.y,
            centre.z - extent.z, centre.z + extent.z)


slab = one(OFFICE_SLAB)
require(abs(slab[4] - SLAB_Z0) < 2.0 and abs(slab[5] - SLAB_Z1) < 2.0,
        "%s sits at z %.0f..%.0f, not the %.0f..%.0f this file is built "
        "against" % (OFFICE_SLAB, slab[4], slab[5], SLAB_Z0, SLAB_Z1))
SUITE_X0, SUITE_X1, SUITE_Y0, SUITE_Y1 = slab[0], slab[1], slab[2], slab[3]
say("%s: x %.0f..%.0f y %.0f..%.0f, floor top z %.0f, %.0f x %.0f cm = %.0f m2"
    % (OFFICE_SLAB, SUITE_X0, SUITE_X1, SUITE_Y0, SUITE_Y1, SLAB_Z1,
       SUITE_X1 - SUITE_X0, SUITE_Y1 - SUITE_Y0,
       (SUITE_X1 - SUITE_X0) * (SUITE_Y1 - SUITE_Y0) / 10000.0))
require(SHAFT_SEARCH_X0 >= SUITE_X0 and SHAFT_SEARCH_X1 + SHAFT_W <= SUITE_X1,
        "the stairwell search band x %.0f..%.0f does not fit inside the "
        "slab's x %.0f..%.0f" % (SHAFT_SEARCH_X0, SHAFT_SEARCH_X1 + SHAFT_W,
                                 SUITE_X0, SUITE_X1))
core = one(CORE_CEILING)
say("%s: x %.0f..%.0f y %.0f..%.0f z %.0f..%.0f"
    % (CORE_CEILING, core[0], core[1], core[2], core[3], core[4], core[5]))
require(core[2] >= SHAFT_Y1 - 1.0,
        "%s reaches south to y %.0f, into the flight that ends at y %.0f; it "
        "would have to be cut after all" % (CORE_CEILING, core[2], SHAFT_Y1))
require(core[5] < SLAB_Z0 - 10.0,
        "%s tops out at z %.0f, which the landing at %.0f cannot clear"
        % (CORE_CEILING, core[5], SLAB_Z0))
require(SHAFT_Y1 < SUITE_Y0,
        "the flight ends at y %.0f, not south of the slab's edge at y %.0f"
        % (SHAFT_Y1, SUITE_Y0))
say("the flight ends at y %.0f and a %.0f cm landing crosses the service "
    "hall's roof to the slab at y %.0f"
    % (SHAFT_Y1, SUITE_Y0 - SHAFT_Y1, SUITE_Y0))

shaft_box = one(ELEVATOR_SHAFT)
door_box = one(ELEVATOR_DOOR)
say("%s: x %.0f..%.0f y %.0f..%.0f z %.0f..%.0f"
    % (ELEVATOR_SHAFT, shaft_box[0], shaft_box[1], shaft_box[2],
       shaft_box[3], shaft_box[4], shaft_box[5]))
say("%s: x %.0f..%.0f y %.0f..%.0f z %.0f..%.0f - the slab's east edge is "
    "x %.0f, so the gap this landing closes is %.0f cm"
    % (ELEVATOR_DOOR, door_box[0], door_box[1], door_box[2], door_box[3],
       door_box[4], door_box[5], SUITE_X1, door_box[1] - SUITE_X1))

# The slab must be standing on the upper deck, and clear to the roof.
for cx, cy in ((SUITE_X0 + 100.0, SUITE_Y0 + 100.0),
               (SUITE_X1 - 100.0, SUITE_Y0 + 100.0),
               (SUITE_X0 + 100.0, SUITE_Y1 - 100.0),
               (SUITE_X1 - 100.0, SUITE_Y1 - 100.0),
               ((SUITE_X0 + SUITE_X1) / 2.0, (SUITE_Y0 + SUITE_Y1) / 2.0)):
    down, label = trace(cx, cy, SLAB_Z1 + 150.0, SLAB_Z0 - 50.0)
    require(down is not None and abs(down - SLAB_Z1) < 4.0,
            "the office floor is not under (%.0f,%.0f): %s at z %s"
            % (cx, cy, label, "nothing" if down is None else "%.0f" % down))
    up, up_label = trace(cx, cy, SLAB_Z1 + 20.0, 2200.0)
    require(up is not None and up - SLAB_Z1 > 300.0,
            "only %s cm of headroom over the office floor at (%.0f,%.0f)"
            % ("no ceiling and" if up is None else "%.0f" % (up - SLAB_Z1),
               cx, cy))
say("the office floor stands at z %.0f with %.0f cm clear under the roof"
    % (SLAB_Z1, ROOF_UNDER - SLAB_Z1))


# ================================================================= materials

def ensure_material(name, colour):
    path = MATERIAL_DIR + "/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        existing = unreal.EditorAssetLibrary.load_asset(path)
        if isinstance(existing, unreal.MaterialInstanceConstant):
            return existing
    parent = unreal.EditorAssetLibrary.load_asset(FIXTURE_PARENT)
    require(isinstance(parent, unreal.Material), "parent material missing")
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    mat = tools.create_asset(name, MATERIAL_DIR,
                             unreal.MaterialInstanceConstant,
                             unreal.MaterialInstanceConstantFactoryNew())
    require(mat is not None, "could not create " + path)
    unreal.MaterialEditingLibrary.set_material_instance_parent(mat, parent)
    unreal.MaterialEditingLibrary.set_material_instance_vector_parameter_value(
        mat, "BaseColour",
        unreal.LinearColor(colour[0], colour[1], colour[2], 1.0))
    unreal.MaterialEditingLibrary.set_material_instance_scalar_parameter_value(
        mat, "Emissive", 0.0)
    unreal.MaterialEditingLibrary.update_material_instance(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat)
    say("created material %s" % name)
    return mat


MATS = {name: ensure_material(name, colour)
        for name, colour in NEW_MATERIALS.items()}
for name in ("MI_LLK_Carpet_Service", "MI_LLK_Soffit_Structure"):
    asset = unreal.EditorAssetLibrary.load_asset(MATERIAL_DIR + "/" + name)
    require(isinstance(asset, unreal.MaterialInterface), "missing " + name)
    MATS[name] = asset

WALL_MAT = MATS["MI_LLK_Office_Wall"]
CEIL_MAT = MATS["MI_LLK_Office_Ceiling"]
FLOOR_MAT = MATS["MI_LLK_Carpet_Service"]
STRUCT_MAT = MATS["MI_LLK_Soffit_Structure"]

# The cap has to be the same tile as the ceiling it completes, so it is read
# off an existing tile rather than chosen.
tiles = [a for a in level if a.get_actor_label().startswith(CEILING_PREFIX)]
require(len(tiles) > 300, "only %d upper ceiling tiles; the field changed"
        % len(tiles))
sample = tiles[0].get_components_by_class(unreal.StaticMeshComponent)[0]
TILE_MAT = sample.get_material(0)
require(TILE_MAT is not None, "the upper ceiling tiles carry no material")
say("%d ceiling tiles, material %s" % (len(tiles), TILE_MAT.get_name()))


# ================================================================== placing

placed = []




def box(label, x0, x1, y0, y1, z0, z1, material, collision=True):
    require(x1 > x0 and y1 > y0 and z1 > z0,
            "degenerate box %s (%.0f..%.0f, %.0f..%.0f, %.0f..%.0f)"
            % (label, x0, x1, y0, y1, z0, z1))
    full = PREFIX + label
    actor = actors_sub.spawn_actor_from_class(
        unreal.StaticMeshActor,
        unreal.Vector((x0 + x1) / 2.0, (y0 + y1) / 2.0, (z0 + z1) / 2.0),
        unreal.Rotator())
    require(actor is not None, "could not spawn " + full)
    actor.set_actor_label(full)
    comp = actor.get_components_by_class(unreal.StaticMeshComponent)[0]
    comp.set_mobility(unreal.ComponentMobility.STATIC)
    if comp.static_mesh != cube:
        require(comp.set_static_mesh(cube), "mesh assignment failed " + full)
    actor.set_actor_scale3d(unreal.Vector((x1 - x0) / 100.0, (y1 - y0) / 100.0,
                                          (z1 - z0) / 100.0))
    comp.set_material(0, material)
    if not collision:
        actor.set_actor_enable_collision(False)
        comp.set_collision_profile_name("NoCollision")
        comp.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    placed.append(full)
    return actor


def lamp(label, x, y, z, tag, candelas, radius, colour):
    full = PREFIX + label
    light = actors_sub.spawn_actor_from_class(
        unreal.PointLight, unreal.Vector(x, y, z), unreal.Rotator())
    require(light is not None, "could not spawn " + full)
    light.set_actor_label(full)
    light.set_editor_property("tags", [tag])
    comp = light.get_component_by_class(unreal.PointLightComponent)
    comp.set_editor_property("intensity", candelas)
    comp.set_editor_property("intensity_units", unreal.LightUnits.CANDELAS)
    comp.set_editor_property("attenuation_radius", radius)
    comp.set_editor_property("light_color", colour)
    comp.set_editor_property("cast_shadows", False)
    comp.set_editor_property("source_radius", 400.0)
    comp.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE)
    # Visibility, not affects_world: ULLKPowerSubsystem::ApplyToLights toggles
    # ULightComponent::SetVisibility, so the authored default IS the power
    # state. A mains light left visible here would burn with the breaker off,
    # which is the whole defect
    # docs/FINDINGS-FIFTY-LIGHTS-ON-NO-CIRCUIT.md is about.
    comp.set_visibility(tag != MAINS_TAG)
    placed.append(full)
    return light




def wall(label, axis, fixed_lo, fixed_hi, run_lo, run_hi, z0, z1,
         openings, material):
    """A wall along one axis, broken by doorways, with a header over each.

    `openings` are (centre, width) along the running axis. Written once
    because the suite has eight of them, and a wall assembled by hand in
    eight places is a wall with a hole in it somewhere.
    """
    cuts = []
    for centre, width in sorted(openings):
        lo = max(centre - width / 2.0, run_lo)
        hi = min(centre + width / 2.0, run_hi)
        if hi > lo:
            cuts.append((lo, hi))

    def emit(name, a, b, za, zb):
        if b - a <= 1.0 or zb - za <= 1.0:
            return
        if axis == "y":
            box(name, fixed_lo, fixed_hi, a, b, za, zb, material)
        else:
            box(name, a, b, fixed_lo, fixed_hi, za, zb, material)

    edge = run_lo
    for index, (lo, hi) in enumerate(cuts):
        emit("%s_S%d" % (label, index), edge, lo, z0, z1)
        emit("%s_HEAD%d" % (label, index), lo, hi, z0 + DOOR_H, z1)
        edge = hi
    emit("%s_SEND" % label, edge, run_hi, z0, z1)


# ---------------------------------------------- 1. complete the 1050 ceiling

# Every cell the 300 cm grid should have and does not, filled only where a
# trace from just under the ceiling plane reaches the roof. That rule is what
# keeps this from roofing the service core, which has its own lid at 1025, and
# it is measured rather than listed.
def cell_of(x, y):
    return (int((x - TILE_X0) // TILE), int((y - TILE_Y0) // TILE))


existing = set()
for actor in tiles:
    centre, _ = actor.get_actor_bounds(False)
    existing.add(cell_of(centre.x, centre.y))
say("%d distinct ceiling grid cells occupied" % len(existing))

SHAFT_OPEN_X0 = TILE_X0 + TILE * int((SHAFT_X0 - WALL_T - TILE_X0) / TILE)
SHAFT_OPEN_X1 = TILE_X0 + TILE * (int((SHAFT_X1 + WALL_T - TILE_X0) / TILE) + 1)
SHAFT_OPEN_Y0 = TILE_Y0 + TILE * int((SHAFT_Y0 - TILE_Y0) / TILE)
SHAFT_OPEN_Y1 = TILE_Y0 + TILE * (int((SHAFT_Y1 - TILE_Y0) / TILE) + 1)
say("the stairwell takes the ceiling out over x %.0f..%.0f y %.0f..%.0f"
    % (SHAFT_OPEN_X0, SHAFT_OPEN_X1, SHAFT_OPEN_Y0, SHAFT_OPEN_Y1))

missing = []
cx = TILE_X0 + TILE / 2.0
while cx < STORE_X:
    cy = TILE_Y0 + TILE / 2.0
    while cy < STORE_Y:
        key = cell_of(cx, cy)
        in_shaft = (SHAFT_OPEN_X0 <= cx <= SHAFT_OPEN_X1
                    and SHAFT_OPEN_Y0 <= cy <= SHAFT_OPEN_Y1)
        if key not in existing and not in_shaft:
            z, _ = trace(cx, cy, CEIL_Z0 - 50.0, 2200.0)
            if z is None or z > CEIL_Z1 + 100.0:
                missing.append((cx, cy))
        cy += TILE
    cx += TILE

say("CAP: %d grid cell(s) open to the roof" % len(missing))
for cx, cy in missing:
    box("CAP_%d_%d" % (int(cx), int(cy)),
        cx - TILE / 2.0, cx + TILE / 2.0, cy - TILE / 2.0, cy + TILE / 2.0,
        CEIL_Z0, CEIL_Z1, TILE_MAT)
if missing:
    cap_xs = [c[0] for c in missing]
    cap_ys = [c[1] for c in missing]
    say("CAP covers x %.0f..%.0f y %.0f..%.0f"
        % (min(cap_xs) - 150.0, max(cap_xs) + 150.0,
           min(cap_ys) - 150.0, max(cap_ys) + 150.0))


# ------------------------- 1b. and a second pass, driven by the probe itself

# The grid pass closed the atrium - 18 cells, exactly x -450..450, y -900..900.
# It did NOT close a 19 m slot at x -4000, y -2050..-400, because every one of
# the 402 cells there is occupied: the tiles are present and a trace from the
# deck goes straight through them anyway. Whatever the cause - a tile field
# authored off its own labelled pitch, or collision narrower than the mesh -
# the grid is the wrong thing to ask. So the second pass asks the only
# question that matters: **standing on the second floor, can you see the
# roof?**
#
# Patches sit at 1044..1056, six centimetres below the tile plane, so they
# overlap the tiles without two coplanar faces fighting over the same pixels.
# From a deck four metres down a 6 cm reveal is not visible; a strip of sky
# is.

def leak_points(step):
    """Every point on the second floor that still sees the roof."""
    found = []
    px = -4300.0
    while px < STORE_X:
        py = -2650.0
        while py < STORE_Y:
            if not (SHAFT_OPEN_X0 - 1.0 <= px <= SHAFT_OPEN_X1 + 1.0
                    and SHAFT_OPEN_Y0 - 1.0 <= py <= SHAFT_OPEN_Y1 + 1.0):
                z, label = trace(px, py, DECK_Z + 40.0, 2200.0)
                if z is None or z > CEIL_Z1 + 100.0:
                    found.append((px, py, z, label))
            py += step
        px += step
    return found


def groups_of(points, step):
    """Contiguous runs, so each gets one patch instead of overlapping ones."""
    remaining = {(p[0], p[1]) for p in points}
    out = []
    while remaining:
        seed = remaining.pop()
        cluster = [seed]
        queue = [seed]
        while queue:
            cx, cy = queue.pop()
            for dx in (-step, 0.0, step):
                for dy in (-step, 0.0, step):
                    neighbour = (cx + dx, cy + dy)
                    if neighbour in remaining:
                        remaining.remove(neighbour)
                        cluster.append(neighbour)
                        queue.append(neighbour)
        out.append(cluster)
    return out


# A BACKING LAYER, not 442 patches.
#
# The patch-and-re-probe loop worked and its result was wrong. At one pitch it
# found a 19 m slot at x -4000; at three pitches it found **442 separate
# single-point leaks** scattered across the whole field, and dutifully placed
# 442 one-metre squares. Most of those are a ray slipping between two tiles
# that abut exactly, not holes anyone could see - and a store with 442 metre
# squares dropped under its ceiling would be a worse-looking fix than the
# defect.
#
# So the field gets one continuous layer six centimetres ABOVE the tile plane
# instead. Above, not below: the tiles stay the surface a keeper sees, and a
# seam between two of them now shows a dark reveal rather than the roof. Four
# boxes, cut round the stairwell, and the probe that found the 442 becomes
# pure verification with nothing left to find.
for label, bx0, bx1, by0, by1 in (
        ("BACKER_W", -STORE_X, SHAFT_X0 - WALL_T, -STORE_Y, STORE_Y),
        ("BACKER_E", SHAFT_X1 + WALL_T, STORE_X, -STORE_Y, STORE_Y),
        ("BACKER_S", SHAFT_X0 - WALL_T, SHAFT_X1 + WALL_T, -STORE_Y, SHAFT_Y0),
        ("BACKER_N", SHAFT_X0 - WALL_T, SHAFT_X1 + WALL_T, SHAFT_Y1, STORE_Y)):
    box(label, bx0, bx1, by0, by1, CEIL_Z1, CEIL_Z1 + 6.0, TILE_MAT)
say("ceiling backing layer at z %.0f..%.0f, cut round the stairwell"
    % (CEIL_Z1, CEIL_Z1 + 6.0))


# -------------------------------------------- 2. re-hang the chandelier

# Idempotent by construction: the delta is measured from where the family is,
# so a second run moves it by nothing. A fixed -406 would have driven it
# through the lower floor on the third run.
chandelier = [a for a in actors_sub.get_all_level_actors()
              if a.get_actor_label().startswith(CHANDELIER_PREFIX)]
require(len(chandelier) >= 40,
        "only %d chandelier actors; the fitting changed" % len(chandelier))
tops, bottoms = [], []
for actor in chandelier:
    centre, extent = actor.get_actor_bounds(False)
    tops.append(centre.z + extent.z)
    bottoms.append(centre.z - extent.z)
top, bottom = max(tops), min(bottoms)
target_top = CEIL_Z0 - 6.0
delta = target_top - top
if abs(delta) < 1.0:
    say("the chandelier is already hung under the cap at z %.0f" % top)
else:
    for actor in chandelier:
        here = actor.get_actor_location()
        actor.set_actor_location(
            unreal.Vector(here.x, here.y, here.z + delta), False, False)
    say("moved the chandelier %.0f cm: z %.0f..%.0f becomes %.0f..%.0f"
        % (delta, bottom, top, bottom + delta, top + delta))
    bottom, top = bottom + delta, top + delta
require(bottom > 120.0,
        "the chandelier's foot would sit at z %.0f, in reach of the lower "
        "floor" % bottom)


# --------------------------------------------- 3. the stairwell, bottom up

# The tiles that are in the way, out. Reported one by one because a re-run
# finds none, and a run that silently removed a different six would be
# invisible in a clean log.
removed = 0
for actor in list(actors_sub.get_all_level_actors()):
    if not actor.get_actor_label().startswith(CEILING_PREFIX):
        continue
    centre, extent = actor.get_actor_bounds(False)
    if (centre.x - extent.x < SHAFT_X1 + WALL_T
            and centre.x + extent.x > SHAFT_X0 - WALL_T
            and centre.y - extent.y < SHAFT_Y1
            and centre.y + extent.y > SHAFT_Y0):
        say("stairwell removes %s" % actor.get_actor_label())
        if actors_sub.destroy_actor(actor):
            removed += 1
say("stairwell removed %d ceiling tile(s)" % removed)

# and the collar that closes what is left of that opening
box("COLLAR_W", SHAFT_OPEN_X0, SHAFT_X0 - WALL_T,
    SHAFT_OPEN_Y0, SHAFT_OPEN_Y1, CEIL_Z0, CEIL_Z1, TILE_MAT)
box("COLLAR_E", SHAFT_X1 + WALL_T, SHAFT_OPEN_X1,
    SHAFT_OPEN_Y0, SHAFT_OPEN_Y1, CEIL_Z0, CEIL_Z1, TILE_MAT)
box("COLLAR_S", SHAFT_X0 - WALL_T, SHAFT_X1 + WALL_T,
    SHAFT_OPEN_Y0, SHAFT_Y0, CEIL_Z0, CEIL_Z1, TILE_MAT)
box("COLLAR_N", SHAFT_X0 - WALL_T, SHAFT_X1 + WALL_T,
    SHAFT_Y1, SHAFT_OPEN_Y1, CEIL_Z0, CEIL_Z1, TILE_MAT)

# the shaft. Walls run from the deck to the roof underside rather than to a
# lid: the stair punches the 1050 ceiling plane, so the volume it cuts is 825
# cm tall at the bottom and 345 at the top, which is what a staff stair
# through a plenum in a 1487 roof actually looks like. A lid would need to sit
# above the top tread and below the roof, and there is nothing it would do.
box("SHAFT_WALL_W", SHAFT_X0 - WALL_T, SHAFT_X0, SHAFT_Y0, SHAFT_Y1,
    DECK_Z, ROOF_UNDER, WALL_MAT)
box("SHAFT_WALL_E", SHAFT_X1, SHAFT_X1 + WALL_T, SHAFT_Y0, SHAFT_Y1,
    DECK_Z, ROOF_UNDER, WALL_MAT)
# The south face is the way in from the deck: a 210 cm doorway, wall above it.
box("SHAFT_HEADER_S", SHAFT_X0 - WALL_T, SHAFT_X1 + WALL_T,
    SHAFT_Y0, SHAFT_Y0 + WALL_T, DECK_Z + DOOR_H, ROOF_UNDER, WALL_MAT)

# the flight. Treads first, then a rail that follows them: a single beam from
# the bottom step to the top is not a handrail, which
# build_galleria_upper_level.py found out in a render.
for index in range(TREADS):
    z_top = DECK_Z + (index + 1) * RISER
    y0 = SHAFT_Y0 + index * TREAD_D
    box("STAIR_TREAD_%02d" % index, SHAFT_X0, SHAFT_X1,
        y0, y0 + TREAD_D + 4.0,
        max(DECK_Z + index * RISER - 10.0, DECK_Z), z_top, STRUCT_MAT)
    for side, rail in (("W", (SHAFT_X0, SHAFT_X0 + 12.0)),
                       ("E", (SHAFT_X1 - 12.0, SHAFT_X1))):
        box("STAIR_RAIL_%s_%02d" % (side, index), rail[0], rail[1],
            y0, y0 + TREAD_D + 4.0, z_top + 24.0, z_top + 24.0 + RAIL_H,
            STRUCT_MAT)
say("%d treads at %.2f cm rise, %.0f cm run, z %.0f -> %.0f"
    % (TREADS, RISER, TREADS * TREAD_D, DECK_Z, DECK_Z + TREADS * RISER))

# The landing over the service hall's roof: 310 cm of flat floor at the slab's
# own level, from the head of the flight to the slab's south edge. Parapets
# both sides, because at 1142 with the ceiling 92 cm below you an unguarded
# edge is a fall the player cannot see coming.
box("STAIR_LANDING", SHAFT_X0, SHAFT_X1, SHAFT_Y1, SUITE_Y0,
    SLAB_Z0, SLAB_Z1, FLOOR_MAT)
for side, rail in (("W", (SHAFT_X0 - WALL_T, SHAFT_X0)),
                   ("E", (SHAFT_X1, SHAFT_X1 + WALL_T))):
    box("LANDING_RAIL_" + side, rail[0], rail[1], SHAFT_Y1, SUITE_Y0,
        SLAB_Z1, SLAB_Z1 + PARAPET_H, WALL_MAT)
say("a %.0f cm landing at z %.0f crosses from the flight to the slab"
    % (SUITE_Y0 - SHAFT_Y1, SLAB_Z1))


# -------------------------------------- 4. rooms on the floor that was there

IN_X0, IN_X1 = SUITE_X0 + WALL_T, SUITE_X1 - WALL_T
IN_Y0, IN_Y1 = SUITE_Y0 + WALL_T, SUITE_Y1 - WALL_T
STAIR_DOOR_AT = (SHAFT_X0 + SHAFT_X1) / 2.0
LANDING_DOOR_AT = SUITE_X1 - 100.0

# A single-loaded plan, because the slab is only 750 cm deep: one corridor
# along its south edge, four offices off the north side of it. The corridor is
# where the stair arrives and where the landing to the elevator leaves, so
# everything on this floor is one line a keeper can walk without choosing.
CORRIDOR_Y1 = IN_Y0 + 300.0
ROOM_Y0 = CORRIDOR_Y1 + WALL_T
ROOMS = 4
ROOM_W = (IN_X1 - IN_X0 - (ROOMS - 1) * WALL_T) / ROOMS

# perimeter, floor to roof. The slab had four unguarded edges before this.
box("WALL_W", SUITE_X0, SUITE_X0 + WALL_T, SUITE_Y0, SUITE_Y1,
    SLAB_Z1, ROOF_UNDER, WALL_MAT)
box("WALL_E", SUITE_X1 - WALL_T, SUITE_X1, SUITE_Y0, SUITE_Y1,
    SLAB_Z1, ROOF_UNDER, WALL_MAT)
box("WALL_N", SUITE_X0, SUITE_X1, SUITE_Y1 - WALL_T, SUITE_Y1,
    SLAB_Z1, ROOF_UNDER, WALL_MAT)
wall("WALL_S", "x", SUITE_Y0, SUITE_Y0 + WALL_T, SUITE_X0, SUITE_X1,
     SLAB_Z1, ROOF_UNDER,
     [(STAIR_DOOR_AT, DOOR_W), (LANDING_DOOR_AT, DOOR_W)], WALL_MAT)

room_spans = []
for index in range(ROOMS):
    x0 = IN_X0 + index * (ROOM_W + WALL_T)
    room_spans.append((x0, x0 + ROOM_W))
    if index:
        box("OFFICE_%d_DIVIDER" % index, x0 - WALL_T, x0, ROOM_Y0, IN_Y1,
            SLAB_Z1, ROOF_UNDER, WALL_MAT)
wall("CORRIDOR_WALL_N", "x", CORRIDOR_Y1, ROOM_Y0, SUITE_X0, SUITE_X1,
     SLAB_Z1, ROOF_UNDER,
     [((a + b) / 2.0, DOOR_W) for a, b in room_spans], WALL_MAT)
say("%d offices, each %.0f x %.0f cm = %.0f m2, off a %.0f cm corridor"
    % (ROOMS, ROOM_W, IN_Y1 - ROOM_Y0, ROOM_W * (IN_Y1 - ROOM_Y0) / 10000.0,
       CORRIDOR_Y1 - IN_Y0))


# ------------------------- 4b. the landing the elevator door has never had

# `BSW_REALITY_ELEVATOR_DOOR_OFFICE` is modelled at z 1144..1394 on the east
# face of a SOLID shaft, with the office slab 300 cm away on the far side of
# it and no floor in front of it at all. This walks round the shaft's south
# side to reach it. It does not make the elevator stop there - ALLKStoreElevator
# has two stops and this file does not touch them - it makes the door a door
# rather than a picture of one.
# The slab's east edge is x -1500; the door is at x -480..-520 on the EAST
# face of a shaft that runs x -1200..-500. So the walk leaves the suite
# through its south wall, runs east along y 1750..1850 under the slab's edge
# and south of the shaft, then turns north up the shaft's east face to the
# door. 1020 cm of floor that has never existed.
LAND_S_Y0, LAND_S_Y1 = SUITE_Y0 - 100.0, SUITE_Y0
LAND_W_X = SUITE_X1 - 250.0                       # under the suite's doorway
LAND_E_X0 = shaft_box[1]                          # the shaft's east face
LAND_E_X1 = LAND_E_X0 + 220.0
LAND_N_Y = door_box[3] + 70.0
box("LANDING_S", LAND_W_X, LAND_E_X1, LAND_S_Y0, LAND_S_Y1,
    SLAB_Z0, SLAB_Z1, FLOOR_MAT)
box("LANDING_E", LAND_E_X0, LAND_E_X1, LAND_S_Y1, LAND_N_Y,
    SLAB_Z0, SLAB_Z1, FLOOR_MAT)
# parapets on every open edge, because a 1142 platform with no rail is a fall
# the player cannot see coming.
box("LANDING_PARAPET_S", LAND_W_X, LAND_E_X1, LAND_S_Y0, LAND_S_Y0 + WALL_T,
    SLAB_Z1, SLAB_Z1 + PARAPET_H, WALL_MAT)
box("LANDING_PARAPET_W", LAND_W_X, LAND_W_X + WALL_T, LAND_S_Y0, LAND_S_Y1,
    SLAB_Z1, SLAB_Z1 + PARAPET_H, WALL_MAT)
box("LANDING_PARAPET_E", LAND_E_X1 - WALL_T, LAND_E_X1, LAND_S_Y0, LAND_N_Y,
    SLAB_Z1, SLAB_Z1 + PARAPET_H, WALL_MAT)
box("LANDING_PARAPET_N", LAND_E_X0, LAND_E_X1, LAND_N_Y - WALL_T, LAND_N_Y,
    SLAB_Z1, SLAB_Z1 + PARAPET_H, WALL_MAT)
# the stretch of the landing's north edge between the slab and the shaft,
# which is open air down to the ceiling 92 cm below
if shaft_box[0] > SUITE_X1 + WALL_T:
    box("LANDING_PARAPET_GAP", SUITE_X1, shaft_box[0],
        LAND_S_Y1 - WALL_T, LAND_S_Y1, SLAB_Z1, SLAB_Z1 + PARAPET_H, WALL_MAT)
say("landing: x %.0f..%.0f along y %.0f..%.0f, then x %.0f..%.0f north to "
    "the door at y %.0f..%.0f"
    % (LAND_W_X, LAND_E_X1, LAND_S_Y0, LAND_S_Y1, LAND_E_X0, LAND_E_X1,
       door_box[2], door_box[3]))


# ------------------------------------------------------------- 5. the light

LIGHT_Z = ROOF_UNDER - DROP_CM
lights = 0
for index, span in enumerate(room_spans):
    x = (span[0] + span[1]) / 2.0
    y = (ROOM_Y0 + IN_Y1) / 2.0
    lamp("MAINS_OFFICE_%d" % index, x, y, LIGHT_Z, MAINS_TAG,
         MAINS_CD, MAINS_RADIUS, MAINS_COLOUR)
    lamp("EMERGENCY_OFFICE_%d" % index, x, y, LIGHT_Z, EMERGENCY_TAG,
         EMERGENCY_ROOM_CD, EMERGENCY_RADIUS, EMERGENCY_COLOUR)
    lights += 2
for index, frac in enumerate((0.15, 0.5, 0.85)):
    x = IN_X0 + (IN_X1 - IN_X0) * frac
    y = (IN_Y0 + CORRIDOR_Y1) / 2.0
    lamp("MAINS_CORRIDOR_%d" % index, x, y, LIGHT_Z, MAINS_TAG,
         MAINS_CD, MAINS_RADIUS, MAINS_COLOUR)
    lamp("EMERGENCY_CORRIDOR_%d" % index, x, y, LIGHT_Z, EMERGENCY_TAG,
         EMERGENCY_SPINE_CD, EMERGENCY_RADIUS, EMERGENCY_COLOUR)
    lights += 2
lamp("MAINS_LANDING", (LAND_E_X0 + LAND_E_X1) / 2.0,
     (door_box[2] + door_box[3]) / 2.0, LIGHT_Z, MAINS_TAG,
     MAINS_CD, MAINS_RADIUS, MAINS_COLOUR)
lamp("EMERGENCY_LANDING", (LAND_E_X0 + LAND_E_X1) / 2.0,
     (door_box[2] + door_box[3]) / 2.0, LIGHT_Z, EMERGENCY_TAG,
     EMERGENCY_SPINE_CD, EMERGENCY_RADIUS, EMERGENCY_COLOUR)
lights += 2

# The shaft. Two emergency lamps down the run rather than one at the head,
# because the bottom tread is 480 cm below the top and the only route between
# two floors must not be the darkest thing on either of them.
lamp("EMERGENCY_STAIR_LOW", STAIR_DOOR_AT, SHAFT_Y0 + 90.0, DECK_Z + 240.0,
     EMERGENCY_TAG, EMERGENCY_SPINE_CD, EMERGENCY_RADIUS, EMERGENCY_COLOUR)
lamp("EMERGENCY_STAIR_HIGH", STAIR_DOOR_AT, SHAFT_Y1 - 140.0, SLAB_Z1 + 200.0,
     EMERGENCY_TAG, EMERGENCY_SPINE_CD, EMERGENCY_RADIUS, EMERGENCY_COLOUR)
lamp("MAINS_STAIR", STAIR_DOOR_AT, (SHAFT_Y0 + SHAFT_Y1) / 2.0,
     DECK_Z + 600.0, MAINS_TAG, MAINS_CD, MAINS_RADIUS, MAINS_COLOUR)
lights += 3
say("%d lights placed: mains invisible by default, emergency on" % lights)


# The probe that found the 442, kept as the thing that proves the backing
# layer did its job. Three pitches, because one pitch is a guess about how
# narrow the narrowest slot is: a 50 cm grid closed a 19 m slot at x -4000 and
# walked straight past a thinner one at x -1075 that a 75 cm grid had found.
PROBE_PITCHES = (50.0, 75.0, 37.0)


def leak_points(step):
    """Every point on the second floor that still sees the roof."""
    found = []
    px = -4300.0
    while px < STORE_X:
        py = -2650.0
        while py < STORE_Y:
            if not (SHAFT_OPEN_X0 - 1.0 <= px <= SHAFT_OPEN_X1 + 1.0
                    and SHAFT_OPEN_Y0 - 1.0 <= py <= SHAFT_OPEN_Y1 + 1.0):
                z, label = trace(px, py, DECK_Z + 40.0, 2200.0)
                if z is None or z > CEIL_Z1 + 100.0:
                    found.append((px, py, z, label))
            py += step
        px += step
    return found


def all_leaks():
    """Leak points at every pitch, keyed so one point is not counted twice."""
    seen = {}
    for pitch in PROBE_PITCHES:
        for point in leak_points(pitch):
            seen[(round(point[0]), round(point[1]))] = point
    return list(seen.values())


# ============================================================ verification

# Each of these is a thing that would make the floor unplayable rather than
# merely wrong, and each is asked of the world rather than of the constants
# that built it.

after = {}
for actor in actors_sub.get_all_level_actors():
    after.setdefault(actor.get_actor_label(), []).append(actor)
for label in placed:
    require(len(after.get(label, [])) == 1,
            "%s is not in the level exactly once after the run" % label)

# (a) "the second floor ceiling is going to be all level". Nothing standing on
# the upper deck may still see the roof, except inside the stairwell.
# The same probe the patching loop used, asked once more after everything
# else in this file has been placed.
leaks = all_leaks()
for leak in leaks[:16]:
    say("LEAK (%.0f,%.0f) sees %s at z %s"
        % (leak[0], leak[1], leak[3],
           "nothing" if leak[2] is None else "%.0f" % leak[2]))
require(not leaks,
        "%d point(s) on the second floor still look straight up at the roof"
        % len(leaks))
say("the second-floor ceiling is level everywhere outside the stairwell")

# (b) the chandelier hangs below the cap and above the lower floor
chand_top, chand_bottom = -1e9, 1e9
for actor in actors_sub.get_all_level_actors():
    if not actor.get_actor_label().startswith(CHANDELIER_PREFIX):
        continue
    centre, extent = actor.get_actor_bounds(False)
    chand_top = max(chand_top, centre.z + extent.z)
    chand_bottom = min(chand_bottom, centre.z - extent.z)
require(chand_top <= CEIL_Z0 + 1.0,
        "the chandelier's mount is at z %.0f, still above the ceiling it is "
        "meant to hang from" % chand_top)
require(chand_bottom > 400.0,
        "the chandelier's foot is at z %.0f" % chand_bottom)
say("the chandelier hangs z %.0f..%.0f, under a %.0f cap, over the void"
    % (chand_bottom, chand_top, CEIL_Z0))

# (c) every tread is stood on by a trace from above it, and the rise is even
previous = DECK_Z
for index in range(TREADS):
    y = SHAFT_Y0 + index * TREAD_D + TREAD_D / 2.0
    z, label = trace(STAIR_DOOR_AT, y, DECK_Z + (index + 1) * RISER + 80.0,
                     DECK_Z - 50.0)
    require(z is not None, "nothing under tread %d" % index)
    require(label.startswith(PREFIX), "tread %d stands on %s" % (index, label))
    require(z - previous < 30.0,
            "tread %d is %.0f cm above the one before it, which a 134 cm "
            "child cannot climb" % (index, z - previous))
    previous = z
require(abs(previous - SLAB_Z1) < 20.0,
        "the top tread finishes at z %.0f, not the office floor at %.0f"
        % (previous, SLAB_Z1))
say("%d treads, top at z %.0f, no step over 30 cm" % (TREADS, previous))

# (d) the stair head opens into the corridor
through = unreal.SystemLibrary.line_trace_single(
    world, unreal.Vector(STAIR_DOOR_AT, SHAFT_Y1 - 40.0, SLAB_Z1 + 100.0),
    unreal.Vector(STAIR_DOOR_AT, SUITE_Y0 + 250.0, SLAB_Z1 + 100.0),
    unreal.TraceTypeQuery.ECC_VISIBILITY, False, [], unreal.DrawDebugTrace.NONE,
    True)
require(through is None,
        "the stair head is walled off from the corridor by %s"
        % (through.to_tuple()[9].get_actor_label() if through else "?"))
say("the stair head opens into the corridor")

# (d2) and the landing it crosses to get there has floor under all of it
y = SHAFT_Y1 + 20.0
while y < SUITE_Y0:
    down, label = trace(STAIR_DOOR_AT, y, SLAB_Z1 + 150.0, SLAB_Z0 - 60.0)
    require(down is not None and abs(down - SLAB_Z1) < 5.0,
            "the landing has no floor at y %.0f: %s at z %s"
            % (y, label, "nothing" if down is None else "%.0f" % down))
    y += 60.0
say("the landing carries from y %.0f to the slab at y %.0f"
    % (SHAFT_Y1, SUITE_Y0))

# (e) every office has floor, headroom and a door onto the corridor
for index, span in enumerate(room_spans):
    x = (span[0] + span[1]) / 2.0
    y = (ROOM_Y0 + IN_Y1) / 2.0
    down, label = trace(x, y, SLAB_Z1 + 200.0, SLAB_Z0 - 100.0)
    require(down is not None and abs(down - SLAB_Z1) < 5.0,
            "office %d has no floor under it (%s at z %s)"
            % (index, label, "nothing" if down is None else "%.0f" % down))
    up, up_label = trace(x, y, SLAB_Z1 + 20.0, 2200.0)
    require(up is not None and up - SLAB_Z1 > 300.0,
            "office %d has %s cm of headroom"
            % (index, "no ceiling and" if up is None
               else "%.0f" % (up - SLAB_Z1)))
    doorway = unreal.SystemLibrary.line_trace_single(
        world, unreal.Vector(x, IN_Y0 + 150.0, SLAB_Z1 + 100.0),
        unreal.Vector(x, IN_Y1 - 150.0, SLAB_Z1 + 100.0),
        unreal.TraceTypeQuery.ECC_VISIBILITY, False, [],
        unreal.DrawDebugTrace.NONE, True)
    require(doorway is None,
            "office %d has no way in: %s blocks its doorway"
            % (index, doorway.to_tuple()[9].get_actor_label()
               if doorway else "?"))
    say("office %d: floor %.0f, ceiling %.0f (%.0f cm clear), door clear"
        % (index, down, up, up - SLAB_Z1))

# (f) the landing: floor all the way from the suite to the elevator door
walk = []
x = LAND_W_X + 40.0
while x < LAND_E_X1 - 20.0:
    walk.append((x, (LAND_S_Y0 + LAND_S_Y1) / 2.0))
    x += 100.0
y = LAND_S_Y1 + 40.0
while y < LAND_N_Y - 20.0:
    walk.append(((LAND_E_X0 + LAND_E_X1) / 2.0, y))
    y += 100.0
walk.append((LANDING_DOOR_AT, SUITE_Y0 - 50.0))
for x, y in walk:
    down, label = trace(x, y, SLAB_Z1 + 200.0, SLAB_Z0 - 200.0)
    require(down is not None and abs(down - SLAB_Z1) < 5.0,
            "the walk to the elevator door breaks at (%.0f,%.0f): %s at z %s"
            % (x, y, label, "nothing" if down is None else "%.0f" % down))
say("the office elevator door can be stood in front of for the first time, "
    "at x %.0f..%.0f y %.0f..%.0f"
    % (LAND_E_X0, LAND_E_X1, door_box[2], door_box[3]))

say("placed %d actor(s)" % len(placed))
saved = unreal.EditorLoadingAndSavingUtils.save_map(world, MAP)
say("SAVED=%s" % bool(saved))
require(bool(saved), "the map did not save")
