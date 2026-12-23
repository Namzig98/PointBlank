# Local Development build of the slice. Uses an installed Unreal toolchain.
# No publishing. Keep each staged build and its evidence under a fresh path.
param([ValidateRange(1024,65525)][int]$Port=18700)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$project=Join-Path $root 'PointBlank.uproject'
$ue=foreach ($base in $env:UE_ROOT,"$env:ProgramFiles\Epic Games\UE_5.9","$HOME\Epic Games\UE_5.9") {
    if ($base -and (Test-Path -LiteralPath "$base/Engine/Build/BatchFiles/RunUAT.bat")) { $base; break }
}
if (!$ue) { throw 'Set UE_ROOT to the installed Unreal Engine 5.9 directory.' }
$tag='Windows-'+[guid]::NewGuid().ToString('N').Substring(0,12)
$run=Join-Path $root "Saved/Playtests/VS-02/$tag"
New-Item -ItemType Directory -Path $run | Out-Null
Write-Host "Windows build and logs in $run"
foreach ($target in 'PointBlankEditor','PointBlank') {
    & "$ue/Engine/Build/BatchFiles/Build.bat" $target Win64 Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE *> "$run/$target.log"
    if ($LASTEXITCODE) { throw "Check $run/$target.log" }
}
& "$ue/Engine/Build/BatchFiles/RunUAT.bat" -nocompileuat BuildCookRun "-project=$project" -noP4 -installed -unattended -utf8output -nocompile -skipbuildeditor -target=PointBlank -platform=Win64 "-AdditionalCookerOptions=-DisablePlugins=AndroidFileServer" -clientconfig=Development -map=/Engine/Maps/Entry -cook -stage -pak -iostore -prereqs "-stagingdirectory=$run/Stage" *> "$run/Stage.log"
if ($LASTEXITCODE) { throw "Check $run/Stage.log" }
$game=Join-Path $run 'Stage/Windows/PointBlank/Binaries/Win64/PointBlank.exe'
if (!(Test-Path -LiteralPath $game)) { throw "Missing staged executable $game" }
$windows=Join-Path $run 'Stage/Windows'
$review=New-Item -ItemType Directory -Path (Join-Path $windows 'Review')
Copy-Item -LiteralPath "$PSScriptRoot/Review-Slice.ps1" -Destination $review.FullName
@'
@echo off
setlocal
set "PS=powershell.exe"
where pwsh.exe >nul 2>&1 && set "PS=pwsh.exe"
"%PS%" -NoProfile -File "%~dp0Review\Review-Slice.ps1" -Choose
if errorlevel 1 pause
'@ | Set-Content -Encoding ASCII -LiteralPath (Join-Path $windows 'Fresh Playtest.cmd')
@'
RIFT HEIST    /    WINDOWS DEVELOPMENT PLAYTEST

Keep the entire Windows folder together. Use the same build on each PC.
The game needs the Unreal Windows runtime prerequisites including the
Microsoft Visual C++ x64 runtime. PointBlank.exe is the normal launcher.
Use it for regular play and to check runtime requirements on a new PC.
Fresh Playtest needs those runtimes and permission to run local PowerShell
scripts. It does not change your execution policy.

For a fresh test open Fresh Playtest.cmd and choose Solo, Host or Join.
On a trusted LAN, the host opens the Garage first. Up to three guests can
join using the host name or IPv4 address on the same network. Port 7777.
Keep the host in the game. Progress belongs to the host during this run.

This launcher starts a fresh profile every time. Stay in the game for
repeat jobs. Exit normally to finish. Your personal observations, timeline
and Unreal log stay on this PC under %LOCALAPPDATA%\RiftHeist\Playtests.
The log can contain your machine's file paths and network address.
No recordings are made. No playtest records are automatically submitted.
'@ | Set-Content -Encoding ASCII -LiteralPath (Join-Path $windows 'Playtest.txt')
# No map URL on the first launch. A default that returns to a firing range must fail.
& "$PSScriptRoot/Test-NightShift.ps1" -Session -GuardSeed 9980 -Port $Port -WindowsGame $game
Write-Output "$run/Stage/Windows/PointBlank.exe"
