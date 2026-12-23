param([ValidateSet('Bolt','Drill','Mark','Lure','Defense','Lockdown')][string]$Interaction,[switch]$LateLoad,[switch]$CrewVitals,[switch]$LeaveDuringLoad,[switch]$LoadingImages,[switch]$DelayGuest,[switch]$StockRendering,[switch]$FullHD,[ValidateSet('1280x720','2560x1080')][string]$ReviewSize,[switch]$DefaultRHI,[switch]$TeamEntry,[switch]$LostAck,[switch]$LiveRaid,[switch]$LeaveOnRetry,[switch]$Compact,[switch]$PeerView,[switch]$NoCaptures,[string]$WindowsGame,[switch]$Impaired,[switch]$Realtime,[switch]$Departure,[switch]$Session,[switch]$SaveRetry,[switch]$SplitOrder,[switch]$Audio,[ValidateRange(-1,999999)][int]$GuardSeed=-1,[switch]$Order,[switch]$Yard,[switch]$Risk,[switch]$Panel,[switch]$Cut,[switch]$Crew,[switch]$High,[switch]$Failures,[switch]$Contact,[switch]$Stairs,[switch]$Roster,[switch]$Awareness,[switch]$Pressure,[switch]$FullRoster,[switch]$FixedCrew,[ValidateRange(1,4)][int]$Players=1,[int]$Port=18130)
if ($Interaction) {
    $allowed='Interaction','Audio','Port','WindowsGame','DefaultRHI','FullHD','Compact'
    if ($Interaction -in 'Bolt','Drill') { $allowed+='Crew' }
    if ($Interaction -eq 'Drill') { $allowed+='Pressure' }
    if ($Interaction -eq 'Mark') { $CrewVitals=$true }
    if ($Interaction -in 'Defense','Lockdown') { $Pressure=$true }
    if ($Interaction -in 'Bolt','Lure') { $Stairs=$true }
    if ($Interaction -ne 'Mark') { $allowed+='GuardSeed' }
    if ($Crew) { $allowed+='Impaired' }
    if ($PSBoundParameters.Keys | Where-Object { $_ -notin $allowed }) { throw 'Run -Interaction separately. Use -Crew for Bolt and Drill.' }
}
if ($CrewVitals) {
    $options='Interaction','Audio','CrewVitals','FullHD','Compact','DefaultRHI','StockRendering','WindowsGame','Port','Players'
    if (($PSBoundParameters.Keys | Where-Object { $_ -notin $options }) -or
        ($PSBoundParameters.ContainsKey('Players') -and $Players -ne 2)) { throw 'Run -CrewVitals separately with two players.' }
    $Players=2
}
if ($LeaveDuringLoad) {
    if ($Session -or $Departure -or $SplitOrder -or $DelayGuest) { throw 'Run -LeaveDuringLoad separately.' }
    $Crew=$true
    $Stairs=$true
}
if ($LoadingImages) {
    if ($Crew) {
        if (!$WindowsGame -or !($Departure -or $LeaveDuringLoad) -or $FixedCrew) {
            throw 'Use -LoadingImages with a staged real-time -Crew -Departure or -LeaveDuringLoad.'
        }
    } elseif (!$Session -or $NoCaptures -or $Realtime) {
        throw 'Use -LoadingImages with a fixed-step rendered solo -Session.'
    }
}
if ($DelayGuest -and (!$Crew -or (!$Session -and !$Departure))) { throw 'Use -DelayGuest with -Crew and -Session or -Departure.' }
if ($FullHD -and $Compact) { throw 'Select one resolution.' }
if ($ReviewSize) {
    # Fixed route with the same cameras at 16:9 and ultrawide. This is a visual check.
    $allowed='ReviewSize','DefaultRHI','GuardSeed','WindowsGame','Port'
    if ($PSBoundParameters.Keys | Where-Object { $_ -notin $allowed }) {
        throw 'Use -ReviewSize on a solo visual run with optional -WindowsGame, -GuardSeed, -DefaultRHI and -Port.'
    }
}
if ($TeamEntry -and (!$Session -or !$Crew -or $SplitOrder)) { throw 'Use -TeamEntry with -Crew -Session.' }
# The host's map travel countdown advances in simulation seconds, while
# connection teardown and network delivery use real time. Four unthrottled
# processes can finish the countdown before a guest gets ClientTravel.
# Keep -FixedCrew opt-in for stress tests. Live crew input always runs in sync.
if ($Crew -and ($Session -or $Departure) -and (!$FixedCrew -or $TeamEntry)) { $Realtime=$true }
if ($LostAck -and ((!$Session -and !$SplitOrder) -or $LeaveOnRetry)) { throw 'Use -LostAck with -Session or -SplitOrder without -LeaveOnRetry' }
if ($LiveRaid -and (!$Session -or $Cut -or $High)) { throw 'Use -LiveRaid with -Session through Loading' }
if ($LeaveOnRetry -and (!$SplitOrder -or !$SaveRetry -or $PeerView)) { throw 'Use -LeaveOnRetry with -SplitOrder -SaveRetry and without -PeerView' }
if ($LateLoad -and (!$SplitOrder -or !$WindowsGame -or $PeerView -or $LeaveOnRetry -or $FixedCrew)) {
    throw 'Use -LateLoad with -SplitOrder and -WindowsGame, without -PeerView, -FixedCrew or -LeaveOnRetry.'
}
if ($PeerView -and !$SplitOrder) { throw 'Use -PeerView with -SplitOrder' }
if ($NoCaptures -and (!$Session -or $Crew)) { throw 'Use -NoCaptures for solo -Session pacing' }
if ($Impaired -and !($SplitOrder -or ($Crew -and ($Departure -or $Interaction -in 'Bolt','Drill')))) { throw 'Use -Impaired for split orders, crew departure or crew interactions.' }
if ($Realtime -and !($Session -or $Departure)) { throw 'Use -Realtime with -Session or -Departure' }
if ($Departure -and ($Session -or $SplitOrder -or $Cut -or $High -or $SaveRetry)) { throw 'Run -Departure separately' }
if (($Session -or $SplitOrder -or $Departure) -and ($Order -or $Yard -or $Risk -or $Panel -or $Failures -or $Contact -or $Stairs -or $Pressure -or $Awareness -or $Roster -or $FullRoster)) {
    throw 'Run -Session, -Departure or -SplitOrder separately from focused checks'
}
if ($SaveRetry -and !$Session -and !$SplitOrder) { throw 'Use -SaveRetry with -Session or -SplitOrder' }
if ($SplitOrder) {
    if ($Session -or $Cut -or $High) { throw 'Run -SplitOrder separately' }
    $Crew=$true
    $Stairs=$true
}
if ($Audio -and $Interaction -ne 'Mark' -and ($Crew -or $Players -ne 1 -or $Contact -or $Pressure -or $FullRoster)) { throw 'Use -Audio in a rendered solo test' }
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
if ($Players -in 2,3 -and !$Stairs -and !$CrewVitals) { throw "Intermediate crew sizes are supported by -Stairs" }
if ($Contact -and $Stairs) { throw "Run -Contact and -Stairs separately" }
$Crew=($Players -gt 1)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$ue=$env:UE_ROOT
if (!$ue) { $ue="$env:ProgramFiles\Epic Games\UE_5.9" }
if (!(Test-Path $ue)) { $ue="$HOME\Epic Games\UE_5.9" }
$exe="$ue\Engine\Binaries\Win64\UnrealEditor.exe"
$tag="Test_Night_"+[guid]::NewGuid().ToString('N').Substring(0,12)
$screenDir="$root/Saved/Screenshots/WindowsEditor"
if ($WindowsGame) {
    if ($Contact) { throw 'Use the editor for the separate Night Preview contact check.' }
    $exe=(Resolve-Path -LiteralPath $WindowsGame -ErrorAction Stop).Path
    $inner=Join-Path (Split-Path -Parent $exe) 'PointBlank/Binaries/Win64/PointBlank.exe'
    if (Test-Path -LiteralPath $inner -PathType Leaf) { $exe=$inner }
    $userDir="$root/Saved/Playtests/VS-02/$tag"
    $screenDir=if ($PeerView) { "$userDir/Peer1/Saved/Screenshots/Windows" } else { "$userDir/Saved/Screenshots/Windows" }
    New-Item -ItemType Directory -Path $userDir | Out-Null
}
$procs=@()
$base="/Engine/Maps/Entry?game=/Script/PointBlankRange.Dock04Mode?Garage"

function Start-NightParticipant([int]$slot,[string]$url) {
    $flags="-game -unattended -nosound -NoLiveCoding -NoRayTracing -DisablePlugins=AndroidFileServer -ModelContextProtocolPort=$($Port+10+$slot) -NoSteam -forcelogflush -Dock04Check -NightCheck -SecurityCheck -Dock04Guards -DockProfile=${tag}_$slot -log=${tag}_${pass}_$slot.log -nullrhi -port=$Port -ExecCmds=`"t.MaxFPS 30`""
    if ($LeaveDuringLoad -and $slot -eq 3) { $flags+=" -DockHoldSeat=90" }
    if ($DelayGuest -and $slot -eq 3 -and !$pass) { $flags+=" -DockHoldSeat=2.0" }
    if ($LoadingImages -and !$pass) {
        $flags+=" -DockLoadImages"
        if ($Crew) { $flags=$flags.Replace("-nullrhi","-windowed -ResX=960 -ResY=540 -RenderOffscreen") }
    }
    if ($Impaired) { $flags+=" -PktLag=50 -PktLoss=2" }
    if ($Session -or $Departure -or $SplitOrder) { $flags+=" -SliceReview" }
    if ($Session) { $flags+=" -SliceSession" }
    if ($TeamEntry -and !$pass) {
        $flags+=if ($slot) { " -StaffCrew=$slot" } else { ' -StaffCrew' }
    }
    if ($LiveRaid) { $flags+=" -NightLive" }
    if ($CrewVitals) { $flags=$flags.Replace("-nullrhi","-NightCrewVitals -windowed -ResX=1280 -ResY=800 -RenderOffscreen") }
    if ($Interaction) {
        $flags+=" -Night${Interaction}Check"
        if ($Interaction -in 'Bolt','Drill' -and $slot) {
            $flags=$flags.Replace("-nullrhi","-windowed -ResX=1280 -ResY=800 -RenderOffscreen")
        }
    }
    if ($Departure) { $flags+=" -NightDeparture" }
    if ($SaveRetry -and !$pass) { $flags+=" -SliceIOCheck"; if ($Session) { $flags+=" -SliceShortWrite" } }
    if ($LostAck -and !$pass) { $flags+=" -SliceLostAck" }
    if ($SplitOrder) { $flags+=" -NightSplitOrder" }
    if ($LateLoad -and !$pass) {
        $flags+=" -NightLateLoad"
        if ($slot) { $flags=$flags.Replace("-nullrhi","-windowed -ResX=960 -ResY=540 -RenderOffscreen") }
    }
    if ($LeaveOnRetry -and !$pass) { $flags+=" -NightLeaveOnRetry" }
    if ($NoCaptures) { $flags+=" -SliceNoCaptures" }
    if ($PeerView -and !$pass) {
        $flags+=" -NightPeerView"
        if ($slot -eq 1) { $flags=$flags.Replace("-nullrhi","-NightWitness -windowed -ResX=1280 -ResY=800 -RenderOffscreen") }
    }
    if ($Audio -and !$slot -and !$pass) { $flags=$flags.Replace("-nosound","-Dock04Audio -AudioMixer -UseSound -ini:Engine:[Audio]:UnfocusedVolumeMultiplier=1.0") }
    if ($GuardSeed -ge 0) { $flags+=" -GuardSeed=$GuardSeed" }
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
    if ($StockRendering) { $flags+=" -StockRendering" }
    if ($DefaultRHI) { $flags=$flags.Replace("-NoRayTracing","") }
    if ($ReviewSize) {
        $width,$height=$ReviewSize -split 'x'
        $flags=$flags.Replace("-ResX=1280 -ResY=800","-ResX=$width -ResY=$height")
    }
    if ($FullHD) { $flags=$flags.Replace("-ResX=1280 -ResY=800","-ResX=1920 -ResY=1080") }
    if ($Compact) { $flags=$flags.Replace("-ResX=1280 -ResY=800","-ResX=960 -ResY=540") }
    if ($Realtime -and !$Crew -and !$pass) { $flags=$flags.Replace("t.MaxFPS 30","t.MaxFPS 60") }
    if (!$Realtime -and !$Impaired -and (!$Crew -or ($FixedCrew -and !$Failures)) -and !$Stairs) { $flags+=" -UseFixedTimeStep -FPS=30" }
    if ($pass) { $flags+=" -SliceReload" }
    if ($WindowsGame) {
        # Use the packaged default. A listen server only needs a listen URL.
        $connect=if ($slot) { $url } elseif ($Crew) { '/Engine/Maps/Entry?listen' } else { '' }
        $argsGame=$flags.Replace("-log=${tag}_${pass}_$slot.log","")
        $peerDir=if ($slot) { "$userDir/Peer$slot" } else { $userDir }
        $peerLog="$root/Saved/Logs/${tag}_${pass}_$slot.log"
        return Start-Process $exe -WindowStyle Hidden -PassThru -ArgumentList "$connect $argsGame -UserDir=`"$peerDir`" -abslog=`"$peerLog`""
    }
    Start-Process $exe -WindowStyle Hidden -PassThru -ArgumentList "`"$root\PointBlank.uproject`" $url $flags"
}
function Test-RetryJournal([int]$runs) {
    if ($pass) { return }
    if ($LostAck) {
        # No kit debit on the Tutorial loaner. Every other commit must have
        # reached disk exactly once, including writes retried after rejection.
        $expected=($runs*2-[int][bool]$Session)*$Players
        $readbacks=@(Select-String -LiteralPath $log -Pattern 'VS02 save readback written=1 matches=1')
        if ($readbacks.Count -ne $expected) { throw "Expected $expected verified readbacks in $log" }
        Write-Host "Verified $expected saves after lost acknowledgement"
    }
    if (!$SaveRetry) { return }
    if ($Session) {
        $short=@(Select-String -LiteralPath $log -Pattern 'VS02 short write staged=1 preserved=1')
        if ($short.Count -ne $runs*$Players) { throw "Incomplete interrupted-save coverage in $log" }
        Write-Host "Verified $($short.Count) interrupted receipts left all original bytes intact"
    }
    foreach ($phase in 0,1) {
        $events=@(Select-String -LiteralPath $log -Pattern "VS02 refused save receipt=$phase ")
        if ($events.Count -ne $runs*$Players) { throw "Missing write rejection for phase $phase in $log" }
    }
    if (@(Select-String -LiteralPath $log -Pattern 'VS02 retried receipts pending=0').Count -ne $runs) {
        throw "Expected $runs complete save recoveries in $log"
    }
    Write-Host "Verified write recovery across $Players profiles and $runs deployments"
}
function Test-LoadingCards {
    $stages=if ($Session) { 'garage','tutorial','night' } else { 'garage','night' }
    foreach ($slot in 0..($Players-1)) {
        $folder=if (!$slot) { $screenDir } else { "$userDir/Peer$slot/Saved/Screenshots/Windows" }
        $path=Join-Path $root "Saved/Logs/$($tag)_0_$slot.log"
        $peer=Get-Content -LiteralPath $path
        foreach ($scene in $stages) {
            $card=Get-Item -LiteralPath "$folder/DockLoad_$scene.png"
            if ($card.LastWriteTime -lt $procs[0].StartTime -or $card.Length -lt 10240) { throw "Missing screen for $scene in $path" }
            $job=@{ garage=0; tutorial=5; night=6 }[$scene]
            if (!($peer -match "DockScreen job=$job art=1 mark=1") -or $peer -match 'DockLoad warmup limit') {
                throw "Incomplete loading screen for $scene in $path"
            }
            if ($WindowsGame -and !($peer -match "DockScreen blocking job=$job")) { throw "Missing map loading screen for $scene in $path" }
        }
    }
}
function Get-ReleaseTime([string]$line) {
    if ($line -notmatch ' counter=([0-9]+\.[0-9]+) ') { throw "Missing release counter in $line" }
    [double]::Parse($Matches[1],[cultureinfo]::InvariantCulture)
}
function Test-DeploymentTrace {
    if ($pass -or !($Session -or $Departure)) { return }
    $runs=if ($Session) { 3 } else { 5 }
    $lines=Get-Content -LiteralPath $log
    if (@($lines -match "DockLoad synchronized stage=(tutorial|night) ready=$Players seats=$Players deadline=0\.00 ").Count -ne $runs) {
        throw "Expected $runs synchronizations before the clock in $log"
    }
    $frozen=@($lines -match 'DockLoad frozen stage=(tutorial|night) posts=')
    if ($frozen.Count -ne $runs) { throw "Missing pre-start guard check in $log" }
    if ($LiveRaid -and @($frozen -match "stage=night posts=$(7+2*($Players-1))$").Count -ne 2) {
        throw "Wrong initial live guard count in $log"
    }
    $start=@($lines -match 'DockLoad release stage=(tutorial|night) |NS12 raid clock seconds=')
    if ($start.Count -ne 2*$runs) { throw "Incomplete or duplicated raid start in $log" }
    $targets=@()
    $releaseTimes=@()
    $maxLagMs=0
    for ($j=0;$j -lt $runs;++$j) {
        $stage=if ($Session -and !$j) { 'tutorial' } else { 'night' }
        $length=if ($stage -eq 'tutorial') { 300 } else { 600 }
        if ($start[2*$j] -notmatch "DockLoad release stage=$stage .* at=([0-9.]+)$") { throw "Out-of-order release in $log" }
        $targets+=$Matches[1]
        $releaseTimes+=Get-ReleaseTime $start[2*$j]
        if ($start[2*$j+1] -notmatch "NS12 raid clock seconds=$length ") { throw "Wrong clock after release in $log" }
    }
    foreach ($slot in 0..($Players-1)) {
        $path=Join-Path $root "Saved/Logs/$($tag)_0_$slot.log"
        $peer=Get-Content -LiteralPath $path
        if ($peer -match 'DockLoad (warmup limit|absent)|Dock loading artwork unavailable|Surface fallback|Failed to compile Material|Ensure condition failed|Fatal error') {
            throw "Degraded load in $path"
        }
        $releases=@($peer -match "DockLoad release stage=(tutorial|night) .* ready=$Players seats=$Players ")
        if ($releases.Count -ne $runs) { throw "Incomplete scene release in $path" }
        for ($j=0;$j -lt $runs;++$j) {
            if (!$releases[$j].EndsWith(" at=$($targets[$j])")) { throw "Different release time in $path" }
            # Use the common Windows performance counter sampled on the game
            # thread. Log writer timestamps can drift during a heavy load.
            $ms=[math]::Round(1000*((Get-ReleaseTime $releases[$j])-$releaseTimes[$j]),3)
            if ($ms -lt 0) { throw "Client released before server in $path" }
            $maxLagMs=[math]::Max([double]$maxLagMs,$ms)
        }
        $acks=@($peer -match "DockLoad equipped stage=(tutorial|night) .* pawns=$Players .* pso=0 assets=0 ")
        if ($acks.Count -ne $runs) { throw "Incomplete warmups in $path" }
        if ($DelayGuest -and $slot -eq 3) {
            if (@($peer -match 'DockLoad delayed stage=').Count -ne $runs) { throw "Missing delayed client in $path" }
            foreach ($ack in $acks) {
                if ($ack -notmatch 'age=([0-9.]+)' -or [double]::Parse($Matches[1],[cultureinfo]::InvariantCulture) -lt 2) {
                    throw "Early client acknowledgement in $path"
                }
            }
        }
    }
    if ($LoadingImages) { Test-LoadingCards }
    Write-Host "Verified $runs shared starts, full clocks, frozen posts and $Players equipped players. Maximum local release gap $maxLagMs ms."
}
function Test-StagedSession {
    if (!$WindowsGame -or !$Session -or $pass) { return }
    $lines=Get-Content -LiteralPath $log
    foreach ($marker in 'NS06 slab installed','NS06 timber pallets [1-9]','NS06 forklifts [1-9]',
        'NS06 workshop ChargerBank','NS06 workshop Workbench','NS06 shutter LoadingShutter',
        'NS06 shutter PayrollShutter','NS06 shutter ServiceShutter','NS06 roof:', 'NS01 warehouse ready authority=1') {
        if (@($lines -match $marker).Count -ne 2) { throw "Expected $marker in both deployments. Check $log" }
    }
    foreach ($marker in 'NS11B raid policy .+ verified','NS11D raid policy .+ verified',
        'NS06 rack loads [1-9]','First-person reload Pistol loaded','PSOPrecache[.]ProxyCreationStrategy:0',
        'PSOPrecaching[.]MinPriorityForActivePrecacheRequests:2') {
        if (!($lines -match $marker)) { throw "Missing $marker in $log" }
    }
    if (!$Crew) {
        # The Windows review preset retains dynamic and contact shadows without
        # using the virtual shadow culling and projection passes that faulted.
        foreach ($stage in 'garage','tutorial','night') {
            if (!($lines -match "SliceRender stage=$stage .* shadow=[1-9] vsm=0 contact=1 ")) { throw "Unexpected Windows shadow path in $stage" }
        }
        foreach ($job in 0,5,6) {
            if (!($lines -match "DockScreen job=$job art=1 mark=1")) { throw "Missing loading artwork for $job in $log" }
        }
        if (!$StockRendering) {
            foreach ($stage in 'garage','tutorial','night') {
                if (!($lines -match "SliceRender stage=$stage assigned .*M_PB_GloveDetail=.*M_PB_Hardware=")) { throw "Missing player materials in $stage" }
            }
            foreach ($asset in 'M_PB_FruitFloorDetail','M_PB_WarehouseDetail','M_PB_DockForkliftDetail','M_PB_ShutterDetail','M_PB_WorkshopDetail') {
                if (@($lines -match "SliceRender stage=night assigned .*$asset=").Count -ne 2) { throw "Missing $asset in $log" }
            }
            foreach ($env in 'rig=0 environment=SunsetAmbientCubemap','rig=1 environment=DaylightAmbientCubemap','rig=2 environment=SunsetAmbientCubemap') {
                if (!($lines -match "Slice lighting $env")) { throw "Missing $env in $log" }
            }
        }
    }
    if ($NoCaptures -and ($lines -match 'Tracing Screenshot')) { throw "Unexpected capture in $log" }
    if (!$Crew -and !$NoCaptures) {
        foreach ($name in 'KillhousePlan','TrainingBrief0','TrainingBox','NS01_0_Receiving',
            'NS01_0_Before','NS01_0_Pack','NS01_1_Security','NS08_Return_0','NS08_Return_1','NS08_Garage') {
            $image=Get-Item -LiteralPath "$screenDir/$name.png"
            if ($image.LastWriteTime -lt $procs[0].StartTime -or $image.Length -lt 1024) {
                throw "Stale or incomplete capture $image"
            }
        }
    }
    Write-Host 'Windows content, both warehouse loads and guard policies verified'
}
function Test-CrewVitals {
    # Both views render. Wait for independent completion markers and refuse
    # cached captures from a different raid, including concurrent editor runs.
    $logs=@($log,"$root/Saved/Logs/${tag}_0_1.log")
    $limit=(Get-Date).AddSeconds(180)
    do {
        if (@($procs | Where-Object HasExited).Count) { throw "CrewVitals process exited early for $tag" }
        if ((Get-Date) -gt $limit) { throw "Timed out waiting for CrewVitals. See $($logs -join ', ')" }
        Start-Sleep -Milliseconds 350
        if (!(Test-Path -LiteralPath $logs[1])) { continue }
        if (Select-String -LiteralPath $logs -Pattern 'Error:|Ensure condition failed|Fatal error' -Quiet) { throw "Check logs for $tag" }
        $done=@(Select-String -LiteralPath $logs -Pattern 'UI02 vitals (Host|Guest) verified')
    } until ($done.Count -ge 2)

    $states=@('Healthy hp=100 life=0','Hit hp=88 life=0','Critical hp=28 life=0','Down hp=0 life=1',
        'Rescued hp=48 life=0','DownAgain hp=0 life=1','Dead hp=0 life=2','Leaving hp=0 life=2','Receipt hp=0 life=2')
    $expected=if ($FullHD) { '1920x1080' } elseif ($Compact) { '960x540' } else { '1280x800' }
    Add-Type -AssemblyName System.Drawing
    foreach ($slot in 0,1) {
        $side=@('Host','Guest')[$slot]
        $award=@(2250,5100)[$slot]
        $path=$logs[$slot]
        $rows=@(Select-String -LiteralPath $path -Pattern "UI02 vitals $side ")
        if ($rows.Count -ne ($states.Count+1) -or
            $rows[-1].Line -notmatch "UI02 vitals $side verified payout=$award total=7350 raid=([0-9A-F]{32})") {
            throw "Missing $side settlement in $path"
        }
        if (!$slot) { $raid=$Matches[1] }
        elseif ($raid -ne $Matches[1]) { throw "CrewVitals peers did not share one raid in $path" }
        $folder=if ($slot -and $WindowsGame) { "$userDir/Peer1/Saved/Screenshots/Windows" } else { $screenDir }
        $ready=Get-Item -LiteralPath "$folder/UI02_Ready_${tag}_$slot.png"
        if ($ready.LastWriteTime -lt $procs[$slot].StartTime -or $ready.Length -lt 10240) { throw "Invalid ready capture $ready" }
        for ($index=0;$index -lt $states.Count;$index++) {
            $state=$states[$index]
            if (!$rows[$index].Line.Contains("UI02 vitals $side $state")) { throw "Missing $side $state in $path" }
            $name=$state.Split(' ')[0]
            $shot=Get-Item -LiteralPath "$folder/UI02_${raid}_${side}_$name.png"
            if ($shot.LastWriteTime -lt $procs[$slot].StartTime -or $shot.Length -lt 10240) { throw "Invalid $shot" }
            $image=[System.Drawing.Image]::FromFile($shot.FullName)
            try {
                if ("$($image.Width)x$($image.Height)" -ne $expected) { throw "Expected $expected for $shot" }
            } finally { $image.Dispose() }
        }
        Write-Host "Verified $side payout $award and $($states.Count) frames at $folder/UI02_${raid}_${side}_*.png"
    }
    foreach ($pattern in 'Dock revived ','Dock rescue window expired ','Dock departure called seconds=15','Dock settlement id=') {
        if (@(Select-String -LiteralPath $log -Pattern $pattern).Count -ne 1) { throw "Expected one '$pattern' in $log" }
    }
}
function Wait-NightEvent([string]$pattern) {
    $until=(Get-Date).AddSeconds($(if ($Realtime) { 820 } else { 530 }))
    do {
        if (Test-Path $log) {
            if (Select-String -Path "$root\Saved\Logs\${tag}_${pass}_*.log" -Pattern 'Error:|Ensure condition failed|Fatal error' -Quiet) { throw "Check logs for $tag" }
            if ($WindowsGame -and (Select-String -Path "$root/Saved/Logs/${tag}_${pass}_*.log" -Quiet -Pattern 'Range ready:|Failed to find object|Couldn.t find file for package|Failed to load package')) { throw "Missing staged resource or incorrect default in $log" }
            if (Select-String -Path $log -Pattern $pattern -Quiet) { return }
            if ($Pressure -and (Select-String -LiteralPath $log -Quiet -Pattern 'Dock settlement .*outcome=[23] ')) {
                throw "Pressure run ended before $pattern in $log"
            }
        }
        $ended=@($procs | Where-Object HasExited)
        if ($ended.Count -and (!$LeaveOnRetry -or $pass -or $ended.Count -gt 1 -or $procs[0].HasExited -or
            !(Select-String -Path "$root/Saved/Logs/${tag}_0_[123].log" -Quiet -Pattern 'NS17 guest leaving with pending receipt'))) { break }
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
    if ($GuardSeed -ge 0) { $flags+=" -GuardSeed=$GuardSeed" }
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
    if ($Stairs -and $pass -and !$SplitOrder) { break }
    $log="$root\Saved\Logs\${tag}_${pass}_0.log"
    Write-Host $log
    $procs=@()
    try {
        if ($Crew) {
            $procs+=Start-NightParticipant 0 "${base}?listen"
            Wait-NightEvent "IpNetDriver listening on port $Port"
            foreach ($i in 1..($Players-1)) { $procs+=Start-NightParticipant $i "127.0.0.1:$Port" }
        } else { $procs+=Start-NightParticipant 0 $base }
        if ($CrewVitals) {
            Test-CrewVitals
            if ($Interaction -eq 'Mark') {
                foreach ($i in 0,1) {
                    $side=@('Host','Guest')[$i]
                    $folder=if ($i -and $WindowsGame) { "$userDir/Peer1/Saved/Screenshots/Windows" } else { $screenDir }
                    $shot=@(Get-ChildItem -Path "$folder/VS01_Mark_*_$side.png" | Where-Object LastWriteTime -ge $procs[$i].StartTime)
                    if ($shot.Count -ne 1 -or $shot[0].Length -lt 10240) { throw "Missing $side mark frame" }
                    $hidden=@(Get-ChildItem -Path "$folder/VS01_Hidden_*_$side.png" | Where-Object LastWriteTime -ge $procs[$i].StartTime)
                    if ($hidden.Count -ne 1 -or $hidden[0].Length -lt 10240) { throw "Missing $side occlusion frame" }
                    $peer="$root/Saved/Logs/${tag}_0_${i}.log"
                    if (!(Select-String -LiteralPath $peer -Quiet -Pattern "VS01 mark $side verified")) { throw "Missing $side mark in $tag" }
                }
                $bearing=Get-Item -LiteralPath "$screenDir/VS01_Offscreen.png"
                if ($bearing.Length -lt 10240 -or $bearing.LastWriteTime -lt $procs[0].StartTime) { throw 'Missing crew bearing' }
                if ($Audio -and !(Select-String -LiteralPath $log -Quiet -Pattern 'VS01 mark audio local=0')) { throw 'Missing guest mark tone' }
                if (!(Select-String -LiteralPath $log -Quiet -Pattern 'VS01 mark throttled')) { throw "Missing duplicate check in $tag" }
            }
            break
        }
        if ($Interaction -in 'Defense','Lockdown') {
            Wait-NightEvent 'VS01 brace under fire'
            Wait-NightEvent "VS01 defense verified locked=$(if ($Interaction -eq 'Lockdown'){1}else{0})"
            Select-String -LiteralPath $log -Pattern 'VS01 (brace under fire|defense|responder)'
            break
        }
        if ($Interaction -and $Pressure) {
            Wait-NightEvent 'VS01 brace under fire'
            Wait-NightEvent 'NS02 pressure verified'
            Select-String -LiteralPath $log -Pattern 'VS01 brace under fire|NS02 pressure verified'
            break
        }
        if ($Interaction) {
            $message="VS01 $Interaction verified"
            Wait-NightEvent $message
            if ($Impaired) {
                foreach ($i in 0..3) {
                    foreach ($pattern in 'PktLag set to 50\b','PktLoss set to 2\b') {
                        if (!(Select-String -LiteralPath "$root/Saved/Logs/${tag}_0_${i}.log" -Quiet -Pattern $pattern)) {
                            throw "Missing $pattern on slot $i"
                        }
                    }
                }
            }
            if (!$Crew) {
                $frames=if ($Interaction -eq 'Bolt') { 'VS01_Bolt','VS01_BoltReply','VS01_LastSeen' } elseif ($Interaction -eq 'Lure') { 'VS01_Lure','VS01_LureSearch','VS01_Across' } else { 'VS01_Bracing' }
                foreach ($frame in $frames) {
                    $image=Get-Item -LiteralPath "$screenDir/$frame.png"
                    if ($image.Length -lt 10240 -or $image.LastWriteTime -lt $procs[0].StartTime) { throw "Invalid $image" }
                }
                if ($Audio -and $Interaction -eq 'Drill') {
                    foreach ($phase in 0,1) {
                        if (!(Select-String -LiteralPath $log -Quiet -Pattern "VS01 motor braced=$phase ")) { throw "Missing motor phase $phase" }
                    }
                }
            }
            if ($Interaction -eq 'Bolt' -and $Crew) {
                $seen=@(Select-String -Path "$root/Saved/Logs/${tag}_0_[123].log" -Pattern 'VS01 guest bolt spent')
                if ($seen.Count -ne 1 -or $seen[0].Path -notmatch '_0_([123])\.log$') { throw "Missing unique guest bolt in $tag" }
                $guest=[int]$Matches[1]
                $folder=if ($WindowsGame) { "$userDir/Peer$guest/Saved/Screenshots/Windows" } else { $screenDir }
                # The reply is a cosmetic subtitle. Only require it on a clean link.
                if (!$Impaired) {
                    foreach ($frame in 'VS01_GuestBolt','VS01_GuestBoltReply') {
                        $shot=Get-Item -LiteralPath "$folder/$frame.png"
                        if ($shot.Length -lt 10240 -or $shot.LastWriteTime -lt $procs[$guest].StartTime) { throw "Invalid $shot" }
                    }
                }
                Write-Host "Verified a single guest throw in $folder"
            }
            if ($Interaction -eq 'Drill' -and $Crew) {
                $until=(Get-Date).AddSeconds(6)
                do {
                    $seen=@(Select-String -Path "$root/Saved/Logs/${tag}_0_[123].log" -Pattern 'VS01 guest drill opened')
                    if ($seen.Count) { break }
                    Start-Sleep -Milliseconds 100
                } while ((Get-Date) -lt $until)
                if ($seen.Count -ne 1 -or $seen[0].Path -notmatch '_0_([123])\.log$') { throw "Missing unique guest takeover in $tag" }
                $guest=[int]$Matches[1]
                if (!(Select-String -LiteralPath $seen[0].Path -Quiet -Pattern 'VS01 guest bracing after host release') -or
                    !(Select-String -LiteralPath $log -Quiet -Pattern 'VS01 drill transferred to guest')) { throw "Missing handoff in $tag" }
                $folder=if ($WindowsGame) { "$userDir/Peer$guest/Saved/Screenshots/Windows" } else { $screenDir }
                foreach ($frame in 'VS01_WatchingDrill','VS01_TakingOver') {
                    $shot=Get-Item -LiteralPath "$folder/$frame.png"
                    if ($shot.Length -lt 10240 -or $shot.LastWriteTime -lt $procs[$guest].StartTime) { throw "Invalid $shot" }
                }
                Write-Host "Verified guest handoff in $folder"
            }
            Select-String -LiteralPath $log -Pattern $message
            break
        }
        if ($Impaired) {
            Wait-NightEvent 'PktLag set to 50\b'
            Wait-NightEvent 'PktLoss set to 2\b'
        }
        if ($LeaveDuringLoad) {
            Wait-NightEvent 'DockLoad waiting stage=night ready=3 seats=4 deadline=0.00'
            $leaver="$root/Saved/Logs/${tag}_0_3.log"
            $limit=(Get-Date).AddSeconds(15)
            while (!(Select-String -LiteralPath $leaver -Pattern 'DockLoad delayed stage=night' -Quiet)) {
                if ((Get-Date) -gt $limit) { throw "Missing held operator in $leaver" }
                Start-Sleep -Milliseconds 100
            }
            if ($LoadingImages) {
                $limit=(Get-Date).AddSeconds(20)
                foreach ($slot in 0..3) {
                    $folder=if (!$slot) { $screenDir } else { "$userDir/Peer$slot/Saved/Screenshots/Windows" }
                    while (!(Test-Path -LiteralPath "$folder/DockLoad_night.png")) {
                        if ((Get-Date) -gt $limit) { throw "Missing pre-disconnect frame on peer $slot" }
                        Start-Sleep -Milliseconds 100
                    }
                }
                Test-LoadingCards
            }
            if (Select-String -LiteralPath $log -Pattern 'NS12 raid clock|DockLoad release stage=night' -Quiet) { throw "Raid started early in $log" }
            Stop-Process -InputObject $procs[3]
            [void]$procs[3].WaitForExit(5000)
            $procs=$procs[0..2]
            Wait-NightEvent 'NS12 raid clock seconds=600 training=0'
            if (!(Select-String -LiteralPath $log -Pattern 'DockLoad frozen stage=night posts=13' -Quiet)) { throw "Guard freeze missing in $log" }
            foreach ($i in 0..2) {
                $p="$root/Saved/Logs/${tag}_0_$i.log"
                $limit=(Get-Date).AddSeconds(10)
                while (!(Select-String -LiteralPath $p -Pattern 'DockLoad release stage=night .*ready=3 seats=3' -Quiet)) {
                    if ((Get-Date) -gt $limit) { throw "Missing release after disconnect in $p" }
                    Start-Sleep -Milliseconds 100
                }
            }
            $release=foreach ($slot in 0..2) {
                $rows=@(Select-String -LiteralPath "$root/Saved/Logs/${tag}_0_$slot.log" -Pattern 'DockLoad release stage=night ')
                if ($rows.Count -ne 1) { throw "Missing or duplicate start on peer $slot" }
                Get-ReleaseTime $rows[0].Line
            }
            if (($release | Measure-Object -Minimum).Minimum -lt $release[0]) { throw 'An operator started before the host' }
            $gap=[math]::Round(1000*(($release | Measure-Object -Maximum).Maximum-$release[0]),3)
            Write-Host "Held 13 posts and the clock through a disconnected fourth guest. Three started within $gap ms."
            break
        }
        if ($Departure) {
            Wait-NightEvent "VS02 departure bank verified crew=$Players cash=14100 receipts=5 extracts=3"
            Test-DeploymentTrace
            if ($Crew -and !$pass -and !(Select-String -LiteralPath $log -Pattern 'VS02 crew queue blocks combat but permits loading' -Quiet)) {
                throw "Crew blocking the use trace in $log"
            }
            if (!$pass -and @(Select-String -LiteralPath $log -Pattern "VS02 departure round=").Count -ne 5) {
                throw "Missing departure before/after, quiet, wipe or missed in $log"
            }
            if ($Crew -and !$pass) {
                foreach ($i in 1..3) {
                    $peer="$root/Saved/Logs/${tag}_0_$i.log"
                    $rounds=Select-String -LiteralPath $peer -Pattern 'VS02 guest departure round=([0-4])' |
                        ForEach-Object { $_.Matches[0].Groups[1].Value }
                    if (($rounds -join '') -ne '01234') { throw "Missing passenger result in $peer" }
                }
            }
            Select-String -LiteralPath $log -Pattern "VS02 departure"
            continue
        }
        if ($Panel) {
            Wait-NightEvent "NS04 panel verified"
            Select-String -Path $log -Pattern 'NS04 panel verified'
            break
        }
        if ($SplitOrder) {
            $returning=if ($LeaveOnRetry -and !$pass) { 3 } else { 4 }
            Wait-NightEvent "NS17 garage verified players=$returning"
            if (!$pass) {
                if (!(Select-String -Path $log -Quiet -Pattern 'NS17 split verified passengers=3 receipts=4')) {
                    throw "Missing authoritative split settlement in $log"
                }
                $results=foreach ($i in 1..3) {
                    $peer="$root/Saved/Logs/${tag}_0_$i.log"
                    if ($LeaveOnRetry -and (Select-String -LiteralPath $peer -Quiet -Pattern 'NS17 guest leaving with pending receipt')) {
                        if (!(Select-String -LiteralPath $peer -Quiet -Pattern 'NS17 guest claim sent')) { throw "No claim from departing operator" }
                        'left'
                        continue
                    }
                    $until=(Get-Date).AddSeconds(12)
                    do {
                        $result=Select-String -Path $peer -Pattern 'NS17 guest verified result=([12])' | Select-Object -First 1
                        if ($result) { break }
                        Start-Sleep -Milliseconds 100
                    } while ((Get-Date) -lt $until)
                    if (!$result -or !(Select-String -Path $peer -Quiet -Pattern 'NS17 guest claim sent')) {
                        throw "No claim or final result in $peer"
                    }
                    $result.Matches[0].Groups[1].Value
                }
                if ($LateLoad) {
                    $late=@(Select-String -Path "$root/Saved/Logs/${tag}_0_[123].log" -Pattern 'UI02 guest stowing during departure')
                    if ($late.Count -ne 1 -or $late[0].Path -notmatch '_0_([123])\.log$') { throw "Missing guest unload in $tag" }
                    $frame=Get-Item -LiteralPath "$userDir/Peer$($Matches[1])/Saved/Screenshots/Windows/UI02_LateLoad.png"
                    if ($frame.Length -lt 10240 -or $frame.LastWriteTime -lt $procs[0].StartTime) { throw "Invalid $frame" }
                    Write-Host "Checked late delivery in $frame"
                }
                $delivered=@(Select-String -Path "$root/Saved/Logs/${tag}_0_[123].log" -Pattern 'NS17 guest stow sent item=(\d+)')
                if ($delivered.Count -ne 2 -or $delivered[0].Path -eq $delivered[1].Path -or
                    $delivered[0].Matches[0].Groups[1].Value -eq $delivered[1].Matches[0].Groups[1].Value) {
                    throw "Expected different operators to deliver two distinct items in $tag"
                }
                if ($PeerView) {
                    $witness="$root/Saved/Logs/${tag}_0_1.log"
                    if (!(Select-String -LiteralPath $witness -Quiet -Pattern 'NS14 interaction kind=3 local=0')) {
                        throw "No remote stow gesture in $witness"
                    }
                    $bore=@(Select-String -LiteralPath $witness -Pattern 'NS17 witness case .* bore=([0-9.]+)' |
                        ForEach-Object { [double]$_.Matches[0].Groups[1].Value })
                    $grip=@(Select-String -LiteralPath $witness -Pattern 'NS17 witness case .* wrist=([0-9.]+)' |
                        ForEach-Object { [double]$_.Matches[0].Groups[1].Value })
                    $clearance=($bore | Measure-Object -Minimum).Minimum
                    $closest=($grip | Measure-Object -Minimum).Minimum
                    if ($bore.Count -lt 4 -or $grip.Count -ne $bore.Count -or $clearance -lt 2 -or $closest -gt 16) {
                        throw "Check the cargo handoff at $witness. Bore clearance $clearance cm, closest wrist $closest cm"
                    }
                    Write-Host "Guest handoff $($bore.Count) samples. Closest bore $clearance cm, closest wrist $closest cm"
                    foreach ($frame in 0..2) {
                        $file=Get-Item -LiteralPath "$screenDir/NS17_Guest$frame.png" -ErrorAction Stop
                        if ($file.LastWriteTime -lt $procs[1].StartTime) { throw "Stale peer capture $file" }
                    }
                }
                Test-RetryJournal 1
                if ($LeaveOnRetry -and !(Select-String -LiteralPath $log -Quiet -Pattern 'NS17 offline receipt verified')) {
                    throw "Missing offline settlement in $log"
                }
                $expected=if ($LeaveOnRetry) { '12left' } else { '112' }
                if ((($results | Sort-Object) -join '') -ne $expected) { throw "Unexpected guest results $results" }
            }
            Select-String -Path $log -Pattern 'NS17 (garage|split) verified'
            continue
        }
        if ($Stairs) {
            if ($Yard) { Wait-NightEvent "NS12 yard verified" }
            elseif ($Order) { Wait-NightEvent "NS13 order verified" }
            elseif ($Risk) {
                Wait-NightEvent "NS12 risk verified .*payout=8100"
                foreach ($name in 'OuterVan','StillCarrying','AtDoors') {
                    $frame=Get-Item -LiteralPath "$screenDir/UI02_$name.png"
                    if ($frame.LastWriteTime -lt $procs[0].StartTime -or $frame.Length -lt 10240) { throw "Invalid $frame" }
                }
                Write-Host "Verified loading extras before payroll in $screenDir"
            }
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
        $garageCapture="$screenDir/NS08_Garage.png"
        Wait-NightEvent 'NS01 bank verified'
        if ($Session) {
            if (!(Select-String -Path $log -Quiet -Pattern "VS01 continuous verified crew=$Players receipts=3 extracts=2")) {
                throw "Session receipts missing from $log"
            }
            if (!$pass) {
                foreach ($event in 'Tutorial walked trip=0 exit=side bills=1','Slice settlement verified trip=0 outcome=1 cargo=1500 award=1500','VS01 first purchase pick stashed cash=900','VS01 replay equipped pick and armor price=3420') {
                    if (@(Select-String -Path $log -Pattern $event).Count -ne 1) { throw "Expected once in $log - $event" }
                }
                if ($Crew) {
                    foreach ($i in 1..3) {
                        $peer="$root/Saved/Logs/${tag}_0_$i.log"
                        if (!(Select-String -Path $peer -Quiet -Pattern 'Guest verified drill and reroute')) {
                            throw "Training did not replicate in $peer"
                        }
                    }
                }
            }
            if ($TeamEntry -and !$pass) {
                if (!(Select-String -LiteralPath $log -Quiet -Pattern 'VS02 host verified three crew inside Staff')) {
                    throw "Missing crew at Staff in $log"
                }
                foreach ($i in 1..3) {
                    $peer="$root/Saved/Logs/${tag}_0_$i.log"
                    foreach ($event in "guest=$i secured Staff","guest=$i back aboard",
                        'stage=night event=perimeter inside=1','stage=night event=perimeter inside=0') {
                        if (@(Select-String -LiteralPath $peer -Pattern $event).Count -ne 1) { throw "Expected once in $peer - $event" }
                    }
                }
                Write-Host 'Three clients entered Staff, held for payroll and returned to the van.'
            }
            if ($LiveRaid -and !$pass) {
                if (!(Select-String -LiteralPath $log -Quiet -Pattern 'VS02 live raid roster=')) { throw "Missing live gunfight in $log" }
                Select-String -LiteralPath $log -Pattern 'VS02 live raid'
            }
            Test-RetryJournal 3
            Select-String -Path $log -Pattern 'VS01 '
        }
        if (!$pass -and !$Crew -and !$Failures -and !$FullRoster -and !$NoCaptures) {
            # Bank verification and the screenshot request happen on the same frame.
            # Let Unreal finish writing the supplier view before stopping the process.
            $limit=(Get-Date).AddSeconds(10)
            while (!(Test-Path $garageCapture) -or (Get-Item $garageCapture).LastWriteTime -lt $procs[0].StartTime) {
                if ((Get-Date) -gt $limit) { throw "Missing fresh garage capture for $tag" }
                Start-Sleep -Milliseconds 150
            }
            Start-Sleep -Milliseconds 350
        }
        if ($ReviewSize -and !$pass) {
            Add-Type -AssemblyName System.Drawing
            foreach ($name in 'NS01_0_Lane','NS01_0_Receiving','NS01_0_Pack','NS08_Return_0') {
                $shot=Get-Item -LiteralPath "$screenDir/$name.png"
                if ($shot.LastWriteTime -lt $procs[0].StartTime -or $shot.Length -lt 10240) { throw "Invalid $shot" }
                $image=[System.Drawing.Image]::FromFile($shot.FullName)
                try {
                    if ("$($image.Width)x$($image.Height)" -ne $ReviewSize) { throw "Expected $ReviewSize for $shot" }
                } finally { $image.Dispose() }
            }
            Write-Host "Verified yard, alarm, inventory and receipt at $ReviewSize in $screenDir"
        }
        Test-DeploymentTrace
        Test-StagedSession
        if ($Failures -and !$pass) {
            if ($Crew -and (!(Select-String -Path $log -Pattern 'NS17 view verified living owner retained and dead teammate cycle' -Quiet) -or
                !(Select-String -Path $log -Pattern 'NS10 rescue by teammate verified' -Quiet) -or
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
                        # The host can reload the garage before the guests finish
                        # logging their last settlement under fixed-step testing.
                        $guestLog="$root/Saved/Logs/${tag}_0_$i.log"
                        $limit=(Get-Date).AddSeconds(10)
                        while (!(Select-String -Path $guestLog -Pattern "NS08 guest verified run=$run " -Quiet)) {
                            if ($procs[$i].HasExited -or (Get-Date) -gt $limit) {
                                throw "Missing settlement on guest $i for run $run"
                            }
                            Start-Sleep -Milliseconds 150
                        }
                        if (Select-String -Path $guestLog -Pattern 'Error:|Ensure condition failed|Fatal error' -Quiet) {
                            throw "Check guest log $guestLog"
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
