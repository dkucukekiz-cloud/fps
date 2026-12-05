<#
.SYNOPSIS
    Verifies that a usable Unreal Engine installation exists and contains the tools and plugins
    the NightPatrol project needs.
.DESCRIPTION
    Read-only. Exits with 0 when everything is present, 1 otherwise.
.PARAMETER EngineVersion
    Required engine version (default 5.8).
.PARAMETER EngineRoot
    Optional explicit engine folder. Otherwise NP_ENGINE_ROOT or the default install path is used.
.EXAMPLE
    powershell -ExecutionPolicy Bypass -File .\Scripts\CheckUnrealInstallation.ps1
#>

#Requires -Version 5.1
[CmdletBinding()]
param(
    [string]$EngineVersion = '5.8',
    [string]$EngineRoot
)

. "$PSScriptRoot\Common\NPScriptCommon.ps1"

Initialize-NPLog -Name 'CheckUnrealInstallation' | Out-Null
Write-NPLog ("Checking Unreal Engine {0}" -f $EngineVersion) 'INFO'

$root = Get-NPEngineRoot -EngineRoot $EngineRoot -EngineVersion $EngineVersion
if (-not $root) {
    Write-NPLog ("Unreal Engine {0} bulunamadi. NP_ENGINE_ROOT degiskenini ayarlayin veya Epic Games Launcher ile kurun." -f $EngineVersion) 'ERROR'
    exit 1
}
Write-NPLog ("Engine root: {0}" -f $root) 'OK'

$versionFile = Join-Path $root 'Engine\Build\Build.version'
if (Test-Path $versionFile) {
    $buildInfo = Get-Content $versionFile -Raw | ConvertFrom-Json
    $foundVersion = "{0}.{1}.{2}" -f $buildInfo.MajorVersion, $buildInfo.MinorVersion, $buildInfo.PatchVersion
    Write-NPLog ("Engine version: {0}" -f $foundVersion) 'INFO'
    $expectedPrefix = ($EngineVersion -split '\.')[0] + '.' + ($EngineVersion -split '\.')[1]
    if (-not $foundVersion.StartsWith($expectedPrefix)) {
        Write-NPLog ("Beklenen surum {0}, bulunan {1}. NightPatrol.uproject dosyasi {0} bekliyor." -f $expectedPrefix, $foundVersion) 'ERROR'
        exit 1
    }
}
else {
    Write-NPLog 'Build.version okunamadi; surum dogrulanamadi.' 'WARN'
}

$requiredFiles = @(
    'Engine\Binaries\Win64\UnrealEditor.exe',
    'Engine\Binaries\Win64\UnrealEditor-Cmd.exe',
    'Engine\Build\BatchFiles\Build.bat',
    'Engine\Build\BatchFiles\RunUAT.bat',
    'Engine\Build\BatchFiles\GetDotnetPath.bat'
)
$missing = @()
foreach ($relative in $requiredFiles) {
    $path = Join-Path $root $relative
    if (Test-Path $path) {
        Write-NPLog ("OK  {0}" -f $relative) 'OK'
    }
    else {
        Write-NPLog ("EKSIK  {0}" -f $relative) 'ERROR'
        $missing += $relative
    }
}

$requiredPlugins = @(
    'Engine\Plugins\EnhancedInput\EnhancedInput.uplugin',
    'Engine\Plugins\PCG\PCG.uplugin',
    'Engine\Plugins\Animation\MotionWarping\MotionWarping.uplugin',
    'Engine\Plugins\Runtime\Metasound\Metasound.uplugin',
    'Engine\Plugins\Animation\ControlRig\ControlRig.uplugin',
    'Engine\Plugins\Animation\IKRig\IKRig.uplugin',
    'Engine\Plugins\Runtime\GeometryScripting\GeometryScripting.uplugin'
)
foreach ($relative in $requiredPlugins) {
    $path = Join-Path $root $relative
    if (Test-Path $path) {
        Write-NPLog ("OK  {0}" -f $relative) 'OK'
    }
    else {
        Write-NPLog ("EKSIK  {0}" -f $relative) 'ERROR'
        $missing += $relative
    }
}

if ($missing.Count -gt 0) {
    Write-NPLog ("{0} gerekli dosya eksik. Kurulum eksik veya bozuk olabilir; Epic Games Launcher ile onarim yapin." -f $missing.Count) 'ERROR'
    exit 1
}

Write-NPLog 'Unreal Engine kurulumu eksiksiz.' 'OK'
exit 0
