"""What is already standing where the third floor has to go.

Chris, 2026-11-30: *"The ceiling on the third floor needs to be dropped down
where the chandelier is so that that's all one level and then that spot above
it would actually be the third floor. So the second floor ceiling is going to
be all level and then there'll be just a tiny third floor. It's just going to
be the offices up there."*

`docs/PROPOSAL-THE-STORE-IS-NOT-A-LOCK.md` S6 says this costs almost nothing
because the upper ceiling already sits at z1050 and the roof underside is at
z1488. That was arithmetic off saved bounds. Before anything is built on top
of that ceiling this reports what the ceiling actually IS - a field of tiles
with holes in it, or one slab - where the atrium well's edges are, what holds
the chandelier up, and how a keeper gets onto the upper deck today.

A floor slab placed over a hole is a floor; a floor slab placed over a void
whose edges were guessed is a sheet hanging in the air with a 4 m gap at one
end, and this project has shipped exactly that before.

Read-only. Run with Tools/run_editor_python.ps1 while the editor is closed.
"""

import unreal


MAP = "/Game/LLK_Boswells_OpeningPass"
TAG = "THIRD_FLOOR_SITE"
STUD = 28.0


def say(message):
    unreal.log(TAG + " " + message)


world = unreal.EditorLoadingAndSavingUtils.load_map(MAP)
if not world or world.get_name() != "LLK_Boswells_OpeningPass":
    raise RuntimeError(TAG + " wrong map")
level = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
say("actors %d" % len(level))


def span(actor):
    centre, extent = actor.get_actor_bounds(False)
    return (centre.x - extent.x, centre.x + extent.x,
            centre.y - extent.y, centre.y + extent.y,
            centre.z - extent.z, centre.z + extent.z)


def report_family(prefix, limit=8):
    group = [a for a in level if a.get_actor_label().startswith(prefix)]
    if not group:
        say("FAMILY %-34s NONE" % prefix)
        return []
    xs, ys, zs = [], [], []
    for actor in group:
        x0, x1, y0, y1, z0, z1 = span(actor)
        xs += [x0, x1]
        ys += [y0, y1]
        zs += [z0, z1]
    say("FAMILY %-34s %4d actors  x %.0f..%.0f  y %.0f..%.0f  z %.0f..%.0f"
        % (prefix, len(group), min(xs), max(xs), min(ys), max(ys),
           min(zs), max(zs)))
    for actor in group[:limit]:
        x0, x1, y0, y1, z0, z1 = span(actor)
        say("   %-44s x %.0f..%.0f y %.0f..%.0f z %.0f..%.0f"
            % (actor.get_actor_label(), x0, x1, y0, y1, z0, z1))
    if len(group) > limit:
        say("   ... %d more" % (len(group) - limit))
    return group


# ---------------------------------------------------- what is up there now

for prefix in ("BSW_UPPER_CEILING", "BSW_ATRIUM_CHANDELIER", "BSW_ATRIUM",
               "ANCHOR_UPPER", "BSW_SERVICE_CORE_UPPER", "BSW_UPPER_",
               "BSW_ROOF", "BSW_EXT_ROOF", "ROUTE_ESCALATOR"):
    report_family(prefix, limit=6)

for label in ("ANCHOR_UPPER_WEST", "ANCHOR_UPPER_EAST", "ANCHOR_UPPER_NORTH",
              "ANCHOR_FULL_FLOOR_LOWER", "MALL_GLASS_ENTRANCE",
              "BSW_EXT_MALL_UPPER_GLASS", "BSW_REALITY_ELEVATOR_DOOR_UPPER",
              "BSW_OPENING_SERVICE_BELL", "BSW_OPENING_BREAKER_PANEL"):
    found = [a for a in level if a.get_actor_label() == label]
    if not found:
        say("PLACE %-38s MISSING" % label)
        continue
    x0, x1, y0, y1, z0, z1 = span(found[0])
    say("PLACE %-38s %-22s x %.0f..%.0f y %.0f..%.0f z %.0f..%.0f"
        % (label, found[0].get_class().get_name(), x0, x1, y0, y1, z0, z1))


# ------------------------------------------- the ceiling, probed as a grid

# A ceiling is only "all one level" if a trace straight up from the upper deck
# hits something at the same height everywhere. This is the measurement that
# decides whether the well needs a cap and how big the cap is.
say("--- UPWARD TRACES FROM THE UPPER DECK (z700), 500 cm grid ---")
DECK_PROBE_Z = 700.0
holes = []
for ix in range(-8, 9):
    row = []
    for iy in range(-10, 9):
        x = ix * 500.0
        y = iy * 500.0
        hit = unreal.SystemLibrary.line_trace_single(
            world, unreal.Vector(x, y, DECK_PROBE_Z),
            unreal.Vector(x, y, 2000.0),
            unreal.TraceTypeQuery.ECC_VISIBILITY, False, [],
            unreal.DrawDebugTrace.NONE, True)
        if hit is None:
            row.append("....")
            holes.append((x, y, None))
            continue
        tup = hit.to_tuple()
        z = tup[4].z
        label = tup[9].get_actor_label() if tup[9] else "?"
        row.append("%4.0f" % (z / 10.0))
        if z > 1200.0:
            holes.append((x, y, (z, label)))
    say("ROW x%-6.0f %s" % (ix * 500.0, " ".join(row)))

say("CEILING HOLES (nothing overhead, or overhead above z1200): %d" % len(holes))
for x, y, what in holes[:40]:
    if what is None:
        say("HOLE  (%6.0f,%6.0f) OPEN TO THE ROOF - no hit at all" % (x, y))
    else:
        say("HOLE  (%6.0f,%6.0f) first hit z %.0f on %s" % (x, y, what[0], what[1]))
if len(holes) > 40:
    say("HOLE  ... %d more" % (len(holes) - 40))


# --------------------------------------- is there floor under those holes

# A hole in the ceiling over the open well is the atrium. A hole in the
# ceiling over FLOOR is a room with no lid, which is a different problem.
say("--- WHAT IS UNDER EACH HOLE ---")
for x, y, _ in holes[:40]:
    down = unreal.SystemLibrary.line_trace_single(
        world, unreal.Vector(x, y, DECK_PROBE_Z),
        unreal.Vector(x, y, -50.0),
        unreal.TraceTypeQuery.ECC_VISIBILITY, False, [],
        unreal.DrawDebugTrace.NONE, True)
    if down is None:
        say("UNDER (%6.0f,%6.0f) nothing down to z-50" % (x, y))
        continue
    tup = down.to_tuple()
    say("UNDER (%6.0f,%6.0f) floor z %.0f on %s"
        % (x, y, tup[4].z, tup[9].get_actor_label() if tup[9] else "?"))


# ------------------------------------------------------ headroom overhead

say("--- CLEAR HEIGHT ABOVE THE EXISTING CEILING ---")
for x, y in ((-3700.0, 1200.0), (-3700.0, -1200.0), (-2000.0, 0.0),
             (2000.0, 0.0), (3700.0, 1200.0), (0.0, 1800.0)):
    up = unreal.SystemLibrary.line_trace_single(
        world, unreal.Vector(x, y, 1100.0), unreal.Vector(x, y, 2200.0),
        unreal.TraceTypeQuery.ECC_VISIBILITY, False, [],
        unreal.DrawDebugTrace.NONE, True)
    if up is None:
        say("ABOVE (%6.0f,%6.0f) nothing above z1100 at all" % (x, y))
        continue
    tup = up.to_tuple()
    say("ABOVE (%6.0f,%6.0f) roof z %.0f on %s  -> %.0f cm over a 1086 floor"
        % (x, y, tup[4].z, tup[9].get_actor_label() if tup[9] else "?",
           tup[4].z - 1086.0))

say("DONE")
