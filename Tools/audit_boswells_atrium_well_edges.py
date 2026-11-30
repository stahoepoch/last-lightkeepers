"""The exact edges of the two holes in the second-floor ceiling.

The 500 cm grid in `audit_boswells_third_floor_site.py` found the upper ceiling
is 402 tiles covering x -4350..4350, y -2700..2700 at z 1050..1056, with
exactly two places inside the store where a trace up from the deck reaches the
roof at 1487 instead:

  * around x 0, y -500..500 - the atrium well, with the chandelier in it
  * around x -4000, y -2000..-500 - over ANCHOR_UPPER_SOUTH and _WEST, which
    is floor. A hole over floor is a room with no lid, not an atrium.

A cap sized off a 500 cm grid would miss by up to 5 m, so this probes both at
100 cm and prints the real rectangle. It also reports whether each probe point
has upper DECK under it or drops to the lower floor, because that is what
decides whether the chandelier can stay its full 349 cm or has to be
shortened: hung from a cap at 1050 it reaches down to 701, which is 85 cm
BELOW a child's eye on the deck at 786 - fine over a void, a lamp in the face
over a floor.

Read-only. Run with Tools/run_editor_python.ps1 while the editor is closed.
"""

import unreal


MAP = "/Game/LLK_Boswells_OpeningPass"
TAG = "WELL_EDGES"
CEILING_Z = 1056.0
DECK_Z = 662.0
EYE_Z = 786.0          # row 90: 134 cm child, eye at 124


def say(message):
    unreal.log(TAG + " " + message)


world = unreal.EditorLoadingAndSavingUtils.load_map(MAP)
if not world or world.get_name() != "LLK_Boswells_OpeningPass":
    raise RuntimeError(TAG + " wrong map")
level = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()


def hit_above(x, y, from_z):
    result = unreal.SystemLibrary.line_trace_single(
        world, unreal.Vector(x, y, from_z), unreal.Vector(x, y, 2000.0),
        unreal.TraceTypeQuery.ECC_VISIBILITY, False, [],
        unreal.DrawDebugTrace.NONE, True)
    if result is None:
        return None, "OPEN"
    tup = result.to_tuple()
    return tup[4].z, (tup[9].get_actor_label() if tup[9] else "?")


def hit_below(x, y, from_z):
    result = unreal.SystemLibrary.line_trace_single(
        world, unreal.Vector(x, y, from_z), unreal.Vector(x, y, -200.0),
        unreal.TraceTypeQuery.ECC_VISIBILITY, False, [],
        unreal.DrawDebugTrace.NONE, True)
    if result is None:
        return None, "NOTHING"
    tup = result.to_tuple()
    return tup[4].z, (tup[9].get_actor_label() if tup[9] else "?")


def rectangle(name, x_lo, x_hi, y_lo, y_hi, step):
    """Every point with no ceiling, as a bounding box, with what is under it."""
    open_points = []
    floored = 0
    voids = 0
    x = x_lo
    while x <= x_hi:
        y = y_lo
        while y <= y_hi:
            z, _ = hit_above(x, y, DECK_Z + 40.0)
            if z is None or z > CEILING_Z + 100.0:
                open_points.append((x, y))
                below_z, below_label = hit_below(x, y, DECK_Z + 20.0)
                if below_z is not None and below_z > 400.0:
                    floored += 1
                    if floored <= 6:
                        say("%s FLOOR-UNDER-HOLE (%.0f,%.0f) deck z %.0f on %s"
                            % (name, x, y, below_z, below_label))
                else:
                    voids += 1
            y += step
        x += step
    if not open_points:
        say("%s NO HOLE FOUND in x %.0f..%.0f y %.0f..%.0f"
            % (name, x_lo, x_hi, y_lo, y_hi))
        return None
    xs = [p[0] for p in open_points]
    ys = [p[1] for p in open_points]
    say("%s HOLE %d points  x %.0f..%.0f  y %.0f..%.0f  "
        "(%d over deck, %d over the void)"
        % (name, len(open_points), min(xs), max(xs), min(ys), max(ys),
           floored, voids))
    return (min(xs), max(xs), min(ys), max(ys))


say("--- the atrium well ---")
well = rectangle("WELL", -1200.0, 1200.0, -1600.0, 1600.0, 100.0)

say("--- the west hole ---")
west = rectangle("WEST", -4340.0, -3300.0, -2400.0, -200.0, 100.0)

say("--- anywhere else in the store the ceiling is missing (300 cm grid) ---")
whole = rectangle("STORE", -4300.0, 4300.0, -2650.0, 2650.0, 300.0)


# -------------------------------------------- what the chandelier hangs on
chandelier = [a for a in level
              if a.get_actor_label().startswith("BSW_ATRIUM_CHANDELIER")]
say("CHANDELIER %d actors" % len(chandelier))
if chandelier:
    zs = []
    for actor in chandelier:
        centre, extent = actor.get_actor_bounds(False)
        zs += [centre.z - extent.z, centre.z + extent.z]
    say("CHANDELIER z %.0f..%.0f, %.0f cm tall; hung from a cap at 1050 its "
        "foot would sit at %.0f, and a child's eye on the deck is %.0f"
        % (min(zs), max(zs), max(zs) - min(zs),
           1050.0 - (max(zs) - min(zs)), EYE_Z))

# Is there a deck anywhere under the chandelier's own footprint?
say("--- under the chandelier footprint (x -200..200, y -200..200) ---")
for x in (-150.0, 0.0, 150.0):
    for y in (-150.0, 0.0, 150.0):
        z, label = hit_below(x, y, DECK_Z + 20.0)
        say("CHAND-UNDER (%5.0f,%5.0f) %s z %s"
            % (x, y, label, "none" if z is None else "%.0f" % z))

# ------------------------------------------- how anyone reaches 1086 today
say("--- routes up ---")
for label in ("ROUTE_ESCALATOR_ASCEND_HEAD", "ROUTE_ESCALATOR_DESCEND_HEAD",
              "BSW_REALITY_ELEVATOR_DOOR_UPPER", "BSW_SERVICE_CORE_STAIR",
              "BSW_OPENING_SERVICE_BELL"):
    found = [a for a in level if a.get_actor_label() == label]
    if not found:
        say("ROUTE %-38s MISSING" % label)
        continue
    centre, extent = found[0].get_actor_bounds(False)
    say("ROUTE %-38s x %.0f..%.0f y %.0f..%.0f z %.0f..%.0f"
        % (label, centre.x - extent.x, centre.x + extent.x,
           centre.y - extent.y, centre.y + extent.y,
           centre.z - extent.z, centre.z + extent.z))

say("--- every staff/stair actor on the upper deck ---")
for actor in level:
    label = actor.get_actor_label()
    if "STAIR" not in label.upper():
        continue
    centre, extent = actor.get_actor_bounds(False)
    if centre.z + extent.z < 300.0:
        continue
    say("STAIR %-44s x %.0f..%.0f y %.0f..%.0f z %.0f..%.0f"
        % (label, centre.x - extent.x, centre.x + extent.x,
           centre.y - extent.y, centre.y + extent.y,
           centre.z - extent.z, centre.z + extent.z))

say("DONE")
