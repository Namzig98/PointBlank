$ErrorActionPreference='Stop'
$src=Join-Path (Split-Path $PSScriptRoot) 'Plugins/PointBlankRange/Source/PointBlankRange'
function Assert-DependencyBoundary($files,$pattern,$reason) {
    $hits=Select-String -LiteralPath $files -Pattern $pattern
    if ($hits) { throw "$reason`n$($hits -join [Environment]::NewLine)" }
}
$shared=Get-ChildItem -Path "$src/Coop*.cpp","$src/Coop*.h","$src/Coop*.inl"
$missions=Get-ChildItem -Path "$src/Dock*.cpp","$src/Dock*.h","$src/Dock*.inl"
$bank=@("$src/DockBank.h","$src/DockBank.cpp")
$names='NightShift|Killhouse|IsTraining|TrainingAward|NightPreview|NightDev|NS01'
Assert-DependencyBoundary $shared.FullName "($names)|\b[AUF]?Dock\w*|Garage" 'Shared operator code cannot depend on a mission or hub.'
Assert-DependencyBoundary $missions.FullName '\bACoopOperator::\w+\s*\(' 'Define operator actions in shared code.'
Assert-DependencyBoundary $bank "($names)|CoopRange|Dock04[.]h|DockMarket|DockMission|ADock|ACoop" 'Storage cannot depend on mission, player or shop code.'
Assert-DependencyBoundary "$src/DockProgression.cpp" $names 'Supply contract decisions through DockMissionRules.'
$gear=@("$src/DockLoadout.h","$src/DockLoadout.cpp","$src/DockMarket.h")
Assert-DependencyBoundary $gear "($names)|DockContracts|Dock04|DockGarage|DockBank|GetWorld|FVector" 'Loadout rules must remain independent of scenes, contracts and storage.'
$outsideBank=$missions | Where-Object { $_.Name -ne 'DockBank.cpp' }
Assert-DependencyBoundary $outsideBank.FullName 'UGameplayStatics::(AsyncSaveGameToSlot|SaveGameToSlot|SaveDataToSlot)' 'Write operator accounts through DockBank.'
Write-Host 'Player, mission and storage dependency checks passed.'
