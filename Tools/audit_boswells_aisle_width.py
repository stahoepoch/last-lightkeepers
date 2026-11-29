"""Measure the opening map's central aisle, rather than reading a constant.

Chris, 2026-11-28, after twelve clips of a trading Boscov's:

> *"Narrow the aisle"*

`docs/FINDINGS-TWELVE-MINUTES-OF-BOSCOVS.md` found three numbers claiming to
describe the same void and no measurement of it:

* `floor_boswells_departments.py` leaves tile from x -900 to +900 (18 m).
* `BoswellsFullStore_Sockets.csv`'s innermost lower sockets stop at
  x -1160 and +1140 (23 m).
* Nobody has asked the map.

**This asks the map.** It walks a set of y slices down the sales floor and,
for each, finds the nearest solid either side of x = 0 - so the answer is
what a keeper would actually walk between, not what a planner intended.

It writes nothing. Run it before and after any change to the aisle.
"""

import unreal

MAP = "/Game/LLK_Boswells_OpeningPass"

# The sales floor from the census: centre (0,0), extent 4350 x 2700.
FLOOR_HALF_X = 4350.0
FLOOR_HALF_Y = 2700.0

# Waist height. A clothing run is 137 high and a shoe table 45, so a slice at
# the floor would catch carpet planes and a slice at head height would miss
# the merchandise entirely. This is the height at which an aisle is an aisle.
SLICE_Z = 90.0
SLICE_BAND = 40.0        # a solid counts if it spans this much either side

# Every 100 cm down the floor. Fine enough to find the four-way rows at
# y +/-1850 and +/-1650 as well as the long runs at +/-650.
SLICE_STEP = 100.0

# Bounds-reported-in-metres actors that are not geometry a keeper walks round.
# The same list `dress_boswells_display_forms.py` had to learn: a RecastNavMesh
# reports an extent tens of metres wide and would answer every slice.
NOT_GEOMETRY = ("RecastNavMesh", "NavMeshBoundsVolume", "TextRenderActor",
                "NavModifierVolume", "PostProcessVolume",
                "LightmassImportanceVolume", "AtmosphericFog", "SkyLight",
                "PlayerStart", "WorldSettings", "Brush", "LevelBounds")

# Carpet planes and floor slabs are not obstructions. Anything whose top is
# below this is underfoot. The slab tops at 0 and the carpet at 3.
UNDERFOOT_TOP = 20.0


def say(message):
    unreal.log("AISLE " + message)


world = unreal.EditorLoadingAndSavingUtils.load_map(MAP)
if world is None or world.get_name() != "LLK_Boswells_OpeningPass":
    raise RuntimeError("AISLE wrong map")

subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

solids = []
for actor in subsystem.get_all_level_actors():
    name = actor.get_class().get_name()
    if any(skip in name for skip in NOT_GEOMETRY):
        continue
    try:
        origin, extent = actor.get_actor_bounds(only_colliding_components=False)
    except Exception:
        continue
    if extent.x <= 0.0 or extent.y <= 0.0:
        continue
    if origin.z + extent.z <= UNDERFOOT_TOP:
        continue
    # Only the ground storey. The mezzanine underside is 638.
    if origin.z - extent.z >= 638.0:
        continue
    # Must exist at waist height.
    if origin.z - extent.z > SLICE_Z + SLICE_BAND:
        continue
    if origin.z + extent.z < SLICE_Z - SLICE_BAND:
        continue
    if abs(origin.y) - extent.y > FLOOR_HALF_Y:
        continue
    solids.append((actor.get_actor_label(), origin, extent))

say("%d solids stand at waist height on the sales floor" % len(solids))

rows = []
y = -FLOOR_HALF_Y
while y <= FLOOR_HALF_Y:
    left = -FLOOR_HALF_X
    left_label = "(west wall)"
    right = FLOOR_HALF_X
    right_label = "(east wall)"
    for label, origin, extent in solids:
        if origin.y - extent.y > y or origin.y + extent.y < y:
            continue
        x0, x1 = origin.x - extent.x, origin.x + extent.x
        if x1 <= 0.0 and x1 > left:
            left, left_label = x1, label
        if x0 >= 0.0 and x0 < right:
            right, right_label = x0, label
    rows.append((y, left, left_label, right, right_label))
    y += SLICE_STEP

say("")
say("     y      west edge   east edge    clear   what bounds it")
widest = None
narrowest = None
for y, left, left_label, right, right_label in rows:
    clear = right - left
    say("%7.0f   %9.0f   %9.0f   %6.0f   %s | %s"
        % (y, left, right, clear, left_label, right_label))
    if widest is None or clear > widest[1]:
        widest = (y, clear)
    if narrowest is None or clear < narrowest[1]:
        narrowest = (y, clear)

spans = [r[3] - r[1] for r in rows]
spans.sort()
median = spans[len(spans) // 2]

say("")
say("The central aisle is %.0f cm at its narrowest (y %.0f), %.0f cm at its "
    "widest (y %.0f), and %.0f cm in the middle of that."
    % (narrowest[1], narrowest[0], widest[1], widest[0], median))
say("A trading Boscov's main route is about 400 cm "
    "(docs/FINDINGS-TWELVE-MINUTES-OF-BOSCOVS.md section 1).")

# ------------------------------------------------------------------ lanes
# **A single west-to-east clear width stops describing the floor the moment
# anything stands in the middle of it.** Once the spine carries islands the
# honest answer is a list of lanes, so this reports every gap at a slice
# rather than only the outermost two edges.
say("")
say("Lanes at the apparel rows, west to east:")
for want_y in (-1850.0, -650.0, 0.0, 650.0, 1650.0):
    spans = []
    for label, origin, extent in solids:
        if origin.y - extent.y > want_y or origin.y + extent.y < want_y:
            continue
        if abs(origin.x) - extent.x > FLOOR_HALF_X:
            continue
        spans.append((origin.x - extent.x, origin.x + extent.x))
    spans.sort()
    lanes = []
    edge = -FLOOR_HALF_X
    for x0, x1 in spans:
        if x0 > edge:
            lanes.append(x0 - edge)
        edge = max(edge, x1)
    if FLOOR_HALF_X > edge:
        lanes.append(FLOOR_HALF_X - edge)
    # 90 cm, not 60. A 65 cm slot between two perimeter bays is a gap in the
    # fixtures, not a lane: the keeper capsule is 68 across and listing it
    # beside a 340 cm aisle would make the floor look more walkable than it
    # is. The project's measured side-aisle standard is 168.
    walkable = [lane for lane in lanes if lane >= 90.0]
    say("  y %+6.0f : %s" % (want_y, " | ".join("%.0f" % l for l in walkable)))

# ------------------------------------------- how close a lane comes to one
# **The boot report asks whether a walker would wake from the keeper's
# spawn, which is the wrong question once there is a route.** A WindowWalker
# is furniture until a lantern reaches it, so what decides whether the
# family is in the chapter at all is how close the *walkable floor* comes to
# one, not how far away the front door is.
#
# **Two numbers, because one of them lies.** The first version of this
# reported the nearest unoccupied cell and answered 46 cm for every walker,
# which is true and worthless: there is free floor immediately beside a
# figure standing in an aisle. That is the same mistake as the census that
# searched labels instead of meshes - a correct measurement of the wrong
# variable. So:
#
#   * **standable** is the nearest cell with 100 cm clear in every
#     direction, which is floor a 68 cm body can actually occupy. It
#     answers "could this ever wake".
#   * **centre line** is the nearest such cell within 250 cm of x = 0,
#     which is the route a player takes when the spine is one open hall. It
#     answers "does the default crossing wake it".
#
# A walker that wakes only on the first number is in a department you have
# to choose to enter.
walkers = [(a.get_actor_label(), a.get_actor_location())
           for a in subsystem.get_all_level_actors()
           if a.get_class().get_name() == "LLKWindowWalker"]
WAKE_CM = 896.0     # enemies.json wakeRange 32 studs x 28 cm
if walkers:
    say("")
    say("How close the walkable floor comes to each WindowWalker "
        "(wakeRange is %.0f cm):" % WAKE_CM)
    # Rebuild a coarse walkable grid: a point is walkable if no solid covers
    # it. 50 cm steps, which is under the keeper's 68 cm width.
    BODY_CLEAR = 100.0      # half the 200 cm escape gap
    CENTRE_BAND = 250.0
    for label, where in walkers:
        best = None
        best_centre = None
        # Only the box the answer can possibly be in, and only the solids
        # that reach into it. The whole-floor version of this loop was
        # 100 million comparisons and would have taken longer than the
        # editor took to load the map.
        reach = WAKE_CM + 200.0
        near = [(o, e) for _, o, e in solids
                if abs(o.x - where.x) - e.x <= reach + BODY_CLEAR
                and abs(o.y - where.y) - e.y <= reach + BODY_CLEAR]
        steps = int(reach * 2 / 50.0) + 1
        for iy in range(steps):
            gy = where.y - reach + iy * 50.0
            if abs(gy) > FLOOR_HALF_Y:
                continue
            for ix in range(steps):
                gx = where.x - reach + ix * 50.0
                if abs(gx) > FLOOR_HALF_X:
                    continue
                d = ((gx - where.x) ** 2 + (gy - where.y) ** 2) ** 0.5
                on_centre = abs(gx) <= CENTRE_BAND
                if ((best is not None and d >= best)
                        and not (on_centre and
                                 (best_centre is None or d < best_centre))):
                    continue
                if any(abs(o.x - gx) <= e.x + BODY_CLEAR
                       and abs(o.y - gy) <= e.y + BODY_CLEAR
                       for o, e in near):
                    continue
                if best is None or d < best:
                    best = d
                if on_centre and (best_centre is None or d < best_centre):
                    best_centre = d

        def verdict(value):
            if value is None:
                return "    n/a"
            return "  WAKES" if value <= WAKE_CM else "  never"

        say("  %-32s standable %6.0f%s   centre line %6.0f%s"
            % (label,
               best if best is not None else -1, verdict(best),
               best_centre if best_centre is not None else -1,
               verdict(best_centre)))
say("DONE")
