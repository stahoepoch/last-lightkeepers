# engine_root.ps1 — the one place that knows which Unreal install the tools use.
#
# Dot-source this; do not run it. It defines Resolve-LLKEngineRoot and nothing else.
#
# Why this exists
# ---------------
# Until 2026-12-11 nine tools in this folder each carried their own default:
#
#     [string]$EngineRoot = "C:\Program Files\Epic Games\UE_5.8"
#
# Nine copies of one fact. An engine upgrade had to edit all nine together, and
# the failure mode of missing one is bad in a specific way: the tool that still
# points at the old engine does not complain. It finds a real UnrealEditor-Cmd.exe
# at a real path and runs the project against the wrong engine version. Half the
# toolchain on 5.9 and half on 5.8 produces asset and build errors that look like
# content problems, not configuration problems.
#
# The project already records its engine in one authoritative place, the one
# Unreal itself reads: "EngineAssociation" in LastLightkeepers.uproject. So that
# is what this reads. After an upgrade, changing the .uproject moves every tool.
#
# Resolution order, first hit wins:
#   1. -EngineRoot passed on the command line. An explicit argument always wins,
#      so a one-off run against another engine needs no file edits.
#   2. $env:LLK_ENGINE_ROOT. For a machine whose install is somewhere unusual.
#   3. The .uproject's EngineAssociation, looked up in the Epic launcher manifest
#      (LauncherInstalled.dat) to get the real install location, which is not
#      always under C:\Program Files.
#   4. The conventional path for that version, as a last resort.
#
# It never guesses past that. If nothing resolves to a directory holding
# Engine\Binaries\Win64, it throws and lists every path it tried. A wrong engine
# that runs is worse than no engine that stops, which is the lesson X11 taught:
# a tool that silently does the wrong thing and exits 0 costs weeks.

# Deliberately no Set-StrictMode here. This file is dot-sourced, so a strict
# mode set in it would apply to the CALLER's scope and change how nine existing
# tools treat undeclared variables and missing properties. A shared helper must
# not alter the behaviour of the scripts that include it.

$script:LauncherManifest = Join-Path $env:ProgramData 'Epic\UnrealEngineLauncher\LauncherInstalled.dat'

function Get-LLKEngineAssociation {
    <#
        Reads EngineAssociation out of the .uproject. Returns the version string
        ("5.8", "5.9"), or $null if the file is unreadable or the key is absent
        or is a source-build GUID rather than a version.
    #>
    param([Parameter(Mandatory)][string]$ProjectPath)

    if (-not (Test-Path -LiteralPath $ProjectPath)) { return $null }
    try {
        $uproject = Get-Content -LiteralPath $ProjectPath -Raw | ConvertFrom-Json
    } catch {
        Write-Warning "engine_root: could not parse $ProjectPath as JSON: $($_.Exception.Message)"
        return $null
    }
    if (-not $uproject.PSObject.Properties.Name.Contains('EngineAssociation')) { return $null }

    $assoc = $uproject.EngineAssociation
    if ([string]::IsNullOrWhiteSpace($assoc)) { return $null }

    # A source build writes a GUID in braces here instead of a version. We cannot
    # turn that into an install path, so say so rather than build a nonsense path.
    if ($assoc -match '^\{') {
        Write-Warning "engine_root: $ProjectPath names a source build ($assoc), not a version. Pass -EngineRoot or set LLK_ENGINE_ROOT."
        return $null
    }
    return $assoc
}

function Get-LLKInstalledEngineRoot {
    <#
        Looks a version up in the Epic launcher manifest and returns its real
        install location. The manifest is the only record of an install on a
        drive other than C:. Returns $null when the manifest is missing or has
        no entry for that version.
    #>
    param([Parameter(Mandatory)][string]$Version)

    if (-not (Test-Path -LiteralPath $script:LauncherManifest)) { return $null }
    try {
        $manifest = Get-Content -LiteralPath $script:LauncherManifest -Raw | ConvertFrom-Json
    } catch {
        return $null
    }
    if (-not $manifest.PSObject.Properties.Name.Contains('InstallationList')) { return $null }

    # Match on ArtifactId, which is "UE_5.8" for the engine itself. The same
    # InstallLocation also appears under artifacts like FabPlugin_5.8 and
    # QuixelBridge_5.8, so matching on InstallLocation or AppName alone would
    # pick up a plugin entry and be right only by accident.
    foreach ($entry in $manifest.InstallationList) {
        if ($entry.ArtifactId -eq "UE_$Version") { return $entry.InstallLocation }
    }
    return $null
}

function Test-LLKEngineRoot {
    <# True when the path looks like a real Unreal install, not just a directory. #>
    param([string]$Path)
    if ([string]::IsNullOrWhiteSpace($Path)) { return $false }
    return (Test-Path -LiteralPath (Join-Path $Path 'Engine\Binaries\Win64'))
}

function Resolve-LLKEngineRoot {
    <#
        Returns the engine root the tools should use, or throws with every path
        it tried. See the resolution order in this file's header comment.

        -Requested  whatever the caller's -EngineRoot parameter holds; empty is fine
        -ProjectPath  the .uproject; defaults to the one beside this Tools folder
        -Quiet  suppress the one-line note saying where the engine came from
    #>
    param(
        [string]$Requested,
        [string]$ProjectPath,
        [switch]$Quiet
    )

    if ([string]::IsNullOrWhiteSpace($ProjectPath)) {
        $ProjectPath = Join-Path (Split-Path -Parent $PSScriptRoot) 'LastLightkeepers.uproject'
    }

    $tried = [System.Collections.Generic.List[string]]::new()

    if (-not [string]::IsNullOrWhiteSpace($Requested)) {
        if (Test-LLKEngineRoot $Requested) {
            if (-not $Quiet) { Write-Host "engine: $Requested (passed on the command line)" }
            return $Requested
        }
        # An explicit argument that does not exist is a typo, not a cue to go
        # looking elsewhere. Silently substituting another engine here would
        # ignore what the caller actually asked for.
        throw "engine_root: -EngineRoot '$Requested' has no Engine\Binaries\Win64. Check the path."
    }

    if (-not [string]::IsNullOrWhiteSpace($env:LLK_ENGINE_ROOT)) {
        if (Test-LLKEngineRoot $env:LLK_ENGINE_ROOT) {
            if (-not $Quiet) { Write-Host "engine: $env:LLK_ENGINE_ROOT (LLK_ENGINE_ROOT)" }
            return $env:LLK_ENGINE_ROOT
        }
        $tried.Add("$env:LLK_ENGINE_ROOT (LLK_ENGINE_ROOT, no Engine\Binaries\Win64)")
    }

    $version = Get-LLKEngineAssociation -ProjectPath $ProjectPath
    if (-not [string]::IsNullOrWhiteSpace($version)) {
        $installed = Get-LLKInstalledEngineRoot -Version $version
        if (-not [string]::IsNullOrWhiteSpace($installed)) {
            if (Test-LLKEngineRoot $installed) {
                if (-not $Quiet) { Write-Host "engine: $installed (UE $version, from the launcher manifest)" }
                return $installed
            }
            $tried.Add("$installed (launcher manifest for UE $version, no Engine\Binaries\Win64)")
        } else {
            $tried.Add("launcher manifest has no UE_$version entry")
        }

        $conventional = Join-Path ${env:ProgramFiles} "Epic Games\UE_$version"
        if (Test-LLKEngineRoot $conventional) {
            if (-not $Quiet) { Write-Host "engine: $conventional (UE $version, conventional path)" }
            return $conventional
        }
        $tried.Add("$conventional (conventional path for UE $version)")
    } else {
        $tried.Add("$ProjectPath gave no usable EngineAssociation")
    }

    $detail = if ($tried.Count) { "`n  - " + ($tried -join "`n  - ") } else { ' nothing' }
    throw @"
engine_root: could not find the Unreal engine for this project. Tried:$detail

The project asks for UE '$version' (EngineAssociation in LastLightkeepers.uproject).
Either install that version, or run with -EngineRoot "<path>", or set LLK_ENGINE_ROOT.
"@
}
