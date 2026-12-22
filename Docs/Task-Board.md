# Rift Heist · Live production board

**Current milestone** — [One complete 30-minute session](Roadmap.md). **Playable** — [NS-01 solo](../NightShift.cmd) or [garage](Garage.md) for Tutorial and Night Shift.

[Design](Game-Design.md) · [Decisions](Decisions.md) · [Review procedure](Technical-Standards.md#playable-review) · [Historical board and test evidence](Playtest-History.md)

## Integration boundary

Integration owns the [player and mission boundaries](Technical-Standards.md#player-and-mission-boundaries). Level design owns the Night Shift layout separately. Keep the current playable layout available through review of the Blender pass.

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

## Next · waiting on evidence

| ID | Owner | Starts when | Deliverable |
| --- | --- | --- | --- |
| VS-01 | QA | The three spaces are ready for pacing review | Run the [session acceptance checks](Roadmap.md#session-review) solo and with four players. |

## Regression scope

Only Garage, Tutorial and Night Shift ship on the mission path. The district, courier, vault charge, alternate contracts and Dollhouse fixture are retired. Use [the current regression commands](Garage.md#checks). Preserve the nine independent combat ranges and source art.

## Regression verification

Win64 Development Editor built successfully. The Tutorial first clear, replay and restart verified $900 after one pick purchase. Night Shift verified both routes and $35,400 after two payouts and one pick. The developer sandbox checked shortcuts, restart, invalid settings rejection and live reload without writing an operator save. A listen host and three local clients verified ready reset, tutorial doors, lockdown shutters, quiet sensor bypass and settlement. The separate failure test forced a wipe and a missed departure and verified zero cash and pistol-only gear on reload. Uncoached timing and off-machine testing remain open.

## Historical baseline

The archived district had a garage, Killhouse, Payroll, Daylight and a shared Dollhouse encounter. Prior scripted checks covered drill response, lockdown, single-use picks and settlement. They skip travel and cannot establish pacing. See [previous results](Playtest-History.md#safe-and-security-playtest). Earlier Ready, Review and Blocked labels in that archive are historical.

**Handoff to Anthony** — Review the current Night Shift build. Check whether stair movement, alarm pressure and time to react feel fair. Can a crew break contact and explain where reinforcements came from? Keep or revise after playing. [Evidence](Playtest-History.md#ns-01-guard-response).
