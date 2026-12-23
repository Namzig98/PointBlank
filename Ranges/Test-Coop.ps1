# Launch one listen server and three independent game clients on this PC.
param(
    [ValidateRange(1024,65535)][int]$Port=17977,
    [ValidateRange(20,144)][int]$FPS=30,
    [ValidateRange(1,720)][int]$Rounds=12,
    [ValidateSet('Local','Typical','Impaired','Poor','Stress')][string]$Profile='Local',
    [ValidateRange(0,360)][int]$ClientFPS,
    [switch]$Weapons, [switch]$Benchmark, [switch]$RenderHost, [switch]$MemoryCache, [switch]$Impaired
)
if ($PSBoundParameters.ContainsKey('ClientFPS') -and !$Benchmark) { throw 'ClientFPS is for benchmarks only.' }
if ($RenderHost -and (!$Benchmark -or $MemoryCache)) { throw 'RenderHost requires Benchmark and the desktop cache.' }
if ($Benchmark -and !$PSBoundParameters.ContainsKey('FPS')) { $FPS = 120 }
if (!$PSBoundParameters.ContainsKey('ClientFPS')) { $ClientFPS = $FPS }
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
if ($Weapons) {
    if ($Benchmark -or $Profile -ne 'Local') { throw 'Weapons is a two-peer local timing check.' }
    $run += '-Weapons'
}
if ($Benchmark) { $run += '-Bench' }
$last = if ($Weapons) { 1 } else { 3 }
$logs = 0..$last | ForEach-Object { "$root\Saved\Logs\$run-$_.log" }
$processes = @()
$owners = @()
function Start-Participant($slot, $url) {
    # Editor processes share the host but need individual local tool listeners.
    $toolPort=if ($Port -le 65522) { $Port+10+$slot } else { $Port-10-$slot }
    $flags = "-game -CoopCheck -CoopRounds=$Rounds -port=$Port -ModelContextProtocolPort=$toolPort -nullrhi -nosound -unattended -NoLiveCoding -NoSplash -NoSteam -NoCrashDialog -forcelogflush -ExecCmds=`"t.MaxFPS $FPS`" -abslog=`"$($logs[$slot])`""
    if ($Benchmark -and $slot -gt 0) { $flags = $flags.Replace("t.MaxFPS $FPS","t.MaxFPS $ClientFPS") }
    if ($Weapons) { $flags += ' -CoopWeaponCheck' }
    if ($Benchmark) { $flags += ' -CoopBench' }
    if ($RenderHost -and $slot -eq 0) {
        $flags = $flags.Replace('-nullrhi','-windowed -ResX=1280 -ResY=720 -NoVSync')
        return Start-Process $exe -PassThru -ArgumentList "`"$root\PointBlank.uproject`" $url $flags"
    }
    if ($lag -and !$Benchmark) { $flags += ' -CoopLocalClock' }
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
    rounds=$Rounds; fps=$FPS; performance=@(); logs=$logs; passed=$false; failure=$null
}
$summary = "$root\Saved\Logs\$run.json"
New-Item -ItemType Directory -Force "$root\Saved\Logs" | Out-Null
if ($Weapons) { Write-Output "Running two-player weapon check. Report $summary" }
elseif ($Benchmark) { Write-Output "Running $Profile ragdoll benchmark. Report $summary" }
else { Write-Output "Running $Profile ($Rounds rounds). Report $summary" }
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
    foreach ($slot in 1..$last) {
        $processes += Start-Participant $slot "127.0.0.1:$Port"
        Start-Sleep 2
    }
    if ($Weapons) {
        foreach ($path in $logs) {
            Wait-ForLog $path 'PB07 weapons complete' 75
            $lines = Get-Content $path
            $kicks = @($lines -match 'PB07 kick number=' | ForEach-Object { ($_ -split 'number=')[1].Split(' ')[0] })
            if (($kicks -join ',') -ne ((1..75) -join ',')) { throw "Missing or duplicate recoil in $path" }
            if ($lines -match 'Fatal error|Assertion failed|LogNet: Error|Ensure condition failed|NetworkFailure' -or
                @($lines -match 'PB07 weapon t=').Count -ne 12 -or
                !($lines -match 'PB07 weapon t=25\..*slot=1 shots=75 ammo=30 busy=0 reloads=3')) {
                throw "Weapon state mismatch in $path"
            }
        }
        $server = Get-Content $logs[0]
        foreach ($reason in 'empty','reloading') {
            if (@($server -match "PB07 blocked $reason ").Count -ne 1) { throw "Expected one $reason rejection" }
        }
        $report.Remove('rounds')
        $report.passed = $true
        Write-Output 'PASS. Both peers agree on 75 shots, three magazines, interrupted reload and three refills.'
        return
    }
    if ($Benchmark) {
        $report.renderHost = [bool]$RenderHost
        $report.clientFPS = $ClientFPS
        $report.Remove('rounds')
        $failures = @()
        foreach ($path in $logs) {
            Wait-ForLog $path 'PB06 complete' 180
            $lines = Get-Content $path
            if ($lines -match 'Fatal error|Assertion failed|LogNet: Error|Ensure condition failed|NetworkFailure|PB06 miss') {
                $failures += "Runtime or trace failure in $path"
            }
            foreach ($stage in 1..10) {
                $owners = @($lines -match "PB07 impact body=$stage " | ForEach-Object {
                    ($_ -split 'shooter=')[1].Split(' ')[0]
                } | Sort-Object -Unique)
                if ($owners.Count -ne 4) { $failures += "Expected 4 shooters for wave $stage in $path" }
            }
            $results = @($lines -match 'PB06 result ')
            if ($results.Count -ne 10) { $failures += "Missing wave in $path" }
            $expected = 0
            foreach ($line in $results) {
                ++$expected
                $row = [ordered]@{peer=[array]::IndexOf($logs,$path)}
                foreach ($pair in (($line -replace '^.*PB06 result ','') -split ' ')) {
                    $key,$value = $pair.Split('=')
                    $row[$key] = [double]$value
                }
                $report.performance += $row
                $n = if ($row.stage -le 3 -or $row.stage -eq 10) {5} elseif ($row.stage -le 6) {10} else {20}
                if ($row.stage -ne $expected -or $row.minUpdates -lt 3) { $failures += "Missing stage or pose updates $line" }
                if ($RenderHost -and $row.peer -eq 0 -and $row.gpuMs -le 0) { $failures += "Missing GPU timing $line" }
                if ($row.count -ne $n -or $row.falls -ne $n -or $row.hits -ne $n -or
                    ($row.peer -eq 0 -and $row.awake -ne $n)) { $failures += "Body mismatch $line" }
                if ($row.stage -lt 10 -and ($row.fps -lt 60 -or $row.p95 -gt 16.67)) { $failures += "Frame budget exceeded $line" }
                if ($row.stage -eq 10 -and $row.peer -eq 0 -and $row.fps -gt 4) { $failures += "Missing throttle $line" }
            }
        }
        if ($failures.Count) { throw ($failures -join [Environment]::NewLine) }
        $report.passed = $true
        Write-Output 'PASS. Four peers, 5/10/20 bodies and low-FPS recovery.'
        return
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
            $blocked = @($lines -match 'PB07 blocked ')
            $shots = @($lines -match 'PB07 shot ')
            if ($shots.Count -ne 4*$Rounds) { throw "Incorrect server shot count in $path" }
        }
        $events = @($lines -match 'PB07 impact ' | ForEach-Object { $_ -replace '^.*PB07 impact ','' })
        if ($events.Count -ne 4*$Rounds) {
            $failure = "$($events.Count)/$(4*$Rounds) impacts in $path."
            if ($path -eq $logs[0]) {
                # A late shot at the standing aim point can hit the room after the body drops.
                # Keep the strict hit count, but distinguish a server miss from a lost event.
                $round = 1
                $lastFall = 0
                foreach ($line in $lines) {
                    if ($line -match 'PB07 round=(\d+) ') { $round = 1 + [int]$Matches[1] }
                    if ($line -match 'PB07 fall body=(\d+) ') { $lastFall = [int]$Matches[1] }
                    if ($line -match 'PB07 shot (?!SharedTarget )(\S+) hits=\d+ shooter=(\d+)') {
                        $failure += " First miss in round $round. Shooter $($Matches[2]) hit $($Matches[1])"
                        if ($lastFall -eq $round) { $failure += ' after the fall' }
                        $failure += '.'
                        break
                    }
                }
                $disagree = foreach ($peer in $logs[1..3]) {
                    $remote = (Get-Content -LiteralPath $peer) -match 'PB07 impact ' -replace '^.*PB07 impact ', ''
                    if (($remote -join '|') -ne ($events -join '|')) { $peer }
                }
                if ($disagree) { $failure += " Impact sequences differ in $($disagree -join ', ')." }
                else { $failure += ' All four impact sequences match.' }
            }
            throw $failure
        }
        if ($path -eq $logs[0]) { $authority = $events }
        if (($events -join '|') -ne ($authority -join '|')) { throw "Impact sequence mismatch in $path" }
        foreach ($body in 1..$Rounds) {
            $volley = @($events -match "^body=$body ")
            $shooters = @($volley | ForEach-Object { ($_ -split 'shooter=')[1].Split(' ')[0] } | Sort-Object -Unique)
            if ($volley.Count -ne 4 -or $shooters.Count -ne 4 -or
                @($lines -match "PB07 fall body=$body ").Count -ne 1) { throw "Missing fall or shooter for body $body in $path" }
        }
        $perf = @($lines -match 'PB07 perf ')
        if ($perf.Count -ne 1) { throw "Missing performance report in $path" }
        $report.performance += ($perf[0] -replace '^.*PB07 perf ', '')
        $localIds = @()
        foreach ($round in 1..$Rounds) {
            $rows = @($lines -match "PB07 round=$round ")
            if ($rows.Count -ne 4) { throw "Pawn count in $path round $round" }
            $ids = @()
            foreach ($row in $rows) {
                if ($row -notmatch 'id=(\d+) local=(\d) pos=X=([\d.-]+) Y=([\d.-]+) Z=([\d.-]+) hits=(\d+) shots=(\d+) ammo=(\d+) reloads=(\d+) busy=0 seen=(\d+) crouch=(\d) eye=([\d.]+) peak=([\d.]+) aim=(\d) fov=([\d.]+) confirmed=(\d+) shown=(\d+) rig=1\b') { throw $row }
                if ([int]$Matches[16] -ne $round -or [int]$Matches[17] -ne $round) { throw "Shot feedback mismatch $row" }
                $ids += $Matches[1]
                $low = ($round % 3) -eq 2
                $aim = ($round % 3) -eq 0
                $fov = if ($aim) { 60 } else { 84 }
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
                if ([int]$Matches[7] -ne $round -or [int]$Matches[8] -ne (15-($round%3)) -or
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
        if (@($blocked -match "PB07 blocked reloading shooter=$owner\b").Count -ne [Math]::Floor($Rounds/3)) {
            throw "Expected one rejected shot during each reload from $owner"
        }
        $owners += @($localIds[0])
    }
    if (@($owners | Sort-Object -Unique).Count -ne 4) { throw 'Duplicate owners' }
    $report.passed = $true
    $report.owners = $owners
    $report.hits = $shots.Count
    Write-Output "PASS. Four distinct owners, matching ragdoll impacts, movement, stances, aiming, reloads and $($shots.Count) team hits."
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
