$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$ue=$env:UE_ROOT
if (!$ue) { $ue="$env:ProgramFiles\Epic Games\UE_5.9" }
if (!(Test-Path $ue)) { $ue="$HOME\Epic Games\UE_5.9" }
$id="NS01_Dev_"+[guid]::NewGuid().ToString('N')
$log="$root/Saved/Logs/$id.log"
$ini="$root/Saved/Dock04/NightShiftTest.ini"
$flags="-game -windowed -RenderOffscreen -ResX=1280 -ResY=800 -NoLiveCoding -NoRayTracing -DisablePlugins=AndroidFileServer -NoSteam -nosound -unattended -forcelogflush -NightPreview -NightDev -NightDevCheck -DockProfile=$id -log=$id.log"
$p=Start-Process "$ue/Engine/Binaries/Win64/UnrealEditor.exe" -WindowStyle Hidden -PassThru -ArgumentList "`"$root/PointBlank.uproject`" /Engine/Maps/Entry?game=/Script/PointBlankRange.Dock04Mode?Garage $flags"
function Wait-DevEvent([string]$pattern) {
    $until=(Get-Date).AddSeconds(60)
    do {
        if (Test-Path $log) {
            $trace=Get-Content $log -Raw
            if ($trace -match 'Error:|Ensure condition failed|Fatal error') { throw "Check $log" }
            if ($trace -match $pattern) { return }
        }
        if ($p.HasExited) { break }
        Start-Sleep -Milliseconds 300
    } while ((Get-Date) -lt $until)
    throw "Missing $pattern in $log"
}
try {
    Wait-DevEvent 'DEV01 verified'
    if (Test-Path "$root/Saved/SaveGames/PB_Dock04_$id.sav") { throw "Unexpected sandbox save" }
    $snapshot=Get-Content $ini -Raw
    Set-Content $ini -Encoding ascii -Value 'Run=99999'
    Wait-DevEvent 'NightShift.ini rejected'
    # A rapid fix can carry the same write time as the rejected file.
    $stamp=(Get-Item -LiteralPath $ini).LastWriteTimeUtc
    Set-Content $ini -Encoding ascii -Value ($snapshot.Replace('Run=360','Run=370'))
    [System.IO.File]::SetLastWriteTimeUtc($ini,$stamp)
    Wait-DevEvent '(?s)NightShift.ini rejected.*Night Shift tuning reloaded'
    Write-Output "Night Shift sandbox passed. Evidence in $log"
} finally {
    if (!$p.HasExited) { Stop-Process -InputObject $p }
    if ($snapshot) { Set-Content $ini -Encoding ascii -Value $snapshot }
}
