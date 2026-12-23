param([switch]$Crew,[switch]$TutorialView,[switch]$Tutorial,[int]$Port=17920,[ValidateRange(-1,999999)][int]$GuardSeed=-1)
$ErrorActionPreference='Stop'
if ($TutorialView -and !$Crew) { throw 'Use -TutorialView with -Crew.' }
& "$PSScriptRoot/Test-Architecture.ps1"
$root=Split-Path $PSScriptRoot
$ue=$env:UE_ROOT
if (!$ue) { $ue="$env:ProgramFiles\Epic Games\UE_5.9" }
if (!(Test-Path $ue)) { $ue="$HOME\Epic Games\UE_5.9" }
$exe="$ue\Engine\Binaries\Win64\UnrealEditor.exe"
$tag="Test_Slice_"+[guid]::NewGuid().ToString('N').Substring(0,12)
$procs=@()
$base="/Engine/Maps/Entry?game=/Script/PointBlankRange.Dock04Mode?Garage"

function Start-SliceParticipant([int]$slot,[string]$url) {
    $flags="-game -unattended -nosound -NoLiveCoding -NoRayTracing -DisablePlugins=AndroidFileServer -ModelContextProtocolPort=$($Port+10+$slot) -NoSteam -forcelogflush -Dock04Check -SliceCheck -DockProfile=${tag}_$slot -log=${tag}_${pass}_$slot.log -nullrhi -port=$Port -ExecCmds=`"t.MaxFPS 30`""
    $flags+=" -SecurityCheck"
    if (!$Crew) { $flags=$flags.Replace("-nullrhi","-windowed -ResX=1280 -ResY=800 -RenderOffscreen -UseFixedTimeStep -FPS=30") }
    if ($TutorialView -and !$slot -and !$pass) {
        $flags=$flags.Replace("-nullrhi","-windowed -ResX=960 -ResY=540 -RenderOffscreen -TutorialView")
    }
    if ($pass) { $flags+=" -SliceReload" }
    Start-Process $exe -WindowStyle Hidden -PassThru -ArgumentList "`"$root\PointBlank.uproject`" $url $flags"
}
function Wait-SliceEvent([string]$pattern) {
    $until=(Get-Date).AddSeconds(240)
    do {
        if (Test-Path $log) {
            if (Select-String -Path "$root\Saved\Logs\${tag}_${pass}_*.log" -Pattern 'Error:|Ensure condition failed|Fatal error' -Quiet) { throw "Check logs for $tag" }
            if (Select-String -Path $log -Pattern $pattern -Quiet) { return }
        }
        if ($procs.HasExited -contains $true) { break }
        Start-Sleep -Milliseconds 700
    } while ((Get-Date) -lt $until)
    throw "Missing $pattern in $log"
}
if (!$Tutorial) {
    & "$PSScriptRoot/Test-Garage.ps1" -Crew:$Crew -Port ($Port+20)
}
foreach ($pass in 0,1) {
    $log="$root\Saved\Logs\${tag}_${pass}_0.log"
    Write-Host $log
    $procs=@()
    try {
        if ($Crew) {
            $procs+=Start-SliceParticipant 0 "${base}?listen"
            Wait-SliceEvent "IpNetDriver listening on port $Port"
            foreach ($i in 1..3) { $procs+=Start-SliceParticipant $i "127.0.0.1:$Port" }
        } else { $procs+=Start-SliceParticipant 0 $base }
        if ($pass) { Wait-SliceEvent 'Slice restart verified players=' }
        else {
            Wait-SliceEvent 'Slice loop verified players='
            if (!$Crew -and @(Select-String -LiteralPath $log -Pattern 'Tutorial bag verified').Count -ne 1) {
                throw "Missing solo bag input check in $log"
            }
            if (@(Select-String -Path $log -Pattern 'Slice settlement verified').Count -ne 2) { throw "Missing training replay $log" }
            foreach ($event in 'Drill started box=0','Drill finished box=0','Training exit verified responders=3 fired=[23]','Dock lockdown backup','Safe verified drill=0 security=0') {
                if (!(Select-String -Path $log -Pattern $event -Quiet)) { throw "Missing $event in $log" }
            }
            foreach ($walk in 'Tutorial walked trip=0 exit=side bills=1','Tutorial walked trip=1 exit=main bills=1') {
                if (@(Select-String -LiteralPath $log -Pattern $walk).Count -ne 1) { throw "Expected once in $log - $walk" }
            }
            $doors=@(Select-String -Path $log -Pattern 'Killhouse opened door=([012]) held=([0-9.]+)')
            if ($doors.Count -ne 6) { throw "Incomplete tutorial doors $log" }
            for ($i=0;$i -lt 6;$i++) {
                $groups=$doors[$i].Matches[0].Groups
                if ([int]$groups[1].Value -ne ($i%3) -or [double]$groups[2].Value -lt 10) { throw "Early door release $log" }
            }
            if ($TutorialView) {
                if (!(Select-String -Path $log -Pattern 'Tutorial rescue verified 3 to 4' -Quiet)) { throw "Missing crew rescue $log" }
                foreach ($image in 'TrainingRescue','TrainingAllAboard') {
                    $shot=Get-Item -LiteralPath "$root/Saved/Screenshots/WindowsEditor/$image.png"
                    if ($shot.LastWriteTime -lt $procs[0].StartTime -or $shot.Length -lt 1024) { throw "Stale capture $image" }
                }
            }
            if ($Crew) {
                foreach ($i in 1..3) {
                    $peer="$root\Saved\Logs\${tag}_0_$i.log"
                    if (!(Select-String -Path $peer -Pattern 'Guest verified drill and reroute' -Quiet)) { throw "Missing drill replication in $peer" }
                    $opened=Select-String -Path $peer -Pattern 'Training guest opened ([123])' | ForEach-Object { $_.Matches[0].Groups[1].Value }
                    if (($opened -join '') -ne '123123') { throw "Door replication mismatch $peer" }
                }
            }
        }
        Select-String -Path $log -Pattern 'Slice .*verified'
    } finally {
        foreach ($proc in $procs) {
            if (!$proc.HasExited) { Stop-Process -InputObject $proc -ErrorAction SilentlyContinue }
            [void]$proc.WaitForExit(5000)
        }
    }
}

if (!$Tutorial) {
    & "$PSScriptRoot/Test-NightShift.ps1" -Crew:$Crew -GuardSeed $GuardSeed -Port ($Port+40)
    & "$PSScriptRoot/Test-NightShift.ps1" -Failures -Crew:$Crew -GuardSeed $GuardSeed -Port ($Port+60)
}
