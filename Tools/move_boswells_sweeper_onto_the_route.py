"""Put the machine where the player is going, and leave its encounter alone.

Chris, 2026-11-28, told that the rebuilt navigation reports the Sweeper needs
65.3 s to reach the keeper:

> *"Too slow, move it"*

## What was in the way of just moving it

`BSW_KIDS_SWEEPER` and `BSW_KIDS_PATROL_1/2/3` are not loose actors. They were
built together in `7c737df` as the children's-floor hide encounter, and
`docs/FINDINGS-KIDS-FLOOR-STEALTH.md` records the two solid displays at
(-2150, -1650) and (-2150, -500) that were put in **specifically so that
crouching works** there. Translating the cluster north would leave that cover
behind and silently dismantle a deliberate encounter, which `AGENTS.md`
forbids doing quietly.

So this does not move the encounter. It moves the **start of the shift**, and
extends the loop.

## What it changes

1. **The machine's spawn** moves to the free deck cell whose straight line to
   `ANCHOR_PLAYERSTART_ENTRANCE` is closest to `TARGET_STRAIGHT`. At the
   deck's measured ~2.26x detour and 168 cm/s that is about 27 s of walking -
   a threat with a grace period rather than one that is on top of the player
   at spawn, or one that needs over a minute and therefore never arrives.
2. **A fourth patrol point**, `BSW_KIDS_PATROL_4`, at the deck's north end, so
   the loop comes back over the player's route instead of staying in the
   children's department. `ALLKSweeper::NextPatrolPoint` takes "whatever the
   map tagged, in the order the map made them" and wraps, so a fourth tagged
   point joins the route additively. This also speaks to the 77% of the floor
   that three points left unwatched.
3. **Nothing else.** `BSW_KIDS_PATROL_1/2/3` keep their positions, the racks
   and the two crouch displays are untouched, and no light, fixture or piece
   of geometry is altered.

## How the positions are chosen

Traced, not typed, which is this project's standing rule after the west
entrance was typed into a stockroom wall. A cell qualifies only if a downward
trace finds deck floor at 662.5 and an upward trace through a 180 cm capsule
finds nothing standing there. The trace starts **below the deck's own
ceiling** - a first attempt started at z 1100, hit the ceiling at ~1062 first
and reported 13 free cells on the whole deck instead of 983.

The machine's actor z is floor + `CAPSULE_HALF`, which is where it already
sat: 662.5 + 87.5 = 750.

**This saves the map, so navigation must be rebuilt afterwards** with
`Tools/build_navigation.ps1` (X11).
"""

import unreal

MAP = "/Game/LLK_Boswells_OpeningPass"
DECK_Z = 662.5
CAPSULE_HALF = 87.5
CAPSULE_H = 180.0
TARGET_STRAIGHT = 2000.0
PATROL_TAG = "LLK.Patrol"
MIN_PATROL_STRAIGHT = 1200.0
NEW_POINT = "BSW_KIDS_PATROL_4"


def require(condition, message):
    if not condition:
        raise RuntimeError("SWEEP_MOVE " + message)


def say(message):
    unreal.log("SWEEP_MOVE " + message)


world = unreal.EditorLoadingAndSavingUtils.load_map(MAP)
require(world is not None and world.get_name() == "LLK_Boswells_OpeningPass",
        "wrong map")

actors = unreal.get_editor_subsystem(
    unreal.EditorActorSubsystem).get_all_level_actors()
by_label = {a.get_actor_label(): a for a in actors}

require(NEW_POINT not in by_label, NEW_POINT + " already exists; already run?")
machine = by_label.get("BSW_KIDS_SWEEPER")
require(machine is not None, "BSW_KIDS_SWEEPER is missing")
start_actor = by_label.get("ANCHOR_PLAYERSTART_ENTRANCE")
require(start_actor is not None, "ANCHOR_PLAYERSTART_ENTRANCE is missing")
start = start_actor.get_actor_location()

for name in ("BSW_KIDS_PATROL_1", "BSW_KIDS_PATROL_2", "BSW_KIDS_PATROL_3"):
    require(name in by_label, "the encounter this must not disturb is missing: " + name)

was = machine.get_actor_location()
say("machine was ({:.0f},{:.0f},{:.0f}), straight to keeper {:.0f} cm".format(
    was.x, was.y, was.z,
    ((was.x - start.x) ** 2 + (was.y - start.y) ** 2) ** 0.5))


def trace(a, b):
    return unreal.SystemLibrary.line_trace_single(
        world, a, b, unreal.TraceTypeQuery.ECC_VISIBILITY, False, [],
        unreal.DrawDebugTrace.NONE, True, unreal.LinearColor.RED,
        unreal.LinearColor.GREEN, 0.0)


def free_cell(x, y):
    """Deck floor here, and room to stand in."""
    hit = trace(unreal.Vector(x, y, 1000.0), unreal.Vector(x, y, 600.0))
    if hit is None:
        return None
    floor_z = hit.to_tuple()[5].z
    if abs(floor_z - DECK_Z) > 12.0:
        return None
    if trace(unreal.Vector(x, y, floor_z + 20.0),
             unreal.Vector(x, y, floor_z + CAPSULE_H)) is not None:
        return None
    return floor_z


cells = []
for xi in range(-40, 41):
    for yi in range(-30, 31):
        x, y = xi * 100.0, yi * 100.0
        floor_z = free_cell(x, y)
        if floor_z is None:
            continue
        d = ((x - start.x) ** 2 + (y - start.y) ** 2) ** 0.5
        cells.append((x, y, floor_z, d))

require(len(cells) > 200, "only {} free deck cells; the trace is wrong "
                          "again".format(len(cells)))
say("free_deck_cells={}".format(len(cells)))

# 1. the spawn: closest to the target straight line
spawn = min(cells, key=lambda c: abs(c[3] - TARGET_STRAIGHT))
# 2. the new patrol point: the closest free deck cell to the keeper's arrival
#    that is still outside the lit notice radius, so the loop comes back over
#    the player's route rather than idling in a corner.
#
#    A first version of this took `max(y)` - the deck's northernmost cell -
#    and a whole row of cells tie on y, so it picked (-4000, 2600): the far
#    west corner, 4462 cm from the keeper and nowhere near the route. A patrol
#    point is for being somewhere the player has to be, so nearness to the
#    arrival is the criterion, not compass direction.
north = [c for c in cells if c[3] >= MIN_PATROL_STRAIGHT]
require(north, "no deck cell is both free and far enough for a patrol point")
point = min(north, key=lambda c: c[3])

require(abs(spawn[3] - TARGET_STRAIGHT) < 400.0,
        "no free cell near the target straight line; nearest is {:.0f} cm "
        "from the {:.0f} cm target".format(spawn[3], TARGET_STRAIGHT))

machine.set_actor_location(
    unreal.Vector(spawn[0], spawn[1], spawn[2] + CAPSULE_HALF), False, True)
now = machine.get_actor_location()
require(abs(now.x - spawn[0]) < 1.0 and abs(now.y - spawn[1]) < 1.0,
        "the machine did not move")
say("machine now ({:.0f},{:.0f},{:.0f}), straight to keeper {:.0f} cm".format(
    now.x, now.y, now.z, spawn[3]))

made = unreal.EditorLevelLibrary.spawn_actor_from_class(
    unreal.TargetPoint, unreal.Vector(point[0], point[1], point[2] + CAPSULE_HALF))
require(made is not None, "could not spawn " + NEW_POINT)
made.set_actor_label(NEW_POINT)
made.tags = [PATROL_TAG]
require(PATROL_TAG in [str(t) for t in made.tags], "patrol tag did not take")
say("{} at ({:.0f},{:.0f},{:.0f}), straight to keeper {:.0f} cm".format(
    NEW_POINT, point[0], point[1], point[2] + CAPSULE_HALF, point[3]))

# The encounter must be exactly where it was.
after = {a.get_actor_label(): a for a in unreal.get_editor_subsystem(
    unreal.EditorActorSubsystem).get_all_level_actors()}
for name, expected in (("BSW_KIDS_PATROL_1", (-1750.0, -1300.0)),
                       ("BSW_KIDS_PATROL_2", (-850.0, -1300.0)),
                       ("BSW_KIDS_PATROL_3", (-850.0, -250.0))):
    loc = after[name].get_actor_location()
    require(abs(loc.x - expected[0]) < 1.0 and abs(loc.y - expected[1]) < 1.0,
            "the children's encounter moved: " + name)
say("children's encounter unchanged: 3 points at their built positions")

patrol = [n for n, a in after.items() if PATROL_TAG in [str(t) for t in a.tags]]
require(len(patrol) == 4, "expected 4 live patrol points, found {}: {}".format(
    len(patrol), sorted(patrol)))
say("live patrol points: {}".format(", ".join(sorted(patrol))))

require(bool(unreal.EditorLoadingAndSavingUtils.save_map(world, MAP)),
        "map did not save")
say("SAVED - now run Tools/build_navigation.ps1 (X11)")
say("DONE")
