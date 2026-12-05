<#
.SYNOPSIS
    Creates a verified, timestamped backup of the NightPatrol project.
.DESCRIPTION
    Copies the project sources, configuration, content, plugins, scripts and documentation to a
    backup folder, writes a manifest and verifies the copy by file count and total size.
    Nothing is ever deleted without confirmation. Old backups are removed only when -Prune is used.
.PARAMETER BackupRoot
    Folder that holds the backups. Default: ..\NightPatrolBackups next to the repository.
.PARAMETER IncludeBinaries
    Also copy Binaries and Intermediate (large; normally rebuilt from source).
.PARAMETER Prune
    Delete backups older than the newest -Keep backups (asks for confirmation).
.PARAMETER Keep
    Number of backups to keep when pruning (default 10).
.PARAMETER Force
    Skip all confirmation prompts.
.EXAMPLE
    powershell -ExecutionPolicy Bypass -File .\Scripts\BackupProject.ps1
.EXAMPLE
    powershell -ExecutionPolicy Bypass -File .\Scripts\BackupProject.ps1 -BackupRoot D:\Backups -Prune
#>

#Requires -Version 5.1
[CmdletBinding()]
param(
    [string]$BackupRoot,
    [switch]$IncludeBinaries,
    [switch]$Prune,
    [int]$Keep = 10,
    [switch]$Force
)

. "$PSScriptRoot\Common\NPScriptCommon.ps1"

Initialize-NPLog -Name 'BackupProject' | Out-Null

$repoRoot = Get-NPRepoRoot
if (-not $BackupRoot) {
    $BackupRoot = Join-Path (Split-Path -Parent $repoRoot) 'NightPatrolBackups'
}
if (-not (Test-Path $BackupRoot)) {
    New-Item -ItemType Directory -Path $BackupRoot -Force | Out-Null
}

$timestamp = Get-Date -Format 'yyyyMMdd_HHmmss'
$target = Join-Path $BackupRoot ("NightPatrol_{0}" -f $timestamp)
if (Test-Path $target) {
    throw ("Hedef klasor zaten var: {0}" -f $target)
}
New-Item -ItemType Directory -Path $target | Out-Null
Write-NPLog ("Backup hedefi: {0}" -f $target) 'INFO'

# Folders and files that make up a complete, rebuildable copy of the project.
$items = @('Source', 'Config', 'Content', 'Plugins', 'Scripts', 'Build', 'Documentation', 'Tests', '.github')
if ($IncludeBinaries) {
    $items += @('Binaries', 'Intermediate')
}
$files = @('NightPatrol.uproject', 'README.md', '.gitignore', '.gitattributes')

foreach ($item in $items) {
    $source = Join-Path $repoRoot $item
    if (Test-Path $source) {
        Copy-Item -Path $source -Destination (Join-Path $target $item) -Recurse -Force
        Write-NPLog ("Kopyalandi: {0}" -f $item) 'INFO'
    }
}
foreach ($file in $files) {
    $source = Join-Path $repoRoot $file
    if (Test-Path $source) {
        Copy-Item -Path $source -Destination (Join-Path $target $file) -Force
        Write-NPLog ("Kopyalandi: {0}" -f $file) 'INFO'
    }
}

# ---- Manifest -------------------------------------------------------------------------------
$gitCommit = 'unknown'
$gitDirty = 'unknown'
try {
    $gitCommit = (& git -C $repoRoot rev-parse HEAD 2>$null)
    $status = (& git -C $repoRoot status --porcelain 2>$null)
    $gitDirty = if ($status) { 'yes' } else { 'no' }
}
catch { }

$manifestPath = Join-Path $target 'BACKUP_MANIFEST.txt'
$manifest = @()
$manifest += "NightPatrol backup"
$manifest += "Created:        $(Get-Date -Format 'o')"
$manifest += "Source:         $repoRoot"
$manifest += "Git commit:     $gitCommit"
$manifest += "Uncommitted:    $gitDirty"
$manifest += "IncludeBinaries: $IncludeBinaries"
$manifest += ''
$manifest += 'File count and size per top level item:'

$verificationFailed = $false
foreach ($item in ($items + $files)) {
    $sourcePath = Join-Path $repoRoot $item
    $targetPath = Join-Path $target $item
    if (-not (Test-Path $sourcePath)) { continue }

    $sourceStats = Get-ChildItem -Path $sourcePath -Recurse -File -Force -ErrorAction SilentlyContinue | Measure-Object -Property Length -Sum
    $targetStats = Get-ChildItem -Path $targetPath -Recurse -File -Force -ErrorAction SilentlyContinue | Measure-Object -Property Length -Sum
    $sourceCount = [int]$sourceStats.Count
    $targetCount = [int]$targetStats.Count
    $sourceBytes = [int64]$sourceStats.Sum
    $targetBytes = [int64]$targetStats.Sum

    $ok = ($sourceCount -eq $targetCount) -and ($sourceBytes -eq $targetBytes)
    if (-not $ok) { $verificationFailed = $true }
    $manifest += ("{0,-28} files {1,8} -> {2,8}   bytes {3,14} -> {4,14}   {5}" -f $item, $sourceCount, $targetCount, $sourceBytes, $targetBytes, $(if ($ok) { 'OK' } else { 'MISMATCH' }))
}
Set-Content -Path $manifestPath -Value $manifest
Write-NPLog ("Manifest: {0}" -f $manifestPath) 'INFO'

if ($verificationFailed) {
    Write-NPLog 'DOGRULAMA BASARISIZ: kopyada dosya sayisi veya boyutu kaynakla eslesmiyor.' 'ERROR'
    exit 1
}
Write-NPLog 'Yedek dogrulandi (dosya sayisi ve toplam boyut eslesti).' 'OK'

# ---- Optional pruning -----------------------------------------------------------------------
if ($Prune) {
    $backups = Get-ChildItem -Path $BackupRoot -Directory -Filter 'NightPatrol_*' | Sort-Object -Property Name -Descending
    if ($backups.Count -gt $Keep) {
        $toDelete = $backups | Select-Object -Skip $Keep
        Write-NPLog ("{0} eski yedek silinecek:" -f $toDelete.Count) 'WARN'
        $toDelete | ForEach-Object { Write-NPLog ("  {0}" -f $_.FullName) 'WARN' }
        Confirm-NPAction -Message 'Bu yedekler silinsin mi?' -Force:$Force
        $toDelete | ForEach-Object { Remove-Item $_.FullName -Recurse -Force }
        Write-NPLog 'Eski yedekler silindi.' 'OK'
    }
}

exit 0
