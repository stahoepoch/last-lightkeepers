"""Three round racks are solid and invisible. Make them visible.

Found 2026-11-28 while checking whether a keeper can hide inside a rack.
A probe of every actor wearing `SM_BSW_RoundRack` reported:

    BSW_APPAREL_LOWER_ROUND_RACK_-3150_-1850   hidden_in_game=True
    BSW_APPAREL_LOWER_ROUND_RACK_-2150_-1850   hidden_in_game=True
    BSW_APPAREL_LOWER_ROUND_RACK_-1250_-1850   hidden_in_game=True

All three are on the southern row at y -1850, all three block the player,
and none of them is drawn. A camera placed in the middle of the last one
saw the whole department, which is what sent the investigation down a
wrong path for an hour: the rack was not see-through, it was not there.

This is `HANDOFFS.md` X9's cost in its purest form - *"the keeper catches
on invisible geometry"* - and it is three actors rather than a system.

**Why unhide rather than delete.** Each one is a real fixture position from
the authored apparel plan, each now carries the sight-blocking collision
that `make_boswells_racks_hideable.py` set, and the floor is short of
merchandise rather than over-supplied. An invisible obstacle is a bug; a
visible rack is the thing the plan asked for.

It changes nothing else: no move, no scale, no collision, no new actor.
"""

import unreal

MAP = "/Game/LLK_Boswells_OpeningPass"
ROUND_RACK = "SM_BSW_RoundRack"


def require(ok, why):
    if not ok:
        raise RuntimeError("UNHIDE " + why)


def say(message):
    unreal.log("UNHIDE " + message)


world = unreal.EditorLoadingAndSavingUtils.load_map(MAP)
require(world is not None and world.get_name() == "LLK_Boswells_OpeningPass",
        "wrong map")

sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

racks = []
for actor in sub.get_all_level_actors():
    if not isinstance(actor, unreal.StaticMeshActor):
        continue
    component = actor.static_mesh_component
    mesh = component.get_editor_property("static_mesh") if component else None
    if mesh is not None and mesh.get_name() == ROUND_RACK:
        racks.append(actor)

require(len(racks) == 21, "expected the 21 round racks, found %d" % len(racks))

hidden = [a for a in racks if a.get_editor_property("hidden")]
say("%d of %d round racks are hidden in game" % (len(hidden), len(racks)))
require(len(hidden) > 0, "nothing is hidden; this pass has already run")

for actor in hidden:
    where = actor.get_actor_location()
    actor.set_editor_property("hidden", False)
    component = actor.static_mesh_component
    component.set_visibility(True, True)
    say("%s at (%.0f,%.0f) is now drawn"
        % (actor.get_actor_label(), where.x, where.y))

# Read the level back rather than trusting the setters.
after = [a for a in sub.get_all_level_actors()
         if isinstance(a, unreal.StaticMeshActor)
         and a.static_mesh_component is not None
         and a.static_mesh_component.get_editor_property("static_mesh")
         is not None
         and a.static_mesh_component.get_editor_property(
             "static_mesh").get_name() == ROUND_RACK]
require(len(after) == 21, "rack count changed to %d" % len(after))
still = [a.get_actor_label() for a in after if a.get_editor_property("hidden")]
require(not still, "still hidden after the write: %s" % still)
say("all 21 round racks are drawn and solid")

require(bool(unreal.EditorLoadingAndSavingUtils.save_map(world, MAP)),
        "map did not save")
say("SAVED - now run Tools/build_navigation.ps1 (X11)")
say("DONE")
