# Opt-in human session. No preview equipment, objective driver or test deadline.
[CmdletBinding(DefaultParameterSetName='Play')]
param(
    [Parameter(ParameterSetName='Play')][ValidateSet('Solo','Host','Join')][string]$Mode='Solo',
    [Parameter(ParameterSetName='Play')][ValidatePattern('^[a-zA-Z0-9.-]+$')][string]$Address,
    [Parameter(ParameterSetName='Play')][string]$WindowsGame,
    [Parameter(ParameterSetName='Play')][switch]$CheckStartup,
    [Parameter(ParameterSetName='Play')][switch]$Choose,
    [Parameter(ParameterSetName='Read')][switch]$Report,
    [Parameter(ParameterSetName='Play')][ValidateRange(1024,65525)][int]$Port=7777,
    [Parameter(Mandatory,ParameterSetName='Read')][string]$ReadLog
)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
if ($ReadLog) {
    $entries=Select-String -LiteralPath $ReadLog -Pattern 'SliceReview (t=\d+\.\d+ stage=.+)$'
    if (!$entries) { throw 'No SliceReview entries. Use a log from Review-Slice or a continuous session test.' }
    if ($Report) {
        # Use world changes as boundaries. The final sample gives a lower bound
        # if the game closed without logging another frame or state change.
        function Format-ObservedKit([int]$Bits) {
            # DockMarket.h retains the retired bit 256 in older profiles.
            $labels='pistol','carbine','rifle','ammo','armor','trauma kit','injector','field pack','','slim pick'
            $names=for ($i=0; $i -lt $labels.Count; ++$i) {
                if ($labels[$i] -and ($Bits -band (1 -shl $i))) { $labels[$i] }
            }
            if ($names) { return $names -join ', ' }
            'no kit observed'
        }
        $worlds=@()
        $run=$null
        $seconds=0
        foreach ($line in $entries) {
            $values=@{}
            foreach ($field in ($line.Matches[0].Groups[1].Value -split ' ')) {
                $key,$value=$field -split '=',2
                $values[$key]=$value
            }
            $seconds=[double]::Parse($values.t,[cultureinfo]::InvariantCulture)
            if ($values.event -eq 'begin') {
                if ($run) { $run.end=$seconds }
                $run=@{stage=$values.stage; start=$seconds; end=$seconds; host=$values.host; scripted=$values.scripted
                    fixed=$values.fixed; crew=0; kit=$null; markers=@{}; state=$null; perimeter=''}
                $worlds+=$run
            }
            if (!$run) { continue }
            $run.end=$seconds
            if ($values.event -eq 'state') {
                if (!$run.kit -and [int]$values.kit -gt 0) { $run.kit=[int]$values.kit }
                $run.state=$values
                $run.crew=[math]::Max($run.crew,[int]$values.crew)
                foreach ($key in 'ready','cut','drill','shutter','pack','loaded','leaving','outcome','pending') {
                    if ([int]$values[$key] -gt 0 -and !$run.markers.ContainsKey($key)) {
                        $run.markers[$key]=$seconds
                    }
                }
                if ([int]$values.alarm -ge 0 -and !$run.markers.ContainsKey('alert')) { $run.markers.alert=$seconds }
            } elseif ($values.event -eq 'perimeter' -and $values.inside -eq '1' -and !$run.perimeter) {
                $run.perimeter="x=$($values.x), y=$($values.y), z=$($values.z)"
                $run.markers.entry=$seconds
            }
        }
        if (!$worlds.Count) { throw 'No world start. Check for a truncated session log.' }
        $kind=if ($worlds[0].scripted -eq '1') { 'Scripted gameplay' } else { 'No gameplay driver detected' }
        $clock=if ($worlds[0].fixed -eq '1') { 'Fixed step. Do not use for pacing.' } else { 'Real time.' }
        $role=if ($worlds[0].host -eq '1') { 'Host or solo' } else { 'Guest' }
        "# Session | $role"
        ''
        "$kind. $clock Times are elapsed seconds since the first observed world."
        "Last observation at $seconds s. Travel is counted through the next world start. The final section can be incomplete."
        ''
        foreach ($world in $worlds) {
            $name=@{garage='Garage';tutorial='Tutorial';night='Night Shift'}[$world.stage]
            "## $name | $($world.start) to $($world.end) s | up to $($world.crew) connected"
            ''
            if ($world.perimeter) { "- First warehouse crossing at $($world.perimeter)." }
            foreach ($mark in ($world.markers.GetEnumerator() | Sort-Object Value,Name)) {
                "- $($mark.Value) s - $($mark.Key)"
            }
            $s=$world.state
            if ($s) {
                "- Last observed balance $" + $s.cash + "."
                "- First kit observed - $(Format-ObservedKit $world.kit)."
                if ($world.kit -ne [int]$s.kit) { "- Last kit observed - $(Format-ObservedKit $s.kit)." }
                if ([int]$s.outcome -gt 0) {
                    $outcome=@('unresolved','cargo extracted','crew down','departure failed')[[int]$s.outcome]
                    $result=@('unresolved','aboard','missed van','died','failed')[[int]$s.result]
                    "- Crew $outcome. Local operator $result. Payout shown $"+$s.payout+"."
                    if ($s.pending -eq '1') { '- Payment still pending at the last sample.' }
                }
            } else { '- Operator registration was not observed.' }
            ''
        }
        '## Observer notes'
        ''
        '- What did players find or miss without coaching?'
        '- Which valuables were left behind, and why?'
        '- What did the crew think it kept or lost?'
        '- Did the crew choose to go back? Record the reason, even if they stopped.'
        '- What was the biggest obstacle, and when did it happen?'
        return
    }
    $previous=@{}
    foreach ($line in $entries) {
        $row=$line.Matches[0].Groups[1].Value
        if ($row -match 'event=begin ') { $previous=@{} }
        if ($row -notmatch 'event=state ') { $row; continue }
        $diff=foreach ($pair in ($row -split ' ')) {
            $key,$value=$pair -split '=',2
            if ($key -in 't','stage','clock' -or $previous[$key] -ne $value) { $pair }
            $previous[$key]=$value
        }
        $diff -join ' '
    }
    return
}
$portable=Join-Path $root 'PointBlank/Binaries/Win64/PointBlank.exe'
if (!$WindowsGame -and (Test-Path -LiteralPath $portable -PathType Leaf)) { $WindowsGame=$portable }
if ($Choose) {
    Write-Host 'RIFT HEIST    /    FRESH PLAYTEST'
    Write-Host '1  Solo    2  Host on LAN    3  Join on LAN'
    $Mode=switch (Read-Host 'Choose 1, 2 or 3') {
        '1' { 'Solo' }
        '2' { 'Host' }
        '3' { 'Join' }
        default { throw 'Choose 1, 2 or 3.' }
    }
    if ($Mode -eq 'Join') { $Address=Read-Host 'Host name or IPv4 address' }
}
if ($Address -and $Address -notmatch '^[a-zA-Z0-9.-]+$') { throw 'Use the host name or IPv4 address without a port.' }
if ($Mode -eq 'Join' -and !$Address) { throw 'Supply the host name or IPv4 address with -Address.' }
if ($Mode -ne 'Join' -and $Address) { throw 'Use -Address only for a guest.' }
if ($CheckStartup -and $Mode -eq 'Join') { throw 'Check a fresh solo or listen-server Garage before joining.' }
if ($WindowsGame) {
    $exe=(Resolve-Path -LiteralPath $WindowsGame).Path
    # Resolve the bootstrapper to the game it starts, so we record the right
    # hash and watch the actual game process until it closes.
    $inner=Join-Path (Split-Path -Parent $exe) 'PointBlank/Binaries/Win64/PointBlank.exe'
    if (Test-Path -LiteralPath $inner -PathType Leaf) { $exe=$inner }
    $binary=$exe
    $project=''
    $url=if ($Mode -eq 'Host') { '/Engine/Maps/Entry?listen' } else { '' }
} else {
    $exe=foreach ($base in $env:UE_ROOT,"$env:ProgramFiles\Epic Games\UE_5.9","$HOME\Epic Games\UE_5.9") {
        if (!$base) { continue }
        $candidate=Join-Path $base 'Engine\Binaries\Win64\UnrealEditor.exe'
        if (Test-Path -LiteralPath $candidate -PathType Leaf) { $candidate; break }
    }
    if (!$exe) { throw 'Set UE_ROOT to the installed engine or pass the staged executable with -WindowsGame.' }
    $binary="$root/Plugins/PointBlankRange/Binaries/Win64/UnrealEditor-PointBlankRange.dll"
    $project='"'+$root+'\PointBlank.uproject"'
    $url='/Engine/Maps/Entry?game=/Script/PointBlankRange.Dock04Mode?Garage'
    if ($Mode -eq 'Host') { $url+='?listen' }
}
if ($Mode -eq 'Join') {
    # A colon before a dot in a short Windows host name is ambiguous in FURL.
    $ip=[System.Net.Dns]::GetHostAddresses($Address) | Where-Object {
        $_.AddressFamily -eq [System.Net.Sockets.AddressFamily]::InterNetwork
    } | Select-Object -First 1
    if (!$ip) { throw 'No IPv4 address found for the host. Use its local IPv4 address.' }
    $url="$($ip.IPAddressToString):$Port"
}
$kind=if ($CheckStartup) { 'Scripted' } elseif ($Mode -eq 'Solo') { 'Solo' } else { 'Crew' }
$question=if ($CheckStartup) { 'Does a fresh player reach the normal Garage?' } else { 'What did the crew risk, and did they choose another run?' }
$tag='Review_'+[guid]::NewGuid().ToString('N').Substring(0,12)
if (Test-Path -LiteralPath "$PSScriptRoot/New-Playtest.ps1") {
    $record=& "$PSScriptRoot/New-Playtest.ps1" -Task VS-01 -Mode $kind -Question $question
} else {
    # A copied Windows build needs neither a source checkout nor write access
    # to the game folder. Each launch gets an isolated user directory.
    $stamp=[DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss-fff')
    $record=Join-Path $env:LOCALAPPDATA "RiftHeist/Playtests/$stamp-$Mode-$tag"
    New-Item -ItemType Directory -Path $record | Out-Null
}
$log=Join-Path $record 'session.log'
$flags="-game -windowed -ResX=1280 -ResY=800 -NoLiveCoding -NoRayTracing -NoSteam -DisablePlugins=AndroidFileServer -port=$Port -SliceReview -DockProfile=$tag -abslog=`"$log`""
if ($WindowsGame) { $flags+=" -UserDir=`"$record`"" }
if ($CheckStartup) { $flags+=' -SliceStartupImage -RenderOffscreen -unattended -nosound -forcelogflush -ExecCmds="t.MaxFPS 60"' }
$hash=(Get-FileHash -LiteralPath $binary).Hash
Set-Content -LiteralPath "$record/session.txt" -Value @($Mode,$kind,$tag,$binary,$hash,$flags,$log) -Encoding UTF8
Write-Host "Review folder $record"
Write-Host "Review log $log"
$window=if ($CheckStartup) { 'Hidden' } else { 'Normal' }
$proc=Start-Process -FilePath $exe -WindowStyle $window -PassThru -ArgumentList "$project $url $flags"
try {
    if ($CheckStartup) {
        $until=(Get-Date).AddSeconds(90)
        do {
            if (Test-Path -LiteralPath $log) {
                if (Select-String -LiteralPath $log -Quiet -Pattern 'Error:|Ensure condition failed|Fatal error') { throw "Check $log" }
                if (Select-String -LiteralPath $log -Quiet -Pattern 'stage=garage event=frames ') {
                    foreach ($pattern in 'stage=garage event=begin scripted=0 fixed=0 host=1','stage=garage event=state .*kit=3 stock=3 cash=0 ') {
                        if (!(Select-String -LiteralPath $log -Quiet -Pattern $pattern)) { throw "Wrong initial state. Check $log" }
                    }
                    if ($Mode -eq 'Host' -and !(Select-String -LiteralPath $log -Quiet -Pattern "listening on port $Port")) { throw "No host on port $Port" }
                    Write-Host 'Fresh Garage startup verified'
                    return
                }
            }
            Start-Sleep -Milliseconds 300
        } while (!$proc.HasExited -and (Get-Date) -lt $until)
        throw "Missing Garage review in $log"
    }
    $proc.WaitForExit()
    if ($proc.ExitCode -ne 0) { throw "Game exited with code $($proc.ExitCode). See $log" }
} finally {
    if ($CheckStartup -and !$proc.HasExited) {
        Stop-Process -InputObject $proc -ErrorAction SilentlyContinue
        [void]$proc.WaitForExit(5000)
    }
    if ((Test-Path -LiteralPath $log) -and (Select-String -LiteralPath $log -Quiet -Pattern 'SliceReview t=')) {
        & $PSCommandPath -ReadLog $log -Report | Set-Content -LiteralPath "$record/Observations.md" -Encoding UTF8
        & $PSCommandPath -ReadLog $log | Set-Content -LiteralPath "$record/timeline.txt" -Encoding UTF8
    }
}
