param([switch]$Train,[switch]$Check,[switch]$Sight,[switch]$Legs,[switch]$Tactics,[switch]$Baseline,[ValidateRange(0,999999)][int]$Seed=2694)
$ErrorActionPreference='Stop'
if ($Sight -or $Legs) { $Check=$true }
$root=Split-Path $PSScriptRoot
$model="$root/Saved/GuardLab/History"
if ($Train -or !(Test-Path "$model/policy.txt") -or (Get-Content "$model/policy.txt" -First 1) -eq 'NS11B1') {
    & python -B "$root/Tools/GuardLab/train.py" --out $model
    if ($LASTEXITCODE) { throw "Guard training failed" }
}
$tacticalModel="$root/Saved/GuardLab/Tactics"
if ($Train -or !(Test-Path "$tacticalModel/policy.txt") -or !(Test-Path "$tacticalModel/report.json")) {
    & python -B "$root/Tools/GuardLab/tactics.py" --out $tacticalModel
    if ($LASTEXITCODE) { throw "Tactical training failed" }
}
$ue=$env:UE_ROOT
if (!$ue) { $ue="$env:ProgramFiles/Epic Games/UE_5.9" }
if (!(Test-Path $ue)) { $ue="$HOME/Epic Games/UE_5.9" }
$id='NS01_Dev_GuardLab_'+[guid]::NewGuid().ToString('N').Substring(0,12)
$log="$root/Saved/Logs/$id.log"
$argsList='"{0}/PointBlank.uproject" /Engine/Maps/Entry?game=/Script/PointBlankRange.Dock04Mode?Garage -game -windowed -ResX=1280 -ResY=800 -NoLiveCoding -NoRayTracing -DisablePlugins=AndroidFileServer -NoSteam -NightPreview -NightDev -CombatLab -GuardLab -Dock04Guards -port=19580 -ModelContextProtocolPort=19590 -forcelogflush -DockProfile={1} -log={1}.log -GuardSeed={2}' -f $root,$id,$Seed
if ($Baseline -or ($Check -and !$Sight -and !$Legs)) { $argsList+=' -GuardBaseline' }
$exe="$ue/Engine/Binaries/Win64/UnrealEditor.exe"
Write-Host $log
if ($Tactics -and !$Check) { $argsList+=' -GuardTacticsStart' }
if (!$Check) {
    Start-Process $exe -ArgumentList $argsList
    return
}
$argsList+=' -RenderOffscreen -nosound -unattended -GuardLabCheck -UseFixedTimeStep -FPS=30'
if ($Tactics) { $argsList=$argsList.Replace('-GuardLabCheck','-GuardTacticsCheck') }
if ($Sight) { $argsList=$argsList.Replace('-GuardLabCheck','-GuardSightCheck') }
if ($Legs) { $argsList=$argsList.Replace('-GuardLabCheck','-GuardLegCheck') }
$p=Start-Process $exe -WindowStyle Hidden -PassThru -ArgumentList $argsList
try {
    $until=(Get-Date).AddSeconds(100)
    while (!$p.HasExited -and (Get-Date) -lt $until) {
        if (Test-Path $log) {
            $raw=(Get-Content -LiteralPath $log -Raw) -join [Environment]::NewLine
            if ($raw -match 'Error:|Ensure condition failed|Fatal error') { throw "Check $log" }
            if ($Tactics -and $raw -match 'NS11D tactics verified') {
                $probe=[regex]::Match($raw,'NS11D ready parity=([-0-9.,]+)')
                if (!$probe.Success) { throw "Tactical model unavailable in $log" }
                $values=$probe.Groups[1].Value.Split(',')
                $scores=(Get-Content "$tacticalModel/report.json" -Raw | ConvertFrom-Json).parity.scores
                if ($scores.Count -ne 6 -or $values.Count -ne 6) { throw "Missing tactic scores in $log" }
                foreach ($i in 0..5) {
                    if ([Math]::Abs([double]$values[$i]-$scores[$i]) -gt .00005) { throw "Tactic score $i failed parity" }
                }
                foreach ($mode in 0,1) {
                    if ($raw -notmatch "NS11D applied post=[0-9]+ learned=$mode action=[0-5]") { throw "Missing tactic trial $mode" }
                }
                Select-String -Path $log -Pattern 'NS11D' | ForEach-Object Line
                return
            }
            if ($Legs -and $raw -match 'NS11C injury verified') {
                Select-String -Path $log -Pattern 'NS11C injury|NS11C ground fire' | ForEach-Object Line
                return
            }
            if ($Sight -and $raw -match 'NS11B sight verified') {
                Select-String -Path $log -Pattern 'NS11B sight|NS11 suppression|NS11C approach' | ForEach-Object Line
                return
            }
            if ($raw -match 'NS11B keys verified') {
                $probe=[regex]::Match($raw,'NS11B ready loaded=1 seed=\d+ parity=([-\d.]+),([-\d.]+)')
                if (!$probe.Success) { throw "Model unavailable in $log" }
                $scores=(Get-Content "$model/report.json" -Raw | ConvertFrom-Json).parity.scores
                foreach ($i in 0,1) {
                    if ([Math]::Abs([double]$probe.Groups[$i+1].Value-$scores[$i]) -gt .00005) { throw 'Network parity failed' }
                }
                foreach ($mode in 0,1) {
                    if ($raw -notmatch "NS11B trial seed=$Seed learned=$mode choices=[1-9]") { throw "Missing trial $mode" }
                }
                Select-String -Path $log -Pattern 'NS11B (sample|trial|ready|keys)|NS11C walk' | ForEach-Object Line
                return
            }
        }
        Start-Sleep -Milliseconds 350
    }
    throw "Guard check incomplete in $log"
} finally {
    if (!$p.HasExited) { Stop-Process -InputObject $p }
}
