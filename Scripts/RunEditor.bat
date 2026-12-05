@echo off
rem ---------------------------------------------------------------------------
rem Opens the project in Unreal Editor.
rem Usage:  Scripts\RunEditor.bat [extra UnrealEditor arguments]
rem Example: Scripts\RunEditor.bat -game      (runs the game in standalone mode)
rem The editor writes its own log to %LOCALAPPDATA%\UnrealEngine\Saved\Logs.
rem ---------------------------------------------------------------------------
setlocal EnableExtensions

call "%~dp0Common\NPResolveEngine.bat"
if errorlevel 1 exit /b 1

echo [INFO] Opening "%UPROJECT%" with "%UE_ROOT%"
"%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" "%UPROJECT%" %*
if errorlevel 1 (
    echo [ERROR] Unreal Editor exited with an error. Check the editor log.
    exit /b 1
)
exit /b 0
