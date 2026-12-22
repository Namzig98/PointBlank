# Rift Heist · PointBlank

**NS-01 playtest** — [NightShift.cmd](NightShift.cmd) starts the warehouse solo with a fresh profile. [Play](Play.cmd) opens the [Garage](Docs/Garage.md) for Tutorial and Night Shift. For live tuning, use the [Night Shift sandbox](Docs/Night-Shift-Dev.md).

**Start here** — [Current playable goal](Docs/Task-Board.md) · [Session plan](Docs/Roadmap.md) · [Play the garage build](Docs/Garage.md) · [Review past evidence](Docs/Playtest-History.md)

[Studio guide](AGENTS.md) · [Department agents](Docs/Agents/README.md) · [Task board](Docs/Task-Board.md) · [Roadmap](Docs/Roadmap.md) · [Asset pipeline](Docs/Asset-Pipeline.md)

[Game design document](Docs/Game-Design.md) — Four-player heists, extraction, reality splits and open design questions.

Unreal Engine 5.9 combat prototype for testing how procedural hit reactions, motion capture, ragdoll physics and squad decisions work together. This checkpoint includes the two C++ plugins, the processed motion tracks and nine playable test ranges.

![Running trip sequence](Docs/Running-Trip.png)

## Run on Windows

1. Install Unreal Engine 5.9 with Templates and Feature Packs and the Visual Studio C++ toolchain for Unreal.
2. Clone the repository. If the engine is outside the usual Epic Games folders under Program Files or your user profile, set UE_ROOT to the UE_5.9 directory.
3. Close Unreal Editor before building. From the repository root, run the following in PowerShell.

~~~powershell
.\Setup.ps1
.\Play.cmd
~~~

Setup restores the 146 stock assets listed in TemplateAssets.txt from your installation, leaves existing assets alone and builds PointBlankEditor. Run Setup.ps1 again after C++ changes. The project runs in standalone game mode through Unreal Editor.

## Developer tests

Run `Ranges/Test-Slice.ps1` for Garage, Tutorial and Night Shift. Add `-Crew` to run the same checks with a listen host and three local clients. See [test coverage](Docs/Garage.md#checks) for focused runs and [Night Shift sandbox](Docs/Night-Shift-Dev.md) for live tuning. The nine combat ranges remain independent of mission dispatch.

## Range 07 four-player co-op

Build with Setup.ps1 after C++ changes. The host takes one of the four slots.

### Fast development in one editor

Double-click `Ranges\07-Coop-Studio.cmd` with the editor closed. The launcher opens the Entry map and runs **PB.Coop**. Look for **Server 0** and three client windows. The host is yours. At **CREW 4/4**, the clients repeatedly move, aim at different torso heights, fire and perform tactical reloads with the pistol, carbine and rifle. They pause if a player leaves. The three clients use scripted input. Join their volley by firing at the mannequin as they stop moving.

- Use WASD to move. Hold Left Shift to jog forward. C or Left Ctrl toggles crouch. Right mouse narrows the view and slows movement. Press 1 for the 15-round pistol, 2 for the 30-round 5.56 carbine or 3 for the 30-round 7.62 rifle. Click once per shot with the pistol or 7.62 rifle. Hold left mouse for automatic fire with the 5.56 carbine. R refills the current magazine. Switching guns cancels a reload and preserves each magazine.
- Solo and co-op share the movement and weapon poses, sight transitions, recoil spring, magazine capacities and reload durations. The server tracks shots, traces from the stance camera with recoil and applies the selected caliber to the target. An orange marker confirms a hit.
- Tab cycles the camera through the squad without transferring control. Home returns to your pawn. Manual movement and firing are suppressed during observation.
- Esc stops Play In Editor. For another run, enter `PB.Coop` in the editor Output Log console. Use `PB.Coop manual` for four human-controlled windows, `PB.Coop lag` for 50 ms outgoing delay with 2% loss, or `PB.Coop manual lag` for both. Stop the previous run first.
- The command requests four worlds in one editor process. It leaves the default game mode intact. Unreal may remember window placement.

### Automated checks

Double-click `Ranges\07-Coop-QA.cmd` for a short local run and a 12-round impaired run. This launches independent headless game processes, waits for the host and three clients, and closes those processes on completion. The launcher uses RemoteSigned only in its Windows PowerShell processes. No machine policy changes are needed.

For individual checks use PowerShell from the project root.

~~~powershell
.\Ranges\Test-Coop.ps1 -Rounds 3 -FPS 30
.\Ranges\Test-Coop.ps1 -Rounds 3 -FPS 120
.\Ranges\Test-Coop.ps1 -Profile Impaired
.\Ranges\Test-Coop.ps1 -Profile Stress -Rounds 3
.\Ranges\Test-Coop.ps1 -Profile Typical -Rounds 360
~~~

| Profile | Outgoing delay per endpoint | Packet loss per endpoint |
| --- | ---: | ---: |
| Local (default) | 0 ms | 0% |
| Typical | 40 ms | 1% |
| Impaired | 50 ms | 2% |
| Poor | 75 ms | 3% |
| Stress | 250 ms | 10% |

Use `-MemoryCache` when Zen is unavailable, or `-Port` to change UDP port 17977. Use `-FPS` to set a 20 to 144 fps cap (30 by default). Each three-round cycle tests jogging, crouched travel and an aimed diagonal step. Each round lasts at least five seconds, seven for Stress. Stress is diagnostic. Slow delivery can exceed the snapshot deadline. The server starts each round after all four owners acknowledge the preceding one.

Each run writes four logs and a JSON report under `Saved/Logs/PB07-*`. A pass requires three joins, four distinct owners, one target, matching settled positions within 2 cm per axis, matching stance, eye height and field of view, one credited hit per player per round, and matching ammo and reload counts. Inspect the failure field and the four logs if a run exits nonzero. Logs include Unreal startup diagnostics. Check animation quality separately in the studio.

Every third round each player reloads after three pistol shots and tries to fire during the reload. QA checks the rejection, replicated hit and shot counts and required weapon assets. Run `./Ranges/Test-Coop.ps1 -Weapons` for a separate local host and client check covering semi-auto and sustained fire, empty magazines, reload blocking, switching during a reload and all three weapon refills. Run without starting the editor mid-test to avoid CPU stalls during timed checkpoints. The headless test does not render the weapon or play audio.

### Four-player physics benchmark

Run `Ranges\07-Coop-Benchmark.cmd` for one visible 1280x720 host capped at 120 FPS and three headless clients capped at 240 FPS. Keep the host in the foreground. The script closes its four processes at completion. For simulation only, run `.\Ranges\Test-Coop.ps1 -Benchmark -MemoryCache` from the project root. Reports go under `Saved/Logs/PB07-*-Bench.json`. A nonzero exit means at least one check failed.

PowerShell uses a 120 FPS benchmark cap for all participants unless overridden. Use `-FPS` for the host and `-ClientFPS` for the three clients. The desktop launcher uses a higher client cap because the hidden clients showed uneven pacing at 120 on the development PC. Use `-ClientFPS 0` only for an uncapped comparison that can use substantial CPU time.

After all four owners acknowledge readiness, each requests a burst against its share of a line of targets in an unobstructed bay. The server traces from each player and applies the normal pistol impulse to each hit bone. These synchronized load bursts bypass magazine size and cadence only in benchmark mode. Run the regular QA script separately for weapon rules.

Three waves each at 5, 10 and 20 targets test simultaneous wake-up and collapse. Each measured window runs from the first hit to the end of the wave, including settling. The host must reach the requested peak awake count. All peers must see all four shooters, every hit and every fall. Each normal wave must average at least 60 FPS with a 95th percentile frame interval of at most 16.67 ms. The final five-body wave deliberately caps the host at 3 FPS to exercise the slow-frame clock and is exempt from that budget.

Peer 0 is the host. The report includes process CPU percentage, mean GPU frame milliseconds (-1 when unavailable), total inbound and outbound game traffic in decimal KB/s, and the fewest pose updates observed for any target in the wave. Host traffic covers all connections. These are same-machine range measurements, with one rendered view at most. They do not model a crowded mission or a sustained 20-body pile.

### Standalone and LAN checks

Run `Ranges\07-Coop-Host.cmd`. After the host sees the counter, run `Ranges\07-Coop-Local-Trio.cmd` once on the same PC to start three rendered clients, or run `Ranges\07-Coop-Join.cmd` on each client and enter the host's LAN IPv4 address. Use the same build on a trusted LAN, UDP port 7777. Closing the host ends the session.

### Shared ragdoll and performance

The shared target uses the solo range's unarmored automatic reactions. Hit location, caliber and previous injuries determine the response. A hit can stagger the target, compromise a limb or trigger a fall. Later shots strike the moving body, including after physics takes over. The multiplayer target remains a practice target and does not fire back. Only the benchmark forces a physics release on first contact.

The host simulates the target. Clients receive ordered impact events and 23-joint snapshots with the mesh and sidearm transforms. Active reactions update at up to 30 Hz, idle poses at 5 Hz and sleeping bodies at 2 Hz. The range resets after a physics fall and at least 2.1 seconds without another hit, or after eight seconds without another hit for a surviving or stuck target. These timers advance by at most 33 ms per frame. A low stance alone does not count as a fall.

The overlay shows frame timing over approximately one second, pose updates per second, server impact cost, the last shooter and bone, and the most recent volley count. Server hit cost covers release and impulse handling. It excludes tracing, the subsequent physics solve, transport and rendering.

Automated checks compare ordered events on all four peers and require four shooters and one pelvis drop below 50 cm for each target. The JSON performance entries are in host and client launch order. Frame intervals include four-player startup and the frame cap. Active samples cover two seconds after each impact. The editor shares frame time across four worlds. Separate headless processes measure simulation without GPU rendering.

## First-person movement

Press **C** or **Left Ctrl** to toggle between standing and crouching. WASD moves in both stances. Shift only affects standing movement. The camera moves between 163 cm and 115 cm. The movement sweep checks clearance on the way up. F5 returns you to standing.

Run `-game -RangeCheck -PostureCheck -benchmark -fps=60` for the Range 07 stance, sights and reload captures. Use `-game -RangeBay=7 -RangeCheck -CharacterViewCheck -HipLineCheck -benchmark -fps=60` to check rifle hip-fire impacts and stance controls.

Look down to see Manny’s lower torso, legs and feet. Try walking, strafing, then turning in place. The head follows aim and the hips begin following even small turns. Press K in Range 07 for the [character inspection camera](Docs/Character-View.md). The camera leans forward inside the capsule and the weapon shifts aside at steep angles until you aim or reload.

[PlayerBody.cpp](Plugins/PointBlankRange/Source/PointBlankRange/PlayerBody.cpp) poses the local body on the range’s flat floor. The existing weapon rig controls the arms. Run with `-game -RangeCheck -PlayerBodyCheck -benchmark -fps=60` to capture first-person movement, aiming and reload frames in Saved/Screenshots/WindowsEditor.

Use WASD relative to the camera. Q and E also strafe. Hold Left Shift to jog forward. Right mouse zoom takes priority and steadies the weapon. G toggles target armor. R reloads after firing. V previews the reload even with a full magazine. F5 clears momentum, cancels reloads, refills all slots and resets the targets in place. The log records the reset duration in milliseconds. Use -RangeCheck -QuickResetCheck to exercise V and F5 six times.

Try Range 07. Walk up to the low barrier, hold forward and add a strafe, then switch sides. Release the keys to feel the short braking step. Try the same sequence while zoomed.

The flat-floor range pawn uses a swept capsule and world-space velocity. [RangeMovement.h](Plugins/PointBlankRange/Source/PointBlankRange/RangeMovement.h) sets movement speeds, acceleration, braking and the camera and weapon offsets. [RangeMovement.cpp](Plugins/PointBlankRange/Source/PointBlankRange/RangeMovement.cpp) handles wall contact and the scripted movement check. There is no jump, terrain traversal or network prediction in this pass.

To check timing and wall contact, run the following from the project directory after building. Repeat with 30 and 120 fps and inspect Saved/Logs/PointBlank.log for Movement samples and failed ensures.

~~~powershell
.\Play.cmd -RangeCheck -MovementCheck -benchmark -fps=60
~~~

## First-person weapon skins

1 selects the pistol, 2 the compact and 3 the wood-finished rifle. Hold right mouse to aim down the sights. R reloads a partial or empty magazine with unlimited reserve. Switching slots cancels a reload and preserves the current round count. [Preview-Weapons.cmd](Previews/Preview-Weapons.cmd) runs all three in sequence. See [source and license](ArtSource/RangeWeapons/README.md).

### Arm and hand animation

The pistol uses a dedicated baked Manny reload. [Range 07 pistol](Previews/Range07-Pistol.cmd) starts with it equipped. Press V to preview. The compact and rifle retain their procedural reloads. See [First-person reload setup](Docs/First-Person-Reload.md).

[PlayerHands.cpp](Plugins/PointBlankRange/Source/PointBlankRange/PlayerHands.cpp) poses the local mannequin against the final weapon transform, including recoil. The right hand keeps its firing grip while the left hand transfers from the support position to the magazine. The pistol and wood rifle load from below. The compact uses a top grip. The old and new magazines share a mesh that is reused below the camera.

[WeaponView.cpp](Plugins/PointBlankRange/Source/PointBlankRange/WeaponView.cpp) controls the aim spring, weapon-specific grip transitions and magazine timing. To exercise an interrupted aim raise and log grip checks, run the following in PowerShell after building.

~~~powershell
.\Play.cmd -RangeCheck -WeaponCheck -HandsCheck -benchmark -fps=60
~~~

[HandFits.h](Plugins/PointBlankRange/Source/PointBlankRange/HandFits.h) stores weapon-specific grip frames and joint angles. If a mesh changes, check each of its three poses in the preview. The test flags wrist bends above 45 degrees and checks the middle knuckle against its target on each frame, checks that the sights settle, attempts to fire during the reload and verifies the magazine returns to its seated position. Finger clipping still needs visual review.

## Test ranges

Choose a launcher in [Ranges](Ranges). Use F5 to reset the targets.

| Range | What to try |
| --- | --- |
| 01 Momentum | Watch how the body absorbs repeated impacts. |
| 02 Crossing run | Compare a hit on a planted leg with one on the swinging leg. |
| 03 Limbs | Change caliber and check grip, hand switching and loss of mobility. |
| 04 Landing | Watch the transition into physics and ground contact. |
| 05 Supported rise | Compare a successful brace with a failed recovery. |
| 06 Crawl | Watch elbow plants and leg drag during prone turns. |
| 07 Solo cover | Keep pressure on a firing position, then pause. |
| 08 Squad | Look for covering fire, relief and flanking. |
| 09 Critical hits | Hold H to inspect the region at the crosshair. B turns and refreshes the target. |

### Hit regions and physical response

[Range 09](Ranges/09-Critical-Hits.cmd) shows the region, underlying collision bone and accumulated local injury while you hold H. Use 1, 2 and 3 for the pistol, compact and rifle. F5 gives you a fresh target. Use [Range 03](Ranges/03-Limbs.cmd) for grip, return fire and balance checks.

| Area | Regions |
| --- | --- |
| Head and neck | Skull, face, jaw, neck |
| Torso | Left chest, right chest, sternum, abdomen, pelvis, heart, upper spine, lower spine |
| Each arm | Shoulder, upper arm, elbow, forearm, hand |
| Each leg | Thigh, knee, calf, foot |

The first blocking physics body determines which regions can be hit. [CriticalHits.cpp](Plugins/PointBlankRange/Source/PointBlankRange/CriticalHits.cpp) refines the contact using the current pose and incoming direction. A joint can register on either adjoining body. The regions approximate the mannequin inside its collision shapes. Shots through gaps in those shapes still miss. Left and right refer to the target.

[RangeRegions.cpp](Plugins/PointBlankRange/Source/PointBlankRange/RangeRegions.cpp) holds gameplay weights for local injury, impulse and joint response. Repeated hits build local injury. Arm and leg function also accumulate damage across regions on the same limb. The displayed percentage measures local injury, separate from overall limb function and critical outcomes. Armor applies to the torso. In Auto, head contacts still collapse immediately, heart hits have a delay and spinal hits bring the target down.

Each impact drives bounded, damped joint rotations using the contact lever and shot direction. Six joints can retain overlapping impulses per target. Physical animation and the existing captured reactions supply the broader movement, with less capture influence during initial contact.

Run `Play.cmd -RangeCheck -RegionCheck` for an eight-direction collision scan and per-caliber injury checks. The log reports counts per region and total coverage. Use `-CriticalCheck`, `-BurstCheck`, `-TransferCheck` or `-LimbCheck` in place of `-RegionCheck` to inspect behavior over time.

Run `Play.cmd -RangeCheck -HeadFollowCheck -benchmark -fps=60` to compare a headshot-only fall with three more runs using pistol, compact and rifle follow-ups. Each run starts with the same compact headshot. The test traces at the moving torso, arm and pelvis 0.10, 0.25 and 0.40 seconds later. Look for `Burst physics` and `Follow case` in the log. The struck body wakes on contact and receives a bounded impulse at the hit point. The fall keeps its current momentum and the body can sleep after settling.

![Firing, shelter and return fire](Docs/Cover-Response.png)

[Previews](Previews) contains scripted runs that exit automatically. Start with Preview-Survival.cmd for the solo cover sequence. See [animation checks](Docs/Animation-Checks.md) for measurements, screenshots and test limitations.

### Ground impacts

In Range 09, let the target land, approach and aim down at a limb. The camera can pitch down 80°. A shot on a supported limb wakes the struck body and transfers an impulse at the contact point. The normal airborne response still handles unsupported limbs. The surface check runs on limb hits only. Dead targets pause animation and actor ticking after the physics handoff. Chaos can sleep naturally. Two low-motion samples help stop residual jitter, and another hit restarts the delay.

Use `Play.cmd -RangeCheck -GroundHitCheck -benchmark -fps=60` for six limb segments across three calibers. The log records the target's sleep state before contact, linear and angular speeds afterward, and sleep state eight seconds later. Add `-GroundPreview` to capture one rifle hit on a resting forearm.

## Code

- [GroundedCombat](Plugins/GroundedCombat) provides recoil, caliber profiles, hit reactions and automation tests.
- [PointBlankRange](Plugins/PointBlankRange/Source/PointBlankRange) drives the range, movement, injury states, pose evaluation, cover selection and squad behavior. CaptureTracks.h contains sampled motion data. Raw recordings are excluded.

This checkpoint targets the local mannequin ranges. Multiplayer behavior, other skeletons and uneven terrain still require testing.
