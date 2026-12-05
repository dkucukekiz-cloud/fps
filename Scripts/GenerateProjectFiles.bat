@echo off
rem ---------------------------------------------------------------------------
rem Generates the Visual Studio solution and project files for NightPatrol.
rem Usage:  Scripts\GenerateProjectFiles.bat
rem Output: NightPatrol.sln in the repository root (not tracked by Git).
rem Log:    Logs\GenerateProjectFiles_<timestamp>.log
rem ---------------------------------------------------------------------------
setlocal EnableExtensions

call "%~dp0Common\NPResolveEngine.bat"
if errorlevel 1 exit /b 1

for /f %%a in ('powershell -NoProfile -Command "Get-Date -Format yyyyMMdd_HHmmss"') do set "TS=%%a"
set "LOG=%LOG_DIR%\GenerateProjectFiles_%TS%.log"

echo [INFO] Engine:   "%UE_ROOT%"
echo [INFO] Project:  "%UPROJECT%"
echo [INFO] Log file: "%LOG%"

"%UE_ROOT%\Engine\Build\BatchFiles\Build.bat" -projectfiles -project="%UPROJECT%" -game -rocket -progress > "%LOG%" 2>&1
if errorlevel 1 (
    echo [ERROR] Project file generation failed. See "%LOG%".
    exit /b 1
)

if not exist "%REPO_ROOT%\NightPatrol.sln" (
    echo [ERROR] NightPatrol.sln was not created. See "%LOG%".
    exit /b 1
)
echo [OK] Project files generated: "%REPO_ROOT%\NightPatrol.sln"
exit /b 0
