"""Stand display forms in Boswell's apparel departments.

Chris, 2026-11-28, after being shown that the enemy roster he asked for
already exists and five of its six families have no actor:

> *"Mannequins first"*

## What this is, and what it deliberately is not

This is dressing. It places **no gameplay**: no wake radius, no perception,
no `ALLKWindowWalker`. A department store that displays a hundred and
sixty-five rails of clothing with nobody wearing anything is wrong as a store
before it is wrong as a level, and that is the part fixed here.

## The masters already existed

`SM_BSW_Juniors_DisplayA` and `SM_BSW_Juniors_DisplayB` are authored in
`assets/models/boswells/make_juniors_merchandise.py` and imported to
`/Game/LLK/Boswells/Fixtures`: dressed, lofted figures 177 cm tall and
80 x 36 cm across, with their floor at local z 0 and collision built. Each
was placed in the map **exactly once**, both in Juniors at y -1850, and
nowhere else in a building with thirty-six designed apparel fixtures.

So nothing is modelled or imported here. Two masters is a real limitation -
twenty-four figures in two outfits - and it is recorded rather than hidden.

## How the stands are chosen

Traced, not typed, which is this project's standing rule after the west
entrance was typed into a stockroom wall.

For every `BSW_APPAREL_LOWER_*` fixture the tool reads the fixture's **own
world bounds** and offsets `STAND_OFF` past its long end, toward the store's
central crossing - which is where a shopper stands and therefore where a form
faces. Each candidate must then pass three tests:

1. a downward trace, started well **below** the sales floor's ceiling, finds
   floor within 14 cm of zero;
2. no actor's bounds intrude on the form's 177 cm volume, *excluding* the
   floor slab itself. `ANCHOR_FULL_FLOOR_LOWER` tops at exactly z 0, and an
   earlier version of this test compared it against a traced floor of 0.0 and
   so rejected three good stands for standing on the floor;
3. five visibility traces through the form's own volume find nothing.

Test 2 is a bounds test rather than only a trace because the generator's own
docstring records that *"the map's existing structural cubes remain as hidden
collision proxies"* - and a visibility trace cannot see a hidden actor, so a
trace-only check would place a figure inside a wall with a clean log.

Non-solids are excluded from test 2 by class, not by guesswork: the recast
navmesh, the nav bounds volume and `TextRenderActor` signs all report bounds
thousands of centimetres across and intrude on every candidate.

## This changes collision, so navigation must be rebuilt

Twenty-four 80 cm solids now stand on the sales floor. **Run
`Tools/build_navigation.ps1` afterwards** (X11), or the Sweeper will path
through them.
"""

import unreal

MAP = "/Game/LLK_Boswells_OpeningPass"
FIXTURES = "/Game/LLK/Boswells/Fixtures"
MASTERS = ("SM_BSW_Juniors_DisplayA", "SM_BSW_Juniors_DisplayB")

PREFIX = "BSW_APPAREL_DISPLAY_FORM_"
# A marker, nothing more. No C++ reads this tag today, and adding one is a
# separate decision that is Chris's: see
# docs/FINDINGS-THE-ROSTER-ALREADY-EXISTS-AND-HAS-NO-BODIES.md section 5.
FORM_TAG = "LLK.DisplayForm"

FORM_H = 177.0          # measured off the master, not assumed
FORM_R = 45.0           # half the 80 cm shoulder span, with margin
FORM_D = 18.0           # half the 36 cm depth
STAND_OFF = 125.0       # fixture bound to form centre
CLEAR_PAD = 12.0
FLOOR_TOLERANCE = 14.0
MIN_STANDS = 22         # fewer than this means the trace or the floor changed

# The two figures that already exist, which this must not disturb.
EXISTING = {"BSW_JUNIORS_DRESS_FIGURE_1": (-3150.0, -1850.0),
            "BSW_JUNIORS_DRESS_FIGURE_4": (-1650.0, -1850.0)}

# Classes whose bounds are not geometry. The navmesh and its bounds volume
# span the whole level; a TextRenderActor reports bounds tens of metres wide.
NOT_GEOMETRY = ("RecastNavMesh", "NavMeshBoundsVolume", "TextRenderActor",
                "NavModifierVolume", "PostProcessVolume", "LightmassImportanceVolume")

# A few degrees off square, so two dozen figures do not read as a parade.
# Deterministic, so a re-run after a revert reproduces the same floor.
JITTER = (-7.0, 4.0, -3.0, 9.0, 0.0, -11.0, 6.0, -5.0)


def require(condition, message):
    if not condition:
        raise RuntimeError("FORMS " + message)


def say(message):
    unreal.log("FORMS " + message)


world = unreal.EditorLoadingAndSavingUtils.load_map(MAP)
require(world is not None and world.get_name() == "LLK_Boswells_OpeningPass",
        "wrong map")

masters = []
for name in MASTERS:
    mesh = unreal.EditorAssetLibrary.load_asset(FIXTURES + "/" + name)
    require(isinstance(mesh, unreal.StaticMesh), "master missing: " + name)
    bounds = mesh.get_bounds()
    floor = bounds.origin.z - bounds.box_extent.z
    require(abs(floor) < 1.0,
            "{} does not sit on its own origin: floor at {:.1f} cm".format(
                name, floor))
    require(abs(bounds.box_extent.z * 2 - FORM_H) < 2.0,
            "{} is {:.0f} cm tall, not the {:.0f} this tool measures "
            "against".format(name, bounds.box_extent.z * 2, FORM_H))
    masters.append(mesh)

subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
actors = subsystem.get_all_level_actors()

for label in sorted(a.get_actor_label() for a in actors):
    require(not label.startswith(PREFIX),
            "the floor is already dressed: " + label + " exists. Revert the "
            "map before re-running, rather than doubling the figures")

for name, expected in EXISTING.items():
    match = [a for a in actors if a.get_actor_label() == name]
    require(len(match) == 1, "the figure that already existed is missing: " + name)
    loc = match[0].get_actor_location()
    require(abs(loc.x - expected[0]) < 1.0 and abs(loc.y - expected[1]) < 1.0,
            "{} is not where it was built: ({:.0f},{:.0f})".format(
                name, loc.x, loc.y))

fixtures = []
for actor in actors:
    label = actor.get_actor_label()
    if not label.startswith("BSW_APPAREL_LOWER_"):
        continue
    if not isinstance(actor, unreal.StaticMeshActor):
        continue
    origin, extent = actor.get_actor_bounds(False)
    fixtures.append((label, origin, extent))
require(len(fixtures) >= 30,
        "only {} designed apparel fixtures; the apparel pass has "
        "changed".format(len(fixtures)))
say("designed apparel fixtures: {}".format(len(fixtures)))

solids = []
for actor in actors:
    if actor.get_class().get_name() in NOT_GEOMETRY:
        continue
    origin, extent = actor.get_actor_bounds(False)
    if extent.x <= 0.0 and extent.y <= 0.0 and extent.z <= 0.0:
        continue
    solids.append((actor.get_actor_label(), origin, extent))
say("solids considered for clearance: {}".format(len(solids)))


def trace(a, b):
    return unreal.SystemLibrary.line_trace_single(
        world, a, b, unreal.TraceTypeQuery.ECC_VISIBILITY, False, [],
        unreal.DrawDebugTrace.NONE, True, unreal.LinearColor.RED,
        unreal.LinearColor.GREEN, 0.0)


def floor_at(x, y):
    """Start below the sales floor's own ceiling, or the ceiling is the floor."""
    hit = trace(unreal.Vector(x, y, 500.0), unreal.Vector(x, y, -40.0))
    return None if hit is None else hit.to_tuple()[5].z


def intruder(x, y, floor_z):
    top = floor_z + FORM_H
    for label, origin, extent in solids:
        # The slab the form stands on is not an obstruction.
        if origin.z + extent.z <= floor_z + 6.0:
            continue
        if abs(origin.x - x) > extent.x + FORM_R + CLEAR_PAD:
            continue
        if abs(origin.y - y) > extent.y + FORM_D + CLEAR_PAD:
            continue
        if origin.z - extent.z > top:
            continue
        return label
    return None


def headroom(x, y, floor_z):
    for dx, dy in ((0.0, 0.0), (-FORM_R, 0.0), (FORM_R, 0.0),
                   (0.0, -FORM_D), (0.0, FORM_D)):
        if trace(unreal.Vector(x + dx, y + dy, floor_z + 25.0),
                 unreal.Vector(x + dx, y + dy, floor_z + FORM_H)) is not None:
            return False
    return True


stands, refused = [], []
for label, origin, extent in sorted(fixtures):
    if extent.y >= extent.x:
        axis, reach = "y", extent.y
    else:
        axis, reach = "x", extent.x
    here = origin.y if axis == "y" else origin.x
    step = -1.0 if here > 0 else 1.0
    offset = step * (reach + STAND_OFF)
    x = origin.x + (0.0 if axis == "y" else offset)
    y = origin.y + (offset if axis == "y" else 0.0)
    # The master's own garment front is local -Y, so yaw 0 looks toward
    # world -Y. A form faces away from the fixture it dresses.
    if axis == "y":
        yaw = 0.0 if step < 0 else 180.0
    else:
        yaw = 90.0 if step < 0 else 270.0

    floor_z = floor_at(x, y)
    if floor_z is None or abs(floor_z) > FLOOR_TOLERANCE:
        refused.append((label, x, y, "no sales floor: {}".format(
            "trace missed" if floor_z is None else "{:.0f} cm".format(floor_z))))
        continue
    blocker = intruder(x, y, floor_z)
    if blocker is not None:
        refused.append((label, x, y, "would stand in " + blocker))
        continue
    if not headroom(x, y, floor_z):
        refused.append((label, x, y, "the 177 cm volume is occupied"))
        continue
    stands.append((label, x, y, floor_z, yaw))

for label, x, y, why in refused:
    say("refused {:<46} ({:7.0f},{:7.0f}) {}".format(label, x, y, why))
require(len(stands) >= MIN_STANDS,
        "only {} stands passed, expected at least {}; the floor or the trace "
        "has changed".format(len(stands), MIN_STANDS))

made = []
for index, (label, x, y, floor_z, yaw) in enumerate(stands):
    mesh = masters[index % len(masters)]
    turned = yaw + JITTER[index % len(JITTER)]
    actor = unreal.EditorLevelLibrary.spawn_actor_from_class(
        unreal.StaticMeshActor, unreal.Vector(x, y, floor_z),
        unreal.Rotator(0.0, 0.0, turned))
    require(actor is not None, "could not spawn a form for " + label)
    actor.static_mesh_component.set_static_mesh(mesh)
    name = "{}{:02d}".format(PREFIX, index + 1)
    actor.set_actor_label(name)
    actor.tags = [FORM_TAG]
    require(FORM_TAG in [str(t) for t in actor.tags],
            "the marker tag did not take on " + name)
    placed = actor.get_actor_location()
    require(abs(placed.x - x) < 1.0 and abs(placed.y - y) < 1.0,
            "{} did not land where it was traced".format(name))
    made.append(name)
    say("stood {:<30} {:<24} ({:7.0f},{:7.0f},{:5.0f}) yaw={:6.1f} "
        "dressing {}".format(name, mesh.get_name(), x, y, floor_z, turned,
                             label))

# Read the result back out of the level rather than trusting the setters.
after = {a.get_actor_label(): a for a in subsystem.get_all_level_actors()}
require(len(made) == len(stands), "lost a form between spawning and counting")
for name in made:
    require(name in after, name + " is not in the level after spawning")

for name, expected in EXISTING.items():
    loc = after[name].get_actor_location()
    require(abs(loc.x - expected[0]) < 1.0 and abs(loc.y - expected[1]) < 1.0,
            "the Juniors figure moved: " + name)
say("the two Juniors figures are untouched")

forms = [n for n, a in after.items()
         if FORM_TAG in [str(t) for t in a.tags]]
require(len(forms) == len(made),
        "expected {} tagged forms, found {}".format(len(made), len(forms)))
say("placed {} display forms, refused {}".format(len(made), len(refused)))

require(bool(unreal.EditorLoadingAndSavingUtils.save_map(world, MAP)),
        "map did not save")
say("SAVED - now run Tools/build_navigation.ps1 (X11)")
say("DONE")
