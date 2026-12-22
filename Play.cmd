@echo off
setlocal
if "%~1"=="" (
    call "%~dp0Garage.cmd"
    exit /b
)
if not defined UE_ROOT set "UE_ROOT=%ProgramFiles%\Epic Games\UE_5.9"
if not exist "%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" set "UE_ROOT=%USERPROFILE%\Epic Games\UE_5.9"
start "" "%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0PointBlank.uproject" -game -windowed -ResX=1280 -ResY=720 -NoLiveCoding %*
