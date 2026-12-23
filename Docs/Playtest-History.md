# Vertical slice task board

## UI-02 · Handoff and first preview, 23 December

**23 December · Saved for review** — Can an operator choose an entry, pack the kit, recognize danger and explain the actual cut? Integration brought the two handoff commits onto `a349440` in `ui/heist-hud-v2`. UI owns the screens and art cache. Multiplayer owns the replicated health display and the two-process check. The scope is the Garage, Tutorial, Night Shift and settlement. Keep the loading barrier, gameplay authority and existing bank format intact. Anthony owns visual acceptance.

The first Unreal preview `28f1eca` reached Night Shift from the Garage, extracted one operator with a $6,150 base share and returned to the Garage. The editor checks `5aefab6bb5f8` and `3ae96b3041a8` exercised station actions, loadout presets, planning, dispatch and profile retry. The compact run recorded 67 of 67 images and 3 of 3 fonts before release. After layout scaling and drag adjustments, the UE 5.9 editor build, dependency checks and Garage run `52496f44c173` passed. The test used both kit drop targets, rejected their gap and verified the balance. Integration inspected the final planning and loadout captures at 1280 × 800.

The early editor pair `8260c1a766a6` stopped under memory pressure while the preview was open. The stock driver died in `d3cfa7da9ee4`. The overlapping run and next stock attempt were stopped. These did not count as completed benchmarks. Anthony requested the two longer comparisons and multiplayer checks before merging. He approved testing with independent local processes in place of the proposed two-person session for the merge. Human and separate-PC checks remain on [the slice checklist](Slice-Checklist.md).

## VS-02 · Visual playtest and loading, 23 December

Anthony paused the Windows comparison to inspect the new surfaces and lighting. Win64 Development Editor `VS02-light3` opened a fresh Garage in `VS-01/20261223-015345-643-Solo` at 1600 × 900. Earlier route `37e9aba51eab` and impaired departures `a9ef50bda9c0` passed. Following this visual playtest he requested synchronized loading before publication. The [Windows checks](VS-01.md#synchronized-deployment) cover the subsequent implementation.

## NS-06 integration with NS-12 and NS-13

Combined afbab2a with c706da2. The inventory HUD retained the side-order panel. Only local identifier names changed in DockPack, DockPackHUD and DockGarageHUD relative to development. Win64 Development Editor and architecture checks passed. The build still reports float conversion warnings in CombatLabPanel.

Night Shift c82fae901698 loaded the workshop, three forklifts, 398 pallets, 356 rack loads and three gameplay shutters. The side-order check verified a $750 bonus. Garage cfe1c54b94bd verified supplier tiers, loadouts and dispatch. Rendered solo 3c6df1db4a7f completed the loud and quiet routes and retained $9,000 after restart. Multiplayer was not rerun for this merge.

## NS-06 workshop

On 9b32736 the charger bay has one workbench (300 by 100 by 95 cm) and a two-station charger bank (320 by 60 by 160 cm). The import checked dimensions and floor pivots. Both use M_PB_Workshop. The modeled tools and cables are static details. Each original box still owns collision, navigation and impact classification. The editor build and architecture check passed. Headless solo 0bd697f4cc48 completed both routes and retained $9,000 on restart. Multiplayer and NS-12/13 integration were not tested.

Run Night Preview with `-ReceivingReview -WorkshopReview`, adding `-StockWorkshop` for the original blocks. Local captures in Saved/NS06/Workshop compare Bench, Bank and Aisle. FinalTop uses a higher camera for the work surface. Anthony owns visual acceptance.

## NS-06 roller shutters

Local NS-06 candidate on 9b32736. Two Blender meshes and one Unreal material cover three gameplay shutters, two closed dock doors and the fixed response gate. Static frames stay in place. Attached curtains inherit visibility from the original door components. The existing instantaneous transition, collision and security rules remain in effect.

Editor build and architecture checks passed. Use Night Preview with `-ReceivingReview -ShutterReview` and add `-StockShutters` for the original geometry. The offline review raises security to level 3 after the first view. The game reported route mask 3. The full rendered solo test was stopped for slow rendering. The same checks using NullRHI (6dde0f258b49) completed quiet and loud trips and verified $9,000 after restart. Multiplayer and NS-12 integration were not tested. Local Review captures in Saved/NS06/Shutter show open and locked Loading, the fixed dock door, locked Payroll and open Service. The response gate and second fixed door share the kit but were not individually inspected. Anthony owns visual acceptance.

## NS-06 dock forklift

On the local 9b32736 art branch, Blender exported one 24,564-triangle truck. Unreal imported it at 327.86 x 120 x 210 cm with no import warnings or errors. Three placements fit the generated Fruit Co blocks without overlaps. Editor build and architecture checks passed. Solo 161a8777ab71 completed both trips and verified $9,000 after restart. Multiplayer and NS-12 integration remain untested. Parked only. The open cab still blocks shots through the original upper box. The fork tips overhang the original collision by 88 cm and have no collision of their own.

For the Loading and charger bay views run Night Preview with `-ReceivingReview -ForkliftReview`. Add `-StockForklifts` for original geometry. See Saved/NS06/Forklift for local Stock and Final views. Anthony owns visual acceptance.

## NS-06 pallet and produce pass

Local candidate on 9b32736. The editor build and architecture check passed after renaming conflicting pack and garage UI identifiers. Unreal counted 398 timber pallets, 252 tall rack loads and 104 low loads. The existing solid boxes still handle cover, traces and navigation. Carton seams and handles are surface details. Solo Night Shift 5b634cb7fcff completed both trips and retained $9,000 after restart. Garage b855350d8429 verified loadout and dispatch. Multiplayer was not rerun for this pass.

Run Night Preview with `-ReceivingReview -PalletReview` and add `-StockPallets` for the comparison. Local captures in Saved/NS06/Pallet show Before and Final views of Base, Rack and Approach. The rack now shows individual cartons. Receiving retains its simpler freestanding stacks. Anthony reviews how well the player can distinguish stock from loot.

## VS-01 · Scripted baseline before NS-11

QA on 2a8c25e ran the solo Loading approach (7bddaadaf5cb) at a 30 FPS cap. Seven guards, two upper patrols, no spawn shots. The first shot came 15.18 seconds after the spawn sample at approximately (-4160, 143). The two Tutorial trips (c803a5cc26bd) covered drill and purchased pick, paying $1,500 then $0. Restart retained $900 and two receipts.

Repeat the same path and log the time **and location** of first fire. A moving guard can change both. These disposable scripted runs do not measure first-time pacing. QA still needs [uninterrupted human sessions](Roadmap.md#session-review) solo and with a crew of four. Record where players hesitate, what prompts a change of entry or retreat, and what they would change after settlement.

## NS-06 Receiving and Security

### NS-06 integration with NS-07 through NS-09

Win64 Development Editor compiled with existing CombatLabPanel float conversion warnings. Architecture, Garage bbe3dd11d1b2, Combat Lab 04f381415dd9492491ab3a8ced8fed1e and gunplay f32ec45a6781 passed. Reviewed scripted captures of Receiving, the roof, Gangman reactions, sights and the results screen. Two-peer Weapons 111403-1184 agreed on 75 shots, an interrupted reload and three refills.

Night Shift solo 0d4704250463 and local four-player 6937b0ee63b0 completed loud and quiet runs and verified $9,000 on host reload. Guests reported $4,500 and $5,100 cuts, matching $18,000 and $20,400 crew payouts. First four-player attempt 62eae386b9b5 lost guest connections returning to Garage after the second extraction while another four-player test was running. The same test passed on retry without changes. Cause unconfirmed. Packaged, off-machine and long-session stability were not tested.

### Fruit Co overhead

Blender 5.2 reload confirmed eight triangulated modules with closed edges, surface UVs and vertex colours. UE 5.9 checked the primary span of each FBX and finished the import with zero errors or warnings. The Win64 editor build passed. All three final standalone runs logged 100 truss sections and 37 fixtures. Original solid geometry and gameplay traces were unchanged.

Saved/NS06/Overhead holds the 1600 by 900 Before and Final overhead cameras, FinalGame standard cameras and FinalFloor threshold checks. The first pass washed out the Security sign. Art reduced direct light and specular reflections, connected the sprinkler branch and checked the sign, 04 stencil and three red beams in the final views. Visual review only. No multiplayer test, packaged build or frame time profile.

### Fruit Co floors

The editor build and standalone floor material import passed. The final material saved with no warnings or errors. Saved/NS06/Floors contains matched Baseline and Detail views of the approach, doorway, desk and drain at 1600 by 900. Game captures check the regular Receiving review cameras. Both variants logged 25 wall runs and 16 full panels. The earlier drain looked white in direct light. The cast iron finish now separates the ribs from the channel. The white guide and 04 stencil line up with the Security threshold. The tile border and runner are material details. No collision or light edits. No packaged build, multiplayer session or GPU timing in this pass.

### Fruit Co warehouse partitions

The NS-06 editor build placed 16 full-size instanced masonry panels across 25 ground-floor partition runs with painted steel returns for short spans. Original solids and door openings still drive collision and navigation. The first test showed a fallback checker because the glTF parent lacked instancing support. The project material now supports Nanite and instancing with all three original textures. Asset reload passed with no warnings or errors.

Saved/NS06/Wall contains Before and CoreRoom fixed cameras for Receiving, Checkpoint and Security. The UsualWall captures show both faces and the entrance under normal streaming. The StockPartitions flag restores the earlier dressed walls. The Bay and Repeat runs failed during startup with D3D12 material and GPU errors. The latter showed the Nanite shadow pass active. After moving panel shadows to the recessed cores, Core and CoreRepeat both completed the same offscreen test and CoreRoom passed with normal streaming. Stability beyond these checks remains unverified. The 139 m of partitions use 88 m of full-size panels on 13 runs and 51 m of painted sections including 12 short runs. No manual optimization, packaged build, multiplayer or performance test in this pass.

### Fruit Co wall fit

Blender 5.2 preserved 4,977,496 source triangles. UE 5.9 Nanite reported 4,977,304. A clean import and reload verified the material, floor pivot, 550 × 20 × 375 cm bounds and one box with zero warnings or errors. The first transfer mishandled invalid tangents. The corrected transfer preserves the original UVs, indices and three textures byte for byte.

The editor build passed. Matched standalone cameras in Saved/NS06/Wall (Stock and Final, Front, Back and Jamb) show the logo on the Security side, the bottom rail on the floor and the 140 × 230 cm entrance clear. The brick face is recessed inside the rails. Original collision and navigation remain active. No traversal, multiplayer or performance test. Anthony approved the scale.

Character and environment art started from 3d9c9b7 plus local Gangman work and pulled 1ed216d for the combined pass. The first base had a stale assertion after panel activation in both the stock and fitted runs. NS-05 corrected the expectation. Art kept the six room trims and labels and replaced repeated catalog imagery with 25 individual loot renders plus body armor.

Local evidence under Saved/NS06 on Win64 Development Editor UE 5.9 and RTX 4080. Baseline, OriginalLighting and Integrated use the same Receiving, Checkpoint, Security and Container cameras at 1440 × 900, 83 degrees, 30 Hz simulation and no motion blur. Integrated c134285d shows the teal threshold, sign clear of the support, scale drawers, counter and a distinct top stripe on the case. The camera fixture freezes guards and places the operator near a locker for Pack. Inventory contents vary. Initial cold captures caught pending shaders and color texture compilation. The repeat GuardFinal f243afe0 showed Gangman dressed, firing and down on a scripted head hit. Unreal rebuilt the FBX bind pose after the known matrix warning.

Scripted checks after NS-05 integration passed. Test-NightShift -Panel e0cb2e241723 covered lockdown, sensor cut, dye and repeat use. Solo -Cut f5a20ca591ac paid $8,700 and $4,500, verified seven quiet patrols with no shots and restored $12,600 after restart. Neither proves first-time recognition. Multiplayer, GPU cost, cooking and external Tripo generation were not tested. Anthony owns creative review.

## NS-03 Gangman clothing and face

Character art refined the guard for recognition before he fires. Compare Saved/Gangman/Polish/Daylight with Saved/Gangman/Tailoring/Finish using Gangman_fit_0.png and Gangman_fit_2.png. Both use the isolated 1920 × 1080 entry camera and a fixed 30 Hz simulation. The eye and hair edges are clearer. The new collar points and creases echo the gunman sheet. Iteration caught sleeve spikes and color bleeding inside the collar. The rig, grips, gameplay and level lighting remain unchanged.

The final Blender check found 110,240 triangles, no nonmanifold edges, 30 weighted finger groups and three packed 4K maps. Unreal regenerated the bind pose following the existing FBX matrix warning. The Solo directory contains the main project scripted guard check. Anthony owns creative acceptance. No packaging, multiplayer or GPU cost measurements on this pass.

## NS-03 Gangman facial planes

Character art revisited the guard after the director flagged patchy skin and a rounded face. The player should recognize the threat before the pistol comes up. The Style B sculpt sharpens the brow, cheek and jaw. Original 4K maps replace the 2K rebake. The material softens skin highlights and local UV repairs remove shirt color from the boots. Routes, lighting and weapon behavior are unchanged.

Local UE 5.9 evidence under Saved/Gangman/Polish compares Before and Sculpt with the same post 0 camera at 1600 × 1000, fixed 30 Hz and motion blur disabled. AI pose varies. Daylight/Gangman_fit_0.png uses a separate 1920 × 1080 review camera. Cheek shadows read more clearly in both views. Some softness remains around the hairline and shirt collar. The importer rebuilt the FBX bind pose after a matrix warning. The main Development Editor build succeeded and solo run Final/NS01_Gangman_39b1d1eb.log recorded patrol, one shot and a head hit that downed the guard. Anthony owns visual acceptance. Multiplayer, packaging and frame cost remain untested.

## NS-03 Gangman

UE 5.9 Win64 Development Editor, base 36aa148 plus the active Fruit Co. changes. Local evidence in `Saved/Playtests/NS-03/Gangman-20261221-231033/Final`. The stock and fitted review cameras follow post 0 near Lockers. AI movement and timing vary. The first review caught a skeleton scale mismatch and a high grip. The corrected main build loaded seven guards in solo run 2a084dd9. Post 0 traveled 165 cm from its patrol start, raised the pistol and fired. Health fell to 52. A scripted visibility trace hit the head, registered damage and downed the guard. The final capture shows the body on the floor. See the [review procedure](../ArtSource/Characters/Gangman/README.md). No packaged build, remote grip review or performance measurements on this revision.

## NS-02 security and infiltration

UE 5.9 Win64 Development at 59e4a65 plus working changes. Saved/Playtests/NS-02/20261222-022857-290-Scripted. Automated local tests on Ryzen 9 9950X3D and RTX 4080. Fixed simulation steps for paired runs. No real-time performance or difficulty conclusions.

- Ranges/Test-NightShift.ps1 solo 51dc6eaabcd6 and -FullRoster 416bb9635d50. Loud route tripped beams, resisted the late panel reset, rerouted through Packing, drilled, loaded and paid. The loud traversal isolates the gates with no patrols and briefly teleports to the panel and back to test the reset. Quiet route bought and consumed one pick, paged idle staff, crouched past 7 or 13 active guards, cut sensors and extracted with no shots fired. $35,400 after two runs and restart.
- -Pressure 9f06a3cbe521 isolated the other order. The test moved the operator to the panel, then payroll, then back to safety. The drill raised an alarm with sensors offline, redirected two defenders, triggered both shutters and dispatched two more guards. A firefight during the complete drill defense still needs player review.
- -Crew -FixedCrew a361e87db9db. One host ran the paired route. Three local guests waited at the van and observed the closed gates on one run and offline sensors with payroll unlocked on the other. Two $18,000 settlements and restart left the host at $8,400 and guests at $9,000 each. Accelerated clients logged saved-move warnings. Test live split approaches and latency separately.
- Early runs found exposed diagonal lanes in lockers and counting and a guard overlapping a new bench. Retested with cover and revised post 12. The -Awareness regression e6f620ec28c6 passed. Anthony owns the next uncoached review. Compare the time pressure of the one-use call with the drill defense before tuning.

## NS-01 guard movement after gunfire

UE 5.9 Win64 Development, working changes on 59e4a65. Evidence in Saved/Playtests/NS-01/20261222-020844-300-Scripted. Scripted local tests on RTX 4080 and Ryzen 9 9950X3D.

- The last preview showed guard 0 down about six seconds before guard 1 took damage. The previous alert speed of 180 cm/s played the forward jog at 56% on axis. An early movement test also showed the responder waiting 1.35 s for the next decision after the initial sound.
- Ranges/Test-NightShift.ps1 -Awareness, fixed 30 Hz. Run 347e1208eee2 measured 345.3 cm of travel and a peak of 350 cm/s at 0.83x jog playback. Reviewed NS01_Stride1 through 3. One guard approached and one held. Both covered the door at 1.45 s and 8.45 s and fired only after exposure.
- Before and after shortening the stride, eight consecutive-frame samples per run qualified with both ankle heights under 13 cm for the sampled foot at speeds above 330 cm/s. Median planar travel fell from about 5 cm (cd0f15ae2c21) to 2 cm per frame. Two final readings exceeded 12 cm around a repeated socket pose. This sparse proxy does not establish a perfect foot plant.
- Four local players passed stairs and dispatch in 6ec9893afb09 before the final stride correction. No remote visual review. Anthony to judge the naturalness of starts, turns and stops in a free encounter.

## NS-01 adjacent room awareness

UE 5.9 Win64 Development, base 59e4a65 plus local changes. Evidence in Saved/Playtests/NS-01/20261222-015726-460-Scripted. Run Ranges/Test-NightShift.ps1 -Awareness to repeat.

- 5a8996fb1a1c placed two defenders facing away in Lockers and used the operator's trigger to kill a guard in Security. At 1.45 s and 8.45 s both defenders faced the door with weapons raised and zero shots. One advanced while the second stayed at his post. Return fire followed exposure. NS01_Attention.png shows the entry.
- At the same obstructed position the test injected walk and sprint velocities through the movement component. Only sprint alerted the listener. The casualty passed the blocked view, exposed witness and repeat discovery checks. This isolates the defenders and teleports the operator between phases.
- Four local players passed the stair and dispatch regression in 464872f7220c. Normal approach b7d506557445 passed before the final investigation destination restriction. The first concurrent rendered stair check hit a GPU crash. The solo rerun 83609fdfa087 passed both flights and dispatch when run separately.
- Anthony owns the next feel check. Test other approaches, late arrivals after vigilance decays and player groups splitting between doors. The scripted doorway test covers one pair of rooms.

## NS-01 guard response

[Behavior and test controls](Night-Shift-Guards.md) · Local evidence `Saved/Playtests/NS-01/20261222-013825-761-Scripted` · UE 5.9 PointBlankEditor Win64 Development on `59e4a65` plus local changes. Automated clients capped at 30 fps. Ryzen 9 9950X3D and RTX 4080. No performance benchmark.

- Tested garage departures with one, two, three and four local operators. Server and connected guests counted 7, 9, 11 and 13 starting posts respectively. Logs fdf40b85a7cd, 38cbd5734f26, 47aa0abf3c9e and 81fae0a2719f.
- The solo and four-player fixtures isolated two defenders in succession. A reported position triggered a climb, the operator was exposed, each guard fired from an upper window and returned downstairs on losing contact. All three guest logs showed both firing events upstairs. Rendered solo captures NS01_WestFire and NS01_EastFire. The earlier district gantry regression 6aa13857 also passed both directions before perception integration.
- Simulated hearing, occlusion, recognition, smoke expiry and directional flashes passed. The drill redirected a post without a new spawn. A nearby operator vetoed the service dispatch permanently. In a separate reset of that test, both responders entered from the concealed corridor once. The fixture explicitly invokes the lockdown handler. A separate normal approach b0acf06cb7b2 observed seven guards and no shots at spawn, then fire near staff.
- Agent review found hearing priority, aim settling, blocked stair replanning and shot attribution risks. Integration changed these paths. Retest player obstruction on a busy flight, actual difficulty, fights across rooms, and long multiplayer runs manually. No new playable equipment. Anthony owns playtest feedback.

## NS-01C service alley and upper wing

Local review folder `Saved/Playtests/NS-01/20261222-011244-138-Scripted`, base `59e4a65` plus the NS-01 working changes. Anthony liked the original layout but could rush through it. The van moved 29 m west and 10 m farther back. The long view now ends at a signed turn. Two staircases link freight to four upstairs spaces with two optional loot boxes. The office and counting approaches gained staggered cover.

- Live contact check `NS01_e89d733ac542` recorded seven guards, two upper posts moving, no shots at spawn and first fire 26.4 seconds after movement began. The first version took about 8 seconds. This is a scripted approach to staff. It stops at first contact.
- Solo `Test_Night_5ec58d8ebc1a` reached the safe in 89.7 s via loading and the entire upstairs route, then 58.5 s via staff. The earlier staff test took 36.2 s. The ground comparison includes the office detour. These are waypoint walks with short capture pauses, no combat and no sprint. The first Records test stopped too far from the box. The revised position produced a search prompt.
- Crew `Test_Night_1f4ee0333708` walked the same loading loop on the host, including both stairs. All three local clients observed shutter collision. Both scripted tests extracted twice and restored two receipts per player after restart. The solo balance was $35,400 and the host balance was $8,400 after the pick. The original district regression `Test_Slice_c6992a1a6024` passed six trips and restart.
- Keep the upper wing optional for this review. Human route choice, full-fight pacing, guest traversal and difficulty remain open. The two upper guards defend their own floor.

## NS-01 warehouse

PointBlankEditor Win64 Development on base `59e4a65` with local NS-01 changes. Local review folder `Saved/Playtests/NS-01/20261222-005536-479-Scripted`. The first review caught a poor starting view and a last-leg teleport in the route test. Reoriented spawn, reduced lighting, added shutter ribs, isolated payroll from the optional loot pages and walked the whole return. Also moved the test waypoint inside the panel's reach after the first staff run failed.

- `Ranges/Test-NightShift.ps1` (0a915dccd582) and `-Crew` (0178eda593da) passed. The host walked to the safe via loading in 35.9 s and staff in 36.2 s. Loading closed after 12 seconds of alarm during the 22-second drill. All three guests registered collision. The host took the case through staff to the van, then repeated via security with a purchased pick. Each trip paid $18,000 once. Fresh processes restored two receipts each, $35,400 solo or $8,400 host and $9,000 per guest.
- These checks reposition in the garage, skip combat and accelerate departure. The local guests waited at the van. `-Contact` (257d6534c5a8) separately confirmed five live guards, no gunfire at spawn and shots outside staff. `Ranges/Test-Slice.ps1` (9a9dbf77b872) passed six district trips and restart.
- **Open** — An uncoached run, guest re-entry, the full fight and pacing. The two approaches take almost identical time on foot. Anthony to review the choice before tuning. The close-up safe still has bright highlights.

## Safe and security playtest

PB01-S, PB09-E and PB10-L integrated the alarm response, garage tools and oversized loot with the shared safe interaction. See [playtest controls](Garage.md#safe-playtest). The editor build, solo garage test, two Killhouse trips solo and with four local operators, and six solo contract trips passed. The solo contract restart restored $88,400 and the lockpick after losing the drill. The tutorial fixture resets the alarm after combat to check the camera separately, then triggers the drill and waits for backup. The contract fixture bypasses security escalation and travel on foot.

The 22-second drill and lockdown shutters passed solo and four-local-player training runs. Three guests reported the drill and changed collision. Capsule sweeps checked the closed cash entrance and clear side exit. The six-trip solo fixture forced and released both district shutters in Daylight and Payroll and checked the receiving side door and east motor pool exit. These checks use teleports and do not measure the difficulty of fighting through the detour.

The standard drill now attracts three staggered responders. Two fired during the solo Killhouse test and three fired in the four-local-player run. Both fixtures started without picks and bought the $600 kit for the replay. The new six-trip solo balance is $89,900. The earlier drill purchase and loss test above describes the previous economy.

Single-use picks passed the solo contract and solo and four-local-player Killhouse checks. A deliberate miss retained the pick. Opening a safe consumed only the opener’s pick across a restart. The Payroll test rejected reuse at dispatch. The shutter sweep now checks geometry separately from guards in the doorway.

Next review belongs to gameplay design. Time the full garage → Killhouse → Payroll → Daylight session. Track whether crews pay $600 per safe, whether split rewards justify risking the haul, and where players need coaching.

[Roadmap](Roadmap.md) · [Roles](Agents/README.md) · [Checks](Technical-Standards.md)

Kickoff reviewed against 7b6defa. Six read-only reviews complete. PB-03 is in review. Ready means available for assignment. Move through Active, Review and Verified with evidence. Mark Blocked with the dependency when necessary.

| ID | Owner | State | Deliverable and acceptance |
| --- | --- | --- | --- |
| PB-00 | pb_studio | Ready | Record the working revision, write scopes and QA baseline for the first sprint. Keep art and network work independent. |
| PB-01 | pb_qa | Review | Capture the existing range baseline at a recorded build and frame rate. Archive each log separately. |
| PB-02 | pb_gameplay | Ready | Trace the RangeMovement.cpp X clamp at −254 cm. Specify a heist traversal check crossing that coordinate both ways while preserving the range test. |
| PB-03 | pb_multiplayer | Review | Inspect ARangeShooter setup and dummy spawning in PointBlankRange.cpp. Establish a listen server and one remote client on Range 07. Check distinct possession, mutual movement and no duplicate targets. Record observed failures before fixes. |
| MP-02 | pb_multiplayer + pb_gameplay + pb_qa | Review | [Four-player development and QA](../README.md#range-07-four-player-co-op). One editor, three scripted clients, camera switching and separate process checks. |
| MP-03 | pb_multiplayer + pb_gameplay | Review | Replicate jog, crouch and aimed movement. Compare positions, stances, camera and pistol state for four owners across frame rates and packet loss. |
| MP-04 | pb_gameplay + pb_qa | Review | First-person test pistol, confirmed hit feedback, and server rejection checks for all four players. |
| MP-05 | pb_multiplayer + pb_qa | Review | Shared Range 07 ragdoll, per-bone impulses, pose delivery and four-player performance checks. |
| MP-06 | pb_multiplayer + pb_qa | Review | Four-player physics load test, replication under load, low-FPS reset and frame-time checks. |
| PB-04 | pb_environment | Review | Deliver one calibration crate following the [pipeline](Asset-Pipeline.md). Send source, export and dimensions to Technical Art. |
| PB-05 | pb_techart | Review | Import and reimport the crate. Confirm bounds, pivot, collision, material slots and lighting response. |
| PB-06 | pb_level | Review | Block out Dock 04. Freeze grid, doors, cover, van clearance and shutter detour before final modular modeling. |
| PB-07 | pb_environment + pb_techart | Blocked by PB-05 and PB-06 | Model one approved bay and capture a matched daylight and lockdown pair. Level Design retains map ownership. |
| PB-08 | pb_multiplayer + pb_qa | Partial | Two simultaneous pickups award one item. Crossing the rift retains cargo without reviving casualties. Extraction pays once. A wipe banks nothing. |

## Ownership

Parallel work from development 48724d1 was integrated locally in PointBlank on codex/compound-alerts. PB-04 used PointBlank-pb04-crate for the calibration source and export. PB-08 used PointBlank-pb08-cargo for shipment handling. Production integrated the changes and owns the current copy. QA used separate logs. PB-04 and PB-05 crate locks released after import review. Assign gameplay rules to Gameplay, server transitions to Multiplayer and persisted rewards to Systems. Agree shared interfaces before editing. QA validates the combined result.

## Kickoff evidence

Blender 5.2.2 LTS started in background factory mode and reported FBX and glTF exporters. No model was exported or imported. The movement and pawn findings are source observations. No Unreal runtime tests have passed or failed in this kickoff.

## PB-03 four-player network check

- Clean starting revision 17b6ea6. Local changes in PointBlankRange, Ranges, README and this board. No binary assets edited.
- Before changes, a Range 07 listen host and one client each logged two independent single-dummy setups after joining (BaselineH and BaselineC). Each shooter built its own room and targets at the same coordinates.
- The separate co-op mode builds one room per world. A fixed mannequin uses a server-scored hit volume. An initial four-player run exposed unresolved movement bases. Named static geometry fixed the warnings. The server rejected a fifth connection with "Server full" (Net0).
- UE 5.9 Development Editor on Windows 11, Ryzen 9 9950X3D, RTX 4080, headless. All nine solo bays reached "Range ready" at -benchmark -fps=60 before the network floor fix. Logs Solo1 through Solo9.
- Run the [four-player check](../README.md#range-07-four-player-co-op) at a 30 fps cap. The host and three local clients completed 12 rounds with four distinct owners, matching settled positions and 48 hits (PB07-20261220-192852). The same check passed with 50 ms outgoing delay and 2% packet loss on each process (PB07-20261220-192956). Logs stay under Saved/Logs.
- Next owner pb_qa. Verify rendered controls, teammate visibility and movement on four separate PCs, then run a longer session with disconnects and rejoins. Full weapon replication, reactions and mission state remain open.

## MP-02 studio and regression checks

Based on 17b6ea6 with the local PB-03 changes. One integration writer. Multiplayer, Gameplay and QA reviewed editor launch, camera ownership, animations and test integrity. No binary assets changed.

- Editor command in Source/PointBlank. Game logic in PointBlankRange. Launchers and test harness in Ranges. The three-round pistol is a test fixture, separate from the solo weapons.
- Windows 11, Ryzen 9 9950X3D, RTX 4080, UE 5.9 Development Editor. The first headless editor startup failed before the command ran. The normal desktop editor started one listen server with three client previews. Verified CREW 4/4, automatic fire, Tab across all three players and Home back to the host. The headless regression suite uses independent game processes.
- QA at 30 fps with -MemoryCache. Check all four owners on every peer, shots credited per shooter, one target, ammo, reload animation entry and completion. Snapshot tolerances are 25 cm from the movement goal and 2 cm per axis between peers.
- Running Stress concurrently with Impaired caused time stamp warnings and a missed movement goal in the first Stress round. The script now locks the suite per checkout to prevent overlap. Do not rely on this check for performance measurement or full combat correctness.
- Final build passed Local (3 rounds, 12 hits), Impaired (12 rounds, 48 hits) and isolated Stress (3 rounds, 12 hits). Reports in Saved/Logs are PB07-20261220-195317-22812-Local.json, PB07-20261220-195353-19800-Impaired.json and PB07-20261220-195518-26680-Stress.json. Verified the lock rejects another writer. All tests were on one machine.
- Next owner pb_qa. Test sustained play on separate PCs, interruption and rejoin, and camera recovery. Check first-person weapon work with pb_gameplay separately. Typical, Poor and the 360-round soak remain untested.

## MP-03 movement checks

- Local changes on 17b6ea6, same Windows 11 hardware and UE 5.9 Development Editor as MP-02. Rebuilt successfully. Solo Range 07 loaded one dummy and the carbine and exited normally (MP03Solo7.log).
- Four independent processes with memory cache. Local runs capped at 30 and 120 fps passed three rounds each with 12 hits each. Impaired at 30 fps passed 12 rounds with 48 hits under 50 ms outgoing delay and 2% loss per endpoint. See Saved/Logs/PB07-20261220-200531-27096-Local.json, PB07-20261220-200608-27096-Local.json and PB07-20261220-200648-27096-Impaired.json.
- Checks cover ownership, per-axis position agreement within 2 cm at checkpoints, gait speed limits, crouch height, aimed strafe, field of view, shared hits and reload state. They do not measure jitter between checkpoints.
- Next owner pb_qa for separate-PC sessions, reconnects and sustained play. The test pistol still needs a full first-person weapon pass from pb_gameplay.

## MP-04 first-person pistol

- Baseline matched development aa14384. UE 5.9 Development Editor, same Windows 11 PC as MP-02. CoopRange, Test-Coop.ps1 and README changed. First run overlapped editor startup and missed the first checkpoint. The fourth shot arrived 0.49 s after the host snapshot. Keep this hitch case open for pb_qa.
- After adjusting sights and audio, four processes passed three Local rounds at a 30 fps cap and six Impaired rounds at a 120 fps cap (50 ms outgoing delay and 2% loss per endpoint). Server credited 36 hits and rejected 12 empty and 12 mid-reload attempts. See Saved/Logs/PB07-20261220-201836-8120-Local.json and PB07-20261220-201926-5532-Impaired.json.
- Corrected the camera-space grip offset after visual inspection. Three additional Impaired rounds at a 30 fps cap passed (12 hits, eight rejected attempts, Saved/Logs/PB07-20261220-202135-19808-Impaired.json).
- The three-round pistol remains a range fixture. Recoil is cosmetic. Next owners are pb_gameplay for weapon tuning and pb_qa for sustained sessions, separate PCs and reconnects.

## MP-05 shared physics target

- Local MP-04 plus CoopTarget.cpp, CoopRange, Test-Coop.ps1 and README. Same Windows 11 PC and UE 5.9 Development Editor. Replaced the fixed scoring box with a server dummy that releases on first hit and applies every contact through HitRagdoll.
- Saved/Logs/PB07-20261220-202815-33344-Impaired.json. Four headless processes at a 60 fps cap with 50 ms outgoing delay and 2% loss per endpoint. All peers matched 12 ordered impacts and three falls. Active p95 frame intervals ranged from 16.96 to 17.06 ms. Maximum active interval 19.07 ms. Peak server impulse handling 89 microseconds. One client reached 750.17 ms outside the active windows.
- Live PIE CoopStudio.log. First two volleys ran at about 3 fps (15 frames in five seconds). Three traces struck RoomBlock77 and neither target crossed the drop threshold before reset. Bodies 3 through 7 each took three impacts and registered a fall in all four worlds at normal foreground speed. Recheck background throttling and reset timing under sustained low fps.
- Next owner pb_qa. Investigate startup hitches and profile rendered sessions on separate PCs. This drill measures one forced collapse at a time, without scaling to a crowd.

## MP-06 four-player physics load

- Local changes following MP-05 on the aa14384 development snapshot. Same Windows 11 PC and UE 5.9 Development Editor. See [benchmark instructions](../README.md#four-player-physics-benchmark). Logs and JSON reports are under Saved/Logs.
- First headless run PB07-20261220-203501-644-Local-Bench lost pose updates. One client saw only five of twenty drops. Independent replicated target channels fixed the missing drops. PB07-20261220-203719-18116-Local-Bench then exposed a client missing wave one. The host now waits for four ready acknowledgements.
- Rendered host at 1280x720 plus three headless clients. PB07-20261220-203910-9276-Local-Bench with all caps at 120 had 110 hits and falls on each peer. Failed client frame pacing at up to 20.20 ms p95. PB07-20261220-204117-6560-Local-Bench with uncapped clients passed the 60 FPS and 16.67 ms p95 gates, but a 20-body host frame took 178.13 ms.
- The separate single-target pistol test PB07-20261220-204305-2324-Impaired passed 12 hits, three falls, ammo, reload and movement checks at a 60 FPS cap with 50 ms outgoing delay and 2% loss per endpoint.
- PB07-20261220-204353-27776-Local-Bench passed with the launcher settings (120 host, 240 client caps). Each peer saw 110 impacts and 110 falls including five at a forced 3 FPS host rate. Twenty-body waves peaked at 20 awake, 119.66–119.87 host FPS, 8.78 ms highest host p95 and 15.92 ms worst host interval. Host CPU averaged 33.79–36.26% per wave, GPU 4.13–4.36 ms and outbound traffic 221.87–222.62 KB/s across three connections.
- Next owner pb_qa. Trace the 106.97 ms outlier on a headless client during the 20-body run, then measure sustained load and packet loss with separate rendered machines. The automated gate covers average and p95, so a single hitch can still pass.

## PB-06 warehouse review

Level Design 07 delivered [The Compound](Dock04.md) against `17b6ea64` using `Dock04Layout.h`. Integration added `Dock04.cpp` and `Dock04.h` in PointBlankRange, both Dock04 launchers and the README entry. All geometry is text-authored. No binary asset locks were needed.

The original layout in daylight and lockdown passed the six Unreal route checks and three cover and exit traces. The operator reached the former cash desk via both approaches. A local host and three clients each saw four operators enter through the open dock. Review the grid, sightlines, door widths and van clearance with Anthony before freezing dimensions. QA should run the split crew route in [Dock 04](Dock04.md). Environment and Tech Art take PB-07 after approval and PB-05.

### Expanded objective route

Anthony requested about 20 minutes for each heist. Receiving replaces the original cash desk. The 157 × 58 m footprint now includes freight, power and a secure counting house. See [the route study](Dock04.md) for timings. The first solo walks measured 3.4–3.6 minutes without resistance. A local listen host and three clients all reported the same assigned bay and completed shipment in a station-based test. A full human crew run remains open.

Next review the routes and navigation with Anthony. QA should check early splits, the two paths around the teller screen, carrier disconnect and street exfiltration. Encounter design and cargo handling are the largest outstanding pacing risks.

### Compound guard playtest

[Guard behavior and test controls](Dock04.md#guard-playtest) are ready for review. DockGuard implements nine server-run patrols. Dock04 connects weapon traces, health and retries. RangeBehavior and PointBlankRange expose external orders while retaining the range reactions. CoopRange provides the shot dispatch hook. Dock04Layout adds two pallet screens.

The development build passed. The daylight entrance test showed patrols, aimed bursts, lateral cover movement, operator damage and a retry. In a local listen session all three clients saw the first guard's shot count and collapse. Distant posts stayed quiet. The test uses a scripted player placement and hit. Next have QA try a split crew in both layouts, check response to losing contact, test carrier downing and measure heist duration with human players. Final visual kit, synchronized corpse poses and persistent death rules remain open.

### Compound guard coordination

Base `48724d1` on `codex/compound-alerts`. The new [alert and flank checks](Dock04.md#guard-playtest) cover perception, local contact reports and paired roles. DockGuard owns server decisions and shared states. Dock04 emits objective sounds and selects the longer player trace through CoopRange. Existing range distances are unchanged.

PointBlankEditor Win64 Development passed. The rendered daylight test at a fixed 30 Hz recorded investigation without a shot through the dispatch wall, street engagement at 38.8 m, a side approach around the racks during covering fire and return to patrol. The scripted operator receives health resets during that test. The local listen host and three headless clients at a 30 fps cap recorded covering fire and the first guard going down. No distant defenders joined the entrance fight.

Next QA should try two independent player contacts, interrupt the covering guard mid-flank, compare walking and crouched approaches and time the other sectors with a human crew. The controlled warehouse test establishes behavior on one route. Other flanking routes and human difficulty still need review.

### Dynamic navigation and guard temperament

DockNavigation uses Unreal AIModule graph search over Dock 04 collision. DockGuard now scores reachable cover and shooting angles, limits group flank decisions and handles blocked paths. No binary assets changed.

The Win64 development build passed. The daylight navigation probe verified a two-segment rack detour and the gate changing from blocked to passable. Across three operator locations with 48 decision seeds each, 34 flank plans were accepted with 14 distinct endpoints. These are planner checks. The rendered 30 Hz scenario used a fixed seed to show a completed flank and a return to patrol. The local four-player test exercised the shoot-first outcome and all three clients registered the guard collapse. See [test flags and references](Dock04.md#guard-playtest).

Next QA should compare human runs in lockdown and daylight, including a moving crew, crowding at doors and encounters beyond receiving.

### Inspection platform

Dock04Layout shares stair geometry with DockNavigation. DockGuard reserves the deck for one yard guard after a confirmed sighting. The Win64 development build and solo daylight `-Dock04High` checks passed at 60 Hz headless and 30 Hz rendered. Power and gate guards took opposite stairs in separate trials, fired over the rail and returned to patrol. The gate guard recalculated its lane after a 6.7 m change in contact position. Alert and ground navigation checks passed. The four-peer entrance fight passed separately.

Next QA should test the platform in co-op with players blocking a stair and splitting around freight. Guards follow a smooth slope with their existing run animation. Feet can intersect individual steps.

### First robbery integration · 48724d1 plus working changes

- Gameplay and animation. Dock guards continue bursts through nonfatal impacts. The rendered 30 Hz test recorded a shot 0.133 s after a body hit and 0.200 s after an arm hit. Both missed and the guard stopped at six shots after collapse. In a local four-peer test all clients saw a live reaction, six shots and collapse. Individual physics poses can differ across machines.
- PB-01. QA ran the Range 07 survival and Range 09 region and burst checks at 60 Hz headless. Survival reached stage 18, region checks passed 30/30 and six burst scenarios ran. Logs are under Saved/Dock04/QA*-20261221095310.log. Full nine-bay baseline remains open.
- PB-08. Solo daylight checked the objective sequence, duplicate uses, drop and recovery, and van loading. A listen host and three local clients tested three claims for one shipment. The winner disconnected, both remaining clients received the drop, and a survivor loaded it. See CargoSolo.log and CargoNet0–3.log under Saved/Dock04. This covers contention and disconnect recovery for one case. Rifts, wipe settlement and payment are still pending.
- PB-04 and PB-05. Blender 5.2.2 and Unreal 5.9 round trips verified the [one-metre crate](../ArtSource/Environment/Dock04/SM_PB_Crate_01.md). Daylight and lockdown confirmed correct bounds and ground alignment, visibility hits and pawn sweeps. The review uses temporary colours. No production map was modified.

Next parallel assignments for the first robbery milestone

| Owner | Next scope | Acceptance |
| --- | --- | --- |
| Gameplay | Operator downing and rescue in the Compound | A teammate can revive during a bleed-out window. An expired operator cannot rejoin the raid. |
| Multiplayer | Timed van departure and outcome | Server records passengers, missed departures and one final outcome. A wipe leaves no unsecured payout. |
| Systems | Disposable profile and settlement checks | Replaying a delivery cannot grant cash twice. A purchase survives restart. |
| Environment and Technical Art | PB-07 after bay layout approval | Review one bay in matched daylight and lockdown views with unchanged movement clearance. |
| QA | Continue PB-01 and PB-08 | Compare solo and four-player outcomes, including carrier loss, network delay and a missed departure. |

### Gunplay review

Pause first robbery expansion for the [gunplay playtest](Dock04.md#gunplay-playtest). Integrated locally on codex/compound-alerts, development 48724d1 plus working changes. FEEL-03 lock released after checking Content/PointBlank/Effects/M_PB_Impact.uasset in the rendered preview.

- FEEL-01 Animation in codex/feel-reactions. Guard-only directional catch, compression, shoulder response and stagger handoff in ImpactSway, RangeBehavior, RangePose and StaggerTravel. Production mirrored the impulse and stair constraints in DockGuard.
- FEEL-02 Weapons in codex/feel-weapon. PointBlankRange.h and WeaponView add caliber-dependent impulses and ejection. Production connected CoopRange presentation to the existing shot events and added a first-person check.
- FEEL-03 Technical Art in codex/feel-effects. DockImpactFX owns bounded mark and particle pools. Production connected confirmed contact points in Dock04 and DockGuard, classified blockout finishes, generated the instanced material and added transient audio layers in DockSound.

Win64 Development Editor built. Saved/Dock04/FeelRepeat.log and FeelBurstVisual.log recorded the follow-up at 0.117 s and 0.100 s into the original response with 4.17 and 3.99 cm of compression. FeelNet0–3.log recorded six shots, live reactions and collapse on four local peers. Range 07 two-peer PB07-20261221-101106-25916-Local-Weapons passed 75 shots and reload checks. FeelAudio.log included one audio underrun during concurrent tests. FeelIsolated.log completed all three slots with audio enabled and no underrun. The first material fallback was replaced before the final previews.

Next owner Anthony for handling and audio balance. QA should verify long bursts under network delay, remote effect visibility and frame time. Cosmetic cues can be lost and do not reproduce exact physics across peers. The nine-bay baseline, packaging and external network tests were not run in this pass.

### Compound gun audio

AUDIO-01 integrated locally from Audio Design and Production. Binary claims released for ArtSource/Audio/Source and Content/PointBlank/Audio/Guns. See [source credits and reproduction](../ArtSource/Audio/README.md). Editor build passed. The standalone mixer capture matched 24 shots across nine weapon and room pairs. Four peers passed the guard impact test and one client logged six remote reports. Next owner is Audio Design for listening tests through walls and under sustained co-op fire.

### First robbery playtest

RAID-01 survival, RAID-02 objectives and loot, RAID-03 departure and settlement integrated locally against 48724d1 plus the existing Compound changes. Production connected the HUD, interaction checks, local receipts and restart. [Controls and test flags](Dock04.md#survival-and-payout).

Win64 Development Editor on Ryzen 9950X3D and RTX 4080. Saved/Dock04 contains RaidBuild, RaidRendered, RaidWipe, RaidMiss, RaidReplayFinal, RaidClock and FinalRaidNet0 through 3 logs. Standalone at a 60 fps cap exercised both routes, bonus choices, self-revive, dropped loot, loading, expiry and replay. The 15 second server countdown took 15.009 seconds in RaidClock. Two $26,000 hauls yielded two receipts and $52,000. Failures paid zero and retained prior cash. Four local peers at a 30 fps cap verified remote rescue, bleed-out, two aboard, one missed and a dead half-share. Range 07 two-peer PB07-20261221-103645-31860-Local-Weapons passed 75 shots and three refills.

Next review is a live playthrough with Anthony for difficulty, pacing and route legibility. Automation teleports to interaction points, injects damage and shortens most clocks. Full traversal with active resistance, hostile reconnects, off-machine latency, all nine ranges and packaged builds remain unverified. Local cash is a prototype. Gear persistence, spending, garage and rift work remain open.

### Teammate rescue only

Free self-revive removed after director review. A solo down or last active operator down ends the run immediately. A purchasable revive item is a future idea. Win64 editor build passed. RescueWipe.log covers an E attempt at zero health with time left and zero payout. RescueNet0 through 3 cover teammate rescue and settlement on four local peers. Next review is encounter design for the short Compound route.

### Industrial district playtest

DIST-01 level, DIST-02 security and DIST-03 cartel integrated from separate 48724d1 worktrees with mirrored local changes. Production connected the host purchase, profile stock, schedule, HUD, task list, audio zones and district checks. See [controls](Dock04.md#access-and-transfer).

Win64 Development Editor, Ryzen 9950X3D and RTX 4080. Saved/Dock04/DistrictBuild5 succeeded. Capsule sweeps, interrupted placement, unfunded denial, badge timing, $6,000 paid stock and one-time consumption exercised in DistrictCard2 and DistrictFinalPaid at a 60 fps cap. Headless 30 Hz DistrictShift completed a scheduled delivery at 73.53 simulated seconds with clock advanced for dispatch and successful recovery. Earlier attempts found the escort blocking a full-lane sweep. Staggered waypoints fixed the handoff. DistrictPhoto exercised interception. DistrictNet0-3 covered purchase and opening on four local peers. DistrictShiftNet0-3 covered replicated courier and interruption. DistrictCash and DistrictFinalRelay checked the two ordinary routes with guards disabled. DistrictFinalCargo checked legacy recovery.

Next review is combat and pacing with Anthony. No 20-minute human playthrough, external network or packaged build check. Early objectives use blockout art, the van shop uses the host profile, and there is no dedicated equipment-hand animation.

### Dock 04 street checkpoints and backpack

Implemented ten split checkpoints in DockDistrict.inl and live drag transfers for existing mission loot in DockPack.inl and DockPackHUD.inl. See Dock04.md for controls. Four slots per operator is a tuning value. The van still holds one shipment and one bonus for the crew.

Editor build PackBuild5 succeeded. DistrictFinalStreets checked 30 eye traces, 20 capsule routes and office access. DistrictFinalPack covered packing, refusal, selective drop, recovery and unloading. DistrictFinalGoods completed the two-trip route. DistrictPhysical covered a live mouse drag both ways, E search, closing and firing. PackPeers and PackContest tested local four-process settlement and simultaneous claims with a disconnect before the final cursor event fix. Evidence is local in Saved/Dock04.

Next review belongs to level design and systems with Anthony for checkpoint pacing and slot costs in a live heist. General equipment storage, arbitrary container contents, external networking and a full timed playthrough remain untested or outside this pass.

### Dock 04 rummaging

The backpack now shows translucent side panels, a four-cell cargo strip and temporary drawn icons. Each operator searches optional cases individually. Freight and Teller B can exchange contents. SearchBuild2 passed. DistrictSearch and DistrictSearchSwap checked timed reveal, cancellation by closing or losing reach, early pickup refusal, drop and recovery. DistrictSearchRaid and SearchNet covered accelerated solo and local four-player settlement. The co-op driver skips the search wait on the host. Next review with Anthony covers readability in combat and search duration. Remote mouse interaction and equipment management remain outside this test.

### Dock 04 lockboxes and alley staging

Twelve numbered boxes roll two to four distinct valuables each. See Dock04.md for the ten test prices. All four operators now start at the west alley van. The guard exclusion, crew purchase, cargo prompts, boarding and departure use the new location.

AlleyBuild3 passed. DistrictAlleyEnd covered reach, overlap, reveal order, resume, dropping, recovery and a $19,100 test settlement. DistrictAlleyWalkEnd and DistrictLockdownWalk each covered twelve blocked rays, both exits and a full scripted walk. DistrictAlleyPack passed. DistrictAlleyDistrict lacked the balance for the paid fixture. The funded rerun DistrictAlleyPaid passed. AlleyNet and AlleyFindNet exercised local four-process settlement and contention. Evidence remains in Saved/Dock04 and Saved/Screenshots/WindowsEditor.

Anthony and level design should review the first encounter and detours in live play. Payout tuning, external network testing and final art remain open.

### Dock 04 backpack grid

Replaced the four-slot strip with a 4 x 3 grid. See Dock04.md for footprints, rotation and controls. Layout belongs to the current raid. Original placeholder drawings remain in use.

GridFinalBuild passed. DistrictGridFinal checked R rotation, overlap, edge rejection, repositioning, drops and unloading. DistrictGridFinalFind and DistrictGridFinalRaid checked rummaging and settlement. GridFinalNet verified one remote winner could move a find to cell 6 while the other players could not move it. A standalone mouse check moved jewels and reopened the bag. Testing used local editor processes. Next review belongs to Anthony and systems for carry limits and item sizing.

### Dock 04 gear screen

Equipment, backpack and vicinity now share the live overlay. Click a weapon or use 1/2/3. The daypack is fixed and the armor slot is empty. ArtSource/RangeWeapons/gear_icons.py renders the three project weapons and a new daypack into Plugins/PointBlankRange/Resources/Dock04. See Art-Direction.md for OpenGame reference searches.

GearArtBuild succeeded. DistrictGearArt, GearArtSwap, GearArtLoot and GearArtRaid covered equip, grid operations, search and extraction. Reviewed GridTight and DockValuables at 1152 x 720. GearNet used four local processes to check ownership and movement before the icon pass. Packaged builds and remote weapon selection were skipped. Anthony owns visual review. Loot drawings are still placeholders.

### Redline hybrid inventory and combat HUD

DockHUD.inl, DockRedline.inl, DockPackHUD.inl and DockEquipment.inl render the selected operator and open sightline layout. DockPack.inl handles the new pointer geometry. The armor slot is visual only. ArtSource/RedlineIcons.ps1 generates eight original PNGs in the plugin Dock04 resources. Runtime text uses Unreal bundled fonts.

RedlineFinalBuild passed. DistrictRedlineFinal, Find, Raid and Lock covered the standalone pack and lockbox checks, scripted health levels, equip, close, recovery and extraction. RedlineNet0 through 3 checked shared ownership and repositioning via local headless processes. No packaged or remote visual check. Anthony owns playtest review.

### Redline visual refinement

DockHUD.inl, DockEquipment.inl, DockPackHUD.inl and DockRedline.inl now use feathered interface shading, angled equipment labels and illustrated loot. Rebuild the new texture set with ArtSource/RedlineDetail.ps1. RedlineSoftBuild and local pack, lockbox, Lockdown and extraction checks passed. Review CheckNorth and PackSearch with Anthony. The level still uses prototype geometry. Remote and packaged checks were skipped this pass.

### Direct inventory dragging

The item follows the pointer while the placement preview snaps to cells. Release carried loot over open space to drop it. Blocked cells and equipment safely cancel. The editor build and scripted pack, standard and Lockdown lockbox, and raid checks passed. UI follow-up is a live mouse feel check.

### Quick take and compact inventory

Ctrl-click packs revealed vicinity loot using server placement with a rotated fallback. Inventory scale is reduced by up to 12% with a small-window readability floor. The editor build, scripted inventory, lockbox, Lockdown and raid checks passed. Reviewed 1152x720 and 1440x810 captures. UI follow-up is live keyboard and mouse testing.

### Redline UMG review

PB10 and PB08 have a standalone [equipment and backpack comparison](Dock04.md#ui-sandbox) ready for art review. Win64 editor built. Scripted F8 background and F6 inventory round trips passed at 1440x810 and 1152x720. The reopened comparison matched the initial capture at each size. The sample uses fixed values and English heading art. Live inventory binding, localization, packaged builds and GPU cost remain untested. Anthony owns visual approval.

### Live Redline inventory

The Compound now displays the live pack, weapons, quest pocket, ground items, lockboxes, drag feedback, clock and footer through native UMG. Standalone checks covered cargo, quest access, Lockdown, empty lockboxes, interrupted rummaging, settlement and a $26,000 host award. The measured left edges of all three panels matched the pointer transform at 1152x720, 1280x800 and 1440x810. QA follow-up covers hands-on mouse interactions, multiplayer and GPU timing.

### Redline combat HUD

PB08 and PB10 supplied the phase art and layout review. The Compound now uses one native UMG widget for combat, inventory and raid results. Win64 Development Editor and standalone checks passed for all three weapons, damage to 28 HP, reload and refill, both routes, a Lockdown wipe and return to inventory. The route 2 check now explicitly unloads goods first because rotated cash also fits. Evidence is in Saved/Logs/HUDReload.log, HUDDayFinal.log, HUDLockFinal.log, HUDGoods.log, HUDProofFinal.log and InventoryPostCombat.log. QA follow-up covers remote rescue and spectating, the live scan meter, and packaged performance.

### Garage progression and receiving bay | Review

See [garage controls and checks](Garage.md). Integrated on aa63bb0 in Win64 Development Editor, UE 5.9. PB07 supplied the walkable garage, PB10 the station interface and expanded backpack, and PB03 the receiving portal (local `ArtSource/Environment/Dock04/Bay/README.md`). Production integrated server-side loadouts, payout receipts, the launch manifest and gear at risk. Prices, the starter carbine and the purchased lethal-hit save are playtest defaults.

Solo at 1280 × 800, fixed 30 FPS on a Ryzen 9 9950X3D and RTX 4080, verified one $18,000 settlement, $10,700 in purchases, a Lockdown wipe and a $7,300 balance with the carbine in storage. Four local processes at a 30 FPS cap verified two server travels and four $4,500 balances. Evidence under Saved/Logs includes Test_Garage_66fafb4d68ef_0.log, Test_Garage_918319016151_0.log and HUDGarageLegacy01.log for a $26,000 direct Compound regression. The fixtures accelerate deadlines and place players at interactions.

Next owners are QA for hands-on client readiness, inventory use under fire, missed extraction and interrupted travel, and environment art for surface wear, material response, LODs and the rest of the receiving bay. Off-machine play, packaged performance, a full live heist and the nine ranges remain unchecked this pass.

### First shared fracture | Review

See [Dollhouse controls and checks](Dollhouse.md). Base aa63bb0 with the local garage pass. PB01 supplied the animated artifact and specimen, PB08 the glass laboratory and observer, PB03 the receiving gallery (local `ArtSource/Environment/Dock04/Receiving/README.md`). Production integrated pickup, carry and drop, one server transition, blackout, warning lights, sound, shutter collision, navigation, optional specimen and cargo exchange. The observer and its movement are a first visual prototype.

Win64 Development Editor passed on the 9950X3D and RTX 4080. Solo 1280 × 800 at fixed 30 FPS used -Dock04Check -RiftCheck and isolated accounts. Saved/Logs/HUDRift05.log records $22,000 entering the rift, a side case traded for a six-cell specimen, and $34,000 banked once. The test preserved 61 HP and seven pistol rounds and checked the closed main door and open service passage. HUDRiftMissA.log (-RiftMiss) and HUDRiftWipeA.log (-RiftWipe, Lockdown) recorded $0. Saved/Dock04/Rift05 contains the reveal captures. Test_Garage_d95cea124aa5_0.log and clients 1–3 recorded the same 362.04 server deadline, then four $4,500 balances after returning home. The headless crew fixture forces a split with the shipment only.

Next owners are QA for full guard resistance, real network latency, separated and dead players, and audio review. Environment art owns observer character polish, door motion and warehouse material wear. Packaging, performance targets and all nine range regressions remain open.

### 30-minute slice | Ready for playtest

Base aa63bb0 plus the local garage and fracture work. The [current prototype](Dollhouse.md) replaces artifact transport and manual van activation. E at the artifact splits the crew immediately. One operator must pass a motion scan at the freight gantry to unlock departure. The optional specimen competes for pack space and the second van slot. No new model imports in this pass.

Win64 Development Editor built successfully. The full loop checks (local `Ranges/Test-Slice.ps1`) used Saved/Logs/Test_Slice_5407fa96521c for solo and Test_Slice_3b3f6067a2b0 for a listen host and three local clients. Each run completed four jobs and a fresh process restart. Both preserved unsecured shipment, 88 HP, six loaded rounds and 12 spare through each split. A guest triggered each co-op split. All three clients saw the same deadline as the server and the shutter and release. A bled-out operator remained dead on the loss runs. Ordinary and specimen successes paid $18,000 and $34,000 before division. A missed van and a wipe with $34,000 loaded each paid zero. Repeating settlement added nothing. After two purchases all accounts retained four receipts, equipment and the expected balance on restart.

Test_Garage_957c3fa2f643_0.log recorded the rendered movement penalty, second scan release and solo payout. HUDScanLockMiss.log verified a Lockdown miss. HUDCourierSlice.log verified scheduled courier delivery with guards separately. Fixtures use disposable accounts, scripted placement and shortened departure waits. QA and design own the blind solo and crew runs with resistance, real traversal, pacing and a debrief. External networking, packaged builds and the nine ranges were outside this pass.

### Compound contracts | Playtest

Added Payroll and Wiretap (see [current contract list](Garage.md#tutorial-and-two-missions)) on the same map. Garage selection, replicated layouts, shutters, objectives and settlement passed the Win64 Development Editor build and the six-trip slice driver. Saved/Logs/Test_Slice_c619cae030d1 and Test_Slice_0a7a79b4f218 recorded solo and local four-player play respectively. Collision probes checked the blocked gates and open freight connections. The fixture rejected early payroll pickup and departure, reset an abandoned uplink, waited the full 18 seconds, and checked six receipts and balances on restart. GaragePlan.png shows the four entries in the rendered planning UI. Next for design and QA is hands-on route timing, signage, guard response and the optional split on both jobs. No packaged or off-machine checks this pass.

### Focused slice and onboarding | Playtest

The public [planning board](Garage.md#tutorial-and-two-missions) now offers Killhouse, Payroll and Daylight. Lockdown and Wiretap remain in regression coverage. See the [gameplay loop](Game-Design.md#core-loop) and proposed [first-session pacing](Game-Design.md#30-minute-vertical-slice). No imported models in this pass.

The Win64 Development Editor build passed. Test_Slice_d93237fd372d (rendered solo) and Test_Slice_0dcd2bf6ff7d (listen host plus three local clients) used fresh accounts. The host fired three carbine shots, verified the case was unavailable before clearing the plates, packed six cells, loaded and departed. Each operator earned $1,500 once. A second run paid zero. A new process restored two receipts, $1,500 and the original equipment. See KillhousePlan.png, KillhouseEntry.png and KillhouseBag.png in Saved/Screenshots/WindowsEditor. Fixtures reposition operators and shorten departure. QA and design should observe an uncoached first run, check how players find the return route and time both live heists. The 30-minute duration is a target.

### Killhouse mini heist | Playtest

Replaced steel plates with two guarded rooms and a lockbox room. Three server-timed ten-second lessons cover entry, cover and looting. Use the [tutorial guide](Garage.md#tutorial-and-two-missions). Training hits cost six HP. Stowing marked bills enables departure.

Win64 Development Editor passed. Test_Slice_ea7a2a2bef75 and Test_Slice_cec8f8a399c8 recorded two runs each in solo and local four-process co-op. Door holds measured 10.00–10.25 game seconds. Each guest saw the three doors unlock in sequence twice. The host shot both guards, rejected a premature pickup, searched and stowed bills. First clear, replay and fresh-process balances passed. Test_Slice_f056ef7388a0 passed the solo heist regression. See TrainingBrief0–2.png and TrainingBox.png in Saved/Screenshots/WindowsEditor. The test driver repositions and aims the host. QA should assess unassisted difficulty, pathfinding under sustained fire and legibility on a first run.

## Garage, Tutorial and Night Shift regression cleanup

Base `24b14db`, Windows Development Editor. These local runs used disposable profiles. Older district and Dollhouse results below their original headings are historical.

| Check | Saved/Logs run IDs | Result |
| --- | --- | --- |
| Garage | `Test_Garage_32ce6334f57a`, `Test_Garage_56f915993446` | Solo dispatch and supply screenshots reviewed. Host-only selection and ready reset passed with three local clients. |
| Tutorial | `Test_Slice_b35bdc403a00`, `Test_Slice_20783cd1333a` | Doors, reroute, drill, pick replay and restart passed. Each operator retained $900. |
| Night Shift | `Test_Night_024dcc985cf6`, `Test_Night_ad93c54fb327` | Two extractions. Solo retained $35,400. The host retained $8,400 and guests $9,000 each. |
| Forced failures | `Test_Night_b2f23a8152fc`, `Test_Night_e45c7438d2ad` | A wipe and missed departure awarded nothing. Pistol-only state persisted through restart. |
| Drill response | `Test_Night_38f8832153a0` | Security cut, drill, two responders and lockdown dispatch passed. |
| Sandbox | `NS01_Dev_253a99b936bb484a942dc5503ae7875d` | Invalid config followed by a valid edit with the same timestamp passed after switching to content comparison. |

The normal crew loop ran before the last UI fixture removal and sandbox polling fix. Forced failure tests ran separately. Accelerated local clients logged saved-move buffer warnings. Check real-time movement separately before judging network quality. No packaged, off-machine or uncoached pacing run.
