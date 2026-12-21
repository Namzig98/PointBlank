# PB-06 · The Compound

[Level Design 07](../.codex/agents/pb_level.toml) owns the [Dock 04 layout](../Plugins/PointBlankRange/Source/PointBlankRange/Dock04Layout.h). The [game design](Game-Design.md#first-mission) sets the mission. These dimensions and routes are first-pass proposals for review.

## Play the space

Double-click [Dock04.cmd](../Dock04.cmd) for daylight or [Dock04-Lockdown.cmd](../Dock04-Lockdown.cmd) for the closed shutter. Both use the PointBlankEditor development build. The [preview mode](../Plugins/PointBlankRange/Source/PointBlankRange/Dock04.cpp) builds the space at runtime in Unreal's Entry map. There is no separate binary map to open.

Use WASD to move, Left Shift to jog, C to crouch and right mouse to aim. Press 1, 2 or 3 to switch weapons. For co-op, run `.\Dock04.cmd host` or `.\Dock04.cmd lockdown host`. Teammates on the same build can use [the co-op join launcher](../Ranges/07-Coop-Join.cmd) with the host IPv4 address on port 7777.

Press **E** within reach of each marked objective. The distance is straight-line range. Follow the signs around corners.

1. Enter Dock 04 or approach dispatch from the side street. Read the monitor on the dispatch desk. The former cash counter now receives ordinary packages.
2. Head through the rear yard door on the service side, or follow the street around the warehouse. Take the seal from the red case in the indicated freight bay. The host selects one of three bays each run.
3. Use the switch behind the power station transformers. A teammate can do this independently, even before dispatch. The seal and override together unlock the counting house.
4. Pass the central teller screen on either side. Follow the yellow lines around the inner wall. Take the black shipment case at the back counter.
5. The carrier returns to the van and loads the shipment. Teammates can escort. Return through the shed or take the side street. The closed shutter variant blocks the front door in both directions.

The server tracks one shipment. Its case disappears from the counter on pickup. The carry state has no visible bag, weight, drop or weapon penalty yet. Loading ends the route test. The workshop, artifact and specimen remain visual placeholders. Live rifts, departure rules and payouts are still pending.

## Guard playtest

Nine [security guards](../Plugins/PointBlankRange/Source/PointBlankRange/DockGuard.cpp) patrol the warehouse crossing, receiving, dispatch, street, assigned freight bay, power station, secure entrance, teller floor and shipment. Guards use pistol animations and physical hit reactions from the combat range. The server selects targets and evaluates shots.

- Wait at the van to watch patrols. Walk through the dock and break sight behind a rack after a guard raises his weapon. Watch for short bursts, movement behind the end of a rack and a return to patrol when contact lapses.
- Try the street next. The street and dispatch posts can cover the same approach. In co-op, split between power and freight and check that the defenders stay in their own areas.
- Guards choose positions along authored patrol segments using traces at eye and torso height. They prefer a clear firing lane with nearby protection and seek concealment after a burst or near miss. A guard without a screened position can pause in the open. There is no free navigation between posts, squad command or reinforcement system yet.
- The van staging area is protected for testing. Each confirmed enemy hit costs 12 of 100 health. At zero, the affected operator returns to the van with full health. A shipment they were carrying resets inside the counting house. Teammates retain progress. This temporary retry rule leaves persistent injuries, revives, death penalties and team wipes for later.

## Twenty-minute heist target

The proposed budget covers the grounded robbery. These are encounter design targets. No step forces players to wait.

| Minutes | Decision | Work remaining |
| --- | --- | --- |
| 0–3 | Breach the dock or flank through the street | Tune first contact and flank visibility |
| 3–7 | Clear receiving, protect the dispatch reader and identify freight | Tune the crossing and office fallback positions |
| 7–11 | Split between power and the selected bay or stay together | Test overlapping fire across the container court and platform |
| 11–14 | Enter the counting house and flank the teller cage | Defend both wings and test how much cash the crew can carry |
| 14–17 | Decide on a detour for the workshop or artifact | Add limited cargo and incentives for a second trip |
| 17–20 | Escort the carrier to the pickup | Add responders, loading risk and departure rules |

Time first-time and experienced crews separately. Record manifest, seal, override, pickup and load timestamps. Compare solo runs with crews that split early before changing distances or adding encounters.

## Environment handoff

Use a 1 m planning grid, centimetres in Unreal, pivots at bottom center, and floor Z = 0. X leads from dock to cash. Positive Y leads to service. The yard and surrounding rooms occupy 157 × 58 m. The shed is 40 × 30 m with 8.4 m roof height. The level apron supports walk-in loading. Both skylights are 2.9 m wide.

| Feature | Location in cm | Blockout dimensions |
| --- | --- | --- |
| Dock 04 | (0, 0) | 700 wide, 460 high |
| Service and street doors | (0, 1200), (3100, −1500) | 360 wide, 270 high |
| Office to shed | (2800, −700) | 240 wide, 266 high |
| Rack bays | X 900 and 2000, Y ±500 | 650 × 166 × 506, 450 cross aisle |
| Aisle pallets | (1080, 235), (1940, −225), (2075, −225) | 128, 190 and 99 high |
| Pickup A | (−1300, 0), rear loading position | Van body 560 × 214, height 249 |
| Pickup B | (540, −1910) | Empty 740 × 364 stand, vehicle clearance only |
| Receiving and artifact | (3320, 0), (3560, −510) | Counter 110 high, plinth 100 high |
| Freight bays | (5250, −2470), (6550, −2470), (7850, −2470) | Each bay 1300 wide |
| Platform | (6460, 570) | 1540 × 520, walking surface 250 high |
| Power override | (6860, 2290) | Access from either side |
| Secure entrance | (9000, 0) | 360 wide, 320 high |
| Shipment | (12592, 0) | Counter 1080 wide |

## Route checks

XY in cm, with a 44 m straight run from receiving to pickup A. Times divide the listed path length by 285 or 430 cm/s. They exclude acceleration, turns, encounters, loading, injuries and squad congestion. They are travel estimates, not measured mission lengths.

| Path | Ordered waypoints | Distance | Walk | Jog |
| --- | --- | ---: | ---: | ---: |
| Direct | (3100,0) → (−1300,0) | 44 m | 15.4 s | 10.2 s |
| Service | (3100,0) → (2800,0) → (2800,1200) → (−1000,1200) → (−1000,0) → (−1300,0) | 68 m | 23.9 s | 15.8 s |
| Specimen | (3100,0) → (2800,0) → (2800,1200) → (−540,1200) → (−540,2020) → (−1000,2020) → (−1000,0) → (−1300,0) | 84.4 m | 29.6 s | 19.6 s |
| Office entry | (−1300,0) → (−1000,0) → (−1000,−1900) → (3100,−1900) → (3100,−1100) → (2800,−1100) → (2800,0) → (3100,0) | 88 m | 30.9 s | 20.5 s |
| Workshop spur, one way | (1900,−1900) → (1900,−2740) → (2260,−2740) | 12 m | 4.2 s | 2.8 s |
| Rack crossing | (1450,−1000) → (1450,1000) | 20 m | 7.0 s | 4.7 s |

An offline check of the authored solid boxes found clearance for a 45 cm radius, 185 cm high envelope along these centerlines in both variants, except for the intended shutter on Direct. The check used the box coordinates and excluded nonblocking trim.

## Unreal checks

For a guard check, use `-Dock04Check -Dock04Guards` in daylight, solo or on all four local peers. Add `-Dock04Photos` on a rendered host to capture the entrance fight. The test moves the host into the crossing, checks that the distant posts remain quiet, traces a shot at the nearest guard, then applies any remaining damage needed to exercise the retry. It checks a shared collapse event. Physics can settle differently on each machine.

The following layout checks suppress guard spawning to keep traversal measurements comparable. Run the preview with `-Dock04Check` to check floor and capsule clearance, the closed counting house, power, freight, pallet cover and the shutter. The camera samples 19 locations. Add `-Dock04Walk` for a solo operator walk using the same server interaction requests as play. The test enters dispatch, visits freight and power, circles the teller screen, takes the shipment and exits via the side street.

At 60 simulated frames per second, the first full daylight run took 213.19 seconds with freight 03. Lockdown took 203.59 seconds with freight 01. The shorter bay route outweighed the shutter detour. This measures unobstructed traversal with known waypoints. A jog or coordinated team can finish faster.

Add `-Dock04Platform` to the solo walk flags to force freight 02 and cross the raised platform on return. The matched runs took 208.33 seconds in daylight and 216.96 in lockdown.

Use `-Dock04Check -Dock04Crew` for a four-player daylight entry test. Use `-Dock04Check -Dock04JobTest` for a separate shared objective test. It places the four operators at separate stations and moves the carrier to the van. It does not measure travel, human coordination or network performance.
