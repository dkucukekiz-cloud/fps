@echo off
rem ---------------------------------------------------------------------------
rem Creates the Windows Shipping build (cook + stage + pak + archive).
rem Usage:  Scripts\PackageWindows.bat [ArchiveDirectory] [--force]
rem   ArchiveDirectory  where the packaged game is written
rem                     (default: <repo>\Saved\Packaged)
rem   --force           overwrite an existing packaged build without asking
rem Output: <ArchiveDirectory>\Windows\  (exe + pak/utoc/ucas + runtime files)
rem Log:    Logs\PackageWindows_<timestamp>.log
rem ---------------------------------------------------------------------------
setlocal EnableExtensions

set "FORCE=0"
set "ARCHIVE_DIR="
if /I "%~1"=="--force" set "FORCE=1"
if /I "%~2"=="--force" set "FORCE=1"
if not "%~1"=="" if /I not "%~1"=="--force" set "ARCHIVE_DIR=%~1"

call "%~dp0Common\NPResolveEngine.bat"
if errorlevel 1 exit /b 1

if "%ARCHIVE_DIR%"=="" set "ARCHIVE_DIR=%REPO_ROOT%\Saved\Packaged"
if not exist "%ARCHIVE_DIR%" mkdir "%ARCHIVE_DIR%"

rem The packaged build is overwritten in place: ask before touching an existing one.
if not exist "%ARCHIVE_DIR%\Windows\NightPatrol.exe" goto :package
if "%FORCE%"=="1" goto :package
set /p "ANSWER=[WARN] A packaged build already exists in "%ARCHIVE_DIR%\Windows". Overwrite? [y/N] "
if /I not "%ANSWER%"=="Y" (
    echo [INFO] Cancelled by the user.
    exit /b 2
)

:package
for /f %%a in ('powershell -NoProfile -Command "Get-Date -Format yyyyMMdd_HHmmss"') do set "TS=%%a"
set "LOG=%LOG_DIR%\PackageWindows_%TS%.log"

echo [INFO] Engine:        "%UE_ROOT%"
echo [INFO] Project:       "%UPROJECT%"
echo [INFO] Configuration: Shipping
echo [INFO] Archive:       "%ARCHIVE_DIR%"
echo [INFO] Log file:      "%LOG%"

"%UE_ROOT%\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun -project="%UPROJECT%" -noP4 -platform=Win64 -clientconfig=Shipping -cook -build -stage -pak -archive -archivedirectory="%ARCHIVE_DIR%" -utf8output > "%LOG%" 2>&1
if errorlevel 1 (
    echo [ERROR] Packaging failed. See "%LOG%".
    exit /b 1
)

if not exist "%ARCHIVE_DIR%\Windows\NightPatrol.exe" (
    echo [ERROR] Packaging finished but "%ARCHIVE_DIR%\Windows\NightPatrol.exe" was not found. See "%LOG%".
    exit /b 1
)
echo [OK] Packaged build: "%ARCHIVE_DIR%\Windows"
exit /b 0
