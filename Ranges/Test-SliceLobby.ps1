# Four rendered windows, normal Garage, no preview kit or scripted interactions.
param(
    [Parameter(Mandatory)][string]$WindowsGame,
    [ValidateRange(1024,65520)][int]$Port=26350
)
$ErrorActionPreference='Stop'
$exe=(Resolve-Path -LiteralPath $WindowsGame).Path
$inner=Join-Path (Split-Path -Parent $exe) 'PointBlank/Binaries/Win64/PointBlank.exe'
if (Test-Path -LiteralPath $inner -PathType Leaf) { $exe=$inner }
$record=& "$PSScriptRoot/New-Playtest.ps1" -Task VS-01 -Mode Scripted -Question "Can four fresh operators join the Garage with personal starter kits?"
Write-Host $record
$tag="Review_"+[guid]::NewGuid().ToString("N").Substring(0,12)
Set-Content -LiteralPath "$record/binary.txt" -Value @($exe,(Get-FileHash -LiteralPath $exe).Hash)
$procs=@()
function Wait-LobbyState([int]$i,[string]$pattern){
    $log="$record/Peer$i/session.log"
    $end=(Get-Date).AddSeconds(75)
    do {
        if (Test-Path -LiteralPath $log) {
            if(Select-String -LiteralPath $log -Quiet -Pattern 'Error:|Fatal error|Ensure condition failed|Failed to load package') { throw "Problem in $log" }
            if(Select-String -LiteralPath $log -Quiet -Pattern $pattern) { return }
        }
        if($procs[$i].HasExited) {throw "Premature exit $i"}
        Start-Sleep -Milliseconds 250
    } while((Get-Date) -lt $end)
    throw "Missing $pattern in $log"
}
try {
    foreach($i in 0..3){
        $url=if(!$i){'/Engine/Maps/Entry?listen'}else{"127.0.0.1:$port"}
        $dir=New-Item -ItemType Directory -Path "$record/Peer$i"
        $q=[char]34
        $arg="$url -game -windowed -ResX=960 -ResY=540 -RenderOffscreen -unattended -NoRayTracing -NoLiveCoding -NoSteam -nosound -forcelogflush -DisablePlugins=AndroidFileServer -port=$port -ModelContextProtocolPort=$($port+1+$i) -SliceReview -SliceStartupImage -DockProfile=$($tag)_$i -UserDir=$q$dir$q -abslog=$q$dir/session.log$q -ExecCmds=$($q)t.MaxFPS 30$q"
        Set-Content -LiteralPath "$dir/args.txt" -Value $arg
        $procs+=Start-Process -FilePath $exe -WindowStyle Hidden -ArgumentList $arg -PassThru
        if(!$i){ Wait-LobbyState 0 "listening on port $port" }
    }
    foreach($i in 0..3) {
        $auth=[int]($i -eq 0)
        Wait-LobbyState $i "stage=garage event=begin scripted=0 fixed=0 host=$auth"
        Wait-LobbyState $i 'stage=garage event=state clock=0.00 crew=4 contract=0 .*kit=3 stock=3 cash=0 '
        $first=(Select-String -LiteralPath "$record/Peer$i/session.log" -Pattern 'stage=garage event=state' | Select-Object -First 1).Line
        if ($first -notmatch ' kit=3 stock=3 cash=0 ') { throw "Unregistered starter gear in initial observation for peer $i" }
        Wait-LobbyState $i 'stage=garage event=frames '
        foreach ($shot in 'VS01_Startup','VS01_Settled') {
            $frame=Get-Item -LiteralPath "$record/Peer$i/Saved/Screenshots/Windows/$shot.png"
            if ($frame.Length -lt 1024) { throw "Invalid $shot on peer $i" }
        }
        Write-Host "Peer $i registered and settled"
    }
    if(@(Select-String -Path "$record/Peer0/session.log" -Pattern 'Garage registered raid=0 kit=3 cash=0').Count -ne 4){throw 'Host registration count'}
    Write-Host 'All four fresh windows joined with starter loadouts'
} finally {
    foreach($proc in $procs){if(!$proc.HasExited){Stop-Process -InputObject $proc -ErrorAction SilentlyContinue}; [void]$proc.WaitForExit(5000)}
    foreach($i in 0..3){
        $path="$record/Peer$i/session.log"
        if((Test-Path -LiteralPath $path) -and (Select-String -LiteralPath $path -Quiet -Pattern 'SliceReview t=')) {
            & "$PSScriptRoot/Review-Slice.ps1" -ReadLog $path | Set-Content -LiteralPath "$record/Peer$i/timeline.txt" -Encoding UTF8
            & "$PSScriptRoot/Review-Slice.ps1" -ReadLog $path -Report | Set-Content -LiteralPath "$record/Peer$i/Observations.md" -Encoding UTF8
        }
    }
}
