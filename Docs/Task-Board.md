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
| PB-04 | pb_environment | Ready | Deliver one calibration crate following the [pipeline](Asset-Pipeline.md). Send source, export and dimensions to Technical Art. |
| PB-05 | pb_techart | Blocked by PB-04 | Import and reimport the crate. Confirm bounds, pivot, collision, material slots and lighting response. |
| PB-06 | pb_level | On demand | Block out Dock 04. Freeze grid, doors, cover, van clearance and shutter detour before final modular modeling. |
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
