@echo off
setlocal
if not defined UE_ROOT set "UE_ROOT=%ProgramFiles%\Epic Games\UE_5.9"
if not exist "%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" set "UE_ROOT=%USERPROFILE%\Epic Games\UE_5.9"
start "" "%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0..\PointBlank.uproject" /Engine/Maps/Entry -NoLiveCoding -DisablePlugins=AndroidFileServer -ExecCmds="PB.Coop" -log=CoopStudio.log
