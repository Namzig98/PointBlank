param([switch]$Compact,[switch]$Crew,[int]$Port=17907)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$ue=$env:UE_ROOT
if (!$ue) { $ue="$env:ProgramFiles\Epic Games\UE_5.9" }
if (!(Test-Path $ue)) { $ue="$HOME\Epic Games\UE_5.9" }
$exe="$ue\Engine\Binaries\Win64\UnrealEditor.exe"
$tag="Test_Garage_"+[guid]::NewGuid().ToString('N').Substring(0,12)
$procs=@()
$base="/Engine/Maps/Entry?game=/Script/PointBlankRange.Dock04Mode?Garage"
$log="$root\Saved\Logs\${tag}_0.log"
function Start-GarageParticipant([int]$slot,[string]$url) {
    $flags="-game -unattended -nosound -NoLiveCoding -NoRayTracing -DisablePlugins=AndroidFileServer -ModelContextProtocolPort=$($Port+10+$slot) -NoSteam -forcelogflush -Dock04Check -GarageCheck -DockProfile=${tag}_$slot -log=${tag}_$slot.log"
    if ($Crew) { $flags+=" -nullrhi -port=$Port -ExecCmds=`"t.MaxFPS 30`"" }
    else { $flags+=" -windowed -ResX=1280 -ResY=800 -RenderOffscreen -benchmark -fps=30 -seconds=36" }
    if ($Compact -and !$Crew) { $flags=$flags.Replace("-ResX=1280 -ResY=800","-ResX=960 -ResY=540") }
    Start-Process $exe -WindowStyle Hidden -PassThru -ArgumentList "`"$root\PointBlank.uproject`" $url $flags"
}
function Wait-GarageLog([string]$pattern) {
    $until=(Get-Date).AddSeconds(100)
    do {
        if (Test-Path $log) {
            if (Select-String -Path "$root/Saved/Logs/${tag}_*.log" -Pattern 'Error:|Ensure condition failed|Fatal error' -Quiet) { throw "Check logs for $tag" }
            if (Select-String -Path $log -Pattern $pattern -Quiet) { return }
        }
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
        Wait-GarageLog 'Garage crew verified players=4 remoteReady=1 cancelled=1'
        Wait-GarageLog 'Garage vote verified'
        if (!(Select-String -Path "$root/Saved/Logs/${tag}_[123].log" -Quiet -Pattern 'Garage guest confirmed current plan')) {
            throw "Missing remote vote for $tag"
        }
    } else {
        $procs+=Start-GarageParticipant 0 $base
        Wait-GarageLog 'Garage supplier verified armor=3040 tiers=3 cash=600'
        Wait-GarageLog 'Garage loadout verified presets=2 cash=600'
        Wait-GarageLog 'Garage dispatch verified tutorial=5 night=6 ready=1'
        Wait-GarageLog 'Garage profile retry input verified'
    }
    if (Select-String -Path "$root\Saved\Logs\${tag}_*.log" -Pattern 'Error:|Ensure condition failed|Fatal error' -Quiet) { throw "Check logs for $tag" }
    Select-String -Path $log -Pattern 'Garage .*verified'
} finally {
    foreach ($proc in $procs) {
        if (!$proc.HasExited) { Stop-Process -InputObject $proc -ErrorAction SilentlyContinue }
    }
}
