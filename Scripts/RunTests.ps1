<#
.SYNOPSIS
    Runs the Unreal automation tests of the project (NightPatrol.*) headlessly and reports the result.
.DESCRIPTION
    Starts UnrealEditor-Cmd with NullRHI, runs the automation tests matching -Filter, exports a JSON
    report and exits with:
        0 = all tests succeeded
        1 = at least one test failed
        2 = the report could not be read (tests may or may not have run)
.PARAMETER Filter
    Test name prefix (default "NightPatrol").
.PARAMETER Force
    Overwrite the previous report folder without asking.
.EXAMPLE
    powershell -ExecutionPolicy Bypass -File .\Scripts\RunTests.ps1
#>

#Requires -Version 5.1
[CmdletBinding()]
param(
    [string]$Filter = 'NightPatrol',
    [switch]$Force
)

. "$PSScriptRoot\Common\NPScriptCommon.ps1"

Initialize-NPLog -Name 'RunTests' | Out-Null

$engineRoot = Get-NPEngineRoot
if (-not $engineRoot) {
    Write-NPLog 'Unreal Engine bulunamadi. Once SetupEnvironment.ps1 calistirin.' 'ERROR'
    exit 2
}

$editorCmd = Join-Path $engineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$repoRoot = Get-NPRepoRoot
$uproject = Join-Path $repoRoot 'NightPatrol.uproject'
$reportDir = Join-Path $repoRoot 'Saved\AutomationReports'

if (Test-Path $reportDir) {
    Confirm-NPAction -Message ("Onceki rapor klasoru silinsin mi? {0}" -f $reportDir) -Force:$Force
    Remove-Item $reportDir -Recurse -Force
}
New-Item -ItemType Directory -Path $reportDir -Force | Out-Null

$arguments = '"{0}" -ExecCmds="Automation RunTests {1}; Quit" -TestExit="Automation Test Queue Empty" -unattended -nopause -NullRHI -NoSound -ReportExportPath="{2}"' -f $uproject, $Filter, $reportDir

try {
    Invoke-NPChecked -FilePath $editorCmd -ArgumentString $arguments -What 'Unreal automation tests'
}
catch {
    Write-NPLog ([string]$_) 'ERROR'
    # The editor returns a non-zero exit code when a test fails; fall through to the report.
}

$indexFile = Join-Path $reportDir 'index.json'
if (-not (Test-Path $indexFile)) {
    Write-NPLog ("Rapor bulunamadi: {0}" -f $indexFile) 'ERROR'
    exit 2
}

try {
    $report = Get-Content $indexFile -Raw | ConvertFrom-Json
}
catch {
    Write-NPLog ("Rapor okunamadi: {0}" -f $indexFile) 'ERROR'
    exit 2
}

$failed = 0
$succeeded = 0
$notRun = 0
if ($report.PSObject.Properties.Name -contains 'failed') { $failed = [int]$report.failed }
if ($report.PSObject.Properties.Name -contains 'succeeded') { $succeeded = [int]$report.succeeded }
if ($report.PSObject.Properties.Name -contains 'notRun') { $notRun = [int]$report.notRun }

Write-NPLog '--- OTOMASYON TEST SONUCLARI ---' 'INFO'
if ($report.PSObject.Properties.Name -contains 'tests') {
    foreach ($test in $report.tests) {
        $state = if ($test.PSObject.Properties.Name -contains 'state') { [string]$test.state } else { 'Unknown' }
        $name = if ($test.PSObject.Properties.Name -contains 'fullTestPath') { [string]$test.fullTestPath } else { [string]$test.testDisplayName }
        $level = switch ($state) { 'Success' { 'OK' } 'Fail' { 'ERROR' } default { 'WARN' } }
        Write-NPLog ("{0}: {1}" -f $state, $name) $level
    }
}
Write-NPLog ("Basarili: {0}  Basarisiz: {1}  Calismayan: {2}" -f $succeeded, $failed, $notRun) $(if ($failed -eq 0) { 'OK' } else { 'ERROR' })
Write-NPLog ("Rapor: {0}" -f $indexFile) 'INFO'

if ($failed -gt 0) { exit 1 }
if ($succeeded -eq 0) { exit 2 }
exit 0
