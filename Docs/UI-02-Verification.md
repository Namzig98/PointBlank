# UI-02 · Windows and multiplayer verification

**23 December 2026** — Anthony reviewed the redesigned interface and authorized a development merge after the benchmarks and independent local multiplayer processes passed. The comparison keeps `development` at `a349440` as the prior interface. The first UI revision was `221fdaa`. [Preview history](Playtest-History.md#ui-02--handoff-and-first-preview-23-december) records the early stops.

## What the operator can trust

The Garage shows who can launch. The host and guests see the same crew total but their own health, cut, replacement cost and bank. The revive prompt and the server use the same distance, expiry and visibility checks. The server rechecks at use time. Motion and packet delay can still change the eligible target between frames.

Behind the van, the boarding area extends five metres. Payroll needs a clear approach within 2.25 m of the rear loading point. A carrier farther back can deposit extras and must step closer to load payroll. The UI quotes what the next use can deliver. Passengers can still unload extras during departure, with rescue taking priority. The Tutorial distinguishes practice goods from the $1,500 first boarding award.

## Frame timing

Win64 Development, UE 5.9, Ryzen 9 9950X3D, RTX 4080, driver 621.14, Windows 11, 31 GiB usable memory. Each run used D3D12 at 1920 × 1080, offscreen with sound, a 60 FPS cap, no captures and a real-time clock. One process at a time, no concurrent build or game. Each fresh profile went through Garage, Tutorial, shopping, a loud heist under fire, rearm, a quiet replay, return and a separate restart. The same seed 9980 sets guard temperaments. Shot timing and damage can differ.

Each row combines complete ten-second windows from the two Night Shift visits. FPS is the median of window rates. GPU is the median of window medians. Each p95 is the highest window p95, and max includes the first window. The texture column is peak sampled streaming plus non-streaming texture memory, a subset of GPU memory. Timings exclude map travel, loading cards, short Garage visits and incomplete windows. A capped run on one PC cannot establish headroom on other hardware.

| Renderer and interface | Log ID | Frames | Median FPS | p95 ms | Max ms | GPU ms | GPU p95 ms | Texture MiB |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Stock switch, prior UI | `34c28cfa2e0e` | 23,992 | 60.0 | 16.97 | 99.06 | 5.53 | 6.85 | 1,163.4 |
| Default, prior UI | `3c4e9d789ec8` | 23,994 | 60.0 | 16.91 | 101.82 | 5.95 | 10.78 | 1,268.4 |
| Default, first UI build | `cfa3339fb6ed` | 24,001 | 60.0 | 16.94 | 26.31 | 6.02 | 10.84 | 1,315.0 |
| Default, reviewed UI | `23531478194c` | 24,004 | 60.0 | 16.98 | 21.02 | 5.91 | 10.42 | 1,315.0 |

Windows package `39f078855ec2` provided the two prior UI runs. The first two runs each saw 17 return shots. The host returned alive with 16 and 52 health respectively. The driver shoots at visible heads within 20 m and keeps moving past more distant shooters. It does not measure human difficulty.

The two UI builds each saw 18 shots back and the host exited with 40 health. Across the final 17 loud and 23 quiet windows every window rounded to 60.0 FPS. The longest frame in the opening window of each heist measured 18.81 and 17.53 ms on the final UI. The old 100 ms hitch did not recur on either UI run. Frame pacing near the 95th percentile was similar. The engine recorded a 13.52 ms GPU peak. The eight complete Tutorial windows on the final build included 4,800 frames at 60.0 FPS median, with a worst p95 of 16.90 ms and maximum of 19.04 ms.

The first Garage hold after spawning increased from 0.597 s with the earlier interface to 1.165 and 1.305 s with the two UI builds. Preloading keeps the interface art and fonts available through travel. The six later holds on the final UI were 0.501–0.513 s. Peak tracked texture memory rose by 46.6 MiB versus the previous UI under the same lighting. No GPU or frame sample was taken from a capture pass for the table.

## Visual comparison

The matched captures used separate runs with a fixed simulation step. The three log IDs in order were `4b9565bbb5dd` (stock lighting), `7721cd102f6e` (previous interface) and `2adbd09214b9` (new interface). Compare `NS01_0_Bend` at the alley seam, `TrainingBrief0` at the door, `NS01_0_Receiving` for daylight against a dark aisle, and `NS01_0_Before` under lockdown. The alarm, crew cut and equipment remained legible as the light changed. Both builds using the current lighting have a thin bright streak above a warehouse doorway. The van corner stays dark. Neither observation changes the route. The original 16:9 planning view still covers the cash and ready totals while the map is open.

## Staging and co-op

Windows `eff1988adaa8` ran a fixed-step solo pass `10988dc20f72`, then host and guest `3cf0bcee4cb7` rendered nine 1080p states each. The guest saw the host at 100, 88 and 28 health, down, rescued to 48, down again and dead. The 25-second rescue window and 15-second departure ran at normal speed. The two receipts showed $2,250 and $5,100 and a shared $7,350. Duplicate use, departure and settlement requests did not duplicate the result. The test arranges damage and payroll at the van. Separate tests exercise the full route.

**First multiplayer revision** — `1b7c20f82139` passed the solo loop `345077098173`. Host and guest `0fe1e820dbd9` repeated the health and receipt sequence and rendered the ready state. Only the host saw the launch instruction. With 50 ms simulated lag and 2% loss, a passenger unloaded the second order item during departure in `90adadc177db`. Three operators received $6,225 each and one missed the van. The four profiles retained their results after restart. Separate checks covered the witness view `42645ecc2728`, competing claims under loss `613f1a888e1f` and disconnect during a save retry `2de4047a7572`.

**Issues found in testing** — In `a6cbad4a93ac`, a pause to capture the boarding prompt allowed the ground-floor guards to claim exit duty before the test removed them. The harness now clears the floor before the first response tick and uses a distinct completion step. The stair and payout assertions are unchanged. A crowded crew row and van icon at 960 × 540 also prompted spacing changes. An editor run `c58f34b9bcea` stopped during UE Concert's initialization check on `CreationTimeInTicks`. The unmodified retry `2e6ae489c745` passed all four Garage votes. No engine changes or error filtering.

**Solo editor route** — Garage `63cc7798486f` covered preset application, drop targets and supplier tiers. Tutorial `3b1b15e0474d` exercised rotation and fit rejection, drag, box return, quick transfer, ground drop and retrieval. The test used logical pointer coordinates and the rotation key handler. A second trip paid zero. `af4bf26b083e` restarted at $9,000 after two successful extractions. Separate wipe and missed-van runs `11f391bc6de0` restarted at $0.

**Four-player editor route** — `d16d48719635` verified the nearest valid revive when two people were down, skipped an expired patient, and went from three to four aboard after a single rescue. Both door sequences and Tutorial rewards replicated. The loud and quiet replays in `3f060a21cd1d` restarted at $9,000 per operator. `cd5074b7d472` covered both failure outcomes, rescue and treatment, then restarted at $0. These route checks deliberately delay patrols on replay. Their largest observed release gap was 361 ms, with the log showing gang assets and late patrols loading after the host released. The live test uses the actual roster during the loading screen.

**Windows revision for review** — Package `c5f6b26d7732` passed the continuous smoke `b31933cf1bb5`. All three loose font files and both licence files matched source hashes. The archive contained all 75 source PNGs in the Dock 04 interface folders, including 35 HUD graphics, and both loading illustrations. The lobby and the other six loads reported 67 of 67 warmed images and three of three fonts with reuse after the first load.

| Scenario | Local run | Observation |
| --- | --- | --- |
| Van lane, steps and alarm | `a2f314c61086` | $3,000 in extras, then $4,500 at the doors. Loft guard 9 reached the west post. $8,100 paid including the bonus. |
| Two rendered operators | `639147940afc` | Both ready states and nine 1080p raid frames per side. One rescue, one expiry, one departure and one settlement. $2,250 plus $5,100. |
| Guest unload during countdown | `cb31aa1d0eb3` | At 50 ms lag and 2% loss the last $300 completed the order. Three received $6,125 each and the fourth missed the van. |
| Guest watching the payroll | `60b2d1fb07de` | Three fresh observer frames and matching account checks on all four profiles after restart. |
| Loading guest quits | `a17e4e1e20b8` | Thirteen posts and the clock stayed held. The three remaining players started within 17.9 ms. |
| Four operators, delayed guest | `fdc62cc303b4` | Maximum local release gap of 35.5 ms over five raids. Three extracts, two failures, five receipts, $14,100 after restart. |
| Same with 50 ms lag and 2% loss | `320e7072f73e` | Maximum gap of 100.2 ms. Same clocks, equipment, five outcomes and balance after restart. |
| Live guards, delayed client and recovery | `cf171b008310` | Four processes went through Tutorial and both heists. All three guests crossed Staff and got back aboard. The largest difference at release was 29.0 ms. |

**Full co-op audit** — The live server and three guests ran at normal speed without rendering. The loud trip had 15 guards, 13 operator shots, 15 shots back and 40 health on return. The second entry cut security and stayed quiet. The script verified 20 writes after a lost acknowledgement and 12 interrupted writes against the original bytes. Each operator kept three receipts and two extracts after a separate launch. The host had $7,080 after the pick and armor purchases. The two rendered operators above exercised the on-screen feedback separately.

The paired 1280 × 720 (`af99aec9e939`) and 2560 × 1080 (`78cf0b5b9920`) routes both restarted at $9,000. The launcher checked fresh image sizes at the alley, alarm, bag and receipt. Review found both corner groups and the alarm separated in Receiving, with the bag and receipt contained at both aspect ratios.

## Additional regressions

- `PB07-20261223-015515-38640-Impaired` passed all 48 contacts at 50 ms lag and 2% loss. An earlier overlapping run had missed two. This isolated repeat confirmed four unique owners, stances, aim, reload and ragdoll state.
- `PB07-20261223-015643-35796-Local-Weapons` confirmed 75 shots, an interrupted reload and three refills on both peers.
- `PB07-20261223-020412-37568-Local-Bench` ran four headless peers at a 120 FPS cap. All ten waves matched on hits and falls. Across the nine normal waves of 5, 10 and 20 bodies, the slowest process average was 119.31 FPS, the worst p95 was 8.71 ms and the longest frame was 14.51 ms. With the host deliberately throttled to 3 FPS, the other three still recorded the five hits and falls. This measures simulation and network behavior without rendering.
- `Range-799051451da5` passed all nine launchers plus movement, grips for three weapons, all 30 impact regions and the body check.
- `20261223-070049-245-Scripted` opened four rendered offscreen Windows games without issuing any gameplay commands. Fresh accounts started with $0 and their starter weapons. The host saw the planning prompt. The guest saw that the host chooses the job.
- Compact Garage `ff2205c9b864` verified supplier tiers, both kit presets and dispatch. The loadout and the folded route map fit. The planning map covers the Garage totals in this layout.

**Editor repeat against the final module** — The fresh solo run repeated the Garage checks `acb399f3a353`, Tutorial inventory and one-time award `7d304dfd788a`, loud and quiet trips `1ed5050bfd49` and both failure outcomes `b9478673c8cc`. The corresponding bank checks after a new launch showed $900 in the Tutorial test, $9,000 in the successful heist test and $0 in the failure test. Each test used its own set of accounts. Four-player Garage `4ef200f993bc` accepted and cancelled a guest vote and rejected stale job and kit input. Tutorial `47dffbd88edf` rescued the fourth player before boarding, paid once on the two trips and retained $900 after the purchase and restart.

Guests in `38f03023266e` saw $4,500 on the first settlement and $5,100 with the quiet bonus on the second. After the $600 pick, the host kept $9,000 on restart. `b890726aac99` repeated the rescue, spectator and treatment checks through the two failure outcomes. All four accounts restarted at $0.

**Release timing caveat** — The four-player editor replay `38f03023266e` reproduced a 371 ms gap. Its test driver starts patrols after releasing the clock. The host log shows a synchronous wait for `SK_PB_Gangman` in that frame. The game and `-LiveRaid` prepare the roster before release. Their timing should be assessed with the three armed starts in `cf171b008310`. The same-PC differences reported here compare the process performance counters at release. They do not measure end-to-end latency over a LAN.

## Repeat the checks

Use a separate `-Port` for each run if a port is busy. Run serially. Use the same test checkout for all measurement logs. `$game` is the staged Windows executable. For the comparison on the earlier package, use its own executable and add `-StockRendering` only for the first pass.

~~~powershell
.\Ranges\Build-WindowsSlice.ps1
.\Ranges\Test-NightShift.ps1 -WindowsGame $game -Session -LiveRaid -Realtime -FullHD -DefaultRHI -Audio -NoCaptures -GuardSeed 9980
.\Ranges\Test-NightShift.ps1 -WindowsGame $game -Session -FullHD -DefaultRHI -GuardSeed 9980 -LoadingImages
python Tools/Measure-SliceRender.py $stock $before $after
.\Ranges\Test-NightShift.ps1 -WindowsGame $game -ReviewSize 1280x720 -DefaultRHI -GuardSeed 9980
.\Ranges\Test-NightShift.ps1 -WindowsGame $game -ReviewSize 2560x1080 -DefaultRHI -GuardSeed 9980
.\Ranges\Test-Slice.ps1 -GuardSeed 9980
.\Ranges\Test-Slice.ps1 -Crew -TutorialView -GuardSeed 9980
.\Ranges\Test-NightShift.ps1 -WindowsGame $game -CrewVitals -FullHD -DefaultRHI
.\Ranges\Test-NightShift.ps1 -WindowsGame $game -Risk -FullHD -GuardSeed 9980
.\Ranges\Test-NightShift.ps1 -WindowsGame $game -SplitOrder -LateLoad -Impaired -GuardSeed 9980
.\Ranges\Test-NightShift.ps1 -WindowsGame $game -LeaveDuringLoad -LoadingImages -GuardSeed 9980
.\Ranges\Test-NightShift.ps1 -WindowsGame $game -Crew -Departure -DelayGuest -LoadingImages -GuardSeed 9980
.\Ranges\Test-NightShift.ps1 -WindowsGame $game -Crew -Departure -DelayGuest -LoadingImages -Impaired -GuardSeed 9980
.\Ranges\Test-NightShift.ps1 -WindowsGame $game -Session -Crew -LiveRaid -TeamEntry -DelayGuest -SaveRetry -LostAck -GuardSeed 9980
.\Ranges\Test-Garage.ps1 -Compact
.\Ranges\Test-SliceLobby.ps1 -WindowsGame $game
.\Ranges\Test-RangeSmoke.ps1
.\Ranges\Test-Coop.ps1 -Weapons
.\Ranges\Test-Coop.ps1 -Profile Impaired
.\Ranges\Test-Coop.ps1 -Benchmark
.\Ranges\Test-Architecture.ps1
~~~

All profiles used by these scripts are disposable. Find the detailed logs in `Saved/Logs/Test_Night_<id>_*.log` and packaged screenshots in `Saved/Playtests/VS-02/Test_Night_<id>`. Each guest has a separate `PeerN` directory. The [slice checklist](Slice-Checklist.md) tracks a separate-PC test and uncoached play. No second human took part in the automated checks.
