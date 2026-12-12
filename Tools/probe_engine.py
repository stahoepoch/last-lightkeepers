"""Report what the editor actually is, and save nothing.

Written 2026-12-12 for the 5.9 migration, but it is not migration-specific: it
answers "what engine, what Python, which plugins, does the opening map load"
without changing anything, which is useful any time the toolchain looks wrong.

READ-ONLY BY CONSTRUCTION. It loads a map but never saves one, so
run_editor_python.ps1's hash guard should report that no .umap changed. That
report is itself part of what this probe checks: a run that claims to save
nothing and then trips the guard would mean the guard or the engine has changed.

    powershell -NoProfile -File Tools/run_editor_python.ps1 -Script Tools/probe_engine.py

Output goes to Saved/Logs/LastLightkeepers.log, NOT to stdout. See the note on
say() below: on 5.9 neither unreal.log nor print() reaches the process stdout.
"""

import sys
import unreal

MAP = "/Game/LLK_Boswells_OpeningPass"

# Plugins LastLightkeepers.uproject enables. Three of these are Experimental and
# carry no cross-version compatibility promise, so "it resolved by name" (which
# preflight_engine_upgrade.ps1 checks against the install) is not the same as
# "it mounted and loaded in a running editor". This is the second question.
EXPECTED_PLUGINS = [
    "EnhancedInput",
    "EngineCameras",
    "ModelContextProtocol",
    "AllToolsets",
    "PythonScriptPlugin",
]


def say(line):
    # unreal.log ONLY, deliberately. On 5.8 the convention in this folder was to
    # print() as well, because unreal.log did not reach stdout. On 5.9 print()
    # does not reach the process stdout either - it is captured into the UE log -
    # so doing both just writes every line to the same log twice. Measured
    # 2026-12-12: this probe's first run duplicated all 22 of its lines and put
    # none of them on stdout. Read Saved/Logs/LastLightkeepers.log.
    unreal.log(line)


def main():
    say("=" * 64)

    version = unreal.SystemLibrary.get_engine_version()
    say("engine version:  %s" % version)
    say("python version:  %s" % sys.version.replace("\n", " "))
    say("python exe:      %s" % sys.executable)

    say("-" * 64)
    say("plugins enabled by the project, as the running editor sees them:")
    try:
        registry = unreal.PluginBlueprintLibrary
        loaded = set()
        for p in registry.get_enabled_plugin_names():
            loaded.add(str(p))
        for name in EXPECTED_PLUGINS:
            say("  %-24s %s" % (name, "loaded" if name in loaded else "NOT LOADED"))
    except Exception as exc:
        # The plugin API is not guaranteed stable across versions; losing it
        # should not cost us the rest of the probe.
        say("  could not enumerate plugins: %s" % exc)

    say("-" * 64)
    say("loading %s (and saving nothing)" % MAP)

    world = unreal.EditorLoadingAndSavingUtils.load_map(MAP)
    if world is None:
        say("FAIL: the map did not load")
        return 1
    say("  world:         %s" % world.get_name())

    actors = unreal.EditorLevelLibrary.get_all_level_actors()
    say("  actors:        %d" % len(actors))

    # Count what matters for X11 rather than asking IsNavigationBuilt, which is
    # a false green: it answers "is anything pending", and an unbuilt navmesh has
    # nothing pending.
    nav = [a for a in actors if "Nav" in a.get_class().get_name()]
    say("  nav actors:    %d" % len(nav))
    for a in nav:
        say("                 %s (%s)" % (a.get_name(), a.get_class().get_name()))

    sweepers = [a for a in actors if "Sweeper" in a.get_class().get_name()]
    say("  sweepers:      %d" % len(sweepers))

    say("-" * 64)
    say("probe finished. Nothing was saved; the runner's hash guard should")
    say("report that no .umap changed.")
    say("=" * 64)
    return 0


sys.exit(main())
