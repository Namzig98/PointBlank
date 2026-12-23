# VS-01 · Crew playtest

**23 December 2026 · Approved for development** — Based on [UI-02 in development](https://github.com/Namzig98/PointBlank/pull/1) at `c889880`. When is it worth taking your eyes off a door to help the crew? The [30-minute route](Roadmap.md) and [acceptance checklist](Slice-Checklist.md) still apply.

## Try two approaches

Start [Night Shift](../NightShift.cmd) for a quick attempt with a separate preview profile. Use [the Garage](../Garage.cmd) to keep progress, resupply and compare payouts. For an uncoached playtest, try the entry before reading the route details.

| Input | What happens | Tradeoff |
| --- | --- | --- |
| **Q** in Night Shift | Toss one loose bolt per operator. Aim at an exposed floor or wall about 1.4–10 m away. Listen for two metal taps. | Idle guards within 9.5 m of the landing with a clear path for sound can check it. They can still see you. A blocked release keeps the bolt. An unanswered throw spends it. |
| **Middle mouse** | Call the point under the sights for four seconds. The crew can read the kind of object and distance or the direction on the caller’s row when looking away. | A guard mark stays at the sighting. Cover and smoke hide it. A new call replaces your previous one. No inventory reveal or through-wall tracking. |
| **Tap F** | Mount the free drill. It runs for 22 seconds. | Move or fire freely. The drill sounds the alarm even with power cut. |
| **Hold F** | Face the drill within 1.75 m. The motor speeds up and the timer shows the faster estimate. One uninterrupted hold takes about 16 seconds. | One person can help. Turning away, firing, aiming down sights, taking damage or leaving breaks the boost. Time already saved counts. A teammate holding F can take over. |
| **E with an equipped $600 pick** | Use the dial at the safe as before. A successful unlock spends one pick. | A wired safe can still trip security. The free drill remains available. |

The Tutorial also supports the drill hold and crew marks. The ten-minute Night Shift clock, base patrol count, alarm reinforcements, weapon damage, ammunition, payouts and save format stay in place. There is no extra shop item. The bolt uses the existing interaction gesture and impact sounds. Guard replies are captions.

## What changed during review

- **Quiet.** A throw just beside the desk initially made the guard turn in place. A longer throw drew him a step, then he spotted the crouched tester on the way to the switch. The clatter now has its own short search. An investigator can approach the clatter more closely than a gunshot. Nearby guards can look over. Their eyes, sight checks, response to stronger evidence and current assignments still apply. The bolt never supplies the player’s location or a target handle.
- **Loud.** In a test on the merged interface (`daaa3ca38127`) the stationary test operator died before the assigned responder fired. The test now returns fire at visible shooters with ordinary weapon traces. Diagnostic run `df89e4ed5a1f` found the room guard occupying the first dispatch point. In `9c51b35e4e9d` a second guard blocked the same corner for multiple responders. Each wave can try another angle. A blocked route gets one detour around the obstruction, with capsule sweeps on the new path. Early drill completion releases outstanding orders for exit duty.
- **Pressure.** In `a633f9a8a667`, two of the three guards reached their posts but only one of the three fired. The shelf hid the player on one side and the north approach could end behind a shutter. Moving those posts left a blocked third route in `7c5f3a1efda1`. The new angles use both sides of the shelf and the open Service approach. Only on the last wave, if nobody else can reach the room, the service lookout can move up. The roster and the 0.35, 3.5 and 7 second dispatch times are unchanged.
- **Reading the room.** The alley and container signs identify delivery lanes without changing collision or putting objective icons on the route. Only a guard’s still-visible target can get a contact caption beyond the normal 19.5 m range, up to the existing 45 m firing limit. Nearby murmurs do not consume the warning cooldown.
- **Drill display.** The Tutorial capture in `cd5c75fea38a` showed 23 seconds and no progress bar on the mount frame. The difference between a rounded deadline and a higher precision clock could exceed the configured duration by a fraction of a millisecond. The HUD now bounds its estimate without changing the server deadline. While bracing, the kit row still reports a bolt if the operator has one.
- **Arrival.** In the old scripted four-player replay, the second roster loaded after the host started. The replay now prepares its roster during loading like a live raid. The empty first trip remains available for isolated progression tests. The full live route runs with guards on both trips.

## Windows evidence

Build `e98cd9449719` passed the dependency check, editor and game builds, cooking, staging and a separate-launch receipt check `d18c395e5d67`. These are development builds. The packaged tests use disposable profiles.

| Check | What the test observed | Run |
| --- | --- | --- |
| Staff | Seven active patrols. The desk guard moved 83 cm closer to the sound before the operator started walking. The panel went offline at 9.50 s with no shots or alarm. The capture still showed partial detection. | `c16d2928a757` |
| Bolt and last sighting | The listener moved 156 cm. A wall blocked another listener. Existing guard orders held. The sighting stayed fixed as the guard moved 132.8 cm away. | `62fa31887a3d` |
| Distant fire | A warning reached the exposed target at 22.85 m. Smoke, losing sight and being a bystander each blocked it. The doorway, sprint, casualty and delayed-entry checks passed. | `93c3d5fe9c12` |
| Switch | The panel released an existing lockdown. A later loud shot alerted the guards with the shutters open. | `44d2ca7b4b01` |
| Guest throw | A quick turn and throw worked with three guests, including with 50 ms simulated lag and 2% loss. The server spent one bolt and discarded a duplicate request. | `94f1cd33a8aa`, `acbe9f8fced7` |
| Assist | The solo interaction check took 16.63 s. Two operators holding did not stack. The guest took over after the host released, for total times of 16.64 s on a clean link and 16.63 s with impairment. | `09b20bb16667`, `3a0a4a488513`, `1d156f907b51` |
| Mark, rescue and cut | The two rendered views agreed on the guest’s van mark, expiry, one rescue and one missed rescue. The host received $2,250 and the guest $5,100 of $7,350. | `dfe4d102687a` |
| Patrols, response and risk | Seven solo guards, stair contact, two backup entrants and two exterior guards clear of the van. The separate timed parcel run returned $8,100. A second Staff seed also cut power with no shots or alarm. | `6d87de14ace3`, `2c31b1e563be`, `46eba0bbc33f`, `cdc45b37472d`, `8d34855189f1` |

### Defending payroll

These six runs put the operator at payroll with damage on for the full drill. Each started three responses. The times are measured server seconds. “First shot” counts the first shot by a responder **after** the drill order. A guard in the room can fire earlier. The health values are what the operator had left at the instant the safe opened.

| Patrol seed | Panel | First shot | Responders firing | Operator shots | Health | Open | Run |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- |
| 9980 | Cut | 3.47 s | 2 | 3 | 64 | 16.67 s | `5775837f2af1` |
| 9980 | Online | 4.07 s | 2 | 3 | 64 | 16.67 s | `1d3083afe070` |
| 4 | Cut | 2.20 s | 2 | 3 | 64 | 16.67 s | `a75d3d74a44c` |
| 4 | Online | 2.23 s | 2 | 3 | 64 | 16.67 s | `e6eb1f381b76` |
| 78 | Cut | 2.20 s | 2 | 3 | 64 | 16.67 s | `d9e4d883a265` |
| 78 | Online | 2.20 s | 3 | 4 | 64 | 16.97 s | `2cfa6d2fd914` |

Both shutters closed with power on. Both stayed open with power cut. Guards broke off to fight before their assigned point or were still moving when the safe opened. None came within 65 cm of their exact dispatch point in these six runs. The separate exit checks `12a94ebae745` and `8270921833e9` measured two defenders in position and facing the approach, after a normal drill and after a partial hold. These are deterministic test inputs with live AI. A patrol seed does not fix every timing difference.

### A crew from Garage through replay

Four Windows processes ran the Tutorial, the loud Loading approach and the quiet Staff replay at normal speed in `243203e18def`. The server delayed release for a late guest. The last guest started 21.35 ms after the host in the Tutorial, 32.45 ms on the first heist and 28.13 ms on the replay. All peers recorded the same server start each time.

- The loud fight had 15 guards. The host landed 14 shots, took five hits before mounting the drill and two after it opened. The guards fired 15 shots. The host extracted with 16 health. On the earlier build the host finished with 40. This is one scripted fighter facing a crew-sized roster, so human balance is still open.
- For the replay all three guests entered Staff. The crew cut the panel and got out without raising the alarm. All four operators received $1,500, $4,500 and $5,100 across the three deployments. After a $600 pick and $3,420 armor purchase, the host had $7,080.
- After 12 interrupted writes and 20 simulated acknowledgement losses, a separate launch verified all four profiles, three receipts and two extractions per operator. No duplicate awards.
- The four-process run used headless clients. The separate two-client mark run rendered both perspectives at 1080p. The four-player handoff and throw checks each rendered a guest.

### Matched frame times

The same RTX 4080 PC ran both Night Shift routes at 1920 × 1080, D3D12, sound enabled, a 60 FPS cap, seed 9980, real time and no screenshots. Results cover complete ten-second windows, excluding loads. The FPS and GPU columns are medians across windows. The p95 column is the slowest window’s 95th percentile. The [UI comparison](UI-02-Verification.md) also covers the previous interface.

| Windows build | Run | Night Shift frames | FPS | Worst p95 | Longest | GPU | Peak tracked textures |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Merged interface | `23531478194c` | 24,004 | 60.0 | 16.98 ms | 21.02 ms | 5.91 ms | 1,315.0 MiB |
| Before timer and lamp correction | `c1a832bd328f` | 24,003 | 60.0 | 16.99 ms | 22.09 ms | 5.98 ms | 1,314.4 MiB |
| Local playtest | `13630fe3411b` | 24,004 | 60.0 | 16.97 ms | 22.55 ms | 5.98 ms | 1,315.0 MiB |
| Before patrol adjustment | `34ac67513c45` | 24,003 | 60.0 | 17.00 ms | 22.15 ms | 5.76 ms | 1,315.0 MiB |
| Patrol fix | `b67912b32c5d` | 24,002 | 60.0 | 16.98 ms | 22.85 ms | 5.81 ms | 1,315.0 MiB |

Run `13630fe3411b` measured 17 loud windows and 23 quiet windows. The first Garage hold was 1.20 s and the six subsequent holds ranged from 0.494 to 0.540 s. Tutorial p95 peaked at 16.83 ms across eight windows. Separate capture pass `f473218c9ba9` recorded the corrected countdown, both approach signs, the Tutorial and two Night Shift routes. These numbers describe this PC with the frame cap in place.

### Solo difficulty

Three extra fixed-step solo runs used the normal encounters and the same driver. All four solo runs extracted twice and returned with the pick spent, armor recovered, three receipts and $7,080 after a restart. Each replay cut power and finished without an alarm.

| Seed | Run | Guard shots on loud route | Health at extraction |
| --- | --- | ---: | ---: |
| 9980, real time | `13630fe3411b` | 18 | 64 |
| 4 | `7a7cc9c9fd94` | 20 | 40 |
| 78 | `c25cdcc4cce1` | 25 | 16 |
| 1107 | `0d2a5009273b` | 22 | 28 |

**Watch solo survivability.** The driver landed eight of eight shots on each loud trip. It turns rapidly and follows the route with little use of cover. A player can be slower to aim but use cover, healing and different gear. These results do not establish a win rate or how fair the attacks feel.

**Aiming and range.** A separate headless editor build changed the test operator only. It tried head or upper-chest aim with 0.36 s or 0.60 s to acquire each target. If the chest was hidden it used the visible head. With the standard 20 m engagement distance it extracted in all four variants on seeds 9980, 4 and 1107. It died in all four on 78, twice while approaching and twice on the return. Two runs recorded a warning at about 34.5 m, outside the tester’s range. The packaged run above survived 78, so this seed alone does not determine the outcome.

On a repeat of 78, the tester could answer a visible guard who had fired out to 45 m. All four runs finished at 88 health. Each fired at least two shots beyond 20 m. The guards, route and damage stayed the same. The driver still scans in all directions and aims perfectly. Use these 20 trials to pick a human playtest, especially the entrance under fire from the upper floor. The alternate driver stays outside the game.

### Other routes, screens and packaging

Including the build smoke, 43 staged checks used build `e98cd9449719`. The audit matched 117 process logs to that package and checked the file structure of 241 captures. Visual review covered selected frames. UnrealPak listed the 95 Dock 04 PNGs and two loading illustrations. The three loose fonts and two licences matched source hashes. Across seven solo loads the game warmed 67 of 67 images and three of three fonts, with reuse after the first load.

| Run | Coverage |
| --- | --- |
| `f473218c9ba9`, `a6890cbfa9a3`, `b7622a056d42` | Reviewed the loading lane, Staff sign, HUD and drill prompts at 1080p, 720p and 2560 × 1080. The Tutorial countdown started at 22 seconds with the progress bar visible in the new 1080p capture. |
| `f173701721ca`, `fcc74e4d47cf` | Reefer approach and separate 13-guard Staff replay, each with a restart. These use isolated first trips. |
| `1563e89b4ef0`, `70d95f843da6` | Four-player yard response with two guards clear of the van. Separate impaired cargo settlement with three passengers, four receipts, a $6,212 cut and $18,636 total. |
| `0436c249da98` | One of four operators disconnected during loading. The clock and all 13 posts stayed held. The three remaining operators started within 26.8 ms. |
| `4494fa60e000`, `32bdb8837e5d` | A late cargo load settled for three passengers with four receipts. A separate run with 50 ms added outgoing delay, 2% loss, save retry and lost acknowledgement settled for $18,261. Both balances survived a restart. |
| `c25b6d03c939` | A guest left with a receipt pending. The host recorded the offline receipt for $6,312. Three profiles checked in before restart and all four afterward. |
| `eeefd1a41bf8` | Delayed guest and network impairment over five departures. Three extractions and two failures left $14,100 with five receipts after restart. |
| `fff984a64dff`, `1d3b3f731bcc` | Two and three players started with nine and eleven guards. Each test saw upper-floor fire and a descent on both stair routes. The east shooter in the trio test suppressed a sighting 0.20 s old. Both runs skipped an exposed or occupied entrance before admitting two reinforcements. |

### Editor and multiplayer regressions

- **Solo** — Garage `17c18ea95ae3`, Tutorial `2b6a2b0cdcac`, Night Shift `54bd42349dac` and failures `5ae353cac170` passed. The Tutorial paid $1,500 once and $0 on replay. A wipe and missed van paid $0 after restart.
- **Four operators** — Garage `281bb55907cc` cancelled readiness on a changed route or kit. Tutorial `a6a832298a99` held all six doors across two runs for 10 seconds each, recorded guest door and reroute events and rescued the fourth operator. Night Shift `7b70d6199c16` now prepares 13 guards before releasing the second clock. The last guest started 8.59 ms behind the host in this replay, compared with 371 ms in `38f03023266e` before the test driver change. The first isolated trip started with zero guards as intended. Live runs use guards on both trips. These gaps compare process counters on one machine. The four-player failure run `daabdadb8d18` retained a zero balance after both failures and restart.
- **First contact** — In editor preview `ca8f0f73e4a9`, seven guards spawned with no shots. Post 2 called contact at 35.54 m on the exposed player, fired and logged a learned policy choice. The capture shows the targeted caption. The editor also displayed a temporary shader preparation message.
- **Range and sandbox** — `Range-6a4ccee5ff34` passed all nine bays and the movement, weapons, regions and body checks. Two peers agreed on 75 shots, an interrupted reload and three refills (`042931-23060`). The Night Shift gun review `70a970bf5a11` exercised the pistol, carbine and rifle in ADS. The live tuning sandbox `362ca057d391` left its test INI unchanged.
- **Physics** — In the four-process headless benchmark `043139-1668`, each process reported 110 hits and 110 falls, including five at a deliberately restricted 3 FPS host rate. The three 20-body waves ran at 119.92–120.00 FPS on the host. The highest host p95 in those waves was 8.46 ms. These are simulation figures. See the rendered Night Shift measurements above for GPU cost.
- **Fresh start** — The packaged lobby test `20261223-093307-869` registered four starter loadouts from fresh profiles.

### Range 07 multiplayer timing

In the original four-player test, each process started its input script when the ready message arrived. With 50 ms outgoing delay and 2% packet loss, the listen host had a head start of roughly one round trip. The first 12-round test produced 47 of 48 impacts, a repeat gave 48 of 48, a 24-round run gave 94 of 96, and a final 12-round run gave 47 of 48. All four peers agreed on the exact sequence in each run. The four missed shots hit the room behind the moving target. The counts remain failures. The first miss in `043011-2420` occurred 200 ms after the server logged the fall.

The single-PC lag test now schedules the input scripts half a second ahead using the shared Windows counter. It leaves the trigger, server traces, reaction and network delay in place. The verifier still requires four distinct hits and one fall per round. On failure it now reports the host’s first off-target shot and compares the impact sequence across all four processes. The offline check covered an intact replay, the real miss and modified copies missing a host or guest impact, a combined miss and divergence, and a changed shooter ID.

At 30 FPS, four matched tests before the change gave 236 hits in 240 shots. Four with the shared counter gave 240 in 240. The median spread between the four end-of-round snapshots fell from 98–99 ms to 11–32 ms. Median time from the first shot to the other shots fell from 167–168 ms to 101 ms. At 60 FPS the separate test gave 48 of 48 with a 14 ms spread and 83 ms offset. This schedules test inputs only. A late shot in live play can still miss.

The isolated checks were `045609-19164`, `045755-35556` and `050042-27460`. The integrated build passed the local control `050543-24864` and the two impaired checks `050620-19600` and `051006-11100`. The final weapon run `050753-14884` confirmed all 75 shots and three refills. The physics repeat `050834-34588` again recorded 110 hits and 110 falls per process, with a highest host p95 of 8.65 ms under 20-body load.

### Integration after the range test change

After the Range 07 test timing change, Windows build `c86c5b946d98` passed the dependency check, both targets, cooking, staging and restart `8c2dbeb57fd2`. All 95 interface image paths and both scene illustrations appeared in the package. The three font files and two licence files matched by hash. The fresh solo launch `101139-710` reached the normal Garage with a starter loadout. In `101154-200` four rendered processes registered with fresh profiles. The host prompt pointed to planning and the guest prompt identified the host as the person who chooses.

| Run | Observed |
| --- | --- |
| `13d71d0ba66e` | The desk guard came 84 cm closer to the landing. Seven posts, 9.50 s crossing, panel cut, zero shots, no alarm. |
| `50018c639c65` | Two 1080p views. The van mark disappeared under occlusion. The host and guest each showed all nine required health and outcome states, with respective cuts of $2,250 and $5,100. |
| `d1adbcf299a0`, `e7e2f025367d` | The guest distracted a guard. The separate drill test showed a handoff, taking 16.64 s total. Both ran with added lag and packet loss. |
| `dfe8c2b38d57`, `a9601faf22d9`, `069a59838262` | Two responders fired in each full defense. Opening took 16.57 s with power cut and 16.67 s in lockdown. The partial hold test verified exit cover. |
| `863825613d8e` | Three passengers, four receipts, $18,786 total. Repeat launch confirmed all four profiles under simulated network impairment. |
| `34ac67513c45` | Full 1080p benchmark. A 1.238 s first hold and six later holds of 0.491–0.512 s. Tutorial p95 peaked at 16.83 ms. |

### The Receiving patrol on crew replays

The replay in `4fc6efe62dcd` passed the loud trip but **failed** the quiet-route check. The operator cut power at 39 s. The scale guard became suspicious around 60 s and confirmed contact through the canteen doorway around 62 s. The shutters stayed open. The operator reached the safe with 20 health. The three guests were on the Staff side. This was a guard alert after the cut, separate from the electrical lockdown.

The delivery call sent the canteen worker to the middle of the scale guard’s aisle on crews of three or four. In earlier run `243203e18def` the scale guard went about 174 s without a new patrol leg. Other runs showed detours. A quiet finish alone missed that problem. The new check on reaching payroll requires the worker to have reached the assigned post, at least 90 cm of measured clearance from the aisle, and three completed patrol stops. Before the fix, `74eb75068263` failed with 1 cm of clearance despite six visits.

The worker now waits by the tunnel rack, 1.25 m off the aisle. This changes a destination on the existing intercom order. The patrol count, operator route, detection, cover tests and alert thresholds stayed intact. The four editor runs below used one operator against a four-person roster of 13. Each replay extracted with no alarm and zero shots.

| Guard seed | Run | Worker clearance | Patrol stops at payroll |
| --- | --- | ---: | ---: |
| 9980 | `ec1077e68676` | 123 cm | 7 |
| 4 | `9e7a099b46b9` | 122 cm | 6 |
| 78 | `e172f9088164` | 123 cm | 7 |
| 1107 | `a35d0882c28a` | 122 cm | 6 |

### Windows build after the patrol fix

Both Development targets and the architecture check passed. The cook for `ea551e4a7454` reported zero errors and zero warnings. Restart smoke `e9d03606d0d4` returned to the Garage with $7,080. The extracted archive matched all 95 Dock 04 images, both loading illustrations and both learned guard policies byte for byte. The three loose fonts, both licences, the launch script and game executable also matched their inputs.

**Crew replay `9039d0008af5`** — A listen server and three clients used normal time with guard seed 9980, the original operator path and a delayed guest. This four-process check used headless rendering. The largest measured difference between the host and a guest at release was 34.19 ms on this PC. The host did the loud job with the guests waiting at the van. On the quiet replay all three guests entered Staff and returned to the van.

| Stage | Team payout | Observed |
| --- | ---: | --- |
| Tutorial | $6,000 | All four started with the same clock. |
| Loading | $18,000 | 15 guards, 18 shots back. The host hit 14 of 14, took six hits and reached extraction with 28 health. |
| Staff | $20,400 | 13 guards and zero shots. Five patrol stops by the safe check, 122 cm of clearance. No alarm or lockdown. |

With 12 interrupted writes and 20 lost acknowledgements, a new launch still found three receipts and two extractions per operator. The host had $7,080 after purchases. The scripted sequence lasted **9 min 9 s** from first observation to final Garage. Carrying payroll to departure took 68 s on Loading and 112 s on Staff. This team knew the layout and spent almost no time shopping or choosing loot. During the human review, watch what each operator does while the carrier makes that longer return.

### Checks repeated in `ea551e4a7454`

| Area | Evidence | Result |
| --- | --- | --- |
| Fresh profiles | `104943-952`, `104957-537`, `105011-028` | The packaged launch script passed solo and listen-host startup. Four separately rendered processes then connected with $0 and starter gear. Each warmed 67 images and three fonts. Host and guest prompts identified who could pick the job. |
| Quiet approach | `390078d73281`, `896e6d490396` | The crouched operator crossed in 9.51 s, cut power and took no fire. With lag and packet loss, a guest threw once and the guard investigated without seeing a target through cover. |
| Mark and rescue | `7d16e2226a99` | Two 1080p views covered placement, hiding under occlusion, expiry and all nine health and outcome states per player. |
| Drill defense | `04e60f04e376`, `b41d23b687a5` | Two out of three responders fired both times. The operator finished with 64 health after 16.67 s with power cut, and 76 health after 16.57 s in lockdown. |
| Handoff and exit | `18ea869d8dcd`, `15f4d41c305b` | The guest took over with lag and loss. Opening took 16.63 s. The other test checked the escape posts during an alert with shutters offline. |
| Payout | `79e4799f7385` | Three passengers, four receipts, $18,261 paid with lag and loss. The Garage verified all four players after restart. |
| Full roster | `51e81621a711`, `b86a860cce2a`, `e61a7707bb1e`, `871fc007251d` | The same four guard seeds passed with 13 patrols. Six completed stops at each safe check. Measured clearance was 123–125 cm. |

The final package passed 15 scripted Night Shift checks including the continuous smoke and its restart. The audit matched the build path on 42 process logs and checked all 74 capture files. The separate fresh launches above covered the normal Garage. Run `b67912b32c5d` measured 17 loud and 23 quiet windows. The first Garage hold was 1.310 s, and the next six holds were 0.502–0.513 s. The highest Tutorial p95 was 16.85 ms. The solo driver extracted with 28 health on Loading and finished Staff without an alarm. The whole scripted session lasted **8 min 29 s**. This timing excludes human exploration, deliberation and mistakes.

## Reproduce

Use a built editor from the project root. For a staged Windows run add `-WindowsGame <path to PointBlank.exe>` to the Night Shift commands. Run each independently so the windows, ports and profiles are isolated.

```powershell
.\Ranges\Test-Architecture.ps1
.\Ranges\Test-Slice.ps1 -GuardSeed 9980
.\Ranges\Test-Slice.ps1 -Crew -TutorialView -GuardSeed 9980
.\Ranges\Test-RangeSmoke.ps1
.\Ranges\Test-Coop.ps1 -Profile Local
.\Ranges\Test-Coop.ps1 -Profile Impaired
.\Ranges\Test-Coop.ps1 -Profile Impaired -Rounds 24
.\Ranges\Test-Coop.ps1 -Profile Impaired -FPS 60
.\Ranges\Test-Coop.ps1 -Weapons
.\Ranges\Test-Coop.ps1 -Benchmark
.\Ranges\Test-NightShift.ps1 -Interaction Lure -Audio -GuardSeed 9980
.\Ranges\Test-NightShift.ps1 -Interaction Bolt -Audio -GuardSeed 9980
.\Ranges\Test-NightShift.ps1 -Interaction Bolt -Crew -Impaired -GuardSeed 9980
.\Ranges\Test-NightShift.ps1 -Interaction Drill -Audio -GuardSeed 9980
.\Ranges\Test-NightShift.ps1 -Interaction Drill -Crew -Impaired -GuardSeed 9980
.\Ranges\Test-NightShift.ps1 -Pressure -GuardSeed 9980
.\Ranges\Test-NightShift.ps1 -Pressure -Interaction Drill -GuardSeed 9980
.\Ranges\Test-NightShift.ps1 -Interaction Defense -GuardSeed 9980
.\Ranges\Test-NightShift.ps1 -Interaction Lockdown -GuardSeed 9980
.\Ranges\Test-NightShift.ps1 -Awareness -GuardSeed 9980
.\Ranges\Test-NightShift.ps1 -Interaction Mark -FullHD -DefaultRHI -Audio
foreach ($seed in 9980,4,78,1107) { .\Ranges\Test-NightShift.ps1 -FullRoster -GuardSeed $seed }
.\Ranges\Test-NightShift.ps1 -Session -Crew -LiveRaid -TeamEntry -DelayGuest -SaveRetry -LostAck -GuardSeed 9980
.\Ranges\Test-NightShift.ps1 -Session -LiveRaid -NoCaptures -GuardSeed 78
.\Ranges\Test-NightShift.ps1 -Session -LiveRaid -Realtime -FullHD -DefaultRHI -Audio -NoCaptures -GuardSeed 9980
.\Ranges\Test-Gunplay.ps1
.\Ranges\Test-NightDev.ps1

# The remaining commands use the staged build. Set $game to the current staged executable.
.\Ranges\Test-SliceLobby.ps1 -WindowsGame $game
.\Ranges\Test-NightShift.ps1 -WindowsGame $game -LeaveDuringLoad
.\Ranges\Test-NightShift.ps1 -WindowsGame $game -Crew -Departure -Impaired -DelayGuest
.\Ranges\Test-NightShift.ps1 -WindowsGame $game -SplitOrder -LateLoad
.\Ranges\Test-NightShift.ps1 -WindowsGame $game -SplitOrder -SaveRetry -Impaired -LostAck
.\Ranges\Test-NightShift.ps1 -WindowsGame $game -SplitOrder -SaveRetry -LeaveOnRetry
.\Ranges\Test-NightShift.ps1 -WindowsGame $game -Stairs -Players 2 -GuardSeed 9980
.\Ranges\Test-NightShift.ps1 -WindowsGame $game -Stairs -Players 3 -GuardSeed 9980
```

**Scope of the evidence.** Lure places the operator on the Staff landing, then uses ordinary movement past the desk. Bolt isolates hearing with positioned guards and temporarily suspends visual scans to check investigation independently. Drill isolates the motor, eligibility and takeover. Pressure moves the operator to the switch and payroll, waits for a redirected guard to shoot, then moves the operator to safety and checks the exit posts. Defense cuts the panel and Lockdown leaves it online. Both place the operator by payroll, then stay at the motor with damage enabled through the entire drill. The driver turns to shoot visible guards after they fire, then turns back to resume bracing. At least two dispatched guards must fire after their orders. An arrival records getting within 65 cm of the assigned point. A guard who breaks off to shoot earlier can register a shot with no arrival. Mark uses two processes and a temporary invisible test volume for smoke, with the existing rescue and settlement test afterward. No smoke item was added. The live routes test combat, completion and receipts separately from these focused interactions. The scripted route driver aims faster than a new player. All network checks here use processes on one Windows PC.

## Review with players

1. Let a new operator choose a lane. Record whether either the Staff route or the intercom is understood before a hint.
2. Try a quiet approach without ringing the intercom. From the Staff landing, throw past the desk guard toward the far wall. Stay low and move behind the counter when the guard turns. Record suspicion separately from a full alarm.
3. On another run, leave the drill alone or brace it while a teammate covers the doorway. Watch for a natural handoff under pressure. Ask who saw the first threat, what made them turn, and whether they trusted the timer.
4. Compare the cuts after extraction and ask whether the crew wants to try another plan. Record time, unprompted choices, confusing cues and where the session actually ends.

Anthony approved these changes for development. QA still needs an uncoached solo run, a human crew and a second machine. The timing, readability and replay appeal of the 30-minute session remain open.
