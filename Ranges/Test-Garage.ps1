param([switch]$Crew,[int]$Port=17907,[switch]$Rift)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$ue=$env:UE_ROOT
if (!$ue) { $ue="$env:ProgramFiles\Epic Games\UE_5.9" }
if (!(Test-Path $ue)) { $ue="$HOME\Epic Games\UE_5.9" }
$exe="$ue\Engine\Binaries\Win64\UnrealEditor.exe"
$tag="Test_Garage_"+[guid]::NewGuid().ToString('N').Substring(0,12)
$procs=@()
$base="/Engine/Maps/Entry?game=/Script/PointBlankRange.Dock04Mode?Garage"
if ($Rift -and !$Crew) { $base=$base.Replace('?Garage','') }
$log="$root\Saved\Logs\${tag}_0.log"
function Start-GarageParticipant([int]$slot,[string]$url) {
    $flags="-game -unattended -nosound -NoLiveCoding -NoRayTracing -DisablePlugins=AndroidFileServer -ModelContextProtocolPort=$($Port+10+$slot) -NoSteam -forcelogflush -Dock04Check -GarageCheck -DockProfile=${tag}_$slot -log=${tag}_$slot.log"
    if ($Rift) { $flags+=" -RiftCheck" }
    if ($Crew) { $flags+=" -nullrhi -port=$Port -ExecCmds=`"t.MaxFPS 30`"" }
    else { $flags+=" -windowed -ResX=1280 -ResY=800 -RenderOffscreen -benchmark -fps=30 -seconds=36" }
    Start-Process $exe -WindowStyle Hidden -PassThru -ArgumentList "`"$root\PointBlank.uproject`" $url $flags"
}
function Wait-GarageLog([string]$pattern) {
    $until=(Get-Date).AddSeconds(100)
    do {
        if ((Test-Path $log) -and (Select-String -Path $log -Pattern $pattern -Quiet)) { return }
        if ($procs[0].HasExited) { break }
        Start-Sleep -Milliseconds 500
    } while ((Get-Date) -lt $until)
    throw "Missing $pattern in $log"
}
try {
    Write-Host $log
    if ($Crew) {
        $procs+=Start-GarageParticipant 0 "${base}?listen"
        Wait-GarageLog "IpNetDriver listening on port $Port"
        foreach ($i in 1..3) { $procs+=Start-GarageParticipant $i "127.0.0.1:$Port" }
        Wait-GarageLog 'Garage crew verified players=4'
        if ($Rift) {
            $deadlines=foreach ($i in 0..3) {
                $hit=Select-String -Path "$root\Saved\Logs\${tag}_$i.log" -Pattern 'Dollhouse shutter sealed deadline=([0-9.]+)'
                if (@($hit).Count -ne 1) { throw "Missing or repeated shutter on process $i" }
                $hit.Matches[0].Groups[1].Value
            }
            if (@($deadlines | Sort-Object -Unique).Count -ne 1) { throw "Deadline mismatch $deadlines" }
        }
    } else {
        $procs+=Start-GarageParticipant 0 $base
        if ($Rift) { Wait-GarageLog 'Rift verified payout=34000' }
        else { Wait-GarageLog 'Garage loop verified bank=7300 stash=3' }
        [void]$procs[0].WaitForExit(15000)
    }
    if (Select-String -Path "$root\Saved\Logs\${tag}_*.log" -Pattern 'Error:|Ensure condition failed|Fatal error' -Quiet) { throw "Check logs for $tag" }
    Select-String -Path $log -Pattern 'Garage .*verified|Dock settlement|Rift verified|Dollhouse shutter'
} finally {
    foreach ($proc in $procs) {
        if (!$proc.HasExited) { Stop-Process -InputObject $proc -ErrorAction SilentlyContinue }
    }
}
