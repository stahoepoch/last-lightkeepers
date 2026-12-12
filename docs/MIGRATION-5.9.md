# Migrating Last Lightkeepers from UE 5.8.4 to UE 5.9

**Status: DONE, 2026-12-12. The project runs on UE 5.9.0 (CL 61469031).**

Every step below ran. What it cost, measured rather than estimated:

| Question asked before the move | Answer |
|---|---|
| C++ API breakage | **None.** Clean build on 5.8's include order, then clean again on 5.9's: zero errors, zero warnings both times. |
| Build settings | **One real break, found only by packaging.** `BuildSettingsVersion.V7` cannot package on 5.9 - the Game target's `IncludeTestsFolder = true` now differs from the prebuilt `UnrealGame` it shares an environment with. Moved both targets to **V8**. The 47 test translation units still compile and all 56 tests still pass. |
| Packaging | **Succeeds on V8.** 713 packages cooked, 0 errors, 5 pre-existing warnings, 1.2 GB Development build. |
| Content resave churn across 406 LFS objects | **Did not happen.** Exactly one `.umap` changed, and only because step 6 deliberately saved it. Two headless project loads and a booted game resaved nothing else. |
| Does the X11 navmesh fix survive | **Yes, proven twice.** Rebuild delta 642,515 bytes, the same figure as 5.8. The booted game answers `11342 cm of path over 4851 cm straight (2.34x), 67.5 s at 168 cm/s` — identical to the 2026-12-09 proof, to the digit. |
| `ModelContextProtocol` and `AllToolsets` renamed? | **No.** Both resolve by name in the install AND load in a running editor. |
| Python 3.11 → 3.13.17 | Fine. None of the 167 `Tools/*.py` imports anything removed in 3.12 or 3.13. |
| Toolchain | Already met 5.9's floor exactly: MSVC 14.44.35207 is VS 2022 17.14, the stated minimum. |
| Tests | 19/19 node suites, 56/56 automation tests `Result={Success}`, input-asset contract passed, data importer wrote 7 DataTables and 4 DataAssets. |

**What it actually cost was three surprises, only one of them in the engine's
code:** `BuildSettingsVersion.V7` cannot package on 5.9; the launcher **removed
5.8** instead of installing alongside it, so the rollback engine is gone; and
`print()` from an editor Python script no longer reaches stdout, which quietly
breaks this folder's documented way of reading a commandlet. All three are
written up below and in the commits.

**The step ordering earned itself.** Packaging is last in this runbook because a
cook reaches what nothing else loads, and that is exactly what happened: two
genuinely clean editor builds could not see the V7 problem, because
`build_editor.ps1` builds only the Editor target and the Editor target does not
share a build environment with the engine's prebuilt `UnrealGame`. Had packaging
not been a required step, this would have surfaced on whichever day someone next
tried to ship a build.

The original status line, for the record: *prepared, not started, 2026-12-11.*

Chris decided on 2026-12-11 to move to 5.9 (`DECISIONS.md` row 108). This is the
runbook. Everything in the "Prepared already" section below is done and pushed;
everything in "The live migration" needs 5.9 on the machine and has not run.

I raised a case for staying on 5.8 and Chris chose to migrate. That decision is
his and this document does not re-argue it. What the earlier concerns become is
*checks in this runbook* — the things worth measuring on the way through, rather
than reasons not to go.

---

## What is actually pinned to 5.8

Measured on 2026-12-11, not assumed:

| Thing | Count | State |
|---|---|---|
| `EngineAssociation` in `LastLightkeepers.uproject` | 1 | **the single source of truth** |
| Hardcoded `UE_5.8` paths in `Tools/*.ps1` | was 9, now **0** | resolved through `Tools/engine_root.ps1` |
| Third-party plugins needing a 5.9 build | **0** | no `Plugins/` directory exists; all 7 are engine-shipped |
| Enabled plugins that are **Experimental** | **3** of 7 | `ModelContextProtocol`, `AllToolsets`, `PythonScriptPlugin` |
| LFS-tracked files | 406 | each resave writes a new object |
| `.uasset` / `.umap` | 837 | |
| `Content/` on disk | 397 MB | |
| Installed engines | 1 | `UE_5.8` at 5.8.4, `++UE5+Release-5.8` |

Two settings in `Source/*.Target.cs` decide how the first compile goes:

```
DefaultBuildSettings = BuildSettingsVersion.V7;
IncludeOrderVersion  = EngineIncludeOrderVersion.Latest;
```

`IncludeOrderVersion.Latest` is the one to watch. It is not a fixed value: on a
5.9 engine it *means* 5.9's include order, so the moment the engine changes, every
header this code was getting transitively but never included itself becomes a
compile error, all at once, with no way to tell which errors are include-order and
which are real API changes. Step 4 below pins it to `Unreal5_8` for the first
build precisely to separate those two piles.

## Prepared already (done and pushed, 2026-12-11)

- **`Tools/engine_root.ps1`** — resolves the engine from, in order: an explicit
  `-EngineRoot`, `$env:LLK_ENGINE_ROOT`, the `.uproject`'s `EngineAssociation`
  looked up in the Epic launcher manifest, then the conventional install path. It
  throws and lists what it tried rather than falling back to a wrong engine,
  because a tool that runs against the wrong engine and exits 0 is the X11 failure
  shape. Verified to resolve to the same path the nine tools used to hardcode.
- **All nine tools rewired** to it: `build_editor`, `build_navigation`,
  `import_unreal_data`, `launch_lan_smoke`, `package_windows`, `run_automation`,
  `run_editor_python`, `shoot_map`, `validate_input_assets`. After this, changing
  `EngineAssociation` moves the whole toolchain. Confirmed: `build_editor.ps1`
  links through the resolver, and all 19 node suites still pass.
- **`Tools/preflight_engine_upgrade.ps1`** — inspects a 5.9 install *without
  opening the project*, and is calibrated: it returns all-clear on 5.8.4.

## The live migration

### 1. Install 5.9 — Chris, and only Chris

Epic Games Launcher → Unreal Engine → Library → add 5.9. **Install it alongside
5.8; do not replace it.** The rollback in this runbook is "use 5.8 again", which
only works if 5.8 is still there.

**Do not open the project when the launcher offers to.** Opening a `.uproject`
with a newer engine is not a read: the editor resaves assets on load and the
launcher offers to convert in place. With 406 LFS objects that is expensive and
LFS history does not give the space back without a rewrite. The first open should
be step 5, deliberately, after the checks.

### 2. Pre-flight

```powershell
powershell -NoProfile -File Tools/preflight_engine_upgrade.ps1 -CandidateEngine "C:\Program Files\Epic Games\UE_5.9"
```

Exit 0 clear, 1 something would break, 2 the engine is unusable. It checks:

- the three entry points the tools use exist, and reports the exact engine version;
- **every enabled plugin still resolves by name.** Unreal resolves plugins by
  name, not path, so a plugin that moved folders is fine and a renamed one is not
  — it produces a "missing plugin" prompt on first open. This is the most likely
  single failure: `ModelContextProtocol` is the MCP bridge, it is Experimental,
  and 5.9's headline feature is an AI assistant, which is exactly the release
  where an experimental protocol plugin gets absorbed or renamed. Same question
  for `PythonScriptPlugin`, which "expanded Python scripting" may promote out of
  Experimental;
- **`bWaitForAsyncLoadingBeforeBuildingNavigationAutomatically` still exists and
  is still config-backed**, and the resave commandlet still accepts
  `-BuildNavigationData`. Both halves of the X11 fix. If the property is renamed
  or stops being config-exposed, the `-ini:` override silently does nothing, the
  navigation build refuses, **and the commandlet still exits 0** — every
  map-saving tool goes back to destroying the navmesh with nothing reporting it.

Fix anything it flags before step 5.

### 3. A rollback that exists before it is needed

```powershell
git status --short     # must be empty
git rev-parse HEAD     # write this down; it is the rollback point
git tag pre-5.9-migration
```

Record the navmesh baseline, which is the X11 witness:

```powershell
(Get-Item Content/LLK_Boswells_OpeningPass.umap).Length   # expect 6978562 on 2026-12-11
```

Rollback, if it comes to that, is: close the editor, `git reset --hard pre-5.9-migration`,
`git clean -fd Content`, set `EngineAssociation` back to `5.8`, delete
`Binaries/` `Intermediate/` `DerivedDataCache/`, rebuild.

**What actually happened on 2026-12-12, which changes this:** installing 5.9
**removed 5.8** rather than installing alongside it. What is left at
`C:\Program Files\Epic Games\UE_5.8` is an 11 MB husk — empty `Saved` and
`Intermediate` trees, no binaries, no `Engine/Build/Build.version`, no source.
The new engine went to `C:\Users\chris\Epic Games\UE_5.9`, and the launcher also
stopped writing `LauncherInstalled.dat`.

So the second leg of the rollback does not exist. The tag still restores the
*project* to its 5.8 state exactly, but there is no 5.8 engine to open it with;
recovering that is a fresh ~100 GB install from the launcher. Two consequences
worth holding on to:

- **Treat the content rollback as the one that works.** This is why step 5
  insists the engine's resave churn goes in its own commit: a commit that
  contains only the engine's rewrite can be reverted on its own even when the
  engine cannot be downgraded.
- **The husk is why `engine_root.ps1` tests for `UnrealEditor-Cmd.exe` and not
  for the `Engine\Binaries\Win64` folder.** The folder survived the uninstall
  empty, and the earlier check accepted it, so the resolver briefly returned a
  deleted engine as valid. Fixed the same day.

### 4. Compile against 5.9 before opening anything

Separate include-order breakage from real API changes, or spend hours unable to
tell them apart. **First** pin the include order to the old engine, in both
`Source/LastLightkeepers.Target.cs` and `Source/LastLightkeepersEditor.Target.cs`:

```csharp
IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;   // temporary, step 4
```

Set `EngineAssociation` to `5.9` in `LastLightkeepers.uproject`, then:

```powershell
powershell -NoProfile -File Tools/build_editor.ps1
```

Everything that fails now is a **real** 5.9 API change. Fix those and get a clean
link. Only then set `IncludeOrderVersion` back to `Latest` and build again;
everything that fails on *that* build is a missing include, which is mechanical.
Do not leave it pinned at `Unreal5_8` — that is a deprecation shim, not a setting.

### 5. First open, watched

Open the editor once and let it do its conversion. Then look at the damage before
committing any of it:

```powershell
git status --short | Measure-Object -Line      # how many assets were touched
git diff --stat
```

A resave of hundreds of `.uasset` files with no authored change is churn, not
work. Commit it as **its own commit**, so the engine's rewrite never sits in the
same diff as a real change and can be reverted on its own.

### 6. Re-prove X11, by bytes and then by boot

The engine upgrade may have resaved the opening map and taken the navmesh with it.
`IsNavigationBuilt` is a false green here — it answers "is anything pending", and
an unbuilt navmesh has nothing pending. Neither the exit code nor
`0/1 packages were resaved` is the test. Two things are:

```powershell
# the destructive reproducer: a no-op save, then the runner's own rebuild
powershell -NoProfile -File Tools/run_editor_python.ps1 -Script Tools/prove_navmesh_survives_a_save.py
(Get-Item Content/LLK_Boswells_OpeningPass.umap).Length   # must come back near 6978562, not ~6336047

# the real proof, from a running game
powershell -NoProfile -File Tools/build_navigation.ps1 -ProveOnly
```

The second must print a reachable path, as it did on 2026-12-09:
`LLKSweeper_0 can reach the keeper: 11342 cm of path over 4851 cm straight (2.34x), 67.5 s at 168 cm/s.`
If it does not, X11 is open again on 5.9 and no dressing tool should be run until
it is closed. See `docs/FINDINGS-THE-OPENING-HAS-NO-NAVMESH.md`.

### 7. The rest of the toolchain

Each of these is uncovered by the others and has its own way of failing quietly:

```powershell
powershell -NoProfile -File Tools/validate_input_assets.ps1
powershell -NoProfile -File Tools/import_unreal_data.ps1
powershell -NoProfile -File Tools/run_automation.ps1
# NOTE: -Command, not -File. With -File every argument arrives as a string and
# the -Shots hashtable dies in parameter binding before the script runs.
powershell -NoProfile -Command "& '.\Tools\shoot_map.ps1' -Map '/Game/LLK_Boswells_OpeningPass' -Shots @{ wide = '1600 -2370 124 0 -162 0' } -Then 'llk.Power 1'"
```

Then the 19 node suites, which do not touch the engine and so should be unchanged
— if any of them moves, the upgrade changed exported data, which is a real finding:

```powershell
Get-ChildItem tests/*.test.mjs | ForEach-Object { node $_.FullName }
```

And the MCP bridge, which `docs/UNREAL-MCP-BRIDGE.md` covers and which no other
check exercises, because bridge writes go through an open editor rather than
through `run_editor_python.ps1`.

### 8. Packaging, last

```powershell
powershell -NoProfile -File Tools/package_windows.ps1 -Configuration Development
```

A cook reaches assets no other step loads, so this is where a conversion problem
in an asset nothing opens finally surfaces.

## What Epic's own notes say (read 2026-12-12)

From the [5.9 release notes](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-5-9-release-notes)
and the [release announcement](https://forums.unrealengine.com/t/unreal-engine-5-9-released/2880274).
The notes are long and parts of them came back only as a summary rather than
verbatim, so items marked *(unverified)* need checking on the page before being
relied on. Nothing here replaces the pre-flight, which reads the installed
engine rather than a web page.

**Install the Engine Source module, or half the pre-flight goes blind.**
Verbatim from the announcement: *"if you installed a version of 5.8 or 5.9 with
a launcher version prior to 0.132.0, the install only included Core Components.
New 5.9.0 installs get the normal defaults."* A new 5.9 install should be fine,
but confirm it, because `preflight_engine_upgrade.ps1` reads
`Engine/Source/Runtime/NavigationSystem/Public/NavigationSystem.h` and the
resave commandlet headers out of the engine install. Without Engine Source those
checks degrade to WARN — honestly, but they stop being evidence. The fix, from
the announcement: the three dots beside the launch button → "Manage modules and
plugins" → enable **"Engine Source"** and **"Templates & Feature Packs"**.

**The toolchain already meets 5.9's floor, exactly.** 5.9 states a minimum of
Visual Studio 2022 v17.14 and Windows SDK 10.0.22621.0. The 5.8 build on this
machine on 2026-12-11 used MSVC 14.44.35207, which is VS 2022 17.14, and SDK
10.0.28000.0. So the minimum is met with nothing to spare on the compiler;
recommended is VS 2026. No action, but if step 4 produces toolchain errors
rather than API errors, this is the first thing to look at.

**Embedded Python goes 3.11 to 3.13.17**, and 3.11 is retired *(unverified)*.
This project has 167 scripts in `Tools/*.py` that run inside the editor, so it
is a real exposure. Checked on 2026-12-12: **none of them import any module
removed in 3.12 or 3.13** (`distutils`, `imp`, `cgi`, `telnetlib`, `pipes` and
the rest of that list), and none use the other version-sensitive patterns worth
grepping for. That is a clean result, not a guarantee — a 3.13 behaviour change
inside a module that still exists would not show up in an import grep.

**The MCP plugin was not renamed**, as far as the notes say — they never name
`ModelContextProtocol` at all, which is itself why the pre-flight checks the
name against the install rather than trusting this. What did change:

- Verbatim: *"Grouped the MCP server settings under a single 'MCP Server' category."*
- Verbatim: *"Added a local stdio transport to the experimental MCP Client Toolset plugin"*, configured at Editor Preferences → Agentic Workflows → MCP Toolset Servers.
- From the announcement: *"Unreal MCP (Experimental) now launches automatically with the editor and keeps agent sessions connected across restarts."*

That last one may make the manual `-ExecCmds="ModelContextProtocol.StartServer"`
launch line in `docs/UNREAL-MCP-BRIDGE.md` unnecessary, or change how the server
comes up. Verify against a running editor rather than editing that doc on the
strength of a forum post.

**`AllToolsets` is not confirmed either way.** The notes add several new toolsets
for Unreal MCP but never name this identifier, and one toolset was definitely
renamed (`WidgetFinderToolset` became a subsystem) *(unverified)*. Since the
project enables a plugin whose identifier is exactly `AllToolsets`, the
pre-flight's by-name check is the thing that answers this, at step 2.

**Nothing in the notes requires a content resave**, and no one-way conversion is
described. That does not mean the first open resaves nothing — the editor
upgrades assets on load regardless — it means Epic is not flagging a forced
migration, so step 5's job is to measure the churn, not to expect a specific
amount of it.

**Worth watching, given this project's history:** *(unverified)* the notes
appear to say `SavePackage`'s default error handler changed from `GError` to
`GWarn`. If so, a save failure that used to be an error becomes a warning. Every
expensive bug in this repository has been a silent failure that still exited 0,
so if that change is real, the byte-delta checks in step 6 matter more on 5.9
than they did on 5.8, not less.

## The two things to decide separately, not as part of this

- **Unreal Canvas generates assets.** `DECISIONS.md` row 24 is LOCKED, Chris,
  2026-10-20: *"Everything we ship, we own. A `rbxassetid` is a pointer, not an
  asset."* Generated art needs a provenance answer before any of it enters
  `Content/`, and on a published Steam page that is legal exposure, not taste.
  Migrating the engine does not settle it, and nothing here puts generated assets
  in the project.
- **Expanded Python scripting** is the part of 5.9 most likely to pay off here,
  because nearly all content work goes through commandlets and
  `docs/TOOLING-TRAPS.md` is largely a catalogue of their limits. Worth a
  deliberate pass *after* the migration is green, not during it.
