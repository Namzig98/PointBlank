# Launch one listen server and three independent game clients on this PC.
param(
    [ValidateRange(1024,65535)][int]$Port=17977,
    [ValidateRange(20,144)][int]$FPS=30,
    [ValidateRange(1,720)][int]$Rounds=12,
    [ValidateSet('Local','Typical','Impaired','Poor','Stress')][string]$Profile='Local',
    [switch]$MemoryCache, [switch]$Impaired
)
if ($Impaired) { $Profile = 'Impaired' }
$lag, $loss = @{Local=0,0; Typical=40,1; Impaired=50,2; Poor=75,3; Stress=250,10}[$Profile]
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$engine = $env:UE_ROOT
if (!$engine) {
    $engine = @("$env:ProgramFiles\Epic Games\UE_5.9", "$HOME\Epic Games\UE_5.9") |
        Where-Object { Test-Path "$_\Engine\Binaries\Win64\UnrealEditor.exe" } | Select-Object -First 1
}
$exe = "$engine\Engine\Binaries\Win64\UnrealEditor.exe"
$run = 'PB07-' + (Get-Date -Format yyyyMMdd-HHmmss) + "-$PID-$Profile"
$logs = 0..3 | ForEach-Object { "$root\Saved\Logs\$run-$_.log" }
$processes = @()
$owners = @()
function Start-Participant($slot, $url) {
    $flags = "-game -CoopCheck -CoopRounds=$Rounds -port=$Port -nullrhi -nosound -unattended -NoLiveCoding -NoSplash -NoSteam -NoCrashDialog -forcelogflush -ExecCmds=`"t.MaxFPS $FPS`" -abslog=`"$($logs[$slot])`""
    if ($Profile -eq 'Stress') { $flags += ' -CoopStress' }
    if ($MemoryCache) { $flags += " -DDC-ForceMemoryCache -NoZenAutoLaunch -NoShaderCompile" }
    if ($lag) { $flags += " -PktLag=$lag -PktLoss=$loss" }
    Start-Process $exe -WindowStyle Hidden -PassThru -ArgumentList "`"$root\PointBlank.uproject`" $url $flags"
}
function Wait-ForLog($path, $pattern, $timeout) {
    $until = (Get-Date).AddSeconds($timeout)
    do {
        if ($processes | Where-Object HasExited) { throw "Process exited early. Inspect $run logs." }
        if ((Test-Path $path) -and (Select-String -Path $path -Pattern $pattern -Quiet)) { return }
        Start-Sleep 1
    } while ((Get-Date) -lt $until)
    throw "Timeout waiting for $pattern in $path"
}
$report = [ordered]@{
    run=$run; profile=$Profile; outgoingDelayMs=$lag; lossPercent=$loss
    rounds=$Rounds; fps=$FPS; logs=$logs; passed=$false; failure=$null
}
$summary = "$root\Saved\Logs\$run.json"
New-Item -ItemType Directory -Force "$root\Saved\Logs" | Out-Null
Write-Output "Running $Profile ($Rounds rounds). Report $summary"
try {
    # Prevent overlapping suites from loading eight game processes and stalling simulation.
    try {
        $lock = [IO.File]::Open("$root\Saved\Logs\PB07-QA.lock", 'OpenOrCreate', 'ReadWrite', 'None')
    } catch [IO.IOException] {
        throw "Could not lock PB07-QA.lock. Check for another active suite in this checkout."
    }
    $processes += Start-Participant 0 '/Engine/Maps/Entry?game=/Script/PointBlankRange.CoopRangeMode?listen'
    Wait-ForLog $logs[0] "IpNetDriver listening on port $Port\b" 90
    Wait-ForLog $logs[0] "PB07 room ready" 60
    foreach ($slot in 1..3) {
        $processes += Start-Participant $slot "127.0.0.1:$Port"
        Start-Sleep 2
    }
    $done = "PB07 complete rounds=$Rounds targets="
    Wait-ForLog $logs[0] $done (100 + 8*$Rounds)
    foreach ($path in $logs) { Wait-ForLog $path $done 30 }
    $positions = @{}
    foreach ($path in $logs) {
        $lines = Get-Content $path
        if ($lines -match 'Fatal error|Assertion failed|LogNet: Error|Ensure condition failed|NetworkFailure|could not resolve the new relative movement base|LogNetPackageMap: Warning') {
            throw "Network or runtime error in $path"
        }
        if (@($lines -match 'PB07 room ready').Count -ne 1) { throw "Room count in $path" }
        if (@($lines -match "PB07 complete rounds=$Rounds targets=1\b").Count -ne 1) { throw "Target count in $path" }
        if ($lag -and (!($lines -match "PktLag set to $lag\b") -or !($lines -match "PktLoss set to $loss\b"))) {
            throw "Emulation missing in $path"
        }
        if ($path -eq $logs[0]) {
            if (@($lines -match 'LogNet: Join succeeded:').Count -ne 3) { throw "Expected three joins in $path" }
            $shots = @($lines -match 'PB07 shot ')
            if ($shots.Count -ne 4*$Rounds) { throw "Incorrect server shot count in $path" }
        }
        $localIds = @()
        foreach ($round in 1..$Rounds) {
            $rows = @($lines -match "PB07 round=$round ")
            if ($rows.Count -ne 4) { throw "Pawn count in $path round $round" }
            $ids = @()
            foreach ($row in $rows) {
                if ($row -notmatch 'id=(\d+) local=(\d) pos=X=([\d.-]+) Y=([\d.-]+) Z=([\d.-]+) hits=(\d+) shots=(\d+) ammo=(\d+) reloads=(\d+) busy=0 seen=(\d+) crouch=(\d) eye=([\d.]+) peak=([\d.]+) aim=(\d) fov=([\d.]+)') { throw $row }
                $ids += $Matches[1]
                $low = ($round % 3) -eq 2
                $aim = ($round % 3) -eq 0
                $fov = if ($aim) { 64 } else { 84 }
                if ([int]$Matches[14] -ne [int]$aim -or [Math]::Abs([double]$Matches[15]-$fov) -gt 0.5) {
                    throw "Aim mismatch in $path. $row"
                }
                $lane = $positions["1-$($Matches[1])-4"]
                if ($round -gt 1 -and [Math]::Abs([double]$Matches[4]-$lane-38*[int]$aim) -gt 15) {
                    throw "Strafe mismatch in $path. $row"
                }
                $height = if ($low) { 115 } else { 163 }
                if ([int]$Matches[11] -ne [int]$low -or [Math]::Abs([double]$Matches[12]-$height) -gt 0.5) {
                    throw "Stance mismatch in $path. $row"
                }
                if ($Matches[2] -eq '1') {
                    $peak = [double]$Matches[13]
                    if (($low -and $peak -gt 141) -or ($aim -and $peak -gt 150) -or ($round -eq 1 -and $peak -lt 300)) {
                        throw "Gait mismatch in $path. $row"
                    }
                }
                if ([int]$Matches[7] -ne $round -or [int]$Matches[8] -ne (3-($round%3)) -or
                    [int]$Matches[9] -ne [Math]::Floor($round/3) -or
                    [int]$Matches[10] -ne [Math]::Floor($round/3)) { throw "Weapon mismatch $row" }
                if ($Matches[2] -eq '1') { $localIds += $Matches[1] }
                $key = "$round-$($Matches[1])"
                $goal = if ($round % 2) { 20 } else { -130 }
                if ([int]$Matches[6] -ne 4*$round) { throw "Team score mismatch in $path. $row" }
                if ([Math]::Abs([double]$Matches[3]-$goal) -gt 25) { throw "Missed movement goal X=$goal in $path. $row" }
                foreach ($axis in 3..5) {
                    $value = [double]$Matches[$axis]
                    if ($path -eq $logs[0]) { $positions["$key-$axis"] = $value }
                    elseif (!$positions.ContainsKey("$key-$axis") -or [Math]::Abs($positions["$key-$axis"]-$value) -gt 2) { throw "Desync $row" }
                }
            }
            if (($ids | Sort-Object -Unique).Count -ne 4 -or $localIds.Count -ne $round) { throw "Possession in $path" }
        }
        if (@($localIds | Sort-Object -Unique).Count -ne 1) { throw "Changed possession in $path" }
        $owner = $localIds[0]
        if (@($shots -match "PB07 shot SharedTarget .*shooter=$owner\b").Count -ne $Rounds) {
            throw "Expected $Rounds hits from $owner"
        }
        Write-Output "$path local player $owner completed $Rounds rounds"
        $owners += @($localIds[0])
    }
    if (@($owners | Sort-Object -Unique).Count -ne 4) { throw 'Duplicate owners' }
    $report.passed = $true
    $report.owners = $owners
    $report.hits = $shots.Count
    Write-Output "PASS. Four distinct owners, matching movement, stances, aiming, reloads and $($shots.Count) team hits."
} catch {
    $report.failure = $_.Exception.Message
    throw
} finally {
    foreach ($proc in $processes) {
        if (!$proc.HasExited) { Stop-Process -InputObject $proc -ErrorAction SilentlyContinue }
    }
    if ($lock) { $lock.Dispose() }
    $report | ConvertTo-Json | Set-Content -Encoding UTF8 $summary
}
