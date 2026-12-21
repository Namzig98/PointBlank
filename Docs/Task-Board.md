# Vertical slice task board

[Roadmap](Roadmap.md) · [Roles](Agents/README.md) · [Checks](Technical-Standards.md)

Kickoff reviewed against 7b6defa. Six read-only reviews complete. PB-03 is in review. Ready means available for assignment. Move through Active, Review and Verified with evidence. Mark Blocked with the dependency when necessary.

| ID | Owner | State | Deliverable and acceptance |
| --- | --- | --- | --- |
| PB-00 | pb_studio | Ready | Record the working revision, write scopes and QA baseline for the first sprint. Keep art and network work independent. |
| PB-01 | pb_qa | Ready | Capture the existing range baseline at a recorded build and frame rate. Archive each log separately. |
| PB-02 | pb_gameplay | Ready | Trace the RangeMovement.cpp X clamp at −254 cm. Specify a heist traversal check crossing that coordinate both ways while preserving the range test. |
| PB-03 | pb_multiplayer | Review | Inspect ARangeShooter setup and dummy spawning in PointBlankRange.cpp. Establish a listen server and one remote client on Range 07. Check distinct possession, mutual movement and no duplicate targets. Record observed failures before fixes. |
| MP-02 | pb_multiplayer + pb_gameplay + pb_qa | Review | [Four-player development and QA](../README.md#range-07-four-player-co-op). One editor, three scripted clients, camera switching and separate process checks. |
| MP-03 | pb_multiplayer + pb_gameplay | Review | Replicate jog, crouch and aimed movement. Compare positions, stances, camera and pistol state for four owners across frame rates and packet loss. |
| MP-04 | pb_gameplay + pb_qa | Review | First-person test pistol, confirmed hit feedback, and server rejection checks for all four players. |
| MP-05 | pb_multiplayer + pb_qa | Review | Shared Range 07 ragdoll, per-bone impulses, pose delivery and four-player performance checks. |
| MP-06 | pb_multiplayer + pb_qa | Review | Four-player physics load test, replication under load, low-FPS reset and frame-time checks. |
| PB-04 | pb_environment | Ready | Deliver one calibration crate following the [pipeline](Asset-Pipeline.md). Send source, export and dimensions to Technical Art. |
| PB-05 | pb_techart | Blocked by PB-04 | Import and reimport the crate. Confirm bounds, pivot, collision, material slots and lighting response. |
| PB-06 | pb_level | Review | Block out Dock 04. Freeze grid, doors, cover, van clearance and shutter detour before final modular modeling. |
| PB-07 | pb_environment + pb_techart | Blocked by PB-05 and PB-06 | Model one approved bay and capture a matched daylight and lockdown pair. Level Design retains map ownership. |
| PB-08 | pb_qa | Blocked by playable loop | Two simultaneous pickups award one item. Crossing the rift retains cargo without reviving casualties. Extraction pays once. A wipe banks nothing. |

## Ownership

No binary locks at kickoff. Before parallel work record path, owner, task, worktree and release condition here. Assign gameplay rules to Gameplay, server transitions to Multiplayer and persisted rewards to Systems. Agree shared interfaces before editing. QA validates the combined result.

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
