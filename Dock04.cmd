@echo off
setlocal
if not defined UE_ROOT set "UE_ROOT=%ProgramFiles%\Epic Games\UE_5.9"
if not exist "%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" set "UE_ROOT=%USERPROFILE%\Epic Games\UE_5.9"
set "MAP=/Engine/Maps/Entry?game=/Script/PointBlankRange.Dock04Mode"
if /i "%~1"=="lockdown" set "MAP=%MAP%?Lockdown"
if /i "%~1"=="host" set "MAP=%MAP%?listen"
if /i "%~2"=="host" set "MAP=%MAP%?listen"
start "" "%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0PointBlank.uproject" "%MAP%" -game -windowed -ResX=1280 -ResY=800 -NoLiveCoding -NoRayTracing -DisablePlugins=AndroidFileServer -log=Dock04Preview.log
