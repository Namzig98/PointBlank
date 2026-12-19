$ErrorActionPreference = 'Stop'
$engine = $env:UE_ROOT
if (!$engine) {
    $engine = @("$env:ProgramFiles\Epic Games\UE_5.9", "$HOME\Epic Games\UE_5.9") |
        Where-Object { Test-Path "$_\Engine\Build\BatchFiles\Build.bat" } | Select-Object -First 1
}
$build = "$engine\Engine\Build\BatchFiles\Build.bat"
if (!(Test-Path $build)) { throw 'Set UE_ROOT to the UE_5.9 installation folder.' }
foreach ($relative in Get-Content "$PSScriptRoot\TemplateAssets.txt") {
    $category, $asset = $relative.Split('\', 2)
    $tier = if ($category -eq 'Characters') { 'High' } else { 'Standard' }
    $source = "$engine\Templates\TemplateResources\$tier\$category\Content\$asset"
    $target = "$PSScriptRoot\Content\$relative"
    if (Test-Path -LiteralPath $target) { continue }
    if (!(Test-Path -LiteralPath $source)) { throw "Install UE 5.9 Templates and Feature Packs. Missing $source" }
    New-Item -ItemType Directory -Force (Split-Path $target) | Out-Null
    Copy-Item -LiteralPath $source -Destination $target
}
& $build PointBlankEditor Win64 Development "-Project=$PSScriptRoot\PointBlank.uproject" -WaitMutex -NoLiveCoding -MaxParallelActions=4
if ($LASTEXITCODE -ne 0) { throw "Unreal build failed ($LASTEXITCODE)" }
