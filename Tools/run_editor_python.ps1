[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)][string]$Script,
    [string]$EngineRoot = "",
    [string]$Project = "",
    [string]$LogPath = "",
    [switch]$AllowUnsafeMapSave
)

. (Join-Path $PSScriptRoot 'engine_root.ps1')
$EngineRoot = Resolve-LLKEngineRoot -Requested $EngineRoot

# Run a Python script against this project with no editor open, through
# UnrealEditor-Cmd's pythonscript commandlet. This is how Content/ gets
# edited when the MCP bridge is down: it is the same editor and the same
# Python API, in a process that exits.
#
# Requires PythonScriptPlugin, which LastLightkeepers.uproject enables. It
# ships prebuilt with the installed engine, so nothing has to be compiled
# for it.
#
# **Two things about output, both found the hard way on 2026-11-09.**
#
# 1. `unreal.log` does NOT reach stdout. It goes to
#    `Saved/Logs/LastLightkeepers.log`. A run piped to a file printed
#    nothing about what it had done while the work was happening fine. The
#    scripts here print to stdout as well for that reason; read both.
#
#    **UPDATE 2026-12-12, UE 5.9: printing as well no longer helps.** Python's
#    own stdout is now captured into the UE log too, so a script that does
#    both writes every line to the log TWICE and still puts nothing on
#    stdout. Measured with Tools/probe_engine.py: 22 lines, each logged
#    twice, zero on stdout - while Display-level engine lines (LogConfig,
#    LogTextureFormatASTC) did reach stdout, so a run looks like it is
#    talking to you while saying nothing about what the script did. New
#    scripts should call `unreal.log` only and the reader should go to
#    `Saved/Logs/LastLightkeepers.log`. Tools that need a parseable result
#    should pass `-abslog` and read that FILE, which is what
#    build_navigation.ps1 does and why its boot proof was unaffected.
# 2. The exit code is better than trap 1 would predict but still not the
#    answer. A Python exception did surface as 255 rather than 0 - so a
#    non-zero code is real - but a script that loads the wrong map, refuses
#    its own safety check, or applies edits and fails the save can exit 0.
#    Read the line the script prints about whether it SAVED.

$ErrorActionPreference = "Stop"
if ([string]::IsNullOrWhiteSpace($Project)) {
    $Project = Join-Path $PSScriptRoot "..\LastLightkeepers.uproject"
}
$editor = Join-Path $EngineRoot "Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
if (-not (Test-Path -LiteralPath $editor)) { throw "UnrealEditor-Cmd.exe not found at '$editor'." }
if (-not (Test-Path -LiteralPath $Script)) { throw "Python script not found at '$Script'." }
$projectPath = (Resolve-Path $Project).Path
$scriptPath = (Resolve-Path $Script).Path.Replace("\", "/")

# ---------------------------------------------------------------------------
# X11: a pythonscript commandlet holds EMPTY navigation data, so any script
# that loads a map and saves it writes that emptiness over the built tiles.
# Navigation was built twice on 2026-11-21 and destroyed twice within minutes
# by other tools in this directory. See
# `docs/FINDINGS-THE-OPENING-HAS-NO-NAVMESH.md`.
#
# **What used to be here, and why it was not enough.** A guard read this
# script's SOURCE TEXT and refused to run it if it matched
# `EditorLoadingAndSavingUtils.save_map`. Two things were wrong with that.
#
#   1. **It missed tools that save a map by another name.** 79 scripts here
#      call `save_map` and were caught. Eighteen call
#      `EditorAssetLibrary.save_loaded_asset` or
#      `EditorLoadingAndSavingUtils.save_dirty_packages` instead, and
#      `place_boswells_opening_grille.py` saves the opening's map through
#      `save_dirty_packages(True, True)` - the second argument is
#      "save map packages" - and walked straight past the guard. Measured
#      2026-12-09.
#   2. **Refusing is not surviving.** The only way past it was
#      `-AllowUnsafeMapSave`, which did nothing except stop the refusal, so
#      the switch that let the work proceed was also the switch that destroyed
#      the navmesh. The documented workflow became "pass the flag, then
#      remember to run build_navigation.ps1 last", and a workflow nobody can
#      forget is not a workflow, it is a hope.
#
# **What replaces it reads the outcome instead of the intent.** Hash every
# .umap before the script runs and again after. A map whose bytes changed has
# been saved, whatever API did it, and its navmesh is now stale - so rebuild
# it, here, before this process returns. A rename, a new helper, or a tool
# written next year cannot slip past a check that looks at the files.
#
# The rebuild is the same path `Tools/build_navigation.ps1` proved on
# 2026-11-21, including the one argument that makes it work at all: the resave
# commandlet async-loads the map, which takes
# `ENavigationBuildLock::AsyncLoadLock`, and the lock only comes off through a
# core ticker a commandlet never pumps - so the build silently refuses AND
# EXITS 0. The lock is only taken when
# `bWaitForAsyncLoadingBeforeBuildingNavigationAutomatically` is true, which
# is `UPROPERTY(config)` and therefore overridable on the command line without
# editing anybody's ini.
# ---------------------------------------------------------------------------
$contentRoot = Join-Path (Split-Path $projectPath) "Content"

function Get-MapFingerprints {
    $prints = @{}
    if (-not (Test-Path -LiteralPath $contentRoot)) { return $prints }
    foreach ($umap in Get-ChildItem -LiteralPath $contentRoot -Filter *.umap -Recurse -File) {
        $prints[$umap.FullName] = (Get-FileHash -LiteralPath $umap.FullName -Algorithm SHA256).Hash
    }
    return $prints
}

$mapsBefore = Get-MapFingerprints
"run_editor_python: watching $($mapsBefore.Count) .umap file(s) for saves"

# An editor holding this project owns the packages we are about to save, and
# a commandlet saving underneath it loses whichever write lands second.
# Failing here is intentional, the same way build_editor.ps1 refuses a Live
# Coding session rather than killing it.
$running = Get-Process -Name "UnrealEditor" -ErrorAction SilentlyContinue
if ($running) {
    throw "An Unreal editor is running (PID $($running[0].Id)). Close it first: a commandlet and an open editor would both write these packages."
}

$editorArgs = @(
    $projectPath,
    "-run=pythonscript",
    "-script=$scriptPath",
    "-stdout",
    "-unattended",
    "-nosplash",
    "-nopause"
)

if ([string]::IsNullOrWhiteSpace($LogPath)) {
    & $editor @editorArgs
} else {
    & $editor @editorArgs | Tee-Object -FilePath $LogPath
}
$scriptExit = $LASTEXITCODE

# ---------------------------------------------------------------------------
# Which maps did it actually save?
# ---------------------------------------------------------------------------
$mapsAfter = Get-MapFingerprints
$savedMaps = @()
foreach ($path in $mapsAfter.Keys) {
    if (-not $mapsBefore.ContainsKey($path)) {
        $savedMaps += $path          # a map the script created
    } elseif ($mapsBefore[$path] -ne $mapsAfter[$path]) {
        $savedMaps += $path          # a map the script saved over
    }
}

if ($savedMaps.Count -eq 0) {
    "run_editor_python: no .umap changed, so no navigation to restore."
    exit $scriptExit
}

"run_editor_python: $($savedMaps.Count) map(s) saved by this script:"
$savedMaps | ForEach-Object { "  " + (Split-Path $_ -Leaf) }

if ($AllowUnsafeMapSave) {
    # The switch now means what its name says and nothing more: skip the
    # rebuild. It is for recovery work where the navmesh is about to be
    # rebuilt by hand anyway, and it says plainly what state it leaves behind.
    "run_editor_python: -AllowUnsafeMapSave set, so navigation was NOT rebuilt."
    "run_editor_python: every map above now has an EMPTY navmesh. Nothing in"
    "run_editor_python: it can path anywhere until Tools/build_navigation.ps1 runs."
    exit $scriptExit
}

# Only maps with somewhere to put a navmesh are worth rebuilding. A map with
# no NavMeshBoundsVolume has no tiles to lose, and the resave would be a
# pointless two minutes.
$navBuildFailed = $false
foreach ($umapPath in $savedMaps) {
    $leaf = [IO.Path]::GetFileNameWithoutExtension($umapPath)
    $relative = $umapPath.Substring($contentRoot.Length).TrimStart('\', '/').Replace('\', '/')
    $packagePath = "/Game/" + ($relative -replace '\.umap$', '')

    $beforeBytes = (Get-Item -LiteralPath $umapPath).Length
    $beforeHash = (Get-FileHash -LiteralPath $umapPath -Algorithm SHA256).Hash
    "run_editor_python: rebuilding navigation in $leaf ($beforeBytes bytes)"

    $resaveArgs = @(
        "`"$projectPath`"",
        "-run=ResavePackages",
        "-PACKAGE=$packagePath",
        "-BuildNavigationData",
        "-ini:Engine:[/Script/NavigationSystem.NavigationSystemV1]:bWaitForAsyncLoadingBeforeBuildingNavigationAutomatically=False",
        "-unattended",
        "-nopause",
        "-nosplash"
    )
    $resave = Start-Process -FilePath $editor -ArgumentList $resaveArgs -PassThru -Wait -NoNewWindow

    $afterBytes = (Get-Item -LiteralPath $umapPath).Length
    $afterHash = (Get-FileHash -LiteralPath $umapPath -Algorithm SHA256).Hash
    $delta = $afterBytes - $beforeBytes

    # The commandlet's exit code is not the test and neither is
    # "0/1 packages were resaved" - that reads 0 on a successful run too,
    # because the resave loop and the navigation build's own save are
    # different code paths. Whether the bytes moved is the test available
    # here; whether the tiles are usable is build_navigation.ps1's boot proof.
    if ($afterHash -eq $beforeHash) {
        "run_editor_python: WARNING - $leaf is byte-identical after the rebuild."
        "run_editor_python: either it has no NavMeshBoundsVolume (fine - nothing"
        "run_editor_python: to build) or the build was locked (not fine). Check"
        "run_editor_python: the log for 'navigation build is locked', and prove"
        "run_editor_python: it with Tools/build_navigation.ps1 before committing."
    } else {
        "run_editor_python: $leaf rebuilt, delta $delta bytes (commandlet exit $($resave.ExitCode), which is not the test)"
    }
    if ($resave.ExitCode -ne 0) { $navBuildFailed = $true }
}

if ($navBuildFailed) {
    "run_editor_python: a navigation rebuild exited non-zero. Treat these maps as unnavigated."
    exit 1
}

"run_editor_python: navigation rebuilt for every map this script saved."
"run_editor_python: Tools/build_navigation.ps1 still owns the boot proof - it is"
"run_editor_python: the only thing that reads the tile count from a running game."
exit $scriptExit
