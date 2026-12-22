# Engineering and integration

Use Unreal Engine 5.9 and the [Windows setup](../README.md). Keep GroundedCombat reusable and PointBlankRange behavior reproducible. Record the baseline hash and working tree status before edits.

## Branches

- main holds stable snapshots. development is the integration branch. Start a short task branch from the latest development revision, for example environment/PB-04-crate. Use separate worktrees for simultaneous writers. Check ignored engine dependencies in each fresh tree.
- Review one scoped change at a time. Resolve source conflicts with owners. For conflicting binary saves choose an owner to reapply the change from the agreed base. Never silently discard one version.
- The coordinator checks expected files, task evidence and regressions before integration. Promote tested work to main and synchronize development after direct documentation updates. No force pushes.

## Player and mission boundaries

- Shared operator code owns movement, camera, life presentation, weapons, magazines and reload timers. Ask the active game state for access, local input capture and environmental audio. Check combat access again on the server. Never cache a mission or controller across travel.
- Mission code owns objectives, encounters, level geometry, security and the conditions for granting supplies. Use the operator API. Keep mission types and map coordinates out of shared player code.
- `DockMissionRules` translates session state into operator permissions, contract terms and developer preview overrides. `DockProgression.cpp` checks deployment, purchases, consumables and settlement. `DockBank` handles profile storage. Preserve existing slot names and receipts. The saved `bTrained` flag represents the Tutorial only. A second first-clear reward will need its own persisted identity.
- For a replacement Night Shift layout, keep spawn, traversal, security and objective locations on the mission side. A layout change should require no player or bank edits.
- Run `Ranges/Test-Architecture.ps1` for a fast source dependency check. It also runs before the slice suite. It checks known names and calls, so review new dependencies manually too.

## Mission regression

Use [the slice tests](Garage.md#checks) for Garage, Tutorial and Night Shift. Run the relevant focused test during iteration and the solo and crew suites when changing travel, replication or settlement. Keep dispatch identical between tests and ordinary play. The independent range checks below cover shared combat code.

## Minimum checks

After building, run relevant checks from the project root. Archive Saved/Logs/PointBlank.log after each launch before the next overwrites it. Review failed ensures and inspect Saved/Screenshots/WindowsEditor/ for clipping. Record SHA, range, flags, hardware, frame rate, expected behavior and observation. See [animation checks](Animation-Checks.md).

~~~powershell
.\Play.cmd -RangeCheck -MovementCheck -benchmark -fps=60
.\Play.cmd -RangeCheck -WeaponCheck -HandsCheck -benchmark -fps=60
.\Play.cmd -RangeCheck -RegionCheck -benchmark -fps=60
.\Play.cmd -RangeCheck -PlayerBodyCheck -benchmark -fps=60
~~~

Repeat movement at 30 and 120 fps for movement changes. Run affected range launchers and verify all nine still open before a milestone. Keep logs outside tracked files.

Standalone tests cover the local mannequin. Network work requires a separate remote client. Compare server and client possession, movement, hit outcomes and shared state. Grow to four players for milestone acceptance. Use disposable saves for duplicate claims, interrupted travel, death and settlement tests. Record regressions with repro steps and severity.

## Playable review

Choose one question before the pass. Set a review point at the earliest playable version and a second at the integrated result. For an ordinary change, use one baseline run and one matched retest. Budget extra passes for unresolved failures. Surface an unfinished test honestly when a budget runs out.

~~~powershell
$run = .\Ranges\New-Playtest.ps1 -Task NS-01 -Mode Solo -Question "Can I find the staff exit after lockdown?"
Get-Content (Join-Path $run 'Review.md')
~~~

This creates an ignored local folder under Saved/Playtests. Record the actual build and copy relevant logs and captures there before another launch overwrites them. The helper records source status only. Keep the last good run separately. Summarize observations on the board so a teammate without local files can reproduce the test.

1. Walk the route in Unreal at player height. Record the map, start position, FOV, kit, encounter state, input sequence and any controllable seed. Compare at matching events when AI timing varies. Do not claim deterministic replay without verifying it.
2. For NS-01, compare the van bend, loading threshold, first view of the safe, both sides of the shutter before and after closure, and the route back. Capture a continuous run for pacing. For art changes compare the same camera and lighting before changing materials. For gameplay changes include the relevant logs.
3. QA or a separate review pass describes what happened, where, why it affects the player and how to reproduce it. Rank blocked progress, lost saves and divergent crew state first. Route the highest-impact problem to its owner. Repeat the failing scenario and check the fallback.
4. Report build results, scripted checks, observed play and open judgments separately. A screenshot can show a landmark. Only a playtest can tell whether a new player recognizes it.
