# NS-09 solo capture. Always use a new disposable preview account.
param([int]$Port=18880,[switch]$Audio,[ValidateRange(30,120)][int]$FPS=60)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$ue=$env:UE_ROOT
if (!$ue) { $ue="$env:ProgramFiles\Epic Games\UE_5.9" }
if (!(Test-Path $ue)) { $ue="$HOME\Epic Games\UE_5.9" }
$tag="NS01_Gun_"+[guid]::NewGuid().ToString('N').Substring(0,12)
$log="$root\Saved\Logs\$tag.log"
$map="/Engine/Maps/Entry?game=/Script/PointBlankRange.Dock04Mode?Garage"
$flags="-game -unattended -NoLiveCoding -NoRayTracing -NoSteam -DisablePlugins=AndroidFileServer -port=$Port -ModelContextProtocolPort=$($Port+10) -forcelogflush -NightPreview -NightGunReview -DockProfile=$tag -log=$tag.log -windowed -ResX=1280 -ResY=800 -RenderOffscreen"
if ($Audio) { $flags+=' -Dock04Audio -AudioMixer -UseSound -ini:Engine:[Audio]:UnfocusedVolumeMultiplier=1.0 -ExecCmds="t.MaxFPS 60"' }
else { $flags+=" -nosound -UseFixedTimeStep -FPS=$FPS" }
$proc=Start-Process "$ue\Engine\Binaries\Win64\UnrealEditor.exe" -ArgumentList "`"$root\PointBlank.uproject`" $map $flags" -WindowStyle Hidden -PassThru
try {
    Write-Host $log
    $until=(Get-Date).AddSeconds(170)
    while (!$proc.HasExited -and (Get-Date) -lt $until) {
        if (Test-Path $log) {
            if (Select-String -Path $log -Pattern 'Error:|Ensure condition failed|Fatal error' -Quiet) { throw "Check $log" }
            if (Select-String -Path $log -Pattern 'NS09 gun review complete' -Quiet) {
                if ($Audio) {
                    if (Select-String -Path $log -Pattern 'recorded output is silent' -Quiet) { throw "Silent mix in $log" }
                    foreach ($room in 0,1,2) {
                        if (!(Select-String -Path $log -Pattern "PB Audio slot=1 room=$room take=2" -Quiet)) { throw "Missing room $room" }
                    }
                    Write-Host "$root/Saved/BouncedWavFiles/PB_Dock04_$tag.wav"
                }
                Select-String -Path $log -Pattern 'NS09 .*Recoil|NS09 gun review complete'
                Start-Sleep -Seconds 2
                return
            }
        }
        Start-Sleep -Milliseconds 350
    }
    throw "Missing gun review completion in $log"
} finally {
    if (!$proc.HasExited) { Stop-Process -InputObject $proc -ErrorAction SilentlyContinue }
    [void]$proc.WaitForExit(5000)
}
