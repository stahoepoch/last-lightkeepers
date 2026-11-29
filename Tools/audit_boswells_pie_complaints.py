"""Chris walked the opening map and three things were wrong. Measure them.

2026-11-29, after the first PIE walk of the dressed floor:

> *"a lot of stuff is floating around, pathways are sometimes blocked by
> clothing ... but i also kept getting teleporting upstairs when i stepped
> on a black square there."*

This reads the map and writes nothing. It answers two of the three in the
geometry, because both are properties of placed actors rather than of play:

1. **The black square.** Every `ALLKStoreElevator` in the level, with its
   trigger volume, its two stops, and whether a stop lands inside another
   elevator's trigger - which would make the ride repeat.

2. **Floating stock.** Every drawn static mesh on the ground floor whose
   underside has nothing beneath it. Traced down from the bottom of the
   actor's own bounds, ignoring itself.

Lane width is already instrumented by `Tools/audit_boswells_aisle_width.py`;
this does not duplicate it.

    Tools/run_editor_python.ps1 -Script <abs path to this file>
"""

import unreal

MAP = "/Game/LLK_Boswells_OpeningPass"

# Ground-floor band. The mezzanine deck underside is 638, so anything whose
# base sits above 400 belongs to the upper level and is not this pass.
GROUND_TOP = 400.0
GROUND_BOTTOM = -80.0

# How far under an actor to look for support, and how big a gap counts as
# floating. Fixtures are placed on whole centimetres and the floor plates are
# a couple of centimetres thick, so 12 is slack without being blind.
PROBE_CM = 420.0
FLOAT_CM = 12.0


def say(message):
    unreal.log("PIE " + message)


world = unreal.EditorLoadingAndSavingUtils.load_map(MAP)
if world is None or world.get_name() != "LLK_Boswells_OpeningPass":
    raise RuntimeError("PIE wrong map")

sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
level = sub.get_all_level_actors()
say("%d actors in %s" % (len(level), world.get_name()))

# ---------------------------------------------------------------- elevators

lifts = [a for a in level if "LLKStoreElevator" in str(a.get_class())]
say("---- %d elevator(s) ----" % len(lifts))

described = []
for lift in lifts:
    where = lift.get_actor_location()
    lower = lift.get_editor_property("lower_stop")
    upper = lift.get_editor_property("upper_stop")
    seconds = lift.get_editor_property("travel_seconds")
    trigger = None
    for comp in lift.get_components_by_class(unreal.BoxComponent):
        trigger = comp
        break
    extent = trigger.get_unscaled_box_extent() if trigger else None
    described.append((lift, where, lower, upper, extent))
    say("%s at (%.0f,%.0f,%.0f)" % (lift.get_actor_label(), where.x, where.y, where.z))
    say("    stops: lower (%.0f,%.0f,%.0f) upper (%.0f,%.0f,%.0f), %.1f s"
        % (lower.x, lower.y, lower.z, upper.x, upper.y, upper.z, seconds))
    if extent is not None:
        say("    trigger half-extent %.0f x %.0f x %.0f -> fires anywhere in "
            "%.0f x %.0f cm of floor, z %.0f to %.0f"
            % (extent.x, extent.y, extent.z, extent.x * 2, extent.y * 2,
               where.z - extent.z, where.z + extent.z))

# Does a stop land inside a trigger? That is a ride that re-fires on arrival.
for lift, where, lower, upper, extent in described:
    for other, owhere, _l, _u, oextent in described:
        if oextent is None:
            continue
        for name, stop in (("lower", lower), ("upper", upper)):
            inside = (abs(stop.x - owhere.x) <= oextent.x
                      and abs(stop.y - owhere.y) <= oextent.y
                      and abs(stop.z - owhere.z) <= oextent.z)
            if inside:
                say("    REPEATS: the %s stop lands inside %s's trigger"
                    % (name, other.get_actor_label()))

# ---------------------------------------------------------------- floaters

# A floater is a drawn mesh that TOUCHES NOTHING. The first version of this
# traced downward for collision and was wrong: most merchandise here rests on
# shelves that were deliberately given `NoCollision`, so the trace fell
# through to the floor and called a folded jumper on a table "floating by
# 90 cm". That is this project's standing failure shape - a correct
# measurement of the wrong variable - and the top of its report was stair
# rails, exit signs and ceiling panels, which are meant to be in the air.
#
# The eye does not judge collision. It judges contact. So: expand each drawn
# mesh's bounds by a small skin and ask whether any OTHER drawn mesh's bounds
# intersect it. A sign bolted to a wall touches the wall. A jumper on a table
# touches the table. A rack hanging in space touches nothing.

SKIN_CM = 6.0
CELL_CM = 400.0

drawn = []
for actor in level:
    if not isinstance(actor, unreal.StaticMeshActor):
        continue
    if actor.get_editor_property("hidden"):
        continue
    comp = actor.static_mesh_component
    if comp is None or comp.get_editor_property("static_mesh") is None:
        continue
    origin, box = actor.get_actor_bounds(False)
    drawn.append((actor,
                  origin.x - box.x, origin.x + box.x,
                  origin.y - box.y, origin.y + box.y,
                  origin.z - box.z, origin.z + box.z))

say("---- %d drawn static meshes in the level ----" % len(drawn))

grid = {}
for index, row in enumerate(drawn):
    _a, x0, x1, y0, y1, _z0, _z1 = row
    for cx in range(int(x0 // CELL_CM), int(x1 // CELL_CM) + 1):
        for cy in range(int(y0 // CELL_CM), int(y1 // CELL_CM) + 1):
            grid.setdefault((cx, cy), []).append(index)

floating = []
for index, row in enumerate(drawn):
    actor, x0, x1, y0, y1, z0, z1 = row
    ax0, ax1 = x0 - SKIN_CM, x1 + SKIN_CM
    ay0, ay1 = y0 - SKIN_CM, y1 + SKIN_CM
    az0, az1 = z0 - SKIN_CM, z1 + SKIN_CM
    near = set()
    for cx in range(int(ax0 // CELL_CM), int(ax1 // CELL_CM) + 1):
        for cy in range(int(ay0 // CELL_CM), int(ay1 // CELL_CM) + 1):
            near.update(grid.get((cx, cy), ()))
    touches = False
    for other in near:
        if other == index:
            continue
        _o, ox0, ox1, oy0, oy1, oz0, oz1 = drawn[other]
        if (ax0 <= ox1 and ox0 <= ax1 and ay0 <= oy1 and oy0 <= ay1
                and az0 <= oz1 and oz0 <= az1):
            touches = True
            break
    if not touches:
        floating.append((actor, z0, z1))

say("%d drawn meshes touch nothing at all (skin %.0f cm)"
    % (len(floating), SKIN_CM))

floating.sort(key=lambda r: r[1])
for actor, z0, z1 in floating[:60]:
    where = actor.get_actor_location()
    mesh = actor.static_mesh_component.get_editor_property("static_mesh")
    say("    ALONE  %s  (%.0f,%.0f) spans z %.0f to %.0f  [%s]"
        % (actor.get_actor_label(), where.x, where.y, z0, z1, mesh.get_name()))
if len(floating) > 60:
    say("    ... and %d more" % (len(floating) - 60))

stems = {}
for actor, _z0, _z1 in floating:
    label = actor.get_actor_label()
    stem = label.rsplit("_", 2)[0] if label.count("_") >= 2 else label
    stems[stem] = stems.get(stem, 0) + 1
if stems:
    say("---- untouching meshes by placement pass ----")
    for stem, count in sorted(stems.items(), key=lambda kv: -kv[1]):
        say("    %4d  %s" % (count, stem))

# Height bands, because a marker cube hanging under the mezzanine deck and a
# glass case hovering at waist height are not the same complaint. The eye
# level in question is a nine-year-old's 124 cm (decision row 90).
BANDS = ((-100.0, 20.0, "underfoot"),
         (20.0, 250.0, "in the walking eyeline"),
         (250.0, 460.0, "overhead but below the deck"),
         (460.0, 10000.0, "ceiling and above"))
say("---- untouching meshes by height ----")
for low, high, name in BANDS:
    rows = [r for r in floating if low <= r[1] < high]
    say("    %4d  %-32s (base z %.0f to %.0f)" % (len(rows), name, low, high))
    for actor, z0, _z1 in rows[:12]:
        where = actor.get_actor_location()
        say("              %s  (%.0f,%.0f) base %.0f"
            % (actor.get_actor_label(), where.x, where.y, z0))
    if len(rows) > 12:
        say("              ... and %d more" % (len(rows) - 12))

say("DONE - nothing was changed or saved")
