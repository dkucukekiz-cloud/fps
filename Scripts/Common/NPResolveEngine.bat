@echo off
rem ---------------------------------------------------------------------------
rem Shared resolver for the NightPatrol batch scripts.
rem Sets REPO_ROOT, UPROJECT, LOG_DIR and UE_ROOT in the caller's scope.
rem Exits with code 1 when the project file or the engine cannot be found.
rem
rem Engine lookup order:
rem   1. UE_ROOT (already set by the caller)
rem   2. NP_ENGINE_ROOT environment variable
rem   3. Default Epic Games Launcher path for NP_ENGINE_VERSION (default 5.8)
rem ---------------------------------------------------------------------------

if not defined REPO_ROOT set "REPO_ROOT=%~dp0..\.."
if not defined UPROJECT set "UPROJECT=%REPO_ROOT%\NightPatrol.uproject"
if not defined LOG_DIR set "LOG_DIR=%REPO_ROOT%\Logs"
if not defined NP_ENGINE_VERSION set "NP_ENGINE_VERSION=5.8"

if not exist "%UPROJECT%" (
    echo [ERROR] Project file not found: "%UPROJECT%"
    exit /b 1
)
if not exist "%LOG_DIR%" mkdir "%LOG_DIR%"

if not defined UE_ROOT set "UE_ROOT=%NP_ENGINE_ROOT%"
if not defined UE_ROOT (
    if exist "C:\Program Files\Epic Games\UE_%NP_ENGINE_VERSION%\Engine\Binaries\Win64\UnrealEditor.exe" (
        set "UE_ROOT=C:\Program Files\Epic Games\UE_%NP_ENGINE_VERSION%"
    )
)
if not defined UE_ROOT (
    echo [ERROR] Unreal Engine %NP_ENGINE_VERSION% was not found.
    echo         Set the engine folder once, for example:
    echo           set NP_ENGINE_ROOT=C:\Program Files\Epic Games\UE_%NP_ENGINE_VERSION%
    exit /b 1
)
if not exist "%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" (
    echo [ERROR] "%UE_ROOT%" is not an Unreal Engine installation.
    exit /b 1
)
exit /b 0
