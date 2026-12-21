# Vertical slice task board

[Roadmap](Roadmap.md) · [Roles](Agents/README.md) · [Checks](Technical-Standards.md)

Kickoff reviewed against 7b6defa. Six read-only reviews complete. Implementation has not started. Ready means available for assignment. Move through Active, Review and Verified with evidence. Mark Blocked with the dependency when necessary.

| ID | Owner | State | Deliverable and acceptance |
| --- | --- | --- | --- |
| PB-00 | pb_studio | Ready | Record the working revision, write scopes and QA baseline for the first sprint. Keep art and network work independent. |
| PB-01 | pb_qa | Ready | Capture the existing range baseline at a recorded build and frame rate. Archive each log separately. |
| PB-02 | pb_gameplay | Ready | Trace the RangeMovement.cpp X clamp at −254 cm. Specify a heist traversal check crossing that coordinate both ways while preserving the range test. |
| PB-03 | pb_multiplayer | Ready | Inspect ARangeShooter setup and dummy spawning in PointBlankRange.cpp. Establish a listen server and one remote client on Range 07. Check distinct possession, mutual movement and no duplicate targets. Record observed failures before fixes. |
| PB-04 | pb_environment | Ready | Deliver one calibration crate following the [pipeline](Asset-Pipeline.md). Send source, export and dimensions to Technical Art. |
| PB-05 | pb_techart | Blocked by PB-04 | Import and reimport the crate. Confirm bounds, pivot, collision, material slots and lighting response. |
| PB-06 | pb_level | On demand | Block out Dock 04. Freeze grid, doors, cover, van clearance and shutter detour before final modular modeling. |
| PB-07 | pb_environment + pb_techart | Blocked by PB-05 and PB-06 | Model one approved bay and capture a matched daylight and lockdown pair. Level Design retains map ownership. |
| PB-08 | pb_qa | Blocked by playable loop | Two simultaneous pickups award one item. Crossing the rift retains cargo without reviving casualties. Extraction pays once. A wipe banks nothing. |

## Ownership

No binary locks at kickoff. Before parallel work record path, owner, task, worktree and release condition here. Assign gameplay rules to Gameplay, server transitions to Multiplayer and persisted rewards to Systems. Agree shared interfaces before editing. QA validates the combined result.

## Kickoff evidence

Blender 5.2.2 LTS started in background factory mode and reported FBX and glTF exporters. No model was exported or imported. The movement and pawn findings are source observations. No Unreal runtime tests have passed or failed in this kickoff.
