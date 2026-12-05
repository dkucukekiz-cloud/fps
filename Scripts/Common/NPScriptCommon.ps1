<#
.SYNOPSIS
    Shared helpers for the NightPatrol PowerShell scripts.
.DESCRIPTION
    Dot-source this file from the other scripts:
        . "$PSScriptRoot\Common\NPScriptCommon.ps1"
    Requires Windows PowerShell 5.1 or PowerShell 7 on Windows.
#>

Set-StrictMode -Version Latest

$script:NPRepoRoot = $null
$script:NPLogFile = $null

function Get-NPRepoRoot {
    if ($null -eq $script:NPRepoRoot) {
        $script:NPRepoRoot = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
    }
    return $script:NPRepoRoot
}

function Initialize-NPLog {
    param([Parameter(Mandatory = $true)][string]$Name)

    $logDir = Join-Path (Get-NPRepoRoot) 'Logs'
    if (-not (Test-Path $logDir)) {
        New-Item -ItemType Directory -Path $logDir -Force | Out-Null
    }
    $script:NPLogFile = Join-Path $logDir ("{0}_{1}.log" -f $Name, (Get-Date -Format 'yyyyMMdd_HHmmss'))
    Set-Content -Path $script:NPLogFile -Value ("NightPatrol log started {0}" -f (Get-Date -Format 'o'))
    return $script:NPLogFile
}

function Write-NPLog {
    param(
        [Parameter(Mandatory = $true)][string]$Message,
        [ValidateSet('INFO', 'WARN', 'ERROR', 'OK')][string]$Level = 'INFO'
    )

    $line = "{0} [{1}] {2}" -f (Get-Date -Format 'HH:mm:ss'), $Level, $Message
    switch ($Level) {
        'ERROR' { Write-Host $line -ForegroundColor Red }
        'WARN'  { Write-Host $line -ForegroundColor Yellow }
        'OK'    { Write-Host $line -ForegroundColor Green }
        default { Write-Host $line }
    }
    if ($script:NPLogFile) {
        Add-Content -Path $script:NPLogFile -Value $line
    }
}

function Test-NPAdministrator {
    $identity = [Security.Principal.WindowsIdentity]::GetCurrent()
    $principal = New-Object Security.Principal.WindowsPrincipal($identity)
    return $principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
}

<#
.SYNOPSIS
    Asks the user before a destructive or overwriting action. Use -Force to skip the question
    (for unattended runs the caller must pass -Force explicitly).
#>
function Confirm-NPAction {
    param(
        [Parameter(Mandatory = $true)][string]$Message,
        [switch]$Force
    )

    if ($Force) {
        Write-NPLog ("Confirmed without prompt (-Force): {0}" -f $Message) 'WARN'
        return
    }
    $answer = Read-Host ("{0} [y/N]" -f $Message)
    if ($answer -notmatch '^[Yy]') {
        throw 'Cancelled by the user.'
    }
}

<#
.SYNOPSIS
    Finds the Unreal Engine installation folder.
.DESCRIPTION
    Lookup order: -EngineRoot parameter, NP_ENGINE_ROOT environment variable, the default Epic Games
    Launcher path for the requested version, then the Epic Games registry keys.
    Returns $null when no valid installation is found.
#>
function Get-NPEngineRoot {
    param(
        [string]$EngineRoot,
        [string]$EngineVersion = '5.8'
    )

    $editorRelativePath = 'Engine\Binaries\Win64\UnrealEditor.exe'
    $candidates = @()
    if ($EngineRoot) { $candidates += $EngineRoot }
    if ($env:NP_ENGINE_ROOT) { $candidates += $env:NP_ENGINE_ROOT }
    $candidates += ("C:\Program Files\Epic Games\UE_{0}" -f $EngineVersion)

    foreach ($candidate in $candidates) {
        if ($candidate -and (Test-Path (Join-Path $candidate $editorRelativePath))) {
            return (Resolve-Path $candidate).Path
        }
    }

    foreach ($hive in @('HKCU:\Software\Epic Games\Unreal Engine', 'HKLM:\SOFTWARE\Epic Games\Unreal Engine')) {
        try {
            $key = Join-Path $hive $EngineVersion
            if (Test-Path $key) {
                $installed = (Get-ItemProperty -Path $key -Name 'InstalledDirectory' -ErrorAction Stop).InstalledDirectory
                if ($installed -and (Test-Path (Join-Path $installed $editorRelativePath))) {
                    return $installed
                }
            }
        }
        catch {
            # key or value missing: try the next location
        }
    }
    return $null
}

<#
.SYNOPSIS
    Runs a program, waits for it, logs its output and throws when the exit code is not zero.
.PARAMETER ArgumentString
    Raw command line arguments. Quote paths and values that contain spaces.
#>
function Invoke-NPChecked {
    param(
        [Parameter(Mandatory = $true)][string]$FilePath,
        [string]$ArgumentString = '',
        [Parameter(Mandatory = $true)][string]$What
    )

    if (-not (Test-Path $FilePath)) {
        throw ("{0}: program not found: {1}" -f $What, $FilePath)
    }

    $stdoutFile = [System.IO.Path]::GetTempFileName()
    $stderrFile = [System.IO.Path]::GetTempFileName()
    try {
        Write-NPLog ("Running: {0} {1}" -f $FilePath, $ArgumentString) 'INFO'
        $process = Start-Process -FilePath $FilePath -ArgumentList $ArgumentString -Wait -PassThru -NoNewWindow `
            -RedirectStandardOutput $stdoutFile -RedirectStandardError $stderrFile

        if (Test-Path $stdoutFile) {
            Get-Content $stdoutFile | ForEach-Object { Write-NPLog ([string]$_) 'INFO' }
        }
        if (Test-Path $stderrFile) {
            Get-Content $stderrFile | ForEach-Object { Write-NPLog ([string]$_) 'WARN' }
        }

        $exitCode = $process.ExitCode
    }
    finally {
        Remove-Item $stdoutFile -ErrorAction SilentlyContinue
        Remove-Item $stderrFile -ErrorAction SilentlyContinue
    }

    if ($exitCode -ne 0) {
        throw ("{0} failed with exit code {1}" -f $What, $exitCode)
    }
    Write-NPLog ("{0} succeeded." -f $What) 'OK'
}

<#
.SYNOPSIS
    Returns a list of objects with the given properties and an access classification.
#>
function New-NPCheck {
    param(
        [Parameter(Mandatory = $true)][string]$Item,
        [Parameter(Mandatory = $true)][string]$Detail,
        [Parameter(Mandatory = $true)]
        [ValidateSet('ERISIM VAR', 'ERISIM SINIRLI', 'ERISIM YOK', 'KULLANICI IZNI GEREKLI', 'TEST EDILMEDI')]
        [string]$Status
    )

    return [PSCustomObject]@{
        Item   = $Item
        Detail = $Detail
        Status = $Status
    }
}
