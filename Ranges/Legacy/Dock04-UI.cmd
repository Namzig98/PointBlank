@echo off
setlocal
if not defined UE_ROOT set "UE_ROOT=%ProgramFiles%\Epic Games\UE_5.9"
if not exist "%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" set "UE_ROOT=%USERPROFILE%\Epic Games\UE_5.9"
set "preview="
if /i "%~1"=="proof" set "preview=-DockProof"
start "" "%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0../../PointBlank.uproject" /Engine/Maps/Entry?game=/Script/PointBlankRange.Dock04Mode -game -windowed -ResX=1440 -ResY=810 -NoRayTracing -DisablePlugins=AndroidFileServer -Dock04Check -Dock04District -Dock04Pack -PackManual -DockUI -DockProfile=Test_UISandbox -log=Dock04UI.log %preview%
