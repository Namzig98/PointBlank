# Rift Heist · 30-minute slice review

**Decision for Anthony** — After a crew sees the cost of its first payroll run, would it choose another entry and different gear? Integration owns the build and the reproducible checks. QA records first plays. Anthony owns acceptance.

This is the [Garage, Tutorial and Night Shift milestone](Roadmap.md). The district contracts, rift and Dollhouse remain parked. A checked box means the behavior ran in Unreal. The minutes below are design targets. No observer has timed a new player through them yet.

## Playable loop

- [x] **0–2 · Garage.** Find planning and the van from the entrance. Choose training or go straight to Night Shift. Inspect kit, save presets and ready up. The host can only launch with the crew ready. Checks include station range, missing kit, insufficient funds, ready cancellation and alternative station locations.
- [x] **2–7 · Tutorial.** Use the loaner carbine, clear two rooms and wait through three ten-second briefings. Drill under pressure, take the side exit, rummage, make room for marked bills, load them and board. The pack separates practice values from the boarding award. The first successful boarding pays $1,500 per operator. The second pays $0. Both paths return to the same Garage.
- [x] **7–9 · First purchase.** Buy a $600 pick, stash it and take the free drill. Equip the pick for the next run. A successful pick opening consumes one pick. A failed attempt retains it. Changing a plan resets ready votes.
- [x] **9–19 · Night Shift.** Approach from the blind alley. The Loading, Staff and Reefer routes reach payroll. Diversion, sight, sound, the cut panel, wired safe, drill, lockdown shutters and alternate exit all have focused checks. With sensors cut, shots still alert the crew. The panel releases an existing lockdown.
- [x] **Risk and extraction.** The 3 × 2 case competes with other loot. Deliver extra freight, risk a dye pack or carry the two requested goods. Test the drill response, exit posts, exterior guards, the deadline, who is aboard and which bonuses survive a late alarm.
- [x] **19–20 · Results.** Show van cargo, personal payout, costs, best cut and supplier prices. The first Night Shift extraction brings armor down to $3,420. With the normal solo route, $1,500 − $600 + $4,500 − $3,420 + $5,100 leaves **$7,080**, a recovered vest and a spent pick after restart.
- [x] **20–30 · Optional replay.** Return through the results action, change gear, take Staff and use the intercom and pick. The quiet route can return without a single guard firing. The test explicitly chooses to replay.

## Coverage by board item

| Item | In the playable build | What a person still needs to judge |
| --- | --- | --- |
| NS-01 to NS-03 | The blind van approach, three entrances, two floors, a payroll room, lockdown detour and the Fruit Co. crew. | Which approach do you find first? Does coming back through Staff make sense? |
| NS-04 to NS-06 | A working shift, delivery diversion, manifest, priority loads, a dye deadline, receiving racks, forklifts, workshop, shutters and security desk. | Are optional leads discoverable without markers? Some rooms, the Tutorial, props and signage still use blockout art. |
| NS-07 and NS-08 | Host plan, ready checks, presets, borrowing and buying gear, extraction report, crew and personal results, replacement cost and return. | Can everyone explain what was paid and what was lost? |
| NS-09 and NS-10 | Three weapons, spray and recoil, hit and near-miss cues, armor, treatment, rescue and death. No bleeding or self-revive. | Is the difference between incoming fire and a hit clear? Is there time to react? |
| NS-11 and NS-12 | Detection, short-term memory, guard decisions, wounded movement, alert and lockdown, drill response, yard posts and the ten-minute clock. | Is the fight believable? Can the crew shake a search without the guards feeling oblivious? |
| NS-13 | Two-item side orders, shared premium, supplier discounts, lost kit and a permanent fallback pistol. | Is a second item worth the extra exposure? |
| NS-14 and NS-15 | Guard attention, weapon grip, hand gestures, moving props, room ambience, close and occluded footsteps and departure cues. | Inspect contact during interruptions. Listen for masking and directional clarity in a fight. |
| NS-16 and NS-17 | First and repeat prompts, bill ownership, current-plan votes, contested pickups, individual accounts and retried settlements. | Does each operator know when to board? Do guest prompts make sense without the host explaining? |
| VS-01 and VS-02 | Repeatable session driver, opt-in observer, Win64 Development game and restart checks. | Uncoached pace and voluntary replay remain open. |

## Test record

Checks started on `c706da2` with the working NS-14 changes. The integration build includes the warehouse update in `e271df5`. Development runs used Windows, Unreal 5.9, a Ryzen 9 9950X3D, RTX 4080 and 31 GiB of usable memory. Test profiles are separate from normal progression. IDs below identify local logs under `Saved/Logs` unless a different location is given. Do not check in generated evidence.

| Check | Observed result |
| --- | --- |
| Garage, two training trips, two heists, failures | Solo `76b055547d5f`, `17c531bcb702`, `21f126df6139`, `a32efcc1dbf5`. Four processes `b16f25e82c43`, `0016faeee436`, `a6c9fb92f88a`, `a26de85784c1`. Training repeated without a second award. Guests saw the doors, drill and reroute. Teammate rescue, treatment, wipe and missed departure passed. Failures kept a pistol and paid zero. |
| One profile across all three trips | Solo `40ab1f761b9a` and four local peers `d2432eb8afc1`. With a $4,200 manager parcel split four ways and a $600 freight bonus, the host banked $8,730. See the [session ledger](VS-01.md). |
| Contacts and routes | `2fc1c8fe0c28` live contact and learned choices. `0d52e090ca01` footsteps, sprint, casualty, doorway and delayed recognition. `b4ef7bab56e4` panel. `efb6c19aa1a3` Reefer. `7065718b6c28` three drill responses and two exit posts. `5a4fc2d021b1` risky parcel. `547a759f1ce7` order paid $750 once. |
| Time and consequences | Packaged preview `Saved/Playtests/VS-02/NS01_Clock_846fbe218860/clock.log` ran 599.9 wall seconds from 599.84 on the clock. At the van without payroll, the solo operator failed and earned $0. In `bdb000e5a40c` a shot event on either side of calling departure cost the $600 clean bonus. Three wins, a wipe and a missed exit retained $14,100 through restart. |
| Contested loot and disconnected passenger | `7c5d1b9cf9f6` ran the claim race at 50 ms packet lag and 2% loss. In the packaged failure case `109d24708e2a` a guest left after a rejected write and lost their cut. With the pending result held on the host by profile, `d4ad133fe7d7` recovered all three $6,175 awards, including the disconnected passenger. The fourth player got $0. On restart all four accounts had one receipt each. |
| Operator and guard presentation | [NS-14 checks](VS-01.md#ns-14-integration-retest) cover injuries, gaze, grip and gestures. On a separate client `3f70b8093641` showed the carbine passing through the case. In `ef4049ac889a`, the closest sampled bore point was 5.7 cm clear of the case bounds and the left wrist came within 7.4 cm. This samples a single transfer pose. It cannot prove surface contact at every angle or distance. |
| Room sound and weapons | `0fbdea9f40ca` logged four environments, the operator’s footsteps, clear and occluded guard steps, grating, security, drill, load and departure cues. `c654bc6a0a2b` exercised the three weapons and three acoustic positions. The 22.6-second stereo mixer capture peaked at −11.67 dBFS with zero full-scale samples. |
| Shared code | Architecture passed. `Saved/Playtests/VS-02/Range-3d01a83154f2` covers all nine bays with six quick resets each, movement, weapons and hands, 30/30 hit regions and body frame 25. |

## Reproduce

Run from the project root in PowerShell. The build helper compiles both Development targets, cooks Windows content, stages into a unique folder and runs the staged game without overriding its default mode. Keep the entire Windows folder together. Run the checks serially to avoid overlapping screenshot names.

~~~powershell
.\Ranges\Build-WindowsSlice.ps1
.\Ranges\Test-Slice.ps1 -GuardSeed 9980
.\Ranges\Test-Slice.ps1 -Crew -GuardSeed 9980
.\Ranges\Test-NightShift.ps1 -Session -LiveRaid -GuardSeed 9980
.\Ranges\Test-NightShift.ps1 -Session -Crew -Cut -SaveRetry -GuardSeed 9980
.\Ranges\Test-NightShift.ps1 -SplitOrder -PeerView
.\Ranges\Test-NightShift.ps1 -SplitOrder -Impaired
.\Ranges\Test-NightShift.ps1 -SplitOrder -SaveRetry -LeaveOnRetry
.\Ranges\Test-NightShift.ps1 -Departure
.\Ranges\Test-NightShift.ps1 -Session -Realtime -Audio -NoCaptures -GuardSeed 9980
.\Ranges\Test-Gunplay.ps1 -Audio
.\Ranges\Test-RangeSmoke.ps1
~~~

Use `-WindowsGame` with the staged inner executable for `-Session` or `-SplitOrder`. Use `-Compact` for 960 × 540. The guard seed matches temperament, without guaranteeing encounter timing. `-SaveRetry` refuses the first write before it reaches disk. The host retries and checks the same receipt. The check does not corrupt a real save. `-Departure` stages the shipment and a shot event, and uses the actual countdown. The order race stages two items and shortens the departure to isolate competing requests.

## Acceptance still open

- [x] Windows `39f078855ec2` ran the deployment and short matched 1080p combat checks. See the [timings and limits](VS-01.md#packaged-deployment-review).
- [x] Compare stock `34c28cfa2e0e`, prior UI `3c4e9d789ec8` and final UI `23531478194c` in real time. [UI-02](UI-02-Verification.md#frame-timing) includes the paired alley, Tutorial wood and mixed-light reviews and the limits of the timing data.

- [ ] Time a fresh uncoached solo run and one four-person run. Record discoveries, actual entry, abandoned loot, boarding, what the players think was paid and whether they voluntarily replay. Use the [observer protocol](VS-01.md#human-review-protocol).
- [ ] Anthony reviews perceived guard and hand animation, audio direction and masking, compact HUD readability, the pressure curve and whether spending the first reward feels worthwhile.
- [ ] Repeat the Windows build on a second PC and verify a real LAN connection. Local listen-server guests and packet simulation cover replication on one machine. The prototype assumes trusted peers, host-owned profiles and a live host. Host migration and recovery after host loss remain unsupported.
