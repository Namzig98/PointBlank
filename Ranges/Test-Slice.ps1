param([switch]$Crew,[switch]$Tutorial,[int]$Port=17920)
$ErrorActionPreference='Stop'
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
    if ($Tutorial) {
        $flags+=" -TutorialCheck -SecurityCheck"
        if (!$Crew) { $flags=$flags.Replace("-nullrhi","-windowed -ResX=1280 -ResY=800 -RenderOffscreen") }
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
            if ($Tutorial) {
                if (@(Select-String -Path $log -Pattern 'Slice settlement verified').Count -ne 2) { throw "Missing training replay $log" }
                foreach ($event in 'Drill started box=0','Drill finished box=0','Training exit verified responders=3 fired=[23]','Dock lockdown backup','Safe verified drill=0 security=0') {
                    if (!(Select-String -Path $log -Pattern $event -Quiet)) { throw "Missing $event in $log" }
                }
                $doors=@(Select-String -Path $log -Pattern 'Killhouse opened door=([012]) held=([0-9.]+)')
                if ($doors.Count -ne 6) { throw "Incomplete tutorial doors $log" }
                for ($i=0;$i -lt 6;$i++) {
                    $groups=$doors[$i].Matches[0].Groups
                    if ([int]$groups[1].Value -ne ($i%3) -or [double]$groups[2].Value -lt 10) { throw "Early door release $log" }
                }
                if ($Crew) {
                    foreach ($i in 1..3) {
                        $peer="$root\Saved\Logs\${tag}_0_$i.log"
                        if (!(Select-String -Path $peer -Pattern 'Guest verified drill and reroute' -Quiet)) { throw "Missing drill replication in $peer" }
                        $opened=Select-String -Path $peer -Pattern 'Training guest opened ([123])' | ForEach-Object { $_.Matches[0].Groups[1].Value }
                        if (($opened -join '') -ne '123123') { throw "Door replication mismatch $peer" }
                    }
                }
            } elseif (@(Select-String -Path $log -Pattern 'Slice settlement verified').Count -ne 6 -or
                @(Select-String -Path $log -Pattern 'Observer accepted').Count -ne 3) { throw "Incomplete loop $log" }
            if ($Crew -and !$Tutorial) {
                $starts=0
                $times=@(Select-String -Path $log -Pattern 'Dollhouse shutter sealed deadline=([0-9.]+)' | ForEach-Object { $_.Matches[0].Groups[1].Value })
                foreach ($i in 1..3) {
                    $guest="$root\Saved\Logs\${tag}_0_$i.log"
                    $starts+=@(Select-String -Path $guest -Pattern 'Slice guest inspected artifact').Count
                    $seen=@(Select-String -Path $guest -Pattern 'Slice guest unlocked deadline=([0-9.]+)' | ForEach-Object { $_.Matches[0].Groups[1].Value })
                    if ($seen.Count -ne 3 -or ($seen -join ',') -ne ($times -join ',')) { throw "Deadline mismatch $guest" }
                }
                if ($starts -ne 3) { throw "Wrong guest activation count $starts" }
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
