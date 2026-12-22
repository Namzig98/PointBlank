@echo off
setlocal
if not defined UE_ROOT set "UE_ROOT=%ProgramFiles%\Epic Games\UE_5.9"
if not exist "%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" set "UE_ROOT=%USERPROFILE%\Epic Games\UE_5.9"
rem Session-only game mode override. Play in Editor uses the normal Entry map.
start "" "%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0../../PointBlank.uproject" /Engine/Maps/Entry -LiveCoding -NoRayTracing -DisablePlugins=AndroidFileServer "-ini:Engine:[/Script/EngineSettings.GameMapsSettings]:GlobalDefaultGameMode=/Script/PointBlankRange.Dock04Mode" -log=Dock04Live.log
