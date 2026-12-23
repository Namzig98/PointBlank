# VS-02. -ListOnly checks the launcher mapping without starting Unreal.
param(
    [ValidateSet('All','Bays','Shared','Movement','Weapons','Regions','Body')]
    [string]$Only='All',
    [ValidateRange(1,65525)][int]$Port=18940,
    [ValidateRange(10,900)][int]$TimeoutSeconds=180,
    [switch]$ListOnly
)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$project=Join-Path $root 'PointBlank.uproject'
$run=Join-Path $root ('Saved\Playtests\VS-02\Range-'+[guid]::NewGuid().ToString('N').Substring(0,12))
$map='/Engine/Maps/Entry?game=/Script/PointBlankRange.PointBlankRangeMode'
$flags="-game -unattended -windowed -ResX=1280 -ResY=720 -RenderOffscreen -nosound -NoSteam -NoLiveCoding -NoRayTracing -DisablePlugins=AndroidFileServer -port=$Port -ModelContextProtocolPort=$($Port+10) -forcelogflush -benchmark -fps=60 -RangeCheck"

# BayCheck's ninth step opens the picker in bay 1. Exercise each launcher
# argument independently with QuickResetCheck's F5 input and automatic exit.
$cases=[ordered]@{}
if ($Only -in 'All','Bays') {
    $launchers=Get-ChildItem -LiteralPath $PSScriptRoot -Filter '??-*.cmd' -File
    foreach ($bay in 1..9) {
        $prefix='{0:00}-' -f $bay
        $entry=@($launchers | Where-Object { $_.Name.StartsWith($prefix) } |
            Select-String -Pattern ('^\s*call\s+"%~dp0\.\.\\Play\.cmd"\s+-RangeBay='+$bay+'\s*$'))
        if ($entry.Count -ne 1) { throw "Expected one Play.cmd launcher for bay $bay" }
        $cases["Bay$bay"]="-RangeBay=$bay -QuickResetCheck"
    }
}
$shared=[ordered]@{ Movement='-MovementCheck'; Weapons='-WeaponCheck -HandsCheck'; Regions='-RegionCheck'; Body='-PlayerBodyCheck' }
foreach ($name in $shared.Keys) {
    if ($Only -in 'All','Shared',$name) { $cases[$name]=$shared[$name] }
}
if ($ListOnly) {
    foreach ($name in $cases.Keys) { Write-Output "$name $map $flags $($cases[$name])" }
    return
}
if (!(Test-Path -LiteralPath $project -PathType Leaf)) { throw "Missing $project" }
$exe=foreach ($base in $env:UE_ROOT,"$env:ProgramFiles\Epic Games\UE_5.9","$HOME\Epic Games\UE_5.9") {
    if (!$base) { continue }
    $candidate=Join-Path $base 'Engine\Binaries\Win64\UnrealEditor.exe'
    if (Test-Path -LiteralPath $candidate -PathType Leaf) { $candidate; break }
}
if (!$exe) { throw 'Set UE_ROOT to the Unreal Engine 5.9 installation.' }

# Unreal resolves fixed screenshot names and log files beneath this fresh UserDir.
New-Item -ItemType Directory -Path $run | Out-Null
Write-Host "Range smoke evidence in $run\Saved"
foreach ($name in $cases.Keys) {
    $log=Join-Path $run "Saved\Logs\$name.log"
    $arguments=('"'+$project+'" '+$map+' '+$flags+' -UserDir="'+$run+'" -log='+$name+'.log '+$cases[$name])
    $proc=Start-Process -FilePath $exe -ArgumentList $arguments -WindowStyle Hidden -PassThru
    try {
        if (!$proc.WaitForExit(1000*$TimeoutSeconds)) { throw "Timed out waiting for $log" }
        if ($proc.ExitCode -ne 0) { throw "Unreal exited $($proc.ExitCode) in $log" }
    } finally {
        if (!$proc.HasExited) {
            Stop-Process -InputObject $proc -ErrorAction SilentlyContinue
            [void]$proc.WaitForExit(5000)
        }
        $proc.Dispose()
    }
    $text=Get-Content -LiteralPath $log -Raw
    if (!$text -or $text -match 'Error:|Ensure condition failed|Fatal error|Assertion failed|Garage registered') {
        throw "Check Unreal errors or unexpected game mode in $log"
    }
    $targets=if ($name -like 'Bay*' -and $name -ne 'Bay8') { 1 } else { 3 }
    $markers=@("Range ready: $targets dummies, weapon (?!None)\S+")
    $screens=@()
    switch ($name) {
        'Movement' { $markers+='Movement 5\.60 x=' }
        'Weapons' {
            foreach ($slot in 0..2) {
                if ([regex]::Matches($text,"WeaponView slot=$slot t=").Count -ne 4) { throw "Incomplete weapon $slot in $log" }
                $screens+="Grip$($slot)_50.png"
            }
        }
        'Regions' { $markers+='Region coverage 30/30\b'; $screens+='Regions.png' }
        'Body' { $markers+='Body check 25 pitch='; $screens+='Gait25.png' }
        default {
            $number=$name.Substring(3)
            if ([regex]::Matches($text,"Quick reset bay=$number targets=$targets ").Count -ne 6) {
                throw "Expected six successful resets for $name in $log"
            }
        }
    }
    foreach ($marker in $markers) {
        if ($text -notmatch $marker) { throw "Missing $marker in $log" }
    }
    foreach ($screen in $screens) {
        $capture=Get-ChildItem -LiteralPath "$run\Saved\Screenshots" -Recurse -File -Filter $screen
        if (!$capture -or !$capture.Length) { throw "Missing $screen for $log" }
    }
    Write-Output "PASS $name $log"
}
