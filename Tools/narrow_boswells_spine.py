"""Narrow Boswell's central aisle by putting a store in the middle of it.

Chris, 2026-11-28, after twelve clips of a trading Boscov's:

> *"Narrow the aisle"*

## What the measurement actually said

`Tools/audit_boswells_aisle_width.py` walked the ground storey and found the
void between the apparel wings is **about 2330 cm at every apparel row** -
not the 1800 that `floor_boswells_departments.py` leaves as tile, and not a
number anyone had measured. Three different values were in the repository
describing one space.

It also found the thing that decides how this gets fixed: **the escalator
well straddles x = 0 from y -600 to +600**, with its rails at x +/-139. The
middle of this store is already occupied for twelve metres of its length.

## Why this adds fixtures instead of moving the departments inward

Moving the apparel block inward is the other way to narrow a spine, and it is
the wrong one here, for three reasons that are measured rather than felt:

1. **It cannot clear the escalator.** To get a 400 cm aisle beside the rails
   the innermost run can come no closer than x +/-539, which still leaves a
   1078 cm void everywhere the escalator is not.
2. **It moves the hole to the walls.** The block is 2575 cm deep and the
   perimeter lane is 610. Shifting the block in by the ~915 cm that would
   actually close the spine leaves a 1525 cm lane against the wall instead,
   and the keeper's route is the middle of the store, not its edge.
3. **It is not what the reference shows.** In every Boscov's clip the centre
   of a crossing carries merchandise: the giftware end-cap island, the
   jewellery islands, the five-figure mannequin group at the JCPenney
   threshold. A department store's main route is narrow *because there is a
   store in the middle of it*, not because the walls are close together.

So this is additive. It leaves every existing fixture, carpet cell, sign,
light and display form exactly where it is, and it is undone by deleting
everything with this prefix.

## The lanes it produces

Two columns of centre fixtures each side of the middle line:

* **Outer columns at x +/-780**, the whole length of the spine.
* **Inner columns at x +/-300**, only clear of the escalator (|y| >= 750).

Against an apparel edge at +/-1165 that gives, across the floor:

    275 | fixture | 260 | fixture | 380 | fixture | 260 | fixture | 275

Every lane between 260 and 380 cm, and the widest one is the middle, which
is where the keeper walks. The footage's main route is about 400.

Inside the escalator band the inner columns are absent, so the keeper gets a
531 cm aisle either side of the rails - a crossing that opens out at the
escalator, which is what the reference does too.

## It does not strip the navmesh, but the save does

Every map-saving tool strips the opening map's navigation (X11), so
`Tools/build_navigation.ps1` must run afterwards. These fixtures carry
collision proxies that *do* affect navigation, deliberately: the whole point
is that a Sweeper has to walk round them.
"""

import unreal

MAP = "/Game/LLK_Boswells_OpeningPass"
PREFIX = "BSW_SPINE_ISLAND_"
FIXTURES = "/Game/LLK/Boswells/Fixtures/"

# The two column pairs, from the docstring's arithmetic.
OUTER_X = 780.0
INNER_X = 300.0

# The escalator well. Rails measured at x +/-139, y -600..+600; the inner
# columns stand off it rather than beside it.
ESCALATOR_CLEAR_Y = 750.0

# The spine's usable length. The arrival checkouts close it at y -2500 and
# the service wall at y +2100; these stop short of both.
SPINE_Y_MIN = -2200.0
SPINE_Y_MAX = 1800.0
ROW_PITCH = 400.0

# A keeper is 68 cm across and the project's escape gap is 200. A placement
# that would leave less than this against anything already standing is
# refused rather than nudged.
CLEAR_PAD = 24.0
MIN_LANE = 200.0

# What a crossing carries, in rotation. All three are roughly square in plan,
# which is what lets one column spacing hold for all of them.
KINDS = ("SM_BSW_Department_FeatureTable_A",
         "SM_BSW_FourWay",
         "SM_BSW_Department_FeatureTable_B",
         "SM_BSW_RoundRack")

# Same list the display-form pass had to learn: these report bounds tens of
# metres wide and would veto every placement on the floor.
NOT_GEOMETRY = ("RecastNavMesh", "NavMeshBoundsVolume", "TextRenderActor",
                "NavModifierVolume", "PostProcessVolume",
                "LightmassImportanceVolume", "AtmosphericFog", "SkyLight",
                "PlayerStart", "WorldSettings", "Brush", "LevelBounds")

UNDERFOOT_TOP = 20.0

# **Anything whose underside is above a keeper's head is not in the way.**
# The first run of this refused all thirty-six placements, every one of them
# blamed on `ANCHOR_UPPER_NORTH`/`SOUTH`/`EAST`/`WEST` - the mezzanine deck
# plates, which of course overlap the whole spine in plan because they are
# the ceiling of it. Filtering on "starts above the mezzanine underside" was
# not enough: a deck plate's bounds start *at* its own underside. The
# question an aisle asks is whether a body can pass, so the test is head
# height, and a fixture 177 tall still clears comfortably beneath these.
HEAD_CLEAR = 210.0

# Below this the pass has not done its job and should not save a map.
MIN_ISLANDS = 24


def require(ok, why):
    if not ok:
        raise RuntimeError("SPINE " + why)


def say(message):
    unreal.log("SPINE " + message)


world = unreal.EditorLoadingAndSavingUtils.load_map(MAP)
require(world is not None and world.get_name() == "LLK_Boswells_OpeningPass",
        "wrong map")

sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
actors = sub.get_all_level_actors()
by_label = {a.get_actor_label(): a for a in actors}
require(len(actors) == len(by_label), "duplicate actor labels")
for label in by_label:
    require(not label.startswith(PREFIX),
            "the spine already has islands: " + label + ". Delete them and "
            "re-run, rather than doubling them")

cube = unreal.EditorAssetLibrary.load_asset("/Engine/BasicShapes/Cube.Cube")
require(isinstance(cube, unreal.StaticMesh), "engine cube missing")

meshes = {}
for name in KINDS:
    mesh = unreal.EditorAssetLibrary.load_asset(FIXTURES + name)
    require(isinstance(mesh, unreal.StaticMesh), "fixture mesh missing: " + name)
    bounds = mesh.get_bounds()
    # The columns are spaced for a half-footprint of 110. A mesh wider than
    # that would eat the lane this pass exists to create, silently.
    require(bounds.box_extent.x <= 112.0 and bounds.box_extent.y <= 112.0,
            "%s is %.0f x %.0f in plan; the column spacing assumes 220 or "
            "less" % (name, bounds.box_extent.x * 2, bounds.box_extent.y * 2))
    require(bounds.origin.z - bounds.box_extent.z > -2.0,
            name + " does not sit on its own floor")
    meshes[name] = mesh
    say("%s is %.0f x %.0f x %.0f" % (
        name, bounds.box_extent.x * 2, bounds.box_extent.y * 2,
        bounds.box_extent.z * 2))

# ---- everything already standing on the ground storey --------------------
solids = []
for actor in actors:
    if any(skip in actor.get_class().get_name() for skip in NOT_GEOMETRY):
        continue
    try:
        origin, extent = actor.get_actor_bounds(only_colliding_components=False)
    except Exception:
        continue
    if extent.x <= 0.0 or extent.y <= 0.0:
        continue
    if origin.z + extent.z <= UNDERFOOT_TOP:
        continue
    if origin.z - extent.z >= HEAD_CLEAR:
        continue
    solids.append((actor.get_actor_label(), origin, extent))
say("%d solids already stand on the ground storey" % len(solids))


def blocked(x, y, half_x, half_y):
    """The nearest thing this placement would crowd, or None."""
    worst = None
    for label, origin, extent in solids:
        gap_x = abs(origin.x - x) - (extent.x + half_x)
        gap_y = abs(origin.y - y) - (extent.y + half_y)
        gap = max(gap_x, gap_y)
        if gap >= CLEAR_PAD:
            continue
        if worst is None or gap < worst[1]:
            worst = (label, gap)
    return worst


# ---- place ---------------------------------------------------------------
made = []
refused = []
index = 0
y = SPINE_Y_MIN
while y <= SPINE_Y_MAX + 0.5:
    for x in (-OUTER_X, -INNER_X, INNER_X, OUTER_X):
        if abs(x) == INNER_X and abs(y) < ESCALATOR_CLEAR_Y:
            continue
        name = KINDS[index % len(KINDS)]
        mesh = meshes[name]
        bounds = mesh.get_bounds()
        hit = blocked(x, y, bounds.box_extent.x, bounds.box_extent.y)
        if hit is not None:
            refused.append((x, y, hit[0], hit[1]))
            index += 1
            continue

        index += 1
        label = "%s%02d" % (PREFIX, len(made) + 1)

        actor = sub.spawn_actor_from_class(
            unreal.StaticMeshActor, unreal.Vector(x, y, 0.0), unreal.Rotator())
        require(actor is not None, "visual spawn failed: " + label)
        actor.set_actor_label(label)
        actor.set_folder_path("Boswells/Lower/SpineIslands")
        component = actor.static_mesh_component
        require(component.set_static_mesh(mesh), "mesh assignment failed: " + label)
        actor.set_actor_enable_collision(False)
        component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        component.set_editor_property("can_ever_affect_navigation", False)

        # The visible mesh carries the silhouette and a conservative cuboid
        # carries collision and navigation, which is the pattern
        # `dress_galleria_near_shops.py` established. Nothing invisible is
        # allowed outside the model's own measured bounds.
        proxy = sub.spawn_actor_from_class(
            unreal.StaticMeshActor,
            unreal.Vector(x + bounds.origin.x, y + bounds.origin.y,
                          bounds.origin.z),
            unreal.Rotator())
        require(proxy is not None, "proxy spawn failed: " + label)
        proxy.set_actor_label(label + "_COLLISION")
        proxy.set_folder_path("Boswells/Lower/SpineCollision")
        body = proxy.static_mesh_component
        require(body.set_static_mesh(cube), "proxy mesh failed: " + label)
        proxy.set_actor_scale3d(unreal.Vector(
            bounds.box_extent.x * .02, bounds.box_extent.y * .02,
            bounds.box_extent.z * .02))
        body.set_visibility(False, True)
        body.set_collision_enabled(unreal.CollisionEnabled.QUERY_AND_PHYSICS)
        body.set_editor_property("can_ever_affect_navigation", True)

        made.append(label)
        solids.append((label, unreal.Vector(x, y, bounds.origin.z),
                       unreal.Vector(bounds.box_extent.x,
                                     bounds.box_extent.y,
                                     bounds.box_extent.z)))
        say("%s %s at (%6.0f,%6.0f)" % (label, name.split("_")[-2:][0], x, y))
    y += ROW_PITCH

for x, y, label, gap in refused:
    say("refused (%6.0f,%6.0f): %.0f cm from %s" % (x, y, gap, label))

say("%d islands placed, %d refused" % (len(made), len(refused)))
require(len(made) >= MIN_ISLANDS,
        "only %d islands cleared; the spine is not narrowed and the map is "
        "not worth saving" % len(made))

# ---- read the level back rather than trusting the setters ----------------
after = {a.get_actor_label(): a for a in sub.get_all_level_actors()}
for label in made:
    require(label in after, label + " is not in the level after spawning")
    require(label + "_COLLISION" in after,
            label + " has no collision proxy; it would be walked through")

require(bool(unreal.EditorLoadingAndSavingUtils.save_map(world, MAP)),
        "map did not save")
say("SAVED - now run Tools/build_navigation.ps1 (X11), then "
    "Tools/audit_boswells_aisle_width.py to read the new lanes")
say("DONE")
