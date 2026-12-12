# The Unreal MCP bridge — how to bring it up

Brought up 2026-12-04. `.mcp.json` has pointed at `http://127.0.0.1:8000/mcp`
for some time and has been failing with `ECONNREFUSED` every session. Nothing
was misconfigured: **the server lives inside the editor**, so it only answers
while the editor is open with it started.

## What it is

Epic's own `ModelContextProtocol` plugin, which ships with the engine. It is
already enabled in `LastLightkeepers.uproject`, along with `AllToolsets`:

```json
{ "Name": "ModelContextProtocol", "Enabled": true },
{ "Name": "AllToolsets",         "Enabled": true }
```

So there is nothing to install. The plugin mounts from the installed engine,
at `Engine/Plugins/Experimental/ModelContextProtocol` - on 5.9.0 that is
`C:/Users/chris/Epic Games/UE_5.9/Engine/Plugins/Experimental/ModelContextProtocol`.

**It survived the 5.9 migration**, verified 2026-12-12 two ways:
`Tools/preflight_engine_upgrade.ps1` found it by name in the install, and
`Tools/probe_engine.py` confirmed it actually LOADED in a running editor, which
is the stronger claim. 5.9's release notes never mention the plugin either way,
which is why both checks read the engine rather than the changelog.

What 5.9 did change, per those notes: MCP server settings are grouped under a
single "MCP Server" category, and a local stdio transport was added to the MCP
Client Toolset plugin under Editor Preferences > Agentic Workflows > MCP Toolset
Servers. The release announcement also says Unreal MCP now launches
automatically with the editor and keeps agent sessions connected across
restarts - if that holds, the manual launch line below is unnecessary, but it
has NOT been re-tested against a running editor yet, so the line stays until it
is.

**It is an Experimental engine plugin, which matters for the 5.9 migration.**
Unreal resolves plugins by name, so one that moves folders is fine and one that
is renamed is not: `LastLightkeepers.uproject` would fail to resolve it and the
editor would prompt about missing plugins on first open. A release whose
headline is an AI assistant is exactly where an experimental protocol plugin
gets absorbed or renamed, so `Tools/preflight_engine_upgrade.ps1` checks this
plugin by name against a candidate engine before the project is ever opened
with it. See `docs/MIGRATION-5.9.md`.

## Bringing it up

Start the editor with the console command on the launch line, so the server
comes up without anybody typing into the editor:

```powershell
# The engine path comes from the .uproject, so this line needs no editing
# when the engine version changes (2026-12-11).
. .\Tools\engine_root.ps1
& (Join-Path (Resolve-LLKEngineRoot) 'Engine\Binaries\Win64\UnrealEditor.exe') "C:\Users\chris\Documents\Last-Lightkeepers\LastLightkeepers.uproject" -ExecCmds="ModelContextProtocol.StartServer"
```

It is up when `Saved/Logs/LastLightkeepers.log` says:

```
LogModelContextProtocol: Starting MCP server on port 8000 (override with -ModelContextProtocolPort=N).
```

Roughly a minute from launch on this machine. Typing
`ModelContextProtocol.StartServer` into the editor's console does the same
thing if the editor is already open.

## What it is worth

Everything done in the editor until now went through
`Tools/run_editor_python.ps1`, which launches a **whole headless editor per
script** — about forty seconds each, and the editor must be closed. Through
the bridge the same work is a call against the editor that is already open.

`list_toolsets` returns about forty toolsets. The ones this project would
actually reach for: `editor_toolset.toolsets.static_mesh.StaticMeshTools`
(bounds, triangle and vertex counts, LODs, collision, material slots,
`import_file`), `MaterialTools` and `MaterialInstanceTools`,
`AssetTools`, `ActorTools` and `SceneTools`, `TextureTools`,
`EditorToolset.EditorAppToolset` (console variables, viewport camera, asset
imaging, Play-In-Editor), `EditorToolset.LogsToolset`, and
`AutomationTestToolset`.

**The automation toolset is the biggest single win, measured.** `DiscoverTests`
once, then `RunTestsByFilter` with `StartsWith:LLK.Lantern` ran all seven
lantern tests — Dial, Feel, KeeperBody, Levels, LightRules, Sputter,
StateRules — **7 passed, 0 failed, 0.88 seconds**. The same suite through
`Tools/run_automation.ps1` takes well over a minute, because almost all of
that time is booting an editor and validating platform SDKs before a single
test runs. A sub-second test loop changes how often it is worth running.

Verified on the day with two reads of assets authored the same session:

```
get_triangle_count  SM_LLK_LanternWand_Body  -> 1860
get_material_slots  SM_LLK_LanternWand_Cell  -> ["LanternCore"]
```

The second is worth knowing: **`usemtl` names in the OBJ masters come through
as named material slots**, so a material can be assigned by slot name rather
than by index — `Tools/generate_lantern_wand.py` writes `LanternMetal` and
`LanternCore`, and those are the names the engine now has.

## One thing the first run surfaced, and it is not a bug

`LLK.Lantern.Levels` and `LLK.Lantern.LightRules` each logged:

> `no ULLKLanternData resolved - running on DECLARED FALLBACK light (radius 30
> studs / 840 cm, cone 110 deg, intensity 150.0, shadows on). Run
> Tools/import_data.py and set LanternData.`

Read cold that looks like the authored three levels never reached the engine,
which is exactly what `data/lantern.json`'s own `_levelsNote` warns about.
Checked through the bridge, it is not: `/Game/Data/DA_Lantern` carries

```
levels: Hooded 8 / 80 / 0.20, Working 20 / 130 / 0.55, Open 30 / 170 / 1.00
defaultLevelName: Working
```

The warning is a **test-harness condition** — those tests build a bare
component with no data asset assigned, so they deliberately exercise the
declared fallback. The degenerate path being a declared behaviour rather than
a surprise is the thing `ULLKLanternData` was written for.

Worth one line anyway: it means the two tests that mention levels test the
*fallback*, and nothing in the automation suite currently exercises the
authored levels end to end. That is a gap, not a defect.

## Three cautions

**A build cannot link while the editor is open.** `Tools/build_editor.ps1`
writes `UnrealEditor-LLK.dll`, which the running editor holds. Close the
editor to build, or use Live Coding for small changes. This is the main
reason not to leave the bridge up all day during C++ work.

**Writing through the bridge touches `Content/`**, and `docs/LANES.md` gives
each binary asset one active writer. Reading is free; creating or modifying an
asset through MCP is the same commitment as doing it by hand, and the same
rule applies — one writer at a time, and say when you are done.

**`Tools/run_editor_python.ps1` does not go away.** It is still the path for
anything that must run with the editor closed, anything scripted and
reproducible, and anything in a commit — a tool in `Tools/` can be reviewed
and re-run, while a sequence of MCP calls cannot. Prefer the bridge for
looking, measuring and iterating; prefer a tool for anything that should
happen the same way twice.

**`Tools/build_navigation.ps1` is no longer a thing you must remember.**
Until 2026-12-09 it had to run last after any map-saving work or the navmesh
was destroyed (X11). `run_editor_python.ps1` now rebuilds navigation for any
map a script saved, so an ordinary tool run keeps its tiles.

**The bridge is the exception, and it is the one case left.** Writing through
MCP goes through the open editor, not through `run_editor_python.ps1`, so
nothing hashes the maps around it. If you save a map through the bridge, run
`Tools/build_navigation.ps1` yourself afterwards - or `-ProveOnly` to check
whether you need to.
