@echo off
setlocal
if not defined UE_ROOT set "UE_ROOT=%ProgramFiles%\Epic Games\UE_5.9"
if not exist "%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" set "UE_ROOT=%USERPROFILE%\Epic Games\UE_5.9"
set "MAP=/Engine/Maps/Entry?game=/Script/PointBlankRange.Dock04Mode?Garage"
set "PROFILE=NS01_Dev_%RANDOM%_%RANDOM%"
start "" "%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0PointBlank.uproject" "%MAP%" -game -windowed -ResX=1280 -ResY=800 -NoLiveCoding -NoRayTracing -DisablePlugins=AndroidFileServer -ModelContextProtocolPort=19081 -port=19071 -NightPreview -NightDev -CombatLab -DockProfile=%PROFILE% -log=CombatLab.log
