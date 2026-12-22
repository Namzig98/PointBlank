param([switch]$Order,[switch]$Yard,[switch]$Risk,[switch]$Panel,[switch]$Cut,[switch]$Crew,[switch]$High,[switch]$Failures,[switch]$Contact,[switch]$Stairs,[switch]$Roster,[switch]$Awareness,[switch]$Pressure,[switch]$FullRoster,[switch]$FixedCrew=$true,[ValidateRange(1,4)][int]$Players=1,[int]$Port=18130)
if ($Panel -and ($Crew -or $Players -ne 1 -or $Stairs -or $Contact -or $Roster -or $Awareness -or $Failures -or $Pressure -or $FullRoster -or $Cut -or $High)) { throw "Run -Panel separately" }
if ($Failures -and ($FullRoster -or $Contact -or $Stairs -or $Pressure -or $Awareness -or $Roster)) { throw "Run -Failures separately" }
if ($FullRoster -and ($Crew -or $Players -ne 1 -or $Stairs -or $Awareness -or $Pressure -or $Contact -or $Roster)) { throw "Run -FullRoster separately" }
if ($Pressure -and ($Crew -or $Players -ne 1 -or $Roster -or $Awareness)) { throw "Run -Pressure separately" }
if ($Risk -and $Yard) { throw "Run -Yard separately" }
if ($Order -and ($Risk -or $Yard -or $Crew -or $Players -ne 1)) { throw "Run -Order separately" }
if ($Risk -or $Yard -or $Order) {
    if ($Panel -or $Pressure -or ($Risk -and ($Crew -or $Players -ne 1)) -or $Failures -or $Contact -or $Awareness -or $Roster -or $FullRoster) { throw "Run -Risk or -Yard separately" }
    $Stairs=$true
}
if ($Pressure) { $Stairs=$true }
if ($Awareness -and ($Crew -or $Players -ne 1 -or $Roster)) { throw "Run -Awareness separately" }
if ($Awareness -or $Roster) { $Stairs=$true }
if ($Crew) { $Players=4 }
if ($Players -in 2,3 -and !$Stairs) { throw "Intermediate crew sizes are supported by -Stairs" }
if ($Contact -and $Stairs) { throw "Run -Contact and -Stairs separately" }
$Crew=($Players -gt 1)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$ue=$env:UE_ROOT
if (!$ue) { $ue="$env:ProgramFiles\Epic Games\UE_5.9" }
if (!(Test-Path $ue)) { $ue="$HOME\Epic Games\UE_5.9" }
$exe="$ue\Engine\Binaries\Win64\UnrealEditor.exe"
$tag="Test_Night_"+[guid]::NewGuid().ToString('N').Substring(0,12)
$procs=@()
$base="/Engine/Maps/Entry?game=/Script/PointBlankRange.Dock04Mode?Garage"

function Start-NightParticipant([int]$slot,[string]$url) {
    $flags="-game -unattended -nosound -NoLiveCoding -NoRayTracing -DisablePlugins=AndroidFileServer -ModelContextProtocolPort=$($Port+10+$slot) -NoSteam -forcelogflush -Dock04Check -NightCheck -SecurityCheck -Dock04Guards -DockProfile=${tag}_$slot -log=${tag}_${pass}_$slot.log -nullrhi -port=$Port -ExecCmds=`"t.MaxFPS 30`""
    if ($Panel) { $flags+=" -NightPanel" }
    if ($Cut) { $flags+=' -NightCut' }
    if ($High) { $flags+=" -NightHigh" }
    if ($Failures) { $flags+=" -NightFailures" }
    if ($Stairs) { $flags+=" -NightStairs -NightCrew=$Players -Dock04Guards" }
    if ($FullRoster) { $flags+=" -NightFullRoster" }
    if ($Yard) { $flags+=" -NightYard"; if (!$Crew) { $flags+=" -UseFixedTimeStep -FPS=30" } }
    if ($Order) { $flags+=" -NightOrder -UseFixedTimeStep -FPS=30" }
    if ($Risk) { $flags+=" -NightRisk -UseFixedTimeStep -FPS=30" }
    if ($Pressure) { $flags+=" -NightPressure -UseFixedTimeStep -FPS=30 -Dock04Guards" }
    if ($Awareness) { $flags+=" -NightAwareness -UseFixedTimeStep -FPS=30" }
    if ($Roster) { $flags+=" -NightRoster" }
    if ($Failures -and !$Crew -and !$pass) { $flags=$flags.Replace("-nullrhi","-windowed -ResX=960 -ResY=540 -RenderOffscreen") }
    if (!$Failures -and !$Crew -and !$pass -and !$Pressure -and !$FullRoster) { $flags=$flags.Replace("-nullrhi","-windowed -ResX=1280 -ResY=800 -RenderOffscreen") }
    # The crew rescue check waits for a remote H press. Headless fixed-step
    # worlds can run through the full treatment before the client gets a frame.
    if ((!$Crew -or ($FixedCrew -and !$Failures)) -and !$Stairs) { $flags+=" -UseFixedTimeStep -FPS=30" }
    if ($pass) { $flags+=" -SliceReload" }
    Start-Process $exe -WindowStyle Hidden -PassThru -ArgumentList "`"$root\PointBlank.uproject`" $url $flags"
}
function Wait-NightEvent([string]$pattern) {
    $until=(Get-Date).AddSeconds(530)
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
# Independent solo smoke with normal survival, perception and reinforcement logic.
if ($Contact) {
    if ($Crew) { throw "Use -Contact separately from -Crew" }
    $tag=$tag.Replace("Test_Night_","NS01_")
    $pass=0
    $log="$root/Saved/Logs/${tag}_0_0.log"
    $flags="-game -unattended -nosound -NoLiveCoding -NoRayTracing -DisablePlugins=AndroidFileServer -ModelContextProtocolPort=$($Port+10) -NoSteam -forcelogflush -NightPreview -NightContact -Dock04Guards -DockProfile=$tag -log=${tag}_0_0.log -windowed -ResX=1280 -ResY=800 -RenderOffscreen -port=$Port -ExecCmds=`"t.MaxFPS 30`""
    try {
        $procs+=Start-Process $exe -WindowStyle Hidden -PassThru -ArgumentList "`"$root\PointBlank.uproject`" $base $flags"
        Wait-NightEvent "NS01 contact fire"
        Wait-NightEvent "NS11B raid choice"
        Select-String -Path $log -Pattern 'NS01 contact|NS11B raid'
    } finally {
        foreach ($proc in $procs) {
            if (!$proc.HasExited) { Stop-Process -InputObject $proc -ErrorAction SilentlyContinue }
            [void]$proc.WaitForExit(5000)
        }
    }
    return
}
foreach ($pass in 0,1) {
    if ($Stairs -and $pass) { break }
    $log="$root\Saved\Logs\${tag}_${pass}_0.log"
    Write-Host $log
    $procs=@()
    try {
        if ($Crew) {
            $procs+=Start-NightParticipant 0 "${base}?listen"
            Wait-NightEvent "IpNetDriver listening on port $Port"
            foreach ($i in 1..($Players-1)) { $procs+=Start-NightParticipant $i "127.0.0.1:$Port" }
        } else { $procs+=Start-NightParticipant 0 $base }
        if ($Panel) {
            Wait-NightEvent "NS04 panel verified"
            Select-String -Path $log -Pattern 'NS04 panel verified'
            break
        }
        if ($Stairs) {
            if ($Yard) { Wait-NightEvent "NS12 yard verified" }
            elseif ($Order) { Wait-NightEvent "NS13 order verified" }
            elseif ($Risk) { Wait-NightEvent "NS12 risk verified" }
            elseif ($Pressure) { Wait-NightEvent "NS02 pressure verified" }
            elseif ($Awareness) { Wait-NightEvent "NS01 awareness verified" }
            elseif ($Roster) { Wait-NightEvent "NS01 roster verified players=$Players" }
            else { Wait-NightEvent "NS01 stairs verified players=$Players" }
            for ($i=1;$i -lt $Players;$i++) {
                if ($Yard) {
                    if (!(Select-String -Path "$root/Saved/Logs/${tag}_0_$i.log" -Pattern "NS12 guest yard verified" -Quiet)) {
                        throw "Missing yard response or shot on guest $i"
                    }
                    continue
                }
                if (!(Select-String -Path "$root/Saved/Logs/${tag}_0_$i.log" -Pattern "NS01 replicated patrols=$($Players*2+5)" -Quiet)) {
                    throw "Missing replicated guard count on guest $i"
                }
                if (!$Roster) {
                    foreach ($post in 2,3) {
                        if (!(Select-String -Path "$root/Saved/Logs/${tag}_0_$i.log" -Pattern "NS01 guest upper fire post=$post" -Quiet)) {
                            throw "Missing elevated fire evidence for guard $post on guest $i"
                        }
                    }
                }
            }
            Select-String -Path $log -Pattern 'NS01 (attention|awareness verified|crew verified|cues verified|ascending|upper fire|descended|stairs verified|dispatch|roster verified)'
            continue
        }
        $garageCapture="$root/Saved/Screenshots/WindowsEditor/NS08_Garage.png"
        Wait-NightEvent 'NS01 bank verified'
        if (!$pass -and !$Crew -and !$Failures -and !$FullRoster) {
            # Bank verification and the screenshot request happen on the same frame.
            # Let Unreal finish writing the supplier view before stopping the process.
            $limit=(Get-Date).AddSeconds(10)
            while (!(Test-Path $garageCapture) -or (Get-Item $garageCapture).LastWriteTime -lt $procs[0].StartTime) {
                if ((Get-Date) -gt $limit) { throw "Missing fresh garage capture for $tag" }
                Start-Sleep -Milliseconds 150
            }
            Start-Sleep -Milliseconds 350
        }
        if ($Failures -and !$pass) {
            if ($Crew -and (!(Select-String -Path $log -Pattern 'NS10 rescue by teammate verified' -Quiet) -or
                !(Select-String -Path "$root/Saved/Logs/${tag}_0_[123].log" -Pattern 'NS10 guest verified treatment' -Quiet))) {
                throw "Missing replicated NS10 rescue for $tag"
            }
            foreach ($outcome in 2,3) {
                if (!(Select-String -Path $log -Pattern "Night failure verified outcome=$outcome crew=$Players" -Quiet)) {
                    throw "Missing failure settlement $outcome in $log"
                }
            }
            Select-String -Path $log -Pattern 'Night failure verified'
        } elseif (!$pass) {
            foreach ($style in "quiet","loud") {
                if (!(Select-String -Path $log -Pattern "NS02 $style verified" -Quiet)) { throw "Missing $style run" }
            }
            if (@(Select-String -Path $log -Pattern 'NS01 paid').Count -ne 2) { throw "Missing payout $log" }
            if ($Crew) {
                foreach ($i in 1..3) {
                    foreach ($run in 1,2) {
                        if (!(Select-String -Path "$root/Saved/Logs/${tag}_0_$i.log" -Pattern "NS08 guest verified run=$run " -Quiet)) {
                            throw "Missing settlement on guest $i for run $run"
                        }
                    }
                    if (!(Select-String -Path "$root/Saved/Logs/${tag}_0_$i.log" -Pattern 'NS02 guest quiet verified' -Quiet)) {
                        throw "Missing guest quiet evidence $i"
                    }
                    $expected = if ($Cut -and !$High) { 'NS12 guest alert without lockdown verified' } else { 'NS01 guest shutters verified' }
                    if (!(Select-String -Path "$root/Saved/Logs/${tag}_0_$i.log" -Pattern $expected -Quiet)) {
                        throw "Missing guest shutter evidence $i"
                    }
                }
            }
        }
        Select-String -Path $log -Pattern 'NS01 (walked|paid|bank verified)'
    } finally {
        foreach ($proc in $procs) {
            if (!$proc.HasExited) { Stop-Process -InputObject $proc -ErrorAction SilentlyContinue }
            [void]$proc.WaitForExit(5000)
        }
    }
}
