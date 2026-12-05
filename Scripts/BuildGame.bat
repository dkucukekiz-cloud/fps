@echo off
rem ---------------------------------------------------------------------------
rem Compiles the project with UnrealBuildTool.
rem Usage:  Scripts\BuildGame.bat [Editor^|Game] [Debug^|Development^|Shipping]
rem   Editor  (default)  builds NightPatrolEditor (needed for the editor, PIE and cook)
rem   Game               builds the standalone game NightPatrol
rem   Shipping is only valid for the Game target.
rem Log:    Logs\BuildGame_<timestamp>.log
rem ---------------------------------------------------------------------------
setlocal EnableExtensions

set "TARGET_TYPE=%~1"
if "%TARGET_TYPE%"=="" set "TARGET_TYPE=Editor"
set "CONFIG=%~2"
if "%CONFIG%"=="" set "CONFIG=Development"

if /I "%TARGET_TYPE%"=="Editor" (
    set "TARGET_NAME=NightPatrolEditor"
) else if /I "%TARGET_TYPE%"=="Game" (
    set "TARGET_NAME=NightPatrol"
) else (
    echo [ERROR] Unknown target type "%TARGET_TYPE%". Use Editor or Game.
    exit /b 1
)

if /I "%CONFIG%"=="Debug" goto :config_ok
if /I "%CONFIG%"=="Development" goto :config_ok
if /I "%CONFIG%"=="Shipping" goto :config_ok
echo [ERROR] Unknown configuration "%CONFIG%". Use Debug, Development or Shipping.
exit /b 1

:config_ok
if /I "%TARGET_TYPE%"=="Editor" if /I "%CONFIG%"=="Shipping" (
    echo [ERROR] The Editor target has no Shipping configuration. Use: BuildGame.bat Game Shipping
    exit /b 1
)

call "%~dp0Common\NPResolveEngine.bat"
if errorlevel 1 exit /b 1

for /f %%a in ('powershell -NoProfile -Command "Get-Date -Format yyyyMMdd_HHmmss"') do set "TS=%%a"
set "LOG=%LOG_DIR%\BuildGame_%TARGET_NAME%_%CONFIG%_%TS%.log"

echo [INFO] Target:        %TARGET_NAME% Win64 %CONFIG%
echo [INFO] Engine:        "%UE_ROOT%"
echo [INFO] Log file:      "%LOG%"

"%UE_ROOT%\Engine\Build\BatchFiles\Build.bat" %TARGET_NAME% Win64 %CONFIG% "%UPROJECT%" -WaitMutex -NoHotReloadFromIDE > "%LOG%" 2>&1
if errorlevel 1 (
    echo [ERROR] Build failed. See "%LOG%".
    exit /b 1
)
echo [OK] Build succeeded.
exit /b 0
