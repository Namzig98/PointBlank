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

## Loading and crew arrival

The Garage ready vote agrees on a plan. A separate acknowledgement confirms that an operator has loaded the next world. Preserve both. The server holds the Tutorial briefing, heist clock, guard decisions, actions and movement while clients register. Host and guests wait for the equipped crew, initial guards and local warmup. The host checks that the crew remains ready for half a second, then publishes one actual start. Each client leaves the card on receipt, so clock estimates from a busy load cannot start play early or add a delay. A late arrival at an open Garage loads locally without pausing other players.

Keep the blocking travel card independent of objects in the world. Draw the matching viewport card while normal rendering, texture streaming and replication run behind it. Wait for the render fence, initial frames, lesson assets and priority graphics pipelines. [Unreal's precaching guidance](https://dev.epicgames.com/documentation/unreal-engine/pso-precaching-for-unreal-engine) describes the outstanding request count. UE 5.9 exposes the priority threshold in `PipelineStateCache.cpp`. Windows counts high and highest priority requests during the wait. Lower priorities still compile. The automated session fails if the warmup limit is reached.

Missing seats expire after 45 seconds if all connected controllers are registered. A registered player who leaves stops counting on logout. A guest still stuck in registration or acknowledgement after 120 seconds is disconnected. The host cannot skip an unreadable profile by waiting. F6 retries. Preserve crew-size, loadout, bank and receipt rules when changing this logic.

Use `Test-NightShift.ps1 -Session -Crew -DelayGuest` for a deliberately slow client and `-LeaveDuringLoad` separately for a dropped connection. With `-WindowsGame`, add `-LoadingImages` to `-Crew -Departure` or `-LeaveDuringLoad` for four rendered views. Check every deployment for a single host start, full clock and unchanged guard positions. Compare the game thread performance counters only for peers on the same PC. Keep wall time through loading separate from frame intervals after release.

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

When proposing or refining a mechanic, check [GameDev Superpowers](https://gamedevsuperpowers.com/) for a relevant demonstration or [symptom](https://gamedevsuperpowers.com/symptoms/). Follow the source links for deeper questions. If a reference informs a change, record the link, the player behavior we expect and one matched check. Treat the idea as a proposal until we have tried it in Rift Heist. Use our own code, art and tuning.

| Design question | Reference and comparison |
| --- | --- |
| Why did a guard freeze? | [Sense, think, act](https://gamedevsuperpowers.com/lessons/sense-think-act/) and [stuck units](https://gamedevsuperpowers.com/symptoms/stuck-units/). Compare recognition, chosen destination and actual eye and barrel clearance against the same player position. A blocked muzzle can look like a guard who never noticed you. |
| Can the crew anticipate danger and find a moment to regroup? | [Telegraphing](https://gamedevsuperpowers.com/lessons/telegraphing/) and [Left 4 Dead pacing](https://gamedevsuperpowers.com/case-studies/the-ai-systems-of-left-4-dead/). Mark the first readable warning, the first hit, the busiest exchange and the next safe decision on quiet and loud routes. Keep the limited roster and protected alley. |
| Can someone tell which room a threat is in? | [Sound occlusion](https://gamedevsuperpowers.com/lessons/sound-occlusion/). Keep the source and listener distance constant. Compare the doorway, the wall and the floor above before changing overall volume. |
| Did two people collect the same item? | [Authority models](https://gamedevsuperpowers.com/lessons/authority-models/). Race one find under lag, then compare the server owner, both packs and the final receipts after restart. |
| Was the second trip the crew’s choice? | [Loops and arcs](https://gamedevsuperpowers.com/lessons/loops-and-arcs/) and [running a playtest](https://gamedevsuperpowers.com/lessons/running-a-playtest/). Stay quiet at the results screen. Record what the players choose before asking why. [Scripted routes](https://gamedevsuperpowers.com/lessons/automated-playtest-bots/) check that each option works. |

~~~powershell
$run = .\Ranges\New-Playtest.ps1 -Task NS-01 -Mode Solo -Question "Can I find the staff exit after lockdown?"
Get-Content (Join-Path $run 'Review.md')
~~~

This creates an ignored local folder under Saved/Playtests. Record the actual build and copy relevant logs and captures there before another launch overwrites them. The helper records source status only. Keep the last good run separately. Summarize observations on the board so a teammate without local files can reproduce the test.

1. Walk the route in Unreal at player height. Record the map, start position, FOV, kit, encounter state, input sequence and any controllable seed. Compare at matching events when AI timing varies. Do not claim deterministic replay without verifying it.
2. For NS-01, compare the van bend, loading threshold, first view of the safe, both sides of the shutter before and after closure, and the route back. Capture a continuous run for pacing. For art changes compare the same camera and lighting before changing materials. For gameplay changes include the relevant logs.
3. QA or a separate review pass describes what happened, where, why it affects the player and how to reproduce it. Rank blocked progress, lost saves and divergent crew state first. Route the highest-impact problem to its owner. Repeat the failing scenario and check the fallback.
4. Report build results, scripted checks, observed play and open judgments separately. A screenshot can show a landmark. Only a playtest can tell whether a new player recognizes it.
