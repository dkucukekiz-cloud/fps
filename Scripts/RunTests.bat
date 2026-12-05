@echo off
rem ---------------------------------------------------------------------------
rem Runs the Unreal automation tests (NightPatrol.*) headlessly.
rem Usage:  Scripts\RunTests.bat [filter] [--force]
rem   filter   test name prefix (default: NightPatrol)
rem   --force  overwrite the previous report folder without asking
rem Exit code: 0 = all tests passed, 1 = a test failed, 2 = report not readable.
rem Report:    Saved\AutomationReports\index.json
rem ---------------------------------------------------------------------------
setlocal EnableExtensions

powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0RunTests.ps1" %*
exit /b %ERRORLEVEL%
