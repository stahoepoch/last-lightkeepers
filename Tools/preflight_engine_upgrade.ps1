[CmdletBinding()]
param(
    # The engine to inspect. Required, and deliberately NOT defaulted through
    # engine_root.ps1: the whole point is to look at an engine the project is
    # not yet associated with.
    [Parameter(Mandatory = $true)][string]$CandidateEngine,
    [string]$Project = ""
)

$ErrorActionPreference = "Stop"

# Inspect an Unreal install the project has NOT been opened with yet, and report
# everything that would break, BEFORE anything is opened or resaved.
#
# Why this runs first
# -------------------
# Opening a .uproject with a newer engine is not a read. The editor resaves
# assets on load and the launcher offers to convert the project in place. In this
# repository that is expensive and hard to undo: 406 LFS-tracked files and
# 837 .uasset/.umap, and every resave writes a NEW LFS object, which LFS history
# does not give back without a rewrite. So the first open has to be a decision,
# not an accident, and it should happen already knowing what will fail.
#
# Everything here is a read of the candidate engine's own files. It opens no
# project, compiles nothing, and writes nothing but its own output.
#
# What it checks, and why each one is here
# ----------------------------------------
# 1. The engine is really there and complete (the three entry points the tools
#    use: UnrealEditor-Cmd.exe, Build.bat, RunUAT.bat).
#
# 2. Every plugin LastLightkeepers.uproject enables still resolves BY NAME in
#    the candidate. Unreal resolves plugins by name, not path, so a plugin that
#    merely moved folders is fine and a plugin that was RENAMED is not: the
#    editor then shows a "missing modules / plugin not found" prompt on first
#    open. Four of this project's seven enabled plugins live under
#    Engine/Plugins/Experimental, which carries no compatibility promise between
#    versions. ModelContextProtocol is the MCP bridge documented in
#    docs/UNREAL-MCP-BRIDGE.md, and an engine release that ships an assistant
#    feature is exactly when an experimental protocol plugin gets absorbed,
#    renamed, or gated differently.
#
# 3. bWaitForAsyncLoadingBeforeBuildingNavigationAutomatically still exists and
#    is still config-backed. The X11 navmesh fix in run_editor_python.ps1
#    overrides it on the command line with -ini:Engine:[...]. If that property is
#    renamed or stops being config-exposed, the override silently does nothing,
#    the resave commandlet keeps ENavigationBuildLock::AsyncLoadLock, the
#    navigation build refuses, AND THE COMMANDLET STILL EXITS 0. That is the
#    worst failure shape this project has: every map-saving tool would quietly go
#    back to destroying the navmesh with no error anywhere. See
#    docs/FINDINGS-THE-OPENING-HAS-NO-NAVMESH.md.
#
# 4. The ResavePackages commandlet still accepts -BuildNavigationData, which is
#    the other half of the same fix.
#
# Exit codes: 0 all clear, 1 something would break, 2 the engine is not usable.

function Write-Check {
    param([string]$Status, [string]$Name, [string]$Detail)
    $colour = switch ($Status) { 'OK' { 'Green' } 'WARN' { 'Yellow' } default { 'Red' } }
    Write-Host ("  [{0,-4}] {1}" -f $Status, $Name) -ForegroundColor $colour
    if ($Detail) { Write-Host "         $Detail" }
}

if ([string]::IsNullOrWhiteSpace($Project)) {
    $Project = Join-Path (Split-Path -Parent $PSScriptRoot) 'LastLightkeepers.uproject'
}
if (-not (Test-Path -LiteralPath $Project)) { throw "Project not found: $Project" }

Write-Host ""
Write-Host "Pre-flight: $CandidateEngine" -ForegroundColor Cyan
Write-Host "Project:    $Project"
Write-Host ""

$problems = [System.Collections.Generic.List[string]]::new()
$warnings = [System.Collections.Generic.List[string]]::new()

# ---------------------------------------------------------------- 1. the engine
Write-Host "Engine install" -ForegroundColor Cyan

if (-not (Test-Path -LiteralPath $CandidateEngine)) {
    Write-Check 'FAIL' 'engine directory' "does not exist: $CandidateEngine"
    Write-Host ""
    Write-Host "Nothing else can be checked. Install the engine first." -ForegroundColor Red
    exit 2
}

$entryPoints = @{
    'UnrealEditor-Cmd.exe' = 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
    'Build.bat'            = 'Engine\Build\BatchFiles\Build.bat'
    'RunUAT.bat'           = 'Engine\Build\BatchFiles\RunUAT.bat'
}
foreach ($name in $entryPoints.Keys | Sort-Object) {
    $full = Join-Path $CandidateEngine $entryPoints[$name]
    if (Test-Path -LiteralPath $full) {
        Write-Check 'OK' $name ''
    } else {
        Write-Check 'FAIL' $name "missing: $full"
        $problems.Add("$name is missing from the candidate engine")
    }
}

$versionFile = Join-Path $CandidateEngine 'Engine\Build\Build.version'
$engineVersion = $null
if (Test-Path -LiteralPath $versionFile) {
    try {
        $v = Get-Content -LiteralPath $versionFile -Raw | ConvertFrom-Json
        $engineVersion = "$($v.MajorVersion).$($v.MinorVersion).$($v.PatchVersion)"
        Write-Check 'OK' 'engine version' "$engineVersion (branch $($v.BranchName))"
    } catch {
        Write-Check 'WARN' 'engine version' "Build.version did not parse"
    }
} else {
    Write-Check 'WARN' 'engine version' "no Engine\Build\Build.version"
}

if ($problems.Count) {
    Write-Host ""
    Write-Host "The candidate engine is incomplete. Stopping." -ForegroundColor Red
    exit 2
}

# --------------------------------------------------------------- 2. the plugins
Write-Host ""
Write-Host "Plugins enabled by the project" -ForegroundColor Cyan

$uproject = Get-Content -LiteralPath $Project -Raw | ConvertFrom-Json
$enabled = @($uproject.Plugins | Where-Object { $_.Enabled })

$candidatePlugins = @{}
$pluginRoot = Join-Path $CandidateEngine 'Engine\Plugins'
if (Test-Path -LiteralPath $pluginRoot) {
    foreach ($up in Get-ChildItem -LiteralPath $pluginRoot -Filter *.uplugin -Recurse -File) {
        # Resolution is by plugin NAME, which is the .uplugin's base name.
        $candidatePlugins[$up.BaseName] = $up.FullName
    }
}
Write-Host "  ($($candidatePlugins.Count) plugins found in the candidate engine)"
Write-Host ""

foreach ($plugin in $enabled) {
    $name = $plugin.Name
    if ($candidatePlugins.ContainsKey($name)) {
        $path = $candidatePlugins[$name]
        $relative = $path.Substring($pluginRoot.Length).TrimStart('\')
        if ($relative -like 'Experimental\*') {
            Write-Check 'OK' $name "Experimental: $relative"
            $warnings.Add("$name is an Experimental plugin in $engineVersion; experimental plugins can change behaviour between releases without notice")
        } else {
            Write-Check 'OK' $name $relative
        }
    } else {
        Write-Check 'FAIL' $name "NOT FOUND by that name in the candidate engine"
        $problems.Add("Plugin '$name' does not exist in the candidate engine. Unreal resolves plugins by name, so the editor will prompt about missing plugins on first open. Find what it was renamed to, or disable it in LastLightkeepers.uproject, BEFORE opening the project.")
    }
}

# ------------------------------------------------- 3 & 4. what the X11 fix needs
Write-Host ""
Write-Host "What the X11 navmesh fix depends on" -ForegroundColor Cyan

$navHeader = Join-Path $CandidateEngine 'Engine\Source\Runtime\NavigationSystem\Public\NavigationSystem.h'
$navProperty = 'bWaitForAsyncLoadingBeforeBuildingNavigationAutomatically'

if (Test-Path -LiteralPath $navHeader) {
    $navLines = Select-String -LiteralPath $navHeader -Pattern $navProperty -SimpleMatch
    if ($navLines) {
        Write-Check 'OK' "$navProperty exists" "$($navHeader | Split-Path -Leaf):$($navLines[0].LineNumber)"

        # The -ini: override only works if the property is config-backed. Look for
        # a UPROPERTY(config...) within a few lines above the declaration.
        $all = Get-Content -LiteralPath $navHeader
        $declLine = $navLines[0].LineNumber - 1
        $from = [Math]::Max(0, $declLine - 6)
        $context = $all[$from..$declLine] -join "`n"
        if ($context -match 'UPROPERTY\s*\([^)]*config') {
            Write-Check 'OK' 'it is still config-backed' 'the -ini: override on the resave commandlet will still apply'
        } else {
            Write-Check 'WARN' 'config-backed could not be confirmed' 'no UPROPERTY(config...) found in the 6 lines above the declaration'
            $warnings.Add("Could not confirm $navProperty is still config-backed. If it is not, the -ini: override in run_editor_python.ps1 silently does nothing and the navigation build refuses while still exiting 0. Re-prove X11 by byte delta before trusting any map-saving tool.")
        }
    } else {
        Write-Check 'FAIL' "$navProperty is gone" 'the -ini: override in run_editor_python.ps1 will silently do nothing'
        $problems.Add("$navProperty no longer exists in NavigationSystem.h. The X11 fix in run_editor_python.ps1 depends on overriding it. Until this is re-solved, EVERY map-saving tool will destroy the navmesh again and exit 0 while doing it. Find the new property name or the new way to lift ENavigationBuildLock::AsyncLoadLock in a commandlet.")
    }
} else {
    Write-Check 'WARN' 'NavigationSystem.h not found' "installed engines ship source headers; check $navHeader"
    $warnings.Add("NavigationSystem.h was not found in the candidate engine, so the X11 dependency could not be checked by reading. Prove it by byte delta instead.")
}

# An installed (non-source) engine ships headers and only some .cpp files, so
# there is no ResavePackagesCommandlet.cpp to read. In 5.8 the switch is declared
# in the commandlet headers and handled in ContentCommandlets.cpp. Check all
# three rather than one guessed path: the question is only whether the engine
# still knows the switch at all, and any of these mentioning it answers that.
$resaveSources = @(
    'Engine\Source\Editor\UnrealEd\Classes\Commandlets\ResavePackagesCommandlet.h'
    'Engine\Source\Editor\UnrealEd\Classes\Commandlets\BaseIteratePackagesCommandlet.h'
    'Engine\Source\Editor\UnrealEd\Private\Commandlets\ContentCommandlets.cpp'
) | ForEach-Object { Join-Path $CandidateEngine $_ } | Where-Object { Test-Path -LiteralPath $_ }

if ($resaveSources.Count -eq 0) {
    Write-Check 'WARN' 'resave commandlet sources not found' 'could not confirm -BuildNavigationData by reading; prove it by byte delta'
    $warnings.Add("None of the known resave commandlet sources were present, so -BuildNavigationData could not be confirmed by reading. Prove the rebuild by byte delta instead (see the runbook).")
} else {
    $found = $resaveSources | Where-Object {
        Select-String -LiteralPath $_ -Pattern 'BuildNavigationData' -SimpleMatch -Quiet
    }
    if ($found) {
        Write-Check 'OK' '-BuildNavigationData still accepted' (($found | Split-Path -Leaf) -join ', ')
    } else {
        Write-Check 'FAIL' '-BuildNavigationData is gone' 'the rebuild half of the X11 fix will do nothing'
        $problems.Add("The resave commandlet sources no longer mention BuildNavigationData. run_editor_python.ps1 passes -BuildNavigationData to rebuild navigation after a map save, and an unrecognised commandlet switch is ignored silently rather than refused.")
    }
}

# ------------------------------------------------------------------- the verdict
Write-Host ""
Write-Host ("=" * 70)
if ($warnings.Count) {
    Write-Host ""
    Write-Host "Worth knowing ($($warnings.Count)):" -ForegroundColor Yellow
    foreach ($w in $warnings) { Write-Host "  - $w" }
}
if ($problems.Count) {
    Write-Host ""
    Write-Host "Would break ($($problems.Count)):" -ForegroundColor Red
    foreach ($p in $problems) { Write-Host "  - $p" }
    Write-Host ""
    Write-Host "DO NOT open the project with this engine yet." -ForegroundColor Red
    Write-Host "Fix the above first; the first open resaves content and is expensive to undo."
    exit 1
}

Write-Host ""
Write-Host "Clear to proceed with the migration in docs/MIGRATION-5.9.md." -ForegroundColor Green
Write-Host "Nothing here proves the C++ compiles or that the navmesh survives;"
Write-Host "those are build and byte-delta steps in the runbook, not file reads."
exit 0
