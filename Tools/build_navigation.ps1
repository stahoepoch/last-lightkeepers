[CmdletBinding()]
param(
    [string]$Map = "/Game/LLK_Boswells_OpeningPass",
    [string]$EngineRoot = "",
    [string]$Project = "",
    [int]$BootTimeoutSeconds = 300,
    [switch]$ProveOnly
)

. (Join-Path $PSScriptRoot 'engine_root.ps1')
$EngineRoot = Resolve-LLKEngineRoot -Requested $EngineRoot

# -ProveOnly skips the build and runs only the boot proof, which is the half
# that actually answers the question. Added 2026-12-09, when the rebuild moved
# into `run_editor_python.ps1` (X11) and this script's own byte-identical check
# started firing as a FALSE FAILURE: a map whose navigation was just rebuilt
# resaves to the same bytes, and "the map is byte-identical, so nothing was
# built" is exactly wrong in that case - nothing needed building. Use
# -ProveOnly to read the tile count out of a running game without touching the
# map.

# Build Recast navigation into a map and then PROVE it from a running game.
#
# This is the second half of X11 in
# `docs/FINDINGS-THE-OPENING-HAS-NO-NAVMESH.md`: navigation must be built once
# at the end of a session with nothing else saving the map, because a
# commandlet world holds empty navigation data and any tool that loads the map
# and saves it writes that emptiness over the built tiles. Navigation was built
# twice on 2026-11-21 and destroyed twice within minutes by other map-saving
# tools.
#
# Three things that document found the hard way and this script encodes:
#
# 1. **The resave commandlet cannot build an async-loaded map in UE 5.8.**
#    (Measured on 5.8.4. Re-prove this on 5.9 before trusting it; see
#    docs/MIGRATION-5.9.md step 6.) It
#    async-loads the map, which takes `ENavigationBuildLock::AsyncLoadLock`
#    (0x20), and the lock only comes off through a core ticker the commandlet
#    never pumps. The build silently refuses and the commandlet still exits 0.
#    The lock is only taken when
#    `bWaitForAsyncLoadingBeforeBuildingNavigationAutomatically` is true, and
#    that is `UPROPERTY(config)`, so it is overridden on the command line
#    rather than in anybody's ini. Safe, because the commandlet already calls
#    `FStaticMeshCompilingManager::FinishAllCompilation()` before building.
#
# 2. **`0/1 packages were resaved` is not the test.** It reads 0 on a
#    successful run too: the resave loop and the navigation build's own
#    `CheckoutAndSavePackage` pass over `ANavigationData` packages are
#    different code paths. The size of the .umap and the boot log are the test.
#
# 3. **`IsNavigationBuilt` is a false green.** It answers "is anything
#    pending", and an unbuilt navmesh has nothing pending. Anything gating on
#    it is gating on nothing, so this script reads the tile count the game
#    reports instead.

$ErrorActionPreference = "Stop"
if ([string]::IsNullOrWhiteSpace($Project)) {
    $Project = Join-Path $PSScriptRoot "..\LastLightkeepers.uproject"
}
$projectPath = (Resolve-Path $Project).Path
$root = Split-Path $projectPath
$editor = Join-Path $EngineRoot "Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
$game = Join-Path $EngineRoot "Engine\Binaries\Win64\UnrealEditor.exe"
if (-not (Test-Path -LiteralPath $editor)) { throw "build_navigation: no UnrealEditor-Cmd.exe at '$editor'" }

# An open editor owns these packages; a commandlet saving underneath it loses
# whichever write lands second. Same refusal as run_editor_python.ps1.
$running = Get-Process -Name "UnrealEditor" -ErrorAction SilentlyContinue
if ($running) {
    throw "build_navigation: an Unreal editor is running (PID $($running[0].Id)). Close it first."
}

$leaf = $Map.Split("/")[-1]
$umap = Join-Path $root "Content\$leaf.umap"
if (-not (Test-Path -LiteralPath $umap)) { throw "build_navigation: no .umap at '$umap'" }

function Get-MapState {
    $item = Get-Item -LiteralPath $umap
    $hash = (Get-FileHash -LiteralPath $umap -Algorithm SHA256).Hash
    return [pscustomobject]@{ Bytes = $item.Length; Hash = $hash }
}

$before = Get-MapState
"build_navigation: $leaf before = $($before.Bytes) bytes, SHA256 $($before.Hash.Substring(0,16))"

if ($ProveOnly) {
    "build_navigation: -ProveOnly, so the map is not touched. Booting to read the tile count."
}
else {
$iniOverride = "-ini:Engine:[/Script/NavigationSystem.NavigationSystemV1]:bWaitForAsyncLoadingBeforeBuildingNavigationAutomatically=False"
$resaveArgs = @(
    "`"$projectPath`"",
    "-run=ResavePackages",
    "-PACKAGE=$Map",
    "-BuildNavigationData",
    $iniOverride,
    "-unattended",
    "-nopause",
    "-nosplash"
)

"build_navigation: building..."
$proc = Start-Process -FilePath $editor -ArgumentList $resaveArgs -PassThru -Wait -NoNewWindow
"build_navigation: commandlet exit $($proc.ExitCode) (not the test - read the size and the boot log)"

$after = Get-MapState
$delta = $after.Bytes - $before.Bytes
"build_navigation: $leaf after  = $($after.Bytes) bytes, SHA256 $($after.Hash.Substring(0,16))"
"build_navigation: delta = $delta bytes"

if ($after.Hash -eq $before.Hash) {
    throw "build_navigation: the map is byte-identical, so nothing was built. Check the log for 'navigation build is locked'. If navigation was ALREADY built - run_editor_python.ps1 now rebuilds after every map save - this is a false failure and -ProveOnly is what you want."
}
}

# The boot log is the test. ALLKTestGameMode::ReportThreatReachability counts
# navigation data actors with valid non-empty bounds and prints whether the
# machine can reach the keeper.
$logDir = Join-Path $root "Saved\Logs"
New-Item -ItemType Directory -Force -Path $logDir | Out-Null
$bootLog = Join-Path $logDir "LLK-NavProof.log"
Remove-Item -LiteralPath $bootLog -Force -ErrorAction SilentlyContinue

$gameArgs = @("`"$projectPath`"", $leaf, "-game", "-windowed", "-resx=640",
              "-resy=360", "-nosplash", "-nopause", "-abslog=`"$bootLog`"")
"build_navigation: booting -game to read the tile count..."
$g = Start-Process -FilePath $game -ArgumentList $gameArgs -PassThru

$marker = $null
$deadline = (Get-Date).AddSeconds($BootTimeoutSeconds)
while ((Get-Date) -lt $deadline) {
    Start-Sleep -Milliseconds 1000
    if (Test-Path -LiteralPath $bootLog) {
        $text = Get-Content -LiteralPath $bootLog -Raw -ErrorAction SilentlyContinue
        if ($text -and ($text -match "can reach the keeper" -or
                        $text -match "navigation data actor\(s\)" -or
                        $text -match "THE NAVMESH HAS NO BUILT TILES")) {
            $marker = $true
            break
        }
    }
    if ($g.HasExited) { break }
}
if (-not $g.HasExited) { Stop-Process -Id $g.Id -Force -ErrorAction SilentlyContinue }

if (-not $marker) {
    "build_navigation: the game did not report on navigation within $BootTimeoutSeconds s. Log: $bootLog"
    exit 1
}

"build_navigation: what the running game says ---"
Select-String -LiteralPath $bootLog -Pattern "can reach the keeper|navigation data actor\(s\)|NO BUILT TILES|EMPTY BOUNDS|nav data .* covers|path query returned" |
    ForEach-Object { $_.Line.Trim() } | Select-Object -Unique

$bad = Select-String -LiteralPath $bootLog -Pattern "THE NAVMESH HAS NO BUILT TILES" -Quiet
if ($bad) {
    "build_navigation: FAILED - the map still has no built tiles."
    exit 1
}
"build_navigation: OK - navigation is built and the game can see it."
"build_navigation: commit $leaf now."
# The warning that stood here - "any later map-saving tool will destroy this
# again (X11)" - was true until 2026-12-09 and is not any more.
# run_editor_python.ps1 hashes every .umap around the script it runs and
# rebuilds navigation for any map that was saved, so the tiles survive an
# ordinary dressing run. This script still owns the boot proof, because it is
# the only thing here that reads the tile count out of a running game.
