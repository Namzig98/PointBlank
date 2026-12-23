# Rift Heist · Live production board

**Current milestone** — [One complete 30-minute session](Roadmap.md). **Playable** — [NS-01 solo](../NightShift.cmd) or [garage](Garage.md) for Tutorial and Night Shift.

[Design](Game-Design.md) · [Decisions](Decisions.md) · [Review procedure](Technical-Standards.md#playable-review) · [Historical board and test evidence](Playtest-History.md)

## Integration boundary

Integration owns the [player and mission boundaries](Technical-Standards.md#player-and-mission-boundaries). Level design owns the Night Shift layout separately. Keep the current playable layout available through review of the Blender pass.

## VS-01 · Playability pass

**23 December · Approved for development** — When is it worth looking away from a doorway to help your crew? Anthony asked for more tension on the existing route. Integration based this [playability pass](VS-01-Playability.md) on the [merged UI](UI-02-Verification.md) at `c889880`. Anthony approved the changes for `development` after a Garage playtest. The ten-minute limit, patrol counts, weapons, supply prices and saves are unchanged.

- Gameplay 01 and Integration added the bolt distraction, optional drill assist, alternate approaches for responders and targeted contact warnings. Multiplayer 02 added temporary crew marks. Level 07 and QA 12 reviewed the entry and prompts. Integration added delivery signage and corrected the drill countdown.
- **Verified** — A crouched operator drew the guard off the Staff desk and cut power with no shots or alarm. In six full drill defenses with damage on, at least two redirected guards fired in each. Two separate escape tests put defenders at the exits. A guest took over the drill on both a clean and impaired connection. The four-operator session retained receipts for the Tutorial and both extractions through a restart.
- **Receiving** — A four-player replay exposed a blocked patrol after the intercom call. Integration moved the waiting guard beside the rack. Four full-roster seeds and the four-process replay passed the movement and clearance check. The host finished the loud job with 28 health. The quiet crew got all four back aboard without a shot. That return took 112 s from the case to departure.
- **Regression** — The local Range 07 network test now gives all four input drivers the same start. The earlier checks lost four hits in 240 attempts. The new timing gave 288 hits in 288 attempts with added lag and loss. Game firing and replication stayed unchanged.
- **Windows `ea551e4a7454`** — 15 packaged checks passed, covering 42 logs and 74 captures. Night Shift ran at a 60 FPS median at 1080p across 24,002 measured frames. The slowest window had a 16.98 ms p95. The scripted solo session lasted 8 min 29 s and the crew sequence lasted 9 min 9 s.
- **Next review** — QA 12 owns the first uncoached solo and four-player sessions and a second-PC LAN check. Watch whether players find Staff, share the door and motor, and choose a replay without coaching. Anthony owns acceptance of pacing and replay value. Scripted checks leave the [30-minute playtest](Slice-Checklist.md) open.

## UI-02 · Interface review

**23 December · Merged** — [PR #1](https://github.com/Namzig98/PointBlank/pull/1) landed on `development` at `c889880`. Can two operators rely on what the display says about their partner and their payout? Anthony approved the new look for development after a Windows performance comparison and local multiplayer tests. The [review](UI-02-Verification.md) compares `a349440`, `221fdaa` and the final interface with separate disposable profiles.

**Results** — The two-client check showed matching health and distinct cuts after rescue and departure. Gameplay and HUD now share the revive check. The van distinguishes extras and payroll, even during departure. All four clients retained their receipts after interrupted writes and a separate launch. The default 1080p build held a median 60 FPS through both heists on this PC. The first Garage hold increased by 0.71 seconds. Anthony and QA own [uncoached play and the second-PC check](Slice-Checklist.md).

## VS-02 · Rendering pass and playable review

**23 December · Deployment and verification** — Anthony approved the visual playtest and requested synchronized loading before the development push. Can the crew start together with a clear view and the entire clock? Base `e271df5` plus the approved working build. VS-02-A Multiplayer reviewed travel, VS-02-B QA reviewed timing. Integration owns code, presentation and tests. Use the existing Style B Garage and Compound PNGs read-only. Review the first delayed four-player start, then compare packaged routes and frame times. Require an equipped crew, responsive profile retry, no pre-start guard or timer activity, and a way past missing seats. Preserve the Garage ready vote, all nine ranges and existing saves.

**Director’s priority during integration** — Bring the whole playable slice to a consistent lighting and surface standard. Can an operator read the van, aim, an approaching guard and the next opening through mixed lighting? Keep the current geometry, collision, art direction, player response and HUD. The final session sign-off now follows the visual retest. Continue the isolated settlement and tutorial checks alongside art.

Integration owns the shared scene setup, local performance measurements and all **new** assets in `/Game/PointBlank/Rendering/`. The two environment cubes are built-in engine assets. The new files are surface maps named `T_PB_*` and material derivatives named `M_PB_*`. Source is in `ArtSource/Rendering`. Existing NS-06 and character binaries stay with their artists. Compare the Windows `600833d3b616` baseline, stock lighting and updated settings at the same cameras. Inspect material response, contact, mid-distance visibility, silhouettes and motion at play speed. Require the same routes to pass, and report frame time, hardware and any art still in blockout.

**23 December · Packaged review** — Windows `39f078855ec2` passed solo, delayed four-operator deployment, loss of a loading guest, impaired departures, both stair routes and contested cargo. The host held combat and the full clock. A three-trip, four-process session recovered $7,080 after restart. The [measurements](VS-01.md#packaged-deployment-review) include a short 1080p comparison. Anthony prioritized the UI-02 handoff. Integration completed the [matched real-time comparisons](UI-02-Verification.md#frame-timing) during that work. QA and Anthony retain the [uncoached and LAN checks](Slice-Checklist.md).

## VS-01 and VS-02 · Garage to replay

**Review question.** After seeing the first payout, can the crew explain what they kept, what they lost and whether they would risk a second entry? Integration owns the full session. Work began on c706da2 with NS-14 in progress. The local integration now includes e271df5 and its NS-06 warehouse update. Stay within Garage, Tutorial and Night Shift. Leave the other contracts and rift parked.

| Owner | Player-facing result | Evidence to review |
| --- | --- | --- |
| Audio 11 · NS-15 | Hear movement through the warehouse, distinguish handling from the drill and hear the van countdown. | Compare close and occluded footsteps, rooms, weapons and the last five seconds. Listen for masking. |
| UI 10 · NS-16 | Find dispatch, understand the first-clear award, choose a tool, pack the bills and board. | Check first and repeat prompts, host and guest instructions and short displays. |
| Multiplayer 02 and Integration · NS-17 | Claim goods once, share an order, retry failed writes and return to the right account. | Race the same item, stow two different goods, leave a guest behind, then reload every profile. |
| QA 12 and Integration · VS-02 | Finish an uninterrupted sequence, preserve earlier cash through failure and verify standalone startup. | [Checklist and test evidence](Slice-Checklist.md), [session record](VS-01.md). Keep human playtime separate from fixture time. |

**Integration evidence.** The [updated session record](VS-01.md#integrated-warehouse-and-recovery-checks) covers physical stealth exits, four-process combat, stale votes, camera ownership, payment recovery and the initial Garage exposure comparison. The [checklist](Slice-Checklist.md) distinguishes normal-start tests, scripted routes, fault injection and open human review.

**Decision.** Anthony owns acceptance of the feel, clarity and desire to replay. QA owns the first uninterrupted uncoached solo and four-person observations. No later milestone starts automatically.

## NS-14 · Guard and operator animation | VS-01 · Session review

Integration, Animation 06, Gameplay 01 and QA 12 on c706da2. Can a player tell when a guard is listening, searching or about to fire, and whether a hand interaction worked before reading the HUD? Keep shot rules, inventory ownership, mission timers, camera input and art assets unchanged. QA owns [matched checks and uncoached session notes](VS-01.md).

**Playable review.** Approach a guard from the side, make noise, cross a doorway and break contact. Check gaze before weapon raise, gait into cover, presentation after injury and grip during fire. At the security panel press E. Search a case, start the drill with F, then load payroll with E. Check that the off hand leaves and returns to the weapon while a nearby teammate sees the same action. Repeat while aiming, reloading and firing to check priority.

**Implementation.** Existing clips now blend with gaze, torso, arm and carry adjustments based on perceived cues. The guard shares shelter and leg state with clients. Generic operator gestures receive a world target from the server after accepted interactions. The switch, case inspection hatch, mounted drill and van cargo animate from mission state with collision disabled. The first inspection leaves the hatch open. These are procedural overlays with bounded reach. Cosmetic gestures can be lost in transit or skipped during another action. Exact hand contact across the full interaction radius, new authored clips and dedicated corner peeks remain outside this pass.

**Evidence and handoff.** Unreal Win64 Development and architecture passed. See the [VS-01 integration retest](VS-01.md#ns-14-integration-retest) for captures, injury movement, attention, tutorial, solo settlement and four-process successes and failures. One scripted stealth attempt ended in a downed operator. Repeat trips with matched guard temperaments completed the route. Guest events establish delivery only. Anthony owns the feel review. QA still needs uncoached solo and four-person sessions.

## NS-13 · Loot and supplier progression

Integration, Systems 09, UI 10 and QA 12 on 49c2739. Decide whether to detour for a [two-item order](Payroll-Night-Shift.md#ns-13--side-orders) or leave with payroll. Only stowed goods qualify. A surviving passenger should see $750 once, the [next supplier tier](Garage.md#ns-13--supplier-discounts) and an affordable upgrade after returning. Existing combat, loss, security, payroll and map rules stand.

**Scripted checks.** Win64 Development Editor, architecture and garage checks passed. Test-NightShift -Order moved an offshore drive and cigars to the alley for isolated rummage, pickup and stow checks. A partial order earned nothing. Settlement produced $7,350 including $750 once. Solo -Cut returned $13,800 after two runs and a lockpick purchase. -Failures returned $0 with zero credited extracts after wipe and timeout. Four-player -Crew -Cut passed two trips and restart with $10,650 on the host. Standard solo restart retained $9,000. The garage showed two credits, 10% off and a $6,480 rifle. Reviewed inventory and results captures at 1280 × 800 and wipe at 960 × 540.

**Director review.** Anthony approved NS-13 for development after the garage playtest. During [VS-01](VS-01.md), Anthony and QA compare a payroll-only escape to chasing a side order. Check whether the first purchase changes the second loadout and whether the bonus warrants another search. Reward amounts and supplier thresholds remain tuning choices. A split delivery by two human players is unverified.

## NS-12 · Ten-minute Night Shift | VS-01 · Session review

Integration, Gameplay 01 and Systems 09 on 9b32736. Decide whether the crew should risk a traced parcel or leave with payroll. [Rules](Payroll-Night-Shift.md#ns-12--one-more-stop) · [QA 12 baseline and retest](VS-01.md). One armed pickup should sound the alarm. Cutting the panel should keep both shutters open. Confirmed contact or drilling still brings armed defenders. Leave with $7,500 aboard and check for $8,100 solo including premium. No extension when calling departure late.

Win64 Development Editor, architecture and whitespace checks passed. Solo 17d629e51d42 verified the parcel, guard arrival, late departure and payout. Inspected the van and caption captures after reducing lamp intensity. Driver uses captions and synthesized cues. Anthony reviews tension from entry through boarding. QA still needs uninterrupted solo and four-person human runs, plus a shared parcel pickup under network latency.

### NS-12 · Container yard

Gameplay and integration. After the alarm, clear the yard or use the containers to break sight before the alley. One extra pair can enter from behind the stacks. No wave repeats. Navigation keeps them at least 17.45 m from the van rear. Anthony reviews the outdoor fight and retreat.

Development build, architecture and whitespace passed. Solo -Yard c007b9ca3dbd and four local peers -Yard -Crew 4b08ccf96d72 verified occupied spawn veto, two arrivals, shots in the yard and no further shots at the van. All three guests observed both guards and fire. Reviewed NS12_Court. Pressure 68f4711ecc08 verified the outdoor call alongside three drill responders and two indoor posts. These checks isolate combat and use scripted exposures. Full crew pacing remains open.

### NS-12 playtest revision · Escape under pressure

Gameplay and integration. Anthony found the return too easy. Choose whether to spend time cutting power to preserve the Loading route. The cut also releases a lockdown in progress. It never returns alerted staff to quiet patrol. Live inventory, the ten-minute clock and the single service dispatch cap remain in force.

Win64 Development Editor and architecture passed. Panel 30f47a6722cd verified release and gunfire after the cut. Awareness 8d7cae9c2ced verified confirmed sight under the cut. Pressure 5efbbafa310c recorded fire with 18.33 seconds on the drill and two defenders in position after payroll pickup. Risk 502fdb3f00d8 isolated the loft guards and recorded post 9 arriving at Security from upstairs. Anthony reviews live pressure and readability. QA owns full human sessions.

## NS-11 · Accepted for the slice

Anthony playtested Night Shift with learned cover and search and accepted guard behavior for now. Animation owns a later pass on more responsive, believable guard reactions. Multiplayer verification remains open for QA.

## NS-11D · Learned search comparison

Integration with 09 Systems, 01 Gameplay and 12 QA. Anthony reviews whether changing angles after contact feels more believable with learned search. Launch [Guard Lab](Guard-Lab.md) with `GuardLab.cmd -Tactics -Seed 3045`, stand using C until recognized and duck again. F6 resets the scene in the opposite mode. Try F3 with multiple guards. Integration has enabled NS11D1 alongside NS11B2 for the Night Shift field trial. Anthony reviews whether breaking sight and changing lanes feels believable in the warehouse.

Field trial on local 2a8c25e with pending NS-11 changes passed Win64 Development Editor and architecture checks. Night Shift awareness 004f10d8281a validated both bundled models, replayed scripted watch and recorded applied reposition and investigate choices. Guard Lab c971b8ff169c retained the F6 comparison and six controlled action probes. Multiplayer remains unverified.

Win64 Development Editor and architecture passed. Two independent 6,000-episode training runs produced identical weights. On 1,024 held-out synthetic episodes the model used all six actions. Mean exposure score fell from 0.824 to 0.308 while reacquisition fell from 56.5% to 47.9% against the simulated script. This tradeoff needs play review. In 036bce90064c the scripted guard posted and the DQN investigated the same contact, without tracking the hidden move. Reviewed both captures. Six Python scores matched Unreal and separate controlled observations exercised all six actions. This does not validate co-op or establish a preferred policy.

## NS-11C · Watch the last sighting from cover

Gameplay and integration. Anthony reviews whether to peek again or change angles after contact. Try Guard Lab F1, break sight after an exchange and use F7 for new dispositions. The inspector distinguishes posting up from holding an angle. The choice is shared by both cover policies.

Win64 Development Editor and architecture passed. Night Shift awareness 5ef778eede21 replayed high and low rolls in the same lane, verified two seconds stationary with weapon raised 112 cm from shelter, facing dot 1.00, no target or new shots, then interrupted the watch with a changed bearing. Guard Lab sight ebdbe9647145 independently selected a 3.93 s watch after contact. Duration and frequency remain subject to play review. Co-op unverified.

## NS-11C · Ground fire and cumulative limb damage

Gameplay and integration. Anthony reviews whether to stay exposed after dropping a guard. In F9 an armed guard with usable grip should pause a crawl for inaccurate single shots only with fresh sight and a clear muzzle. Both arms below grip threshold or accumulated limb damage end the fight.

Win64 Development Editor, architecture, sight and Night Shift awareness 99298a679246 passed. Solo injury fixture 033b3971bc64 logged right and left hand ground shots with 16 and 19 degree spread, 168.4 cm of subsequent crawl, collapse on loss of both arms and death on the eighth heavy hit to one knee. Reviewed GuardGroundFire.png. These are synthetic contacts through the damage handler. Online poses and live accuracy balance remain for review.

## NS-11C · Injured withdrawal

Gameplay and integration. Can a surviving guard escape the lane after losing leg support? Anthony reviews F9 in [Guard Lab](Guard-Lab.md). Target one knee and then both. A disabled leg should trail during withdrawal. With both legs disabled, usable arms should pull the guard behind nearby protection.

Win64 Development Editor and architecture passed. Solo hit fixture 523b3c13abd4 measured 168.2 cm on one leg and 168.1 cm by arm strokes into separate sheltered goals. Inspected GuardDrag and GuardCrawl. Paired duel 62c58ed285b2 and Night Shift awareness 043b663f56f0 passed. Online presentation, stairs and crowded paths remain unverified.

## NS-11C.1–3 · Close approach and investigation

Integration, 10 UI, 01 Gameplay and 09 Systems. Anthony reviews whether to approach from behind quietly or cross a guard's peripheral vision. Start in [Guard Lab](Guard-Lab.md) F9, compare walking and crouching, then try F3. Expect an audible approach to prompt a turn, a visible player to draw a response and a blocked player to stay unidentified. F6 compares cover choices only.

Win64 Development Editor, architecture and diff checks passed on the local 2a8c25e integration with prior NS-11 work. Baseline d51b040ebbc4 ignored the side approach and stayed facing away from a footstep during an investigation at 1.5 m. DQN 51ab0d386a1c and scripted c798363faf7e passed those cases, silent rear, crate, rail and suppression checks. Paired duel d4282d0f8afb verified inspector input, policy parity and actual walk input. Viewed GuardApproach and GuardTurn captures. Night Shift awareness 3dcc7966b66e passed. Co-op, human acceptance and longer search behavior in a full heist remain open.

## NS-11B · Night Shift field trial

Integration enabled the Guard Lab NS11B2 model for guard cover and peek decisions in Night Shift. Anthony owns the solo review. Break sight at Loading and change angles. Check whether guards hold, seek cover and reappear believably without tracking through walls. Use `-GuardBaseline` for the scripted comparison.

Win64 Development Editor built. Night Shift `-Contact` logged seven guards, first fire and a verified model decision at post 1. `-Awareness` passed both floors, including cover travel, rest and peek. Co-op and packaged play remain unverified.

## NS-11B · Guard sight through cover

Gameplay and QA. Can a crouched operator trust the cover in front of them while another guard checks the flank? Guard detection now requires an open path from the animated head to the first-person eye, with a three-centimetre margin and a reverse trace. Direct fire rechecks the path. Hearing, last-position suppression and the DQN stay separate.

Win64 Development and architecture passed. Guard Lab 280669710900 verified low crate concealment, detection from a second angle without sharing visual locks and reacquisition on standing. Of 121 sampled rail positions, 61 passed the new test and 41 previously accepted views were screened. Stairs 10f78aed5f8e passed both flights. Awareness cd448987daf9 checked both turns toward gunshots with no immediate lock through the rail, followed by recognition through open gaps. Anthony reviews live cover in the warehouse. Decorative art without a collision proxy and online replication remain outside these checks.

## NS-11B · Short-term memory and stealth

Gameplay and integration. Decide whether to retreat before recognition or risk holding an angle. Night Shift and Guard Lab share the crouched [visibility indicator](Night-Shift-Guards.md) and limited suppression. The new 11-input model uses recent visual contact, pressure and glimpse history for cover choices, initially in the solo lab. Anthony reviews doorway crossings and switching angles after contact. QA still needs to check multiple simultaneous operators and owner-only meter delivery online.

Win64 Development Editor and architecture passed. Crouch fixtures 8478f0dab241 (DQN) and f3c7329abef5 (scripted) investigated without firing on the first glimpse. In the first run sustained exposure reached confirmation after 2.27 s. After the player moved to the alley the guards fired one and two follow-up shots respectively at the original point. Checked five HUD captures. Awareness 78291b531623, paired duel and inference parity 5e1b2889d2bc and Combat Lab b857e254 passed. With 900 synthetic training episodes and 256 evaluation seeds, immediate reversals averaged 1.59 versus 1.92 for the previous network, high-risk exposure 3.65 versus 3.60. This compares two training runs and cannot isolate memory as the cause.

## NS-11B · Guard Lab

Gameplay, training, QA and integration on 2a8c25e plus uncommitted NS-11. Can a player read the opportunity to switch doors while a guard is in cover? Compare [Guard Lab](Guard-Lab.md) at the same seed, with identical approach and equipment. The lab remains solo. Night Shift now uses a fixed snapshot. Anthony owns blind review. QA should record which looks more human, excessive exposure, reversals and cases where a guard never checks the lane again.

**Experimental results** · Win64 Development Editor, dependency checks, simulator checks and normal awareness df983a3ea4a6 passed. Offline training used 900 synthetic episodes and 256 separate evaluation seeds. After correcting the proxy's indefinite hiding, the DQN scored higher on 250 paired timelines. Immediate reversals fell from 4.63 to 1.92 per 24 steps, but high-risk exposure rose from 3.13 to 3.60 steps. These are proxy metrics only.

**Unreal checks** · Fixed-step Loading, stationary operator, scripted first. Python and C++ agreed within 0.00005 on the probe. Seed 2694 (47e2e5aee397) had 6 versus 7 choices and 3 versus 4 cover arrivals. Seed 7674 (7727166c9b38) had 6 choices per mode. The scripted guard reached cover twice. The learned guard stayed exposed and killed the stationary operator at 14.5 seconds. Scene resets, comparison, seed controls and paired captures checked. Player preference, live movement and long-run generalization remain open.

## NS-11 · Guard personalities and reactions

Gameplay, level design, QA and integration on 2a8c25e. Read an opponent before deciding to expose yourself, hold or change doors. Compare Loading contact before and after, then check how a witness responds to a fallen colleague. Preserve NS-06 routes, fixed staffing, NS-09 gunplay and NS-10 survival. Anthony reviews the first encounter and replay. QA tracks the VS-01 baseline separately.

**Playtest revision · cover and attention** — Gameplay and integration. Anthony reported that the previous build still felt unconvincing. In raid 541674b5ad, post 9 went from search to combat in 0.144 s. Post 1 chose a new shelter on a search transition. Preserve the current retreat through momentary sight changes so the player can use the pause to change doors. Compare the same Loading approach with pressure and a quiet reposition. Anthony reviews believability. [Guard guide](Night-Shift-Guards.md) · [QA baseline](Playtest-History.md). Try Loading twice. Can you read who will duck or keep shooting without seeing a personality label? Does dropping a nearby coworker make a second guard hesitate without giving away a hidden player? Captions stand in for speech. Anthony owns feel review and QA owns the uninterrupted solo and crew VS-01 sessions.

Win64 Development Editor and architecture passed. Contact 8fd91316b792 had seven guards, no spawn shots and first fire at 17.11 seconds near (-3740, -150), compared with 15.18 seconds before. This is a pair of observations with different patrol draws. Lab 1890a922 showed a nearby contact subtitle. Four local processes 2c6465278985 passed stair traversal, guest fire, 13 initial guards and safe dispatch of two. Solo Garage 9124a9f0c899, Tutorial f69af18017af, two settlements and $9,000 restart 5669d8f845d0, wipe and missed departure at $0 a579d1ce6ba2 passed. After restoring the original non-warehouse flank roll and extending the fixture, rebuilt and passed awareness 55497b702425 including four dispositions, pressure, casualty recovery, panel facing and a protective response to a shout. Repeat the full session with people before judging pacing.

**Scripted evidence** — Win64 Development, architecture and awareness e7e827305ea4 passed. A controlled defender completed a 70.7 cm retreat through three forced sight-state changes, selected a 0.65 s pause and planned a 1.12 m step from shelter toward a firing lane without a target lock. The fixture advanced the wait explicitly. Doorway and both upper checks passed. Human comparison and crossing targets in co-op are open. A learned decision policy is a proposal only.

**NS-11 follow-up · Shots from below** — Gameplay and integration. An upstairs defender facing away should interrupt patrol, turn toward incoming rounds and confirm sight before shooting. In the scripted west and east railing checks, shots missed by 52.9 and 54.6 cm. Before (2038a9e0b631), facing dot products after one simulated second were −0.84 and −0.42 with neither player sighting confirmed. After (5bc5a083dd10), both rounded to 1.00 and confirmed sight on subsequent scans. These checks use level traces and controlled turn and sensing steps. Anthony's live review remains open.

## NS-10 · Surviving a firefight

Gameplay, UI, QA and integration from be476a1. Stay in the fight or disengage for a two-second treatment? Compare repeated close passes, four protected hits, exposed hits and recovery in the same lane. No bleeding, aim penalty or free self-revive. Preserve NS-09 gunplay and NS-06 art. Anthony approved this pass on the NS-06 warehouse.

**NS-10 scripted review** · Win64 Development. Lab 43109cbe75e8460aad01e7907af14f34 verified pressure recovery, 100 → 68 HP across four plates, then 56 HP, kit retention on fire or hit, and H completion through a close pass. Reviewed NS10_Break and NS10_Kit at 1280 × 800. Solo gunplay f02efda98298 passed at 60 simulated FPS. Four local processes cf61af1d7781 verified rescue at 48 HP, guest treatment to 98, expired rescue rejection, wipe, missed departure and restart. Use real time for the network failure fixture so the guest has time to respond. Architecture passed. Remote latency and the uninterrupted VS-01 review remain open.

**Near-miss review on NS-06** · Integrated development 7b212aa with local NS-10. The owning player sees a dark peripheral blink on a close pass. It builds through a volley and clears within 0.64 seconds of the last pass. Win64 Development, architecture, Lab a23e9facb0354736bf0c9b1280bd3893 and 60 FPS gunplay 50fa052c7373 passed. Compared Pass, Volley and Clear captures at 1280 × 800 with the reticle and HUD readable. Anthony accepted the survival and suppression changes in the all-weapons Night Shift preview with a vest and trauma kit.

## DEV-02 · [Combat Lab](Night-Shift-Dev.md#combat-lab)

Integration, on the NS-09 working tree based on ebc3432. Choose a weapon setting by replaying the same encounter and comparing stock with live tuning. Win64 Development check 31a29dcd0c4d404b946fad648592716f verified a target clear, three shots from the duel guard, seven warehouse guards, reset from down, saving, external reload, rejection of bad input and no account save. Reviewed all three scenes at 1280×800 and repeated the check (331182a583204105a6cf381826afb061). The mission sandbox passed after adding closer visible guard spawn candidates (b12b09ad7e344f1b9caba6d11f958520). Two-peer Weapons and architecture passed. Production values were unchanged during the initial lab review.

Camera follow-up (integration). Anthony can compare tap fire and bursts in the lane with the saved local settings. The operator view and shot direction now share a gradual rise of at least 60 ms. Mechanical recoil stays unchanged. Win64 Development lab check 16bd592eeeeb4e89a154551bd313ae47 compared weapon transforms, camera peaks and settling at 30, 60 and 120 FPS. Reviewed three ADS sequences in NS01_Gun_560386383a8b. Two-peer Weapons passed 75 shots. Anthony owns comfort review.

Rifle follow-up (integration, NS-09). Compare short bursts against compensating a sustained 5.56 sweep, or choose deliberate 7.62 taps. Win64 Development lab check 01c861a4cc2943ff9bc03e139b42a74a repeated a 30-round path and reset. Local Weapons 105511-13640 checked trace direction at spray landmarks and both peers reported 29 rounds during the 7.62 hold, then zero after 29 taps. Saved lab multipliers unchanged. Anthony owns pattern and cadence review.

Approved defaults (integration, NS-09). All 27 saved gains matched the production values. The lab uses the same baseline for F6 and page reset. Win64 Development build, architecture, lab 6c886b5242ec49a290bf12361fa9091e and two-peer Weapons 105945-8228 passed. Anthony accepted the gunplay after the all-weapons Night Shift heist preview.

## NS-09 · Gunplay and incoming fire

Gameplay, animation, audio and integration from ebc3432. Can an operator tell a near miss from a hit and decide whether to push a wounded guard or take cover? Compare the same approach and kit at Loading. Watch for sight recovery, weight transfer, readable enemy return fire and directional cues. Preserve damage, camera-to-trace alignment, weapon cadence, extraction and NS-06 art. Anthony owns feel review.

Run `Ranges/Test-Gunplay.ps1 -FPS 60` on a disposable solo profile for first-person captures. Repeat at 30 and 120. Use `-Audio` separately for real-time mixer output in Saved/BouncedWavFiles. This enables background audio in the test process. The fixture freezes AI steering, moves one real guard, fires the operator weapon and injects isolated incoming trajectories and damage events. Test normal AI separately with `Ranges/Test-NightShift.ps1 -Contact` and `-Awareness`.

**NS-09 review** · Win64 Development, RTX 4080. Matched live contact at Loading with seven guards and no spawn shots (9268a562b5c9 before, 02e74918a021 after, 30 fps target). First fire moved about 10 cm. The solo fixture passed sprint, ADS, shot count, recoil recovery, forearm reaction and collapse, plus near miss, plate and injury cues at 30 and 120 simulated fps (3e16bd961bd8, 2a70abe30239) before final spring and mix tuning. Reviewed 1280×800 captures after tuning at 60 (aa702716d72b). Listened to the real-time stereo capture (c4fac76ac444, 48 kHz, peak 0.228, zero clipped samples). Two-peer Weapons (PB07-20261222-100842-21364), awareness (f07dac572cc4), drill (57f6fa2f534a), Tutorial (94ed1947c885), architecture and four-process stairs (b39695c9ca64) passed. Guests saw upper fire. Remote hit pose fidelity, owner feedback under packet loss, sustained crossfire mix and frequency of retreats still need live review.

## NS-08 · Night Shift results and replay

Systems, UI and QA from aaf25a2. [Settlement rules](Garage.md#ns-08--night-shift-results). After a heist, can each operator explain the cut, what it costs to replace equipment and what to try next? Review the results screen and Garage return. Verify one receipt per run, matching guest totals and persistent records. No geometry, shared operator, Tutorial economy or NS-06 edits. The $600 award and $3,000 freight threshold are tuning choices for review.

**NS-08 scripted review** · Win64 Development, 30 fps test target. Solo Cut (9341c0c2cf4b) saved $13,800 after the pick, standard (1475923ca6ad) $9,000. Four processes (899bde27ac2a) verified $6,150 and $5,100 per guest, $24,600 and $20,400 paid, and $10,650 host balance after restart. Wipe and missed departure (ba8a73221e24) paid zero. Garage (9604c6d664fa), Tutorial (b59abf0ef384) and architecture passed. Reviewed NS08 captures in Saved/Screenshots/WindowsEditor at 1280×800 and loss at 960×540. Solo Cut rerun after the badge and recap contrast pass. Crew verification covers data only. These scripts cannot judge replay appeal. Anthony owns the next uncoached review.

## NS-07 · Crew plan and replacement gear

Systems and UI, based on 1ed216d. Decide how to enter and how much to spend on replacing gear. Review at dispatch, either shop and the van. The host brief should agree across the crew, all entrances stay open and restocking should charge only for missing items. No map edits or changes to settlement. Anthony owns play review.

Win64 editor build and Garage solo (3632677bf13b) and four-process crew (bdf8d27761e5) passed. Reviewed plan, loadout and van at 1280x800. Solo exercised route hit testing and restock rules. QA still needs to confirm actual mouse drags, shop shortcuts and guest route display. [Controls](Garage.md).

## Garage mechanics

Systems owns the [personal loadout](Garage.md#personal-loadout) and server transaction rules. Level design owns replacement geometry and the [station anchors](Garage.md#replacement-garage-handoff). Both current layouts stay playable while the maps are in development.

## NS-06 Receiving and Security art

Integration combined afbab2a with NS-13 c706da2. [Build, side orders, Garage and solo route checks](Playtest-History.md#ns-06-integration-with-ns-12-and-ns-13) passed. QA owns multiplayer follow-up. Anthony owns visual acceptance of the workshop.

Art owns ArtSource/Environment/NightShift/Workshop and /Game/PointBlank/Environment/NightShift/{SM_PB_Workbench, SM_PB_ChargerBank, M_PB_Workshop}. Preserve the forklift aisle and sightlines. Anthony reviews the [bench and charger bank](Playtest-History.md#ns-06-workshop) from the floor.

Art owns ArtSource/Environment/NightShift/Shutter and /Game/PointBlank/Environment/NightShift/{SM_PB_ShutterFrame, SM_PB_ShutterLeaf, M_PB_Shutter}. Check how players identify open and blocked exits at Loading, Payroll and Service. Keep existing collision and route timing. Anthony approved the [shutter appearance](Playtest-History.md#ns-06-roller-shutters).

Art owns ArtSource/Environment/NightShift/Forklift and /Game/PointBlank/Environment/NightShift/{SM_PB_DockForklift, M_PB_DockForklift}. [Three parked replacements](Playtest-History.md#ns-06-dock-forklift) retain the old cover boxes and aisle routes. Anthony approved the forklift appearance.

Art owns ArtSource/Environment/NightShift/Pallet and /Game/PointBlank/Environment/NightShift/{SM_PB_TimberPallet, M_PB_TimberPallet, M_PB_FruitStack}. Preserve cover and movement while separating fruit stock from loot. Anthony reviews Receiving and rack views.

[Local comparison](Playtest-History.md#ns-06-pallet-and-produce-pass) covers 398 pallets and 356 rack loads. Prioritize modeled and textured replacements for objects already on the map. Defer new additions such as the checkpoint turnstile.

Integration combined art 33985fa with development be476a1. [Merged checks](Playtest-History.md#ns-06-integration-with-ns-07-through-ns-09) passed after one four-player retry. QA owns follow-up on the intermittent Garage disconnect during concurrent tests. Anthony owns visual acceptance.

Art installed the [overhead kit](../ArtSource/Environment/NightShift/Overhead/README.md). Anthony reviews the approach to Security and the balance between the overhead lights and the entrance sign. Integration owns profiling and the packaged build. See [camera checks](Playtest-History.md#fruit-co-overhead).

Art installed the [floor finish](Playtest-History.md#fruit-co-floors) in Night Shift. Anthony reviews the painted path to Security, desk tile and drain against the stock floor. Integration owns packaged and performance checks.

Anthony approved the [Fruit Co wall scale](../ArtSource/Environment/NightShift/FruitCoWall/README.md). Art installed 16 full panels plus painted returns across 25 warehouse partition runs. [Camera review and renderer issue](Playtest-History.md#fruit-co-warehouse-partitions) are recorded. Anthony reviews the finishes. Integration owns the combined build and stability checks.

Art owns the [modular kit](../ArtSource/Environment/NightShift/Benchmark/README.md), Gangman finish and [52 model sheets](Art/NS06/Tripo/Library.html) on codex/ns06-art, integrated locally against 1ed216d. Can the crew recognize Security from the loading lane and distinguish searchable cases from fruit stock? The pass preserves freight logic, labels, collision and travel. Anthony reviews the approach and locker captures before wider rollout. Integration owns the next combined build. See [test notes](Playtest-History.md#ns-06-receiving-and-security).

## NS-05 · Priority freight

Base `3d9c9b7`. NS05-A Gameplay owns loot pools, NS05-B Systems owns payout and kit accounting, NS05-C UI owns the Redline report. Integration owns the Dispatch pass, patrol starts and checks. NS-06 environment art remains separate.

Review the [priority shipment](Payroll-Night-Shift.md#ns-05--priority-freight). Does the crew risk the detour, make a second van trip or leave something behind? Anthony owns the next uncoached run and acceptance of the provisional $4,500 per seat. Check affordability solo and in co-op before tuning again. Full 30-minute review remains open.

**NS05 scripted review** · Win64 Development, RTX 4080, 30 fps test target. Solo `-Cut` (53e17060737e) paid $8,700 then $4,500 and saved $12,600 after a pick. Matched four-process `-Crew -Cut -FixedCrew:$false` (0445856a4a7c) preserved NS-04’s $22,200 and $18,000 crew totals, quiet return with 13 guards and no shots, and $9,450 saved for the host. `-Failures` (628ba0d8f864) passed gear loss, wipe, missed departure and zero cash after restart. `-FullRoster -Cut` (9a01a4e829e7) verified the Reefer seal and crew pass. Tutorial (250358ef8723) and architecture passed. Reviewed Dispatch and success at 1280×800 and loss at 960×540 in Saved/Screenshots/WindowsEditor. The fixtures position the operator for the pass and office, then walk the route. They do not prove unaided discovery or exercise every rare pickup. No NS-06 assets changed.

## NS-04 · Working shift

Base `7903f2f`. NS04-A Gameplay owns guard work stops, NS04-B Level Design owns Fruit Co. dressing and exits, NS04-C QA reviewed optional cargo and expiry, Integration owns security, audio, tests and the combined pass. [Playtest notes](Payroll-Night-Shift.md#ns-04--working-shift).

Watch an uncoached run. Does the crew notice the false bottoms or the office clue? Record whether they risk the extra bag space, when they notice the lockdown and where the first returning defender makes contact. Ask which part they would play differently. The 30-minute review stays open.

**NS04 review evidence** · Win64 Development editor, RTX 4080, 30 fps test target. The automated pressure check sent two responders to payroll and observed guard 2 covering Dispatch after the safe opened (`87e4e5907aa1`). The hatch run observed the unclaimed bundle stain after the alarm (`eebaee82f6cc`). Four local processes at normal speed passed `-Crew -Cut -FixedCrew:$false` including the $22,200 payout, 13-guard quiet return with no shots and the bank restart (`0a6dfe8b6b95`). Accelerated networking lost a guest during travel in an earlier attempt. The pickup fixture teleports to the office and the loud route isolates settlement without patrols. These tests do not measure first-run difficulty, route discovery, audio balance or human session length.

## NS-03 Fruit Co. integration

**Character and prop art** · [Gangman](../ArtSource/Characters/Gangman/README.md) replaces the visible Dock guard. The original body drives collision and animation. Use `-StockGuards` for comparison. The Night Shift solo review recorded patrol, pistol fire, player damage and a head hit that downed post 0. The Style B pass restores angular facial planes and 4K maps with three mesh detail levels. The follow-up sharpens the eyes, hairline, collar points and cloth folds. Anthony reviews guard recognition at the Lockers doorway, facial clarity in daylight and pistol contact. See [matched captures and checks](Playtest-History.md#ns-03-gangman-clothing-and-face). Animation owns any grip revisions. This pass leaves route tuning with level design.

[Dock 04 Fruit Co.](Payroll-Night-Shift.md) is the Night Shift playtest. Layout source and conversion live under `ArtSource/Environment/NightShift`. Level design owns layout revisions. Integration owns gameplay markers, traversal, collision and regression routes. Earlier greybox room names and timings below are historical.

## Now · DEV-01 and slice polish

Anthony approved the security mechanics for iteration. Limit the public loop to Garage, Tutorial and Night Shift. Park RF-01 and the original district. Next review covers navigation, teaching the loop and the loud versus quiet payoff in a timed run.

[Developer sandbox](Night-Shift-Dev.md) on base `59e4a65` with local NS-02 changes. DEV-01A Systems owns tuning, DEV-01B Gameplay owns actions, DEV-01C/D QA covers isolation and dispatch. Integration owns the build and playtest handoff.

## NS-02 · Loud or quiet?

Compare [two ways into Night Shift](Payroll-Night-Shift.md#ns-02-route-experiment). Anthony accepted movement for now and requested this pass. Keep the layout for comparison. The uncoached NS-01 review below remains open.

- Base 59e4a65 plus the working Night Shift build. NS02-A gameplay reviewed security bypasses, NS02-B level design reviewed routes and patrol sightlines, NS02-C QA reviewed the test gaps. Read-only assignments, integration owns all code and test changes.
- Record the chosen approach, first detection, what the crew left behind and why. Check that the quieter return rewards spending a pick and that going loud feels exciting even when the counting door closes early.

## NS-01 · Warehouse checks still open

**Guard response review · NS-01D–F.** Anthony accepted the longer approach and upper wing for testing. The next review covers [guard behavior](Night-Shift-Guards.md), tactical movement and a fixed roster. Original Payroll is archived.

**Player brief** — The van is hidden in a blind alley. Around the bend you hear the counting room above the machinery. Take the fast loading entrance or slip through staff, cross the pallet aisles, steal payroll and get back to the van when the shutter drops. The same room should feel different on the way out.

**Current pass** — Listen for a shot in Security, wait eight seconds and check the Lockers defenders at the doorway. Test whether the player can read a guard’s response, break contact and reliably clear a room. Preserve the original district and Killhouse. Test the lockdown response without replacing fallen guards or creating a wave at the drill.

**Assignment record** — Base `59e4a65`. NS-01A traced the district dependencies. NS-01B (pb_level, `codex/ns01-level`) delivered the warehouse in DockNightLayout.inl. The coordinator integrated gameplay, revised sightlines and lighting and owns the test build. Independent QA reviewed collision, pickup and route evidence. NS-01D gameplay, NS-01E multiplayer and NS-01F QA reviewed the guard changes independently. NS-01G animation, NS-01H gameplay and NS-01I QA independently traced slow guard movement using the working source and preview logs. Integration owns the code and runtime checks. No binary claims.

| Test | What counts as a pass | Evidence still needed |
| --- | --- | --- |
| Entry | Spawn is out of sight. An uncoached player finds both entrances and explains their tradeoff. | Record which entrance the first player noticed, why and when. |
| Room | No shot from spawn to score. The player identifies the return route. | Mark the longest stretch without a decision during live combat. |
| Lockdown | The direct return closes. A player outside can rejoin through staff. | Leave a guest outside during lockdown and watch their return without directions. |
| Finish | A real payroll pickup reaches the van, pays once and survives a restart. Dispatch offers only Tutorial and Night Shift. | Compare live extraction with the [scripted review](Playtest-History.md#ns-01-warehouse). |

**Decision after review** — Keep if players understand the job and choose different approaches for a reason. If they get lost, change one sightline or landmark and replay. If both routes play identically, change the route before adding rooms. Write down the result even if the layout is discarded.

## Current session review

| ID | Owner | Starts when | Deliverable |
| --- | --- | --- | --- |
| VS-01 | QA | Scripted baseline complete, human review pending | Run the [session acceptance checks](Roadmap.md#session-review) solo and with four players. |

## Regression scope

Only Garage, Tutorial and Night Shift ship on the mission path. The district, courier, vault charge, alternate contracts and Dollhouse fixture are retired. Use [the current regression commands](Garage.md#checks). Preserve the nine independent combat ranges and source art.

## Regression verification

Win64 Development Editor built successfully. The Tutorial first clear, replay and restart verified $900 after one pick purchase. Night Shift verified both routes and $35,400 after two payouts and one pick. The developer sandbox checked shortcuts, restart, invalid settings rejection and live reload without writing an operator save. A listen host and three local clients verified ready reset, tutorial doors, lockdown shutters, quiet sensor bypass and settlement. The separate failure test forced a wipe and a missed departure and verified zero cash and pistol-only gear on reload. Uncoached timing and off-machine testing remain open.

## Historical baseline

The archived district had a garage, Killhouse, Payroll, Daylight and a shared Dollhouse encounter. Prior scripted checks covered drill response, lockdown, single-use picks and settlement. They skip travel and cannot establish pacing. See [previous results](Playtest-History.md#safe-and-security-playtest). Earlier Ready, Review and Blocked labels in that archive are historical.

**Handoff to Anthony** — Review the current Night Shift build. Check whether stair movement, alarm pressure and time to react feel fair. Can a crew break contact and explain where reinforcements came from? Keep or revise after playing. [Evidence](Playtest-History.md#ns-01-guard-response).
