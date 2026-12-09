"""Reproduce X11 in its purest form: load the opening and save it, unchanged.

Run it through the runner, which is the point:

    Tools/run_editor_python.ps1 -Script Tools/prove_navmesh_survives_a_save.py

The runner hashes every .umap before and after, sees that this one was saved,
and rebuilds its navigation before returning. Expected output, measured
2026-12-09 on LLK_Boswells_OpeningPass:

    rebuilding navigation in LLK_Boswells_OpeningPass (6336047 bytes)
    LLK_Boswells_OpeningPass rebuilt, delta 642515 bytes

6,977,033 bytes committed, 6,336,047 after this script's no-op save, 6,978,562
after the rebuild. Those 642 KB are the Recast tiles, and they are what every
dressing, lighting and fixture tool in this directory used to delete in
silence. Then prove the tiles are usable rather than merely present:

    Tools/build_navigation.ps1 -ProveOnly

This is the smallest thing that destroyed the navmesh twice on 2026-11-21. It
places nothing, moves nothing and edits nothing - it only loads the map and
asks the editor to save it, which is the step every dressing, lighting and
fixture tool in Tools/ ends with. If the navmesh survives this, it survives
all of them; if it does not, nothing else is worth testing.
"""

import unreal

MAP = "/Game/LLK_Boswells_OpeningPass"

world = unreal.EditorLoadingAndSavingUtils.load_map(MAP)
if world is None or world.get_name() != "LLK_Boswells_OpeningPass":
    raise RuntimeError("wrong map loaded: " + repr(world))

actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
count = len(actors.get_all_level_actors())

nav = [a for a in actors.get_all_level_actors()
       if "NavMesh" in a.get_class().get_name()
       or "NavigationData" in a.get_class().get_name()
       or "RecastNavMesh" in a.get_class().get_name()]

print("X11REPRO: loaded {0} actors, {1} navigation-related".format(count, len(nav)))
for a in nav:
    print("X11REPRO:   {0} <{1}>".format(a.get_actor_label(), a.get_class().get_name()))

# Nothing is modified. The save is the whole experiment.
saved = unreal.EditorLoadingAndSavingUtils.save_map(world, MAP)
print("X11REPRO: save_map returned {0}".format(saved))
print("X11REPRO: DONE - map saved with no edits")
