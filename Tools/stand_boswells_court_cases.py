"""Sixteen glass cases hover at 60 cm in the arrival court. Give them counters.

Chris, 2026-11-29, after the first PIE walk of the dressed opening floor:

> *"a lot of stuff is floating around"*

`Tools/audit_boswells_pie_complaints.py` found 186 drawn meshes in that level
that touch nothing at all, and sorted them by height. Twenty-two are in the
walking eyeline, and sixteen of those are the arrival court's jewellery,
watch and perfume cases - `SM_BSW_CaseGoods_*`, each 140 x 38 cm in plan,
each sitting in mid-air from z 60 to 96, in four groups of four at x +/-770
and y +/-600 to 810. That is the first thing a child sees after the mall
doors, and it is the clearest floater in the building.

They were placed as if on a counter that was never placed. The checkout
counter twelve metres west spans z 0 to 102, so a 60 cm base under a 36 cm
case reads correctly against its own neighbour.

**One counter per group, not sixteen plinths.** Real case goods sit in a run
along a shared base; four separate pedestals under four abutting cases would
be a different and wronger object. The base is solid and affects navigation,
so a Sweeper walks round the court islands instead of through them - which
is also the first thing the old floating cases got wrong, since nothing
invisible was holding them and nothing solid was stopping anybody.

    Tools/run_editor_python.ps1 -Script <abs path> -AllowUnsafeMapSave
    Tools/build_navigation.ps1          # X11: every map save strips nav
"""

import unreal

MAP = "/Game/LLK_Boswells_OpeningPass"
PREFIX = "BSW_COURT_COUNTER_"

# The four groups, by the label stem each one's four cases share.
GROUPS = ("BSW_COURT_ISLAND_JEWELRY_SW", "BSW_COURT_ISLAND_WATCHES_NW",
          "BSW_COURT_ISLAND_ACCESSORIES_SE", "BSW_COURT_ISLAND_ACCESSORIES_NE")

CASES_PER_GROUP = 4

# The counter top meets the underside of the cases; the base starts on the
# floor. A 4 cm overhang on every side, so the cases sit ON it rather than
# flush with its edges, which is what makes it read as a counter.
OVERHANG = 4.0
FLOOR_Z = 0.0


def require(ok, message):
    if not ok:
        raise RuntimeError("COURT " + message)


def say(message):
    unreal.log("COURT " + message)


world = unreal.EditorLoadingAndSavingUtils.load_map(MAP)
require(world is not None and world.get_name() == "LLK_Boswells_OpeningPass",
        "wrong map")

sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
level = sub.get_all_level_actors()
require(not any(a.get_actor_label().startswith(PREFIX) for a in level),
        "this pass has already run")

cube = unreal.EditorAssetLibrary.load_asset("/Engine/BasicShapes/Cube.Cube")
require(isinstance(cube, unreal.StaticMesh), "cube mesh missing")
charcoal = unreal.EditorAssetLibrary.load_asset(
    "/Game/Props/Boswells/Materials/charcoal")
if not isinstance(charcoal, unreal.MaterialInterface):
    charcoal = unreal.EditorAssetLibrary.load_asset(
        "/Game/Props/Boswells/charcoal")
require(isinstance(charcoal, unreal.MaterialInterface),
        "charcoal material missing; the checkout counter uses it")

built = 0
for stem in GROUPS:
    cases = [a for a in level
             if a.get_actor_label().startswith(stem + "_")
             and a.get_actor_label()[len(stem) + 1:].isdigit()]
    require(len(cases) == CASES_PER_GROUP,
            "expected %d cases under %s, found %d"
            % (CASES_PER_GROUP, stem, len(cases)))

    x0 = y0 = 1e9
    x1 = y1 = -1e9
    base = 1e9
    for case in cases:
        origin, box = case.get_actor_bounds(False)
        x0 = min(x0, origin.x - box.x)
        x1 = max(x1, origin.x + box.x)
        y0 = min(y0, origin.y - box.y)
        y1 = max(y1, origin.y + box.y)
        base = min(base, origin.z - box.z)

    require(base > FLOOR_Z + 20.0,
            "%s is not floating (base %.1f); this pass would bury it"
            % (stem, base))

    x0 -= OVERHANG
    x1 += OVERHANG
    y0 -= OVERHANG
    y1 += OVERHANG

    actor = sub.spawn_actor_from_class(
        unreal.StaticMeshActor,
        unreal.Vector((x0 + x1) / 2, (y0 + y1) / 2, (FLOOR_Z + base) / 2),
        unreal.Rotator())
    require(actor is not None, "spawn failed for " + stem)
    actor.set_actor_label(PREFIX + stem.replace("BSW_COURT_ISLAND_", ""))
    actor.set_folder_path("Boswells/Court/Counters")
    comp = actor.static_mesh_component
    require(comp.set_static_mesh(cube), "cube mesh failed for " + stem)
    actor.set_actor_scale3d(unreal.Vector(
        (x1 - x0) / 100.0, (y1 - y0) / 100.0, (base - FLOOR_Z) / 100.0))
    comp.set_material(0, charcoal)
    actor.set_actor_enable_collision(True)
    comp.set_collision_enabled(unreal.CollisionEnabled.QUERY_AND_PHYSICS)
    comp.set_editor_property("can_ever_affect_navigation", True)

    say("%s: %.0f x %.0f cm counter from z %.0f to %.0f under %d cases"
        % (actor.get_actor_label(), x1 - x0, y1 - y0, FLOOR_Z, base, len(cases)))
    built += 1

require(built == len(GROUPS), "built %d of %d counters" % (built, len(GROUPS)))

# Read the level back, and confirm each case now has something under it.
after = sub.get_all_level_actors()
counters = [a for a in after if a.get_actor_label().startswith(PREFIX)]
require(len(counters) == len(GROUPS),
        "expected %d counters after the write, found %d"
        % (len(GROUPS), len(counters)))

standing = 0
for stem in GROUPS:
    for case in [a for a in after if a.get_actor_label().startswith(stem + "_")]:
        origin, box = case.get_actor_bounds(False)
        base = origin.z - box.z
        supported = False
        for counter in counters:
            corigin, cbox = counter.get_actor_bounds(False)
            if (abs(origin.x - corigin.x) <= cbox.x + box.x
                    and abs(origin.y - corigin.y) <= cbox.y + box.y
                    and abs(base - (corigin.z + cbox.z)) <= 2.0):
                supported = True
                break
        if supported:
            standing += 1
say("%d of 16 court cases now stand on a counter" % standing)
require(standing == 16, "only %d of 16 are supported" % standing)

require(bool(unreal.EditorLoadingAndSavingUtils.save_map(world, MAP)),
        "map did not save")
say("SAVED - now run Tools/build_navigation.ps1 (X11)")
say("DONE")
