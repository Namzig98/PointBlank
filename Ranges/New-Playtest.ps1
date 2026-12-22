<#
Create an isolated local record for a manual or scripted test.
This does not start Unreal, modify saves or collect personal recordings.
#>
param(
    [Parameter(Mandatory=$true)][ValidatePattern('^[A-Za-z0-9]+-[0-9]+$')][string]$Task,
    [Parameter(Mandatory=$true)][ValidateNotNullOrEmpty()][string]$Question,
    [ValidateSet('Solo','Crew','Scripted')][string]$Mode='Solo'
)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$revision=git -C $root rev-parse HEAD
if ($LASTEXITCODE -ne 0) { throw 'Cannot identify checkout' }
$changes=git -C $root status --porcelain=v1 --branch --untracked-files=all
if ($LASTEXITCODE -ne 0) { throw 'Cannot read working state' }
$stamp=[DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss-fff')
$folder=Join-Path $root "Saved/Playtests/$Task/$stamp-$Mode"
New-Item -ItemType Directory -Path $folder | Out-Null
Set-Content -LiteralPath (Join-Path $folder 'working-tree.txt') -Value $changes -Encoding UTF8
$record=@"
# $Task / $Mode / $stamp UTC

$Question

Base $revision. See working-tree.txt for branch and changed paths. This identifies the source checkout only. Record the executable actually tested below.

- Build, hardware, frame rate and launch flags
- Tester, player count, host and guest roles
- Map, loadout, starting state and comparison run
- Expected behavior and stopping condition

| Event or timestamp | Observation | Evidence file |
| --- | --- | --- |
| First choice | | |
| Pressure or detour | | |
| Outcome and restart | | |

## Review

- Biggest issue, impact and reproduction steps
- One change to try and who owns it
- Retest under the same conditions
- Untested risks
- Keep, revise or cut, and who decided
"@
Set-Content -LiteralPath (Join-Path $folder 'Review.md') -Value $record -Encoding UTF8
Write-Output $folder
