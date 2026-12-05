<#
.SYNOPSIS
    Audits the Windows development PC for the NightPatrol project and prints an access report.
.DESCRIPTION
    Read-only: this script never installs, changes or deletes anything.
    It checks the operating system, hardware, Visual Studio C++ toolset, Epic Games Launcher,
    Unreal Engine installations, Git and Git LFS, and compares the hardware with the official
    Unreal Engine 5.8 requirements (https://dev.epicgames.com/documentation/unreal-engine/hardware-and-software-specifications-for-unreal-engine).
.PARAMETER EngineVersion
    Unreal Engine version the project needs (default 5.8).
.PARAMETER EngineRoot
    Optional explicit engine folder.
.EXAMPLE
    powershell -ExecutionPolicy Bypass -File .\Scripts\SetupEnvironment.ps1
.OUTPUTS
    Exit code 0 = ready to build, 1 = something required is missing. The log is in Logs\.
#>

#Requires -Version 5.1
[CmdletBinding()]
param(
    [string]$EngineVersion = '5.8',
    [string]$EngineRoot
)

. "$PSScriptRoot\Common\NPScriptCommon.ps1"

$logFile = Initialize-NPLog -Name 'SetupEnvironment'
Write-NPLog "NightPatrol environment audit" 'INFO'
Write-NPLog ("Log file: {0}" -f $logFile) 'INFO'

$checks = @()
$missing = @()

# ---- Operating system ------------------------------------------------------------------------
$os = Get-CimInstance Win32_OperatingSystem
$osName = "{0} ({1}, {2})" -f $os.Caption, $os.Version, $os.OSArchitecture
$isWindows10OrLater = [version]$os.Version -ge [version]'10.0'
$checks += New-NPCheck -Item 'Isletim sistemi' -Detail $osName -Status $(if ($isWindows10OrLater) { 'ERISIM VAR' } else { 'ERISIM YOK' })
if (-not $isWindows10OrLater) { $missing += 'Windows 10/11 64-bit' }

$isAdmin = Test-NPAdministrator
$checks += New-NPCheck -Item 'Yonetici yetkisi' -Detail $(if ($isAdmin) { 'Yonetici' } else { 'Normal kullanici' }) -Status 'ERISIM VAR'

# ---- Hardware --------------------------------------------------------------------------------
$cpu = Get-CimInstance Win32_Processor | Select-Object -First 1
$cpuText = "{0} ({1} cekirdek / {2} is parcacigi)" -f $cpu.Name, $cpu.NumberOfCores, $cpu.NumberOfLogicalProcessors
$cpuOk = $cpu.NumberOfCores -ge 4
$checks += New-NPCheck -Item 'CPU' -Detail $cpuText -Status $(if ($cpuOk) { 'ERISIM VAR' } else { 'ERISIM SINIRLI' })
if (-not $cpuOk) { $missing += 'En az 4 cekirdekli CPU' }

$totalRamGb = [math]::Round((Get-CimInstance Win32_ComputerSystem).TotalPhysicalMemory / 1GB, 1)
$ramOk = $totalRamGb -ge 32
$checks += New-NPCheck -Item 'RAM' -Detail ("{0} GB" -f $totalRamGb) -Status $(if ($ramOk) { 'ERISIM VAR' } elseif ($totalRamGb -ge 16) { 'ERISIM SINIRLI' } else { 'ERISIM YOK' })
if (-not $ramOk) { $missing += '32 GB RAM (Epic onerisi)' }

$gpu = Get-CimInstance Win32_VideoController | Select-Object -First 1
$gpuName = if ($gpu) { $gpu.Name } else { 'Algilanamadi' }
$gpuDriver = if ($gpu) { $gpu.DriverVersion } else { '-' }

# VRAM: nvidia-smi is exact for NVIDIA cards; the registry value works for most others.
$vramGb = $null
$vramSource = 'bilinmiyor'
$nvidiaSmi = Get-Command nvidia-smi -ErrorAction SilentlyContinue
if ($nvidiaSmi) {
    try {
        $vramMb = & $nvidiaSmi.Source --query-gpu=memory.total --format=csv,noheader,nounits 2>$null | Select-Object -First 1
        if ($vramMb -as [int]) {
            $vramGb = [math]::Round([int]$vramMb / 1024, 1)
            $vramSource = 'nvidia-smi'
        }
    }
    catch { }
}
if ($null -eq $vramGb) {
    try {
        $classKey = 'HKLM:\SYSTEM\CurrentControlSet\Control\Class\{4d36e968-e325-11ce-bfc1-08002be10318}'
        Get-ChildItem $classKey -ErrorAction SilentlyContinue | ForEach-Object {
            $props = Get-ItemProperty $_.PSPath -ErrorAction SilentlyContinue
            if ($props -and $props.'HardwareInformation.qwMemorySize' -and $null -eq $vramGb) {
                $vramGb = [math]::Round([double]$props.'HardwareInformation.qwMemorySize' / 1GB, 1)
                $vramSource = 'registry'
            }
        }
    }
    catch { }
}
if ($null -eq $vramGb -and $gpu -and $gpu.AdapterRAM) {
    $vramGb = [math]::Round([double]$gpu.AdapterRAM / 1GB, 1)
    $vramSource = 'Win32_VideoController (4 GB ustu kartlarda hatali olabilir)'
}

$gpuText = "{0} | surucu {1} | VRAM {2} GB ({3})" -f $gpuName, $gpuDriver, $(if ($null -eq $vramGb) { '?' } else { $vramGb }), $vramSource
$gpuOk = ($null -ne $vramGb) -and ($vramGb -ge 8)
$checks += New-NPCheck -Item 'GPU / VRAM' -Detail $gpuText -Status $(if ($gpuOk) { 'ERISIM VAR' } elseif ($null -eq $vramGb) { 'TEST EDILMEDI' } else { 'ERISIM SINIRLI' })
if (-not $gpuOk) { $missing += 'DirectX 12 destekli, en az 8 GB VRAM li ekran karti' }

$systemDrive = Get-PSDrive -Name ($env:SystemDrive.TrimEnd(':'))
$freeGb = [math]::Round($systemDrive.Free / 1GB, 1)
$diskOk = $freeGb -ge 100
$checks += New-NPCheck -Item 'Bos disk alani' -Detail ("{0}: {1} GB bos" -f $env:SystemDrive, $freeGb) -Status $(if ($diskOk) { 'ERISIM VAR' } else { 'ERISIM SINIRLI' })
if (-not $diskOk) { $missing += 'Motor + proje + paketleme icin en az 100 GB bos alan' }

try {
    $dxVersion = (Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\DirectX' -Name Version -ErrorAction Stop).Version
    $dxMinor = ([version]$dxVersion).Minor
    $dxName = switch ($dxMinor) { 12 { 'DirectX 12' } 11 { 'DirectX 11' } 10 { 'DirectX 10' } 9 { 'DirectX 9' } default { "DirectX ($dxVersion)" } }
    $checks += New-NPCheck -Item 'DirectX' -Detail ("{0} (kayit: {1})" -f $dxName, $dxVersion) -Status $(if ($dxMinor -ge 12) { 'ERISIM VAR' } else { 'ERISIM SINIRLI' })
    if ($dxMinor -lt 12) { $missing += 'DirectX 12 (Nanite, Lumen, Virtual Shadow Maps icin gerekli)' }
}
catch {
    $checks += New-NPCheck -Item 'DirectX' -Detail 'Kayit defterinden okunamadi' -Status 'TEST EDILMEDI'
}

# ---- Visual Studio / MSVC --------------------------------------------------------------------
$vsWhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$vsFound = $false
$vsDetail = 'Bulunamadi'
if (Test-Path $vsWhere) {
    $vsInstances = & $vsWhere -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -format json 2>$null | ConvertFrom-Json
    if ($vsInstances -and $vsInstances.Count -gt 0) {
        $vsFound = $true
        $vsDetail = ($vsInstances | ForEach-Object { "{0} {1} ({2})" -f $_.displayName, $_.installationVersion, $_.installationPath }) -join '; '
    }
}
$checks += New-NPCheck -Item 'Visual Studio + MSVC' -Detail $vsDetail -Status $(if ($vsFound) { 'ERISIM VAR' } else { 'ERISIM YOK' })
if (-not $vsFound) { $missing += 'Visual Studio 2022 + "Desktop development with C++" bilesenleri' }

# ---- Epic Games Launcher ---------------------------------------------------------------------
$launcherPaths = @(
    (Join-Path ${env:ProgramFiles(x86)} 'Epic Games\Launcher\Portal\Binaries\Win64\EpicGamesLauncher.exe'),
    (Join-Path $env:ProgramFiles 'Epic Games\Launcher\Portal\Binaries\Win64\EpicGamesLauncher.exe')
)
$launcherPath = $launcherPaths | Where-Object { Test-Path $_ } | Select-Object -First 1
$checks += New-NPCheck -Item 'Epic Games Launcher' -Detail $(if ($launcherPath) { $launcherPath } else { 'Bulunamadi' }) -Status $(if ($launcherPath) { 'ERISIM VAR' } else { 'KULLANICI IZNI GEREKLI' })
if (-not $launcherPath) { $missing += 'Epic Games Launcher (kurulum ve Epic hesabi ile giris kullanici tarafindan yapilir)' }

# ---- Unreal Engine ---------------------------------------------------------------------------
$resolvedEngine = Get-NPEngineRoot -EngineRoot $EngineRoot -EngineVersion $EngineVersion
if ($resolvedEngine) {
    $versionFile = Join-Path $resolvedEngine 'Engine\Build\Build.version'
    $engineVersionText = 'bilinmiyor'
    if (Test-Path $versionFile) {
        $buildInfo = Get-Content $versionFile -Raw | ConvertFrom-Json
        $engineVersionText = "{0}.{1}.{2}" -f $buildInfo.MajorVersion, $buildInfo.MinorVersion, $buildInfo.PatchVersion
    }
    $checks += New-NPCheck -Item ("Unreal Engine {0}" -f $EngineVersion) -Detail ("{0} (surum {1})" -f $resolvedEngine, $engineVersionText) -Status 'ERISIM VAR'
}
else {
    $checks += New-NPCheck -Item ("Unreal Engine {0}" -f $EngineVersion) -Detail 'Bulunamadi' -Status 'KULLANICI IZNI GEREKLI'
    $missing += ("Unreal Engine {0} (Epic Games Launcher > Library > Engine Versions)" -f $EngineVersion)
}

# ---- Git -------------------------------------------------------------------------------------
$git = Get-Command git -ErrorAction SilentlyContinue
$checks += New-NPCheck -Item 'Git' -Detail $(if ($git) { (& git --version) } else { 'Bulunamadi' }) -Status $(if ($git) { 'ERISIM VAR' } else { 'ERISIM YOK' })
if (-not $git) { $missing += 'Git' }

$lfsVersion = $null
if ($git) {
    try { $lfsVersion = (& git lfs version 2>$null) } catch { }
}
$checks += New-NPCheck -Item 'Git LFS' -Detail $(if ($lfsVersion) { $lfsVersion } else { 'Bulunamadi' }) -Status $(if ($lfsVersion) { 'ERISIM VAR' } else { 'ERISIM YOK' })
if (-not $lfsVersion) { $missing += 'Git LFS (git lfs install)' }

# ---- Report ----------------------------------------------------------------------------------
Write-NPLog '--- ERISIM RAPORU ---' 'INFO'
$checks | Format-Table -AutoSize | Out-String -Width 400 | ForEach-Object { $_.TrimEnd() } | Where-Object { $_ } | ForEach-Object { Write-NPLog $_ 'INFO' }

if ($missing.Count -gt 0) {
    Write-NPLog '--- EKSIK / KULLANICI MUDAHALESI GEREKTIRENLER ---' 'WARN'
    $missing | ForEach-Object { Write-NPLog ("- {0}" -f $_) 'WARN' }
    Write-NPLog 'Resmi kurulum adimlari: Documentation/01_DonanimAnalizi.md ve README.md' 'INFO'
    exit 1
}

Write-NPLog 'Ortam hazir: Unreal Engine, derleyici ve Git bulundu.' 'OK'
exit 0
