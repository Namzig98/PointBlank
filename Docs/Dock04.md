# PB-06 · The Compound

[Level Design 07](../.codex/agents/pb_level.toml) owns the [Dock 04 layout](../Plugins/PointBlankRange/Source/PointBlankRange/Dock04Layout.h). The [game design](Game-Design.md#first-mission) sets the mission. These dimensions and routes are first-pass proposals for review.

## Play the space

### Combat HUD

The live HUD uses the same native UMG widget as inventory. Its four corner groups follow the local HUD scale and inset. The central aiming dot and hit marker retain their viewport pixel sizes. **F7** opens development tuning. The objective shows the current phase without exposing undiscovered locations. The upper right clock switches from extraction to departure when the van is called. Combat, inventory and lockbox searches share this clock. Its text follows HUD size and edge spacing independently of inventory zoom. **VAN** shows the value already stowed by the team. **STASH** under health shows your used cells and the value currently in your backpack, including mission cargo. Shared quest items have no cash value. The host can still hold **B** at the van to purchase C4. The cost appears only during the hold. The bank balance stays on the after-action screen.

The six phase headings use fixed English artwork. Generate them and the health segments, brush and backing textures with [RedlineCombat.ps1](../ArtSource/RedlineCombat.ps1) on Windows with Impact installed. The generated PNGs are staged from the plugin's Resources/Dock04/Combat directory.

Add `-DockHUDCheck` to the standalone `-Dock04Check -Dock04Feel -Dock04Photos` pass for a low-health reload and refill check after the three weapon passes. Allow 18 seconds of game time. Raid and feel captures with the UMG_ prefix include the Slate overlay.

### Live inventory

Press **I** in the Compound to see the current operator's equipment and backpack. **E** at a lockbox opens its grid, even when empty. After identification, use **Ctrl-click** to take the first available fit or drag to a specific position. **R** rotates held items. Drag back to the lockbox grid to store eligible valuables. Release in open space to drop. Click a weapon or press **1**, **2**, or **3** to equip it. Hover a quest item to inspect its purpose.

The native UMG widget in [DockRedlineWidget.cpp](../Plugins/PointBlankRange/Source/PointBlankRange/DockRedlineWidget.cpp) reuses image, text and background blur widgets. The HUD supplies the current pack view. The controller maps pointer input through the same grid scale and sends transactions through the existing server checks. The comparison and playable inventory share artwork. Use the pack and find checks with `-Dock04Photos` to capture UMG screens with the UMG_ prefix.

### UI sandbox

Run `Dock04-UI.cmd proof` for the side-by-side Redline review. In the sandbox inventory, **F6** switches between play and review. **F8** changes the right panel's background between the original warehouse illustration and the live sandbox. **I** or **Esc** leaves review. Release any dragged item before entering.

The left pane crops the approved RedlineCombined3 reference at 1440 × 810. The right pane builds a native UMG sample from separate equipment, cash, watch, text and blur layers using the same fixed loadout. The figures are illustrative. Only the regular inventory accepts transactions. The editor sandbox reads the scene from `Docs/Art/Style-B/Compound-Firefight.png`. Regenerate the four English headings and panel textures with `ArtSource/RedlineProof.ps1` on Windows with Impact installed. For automated captures add `-DockProof -DockProofCheck` to the sandbox arguments and allow at least nine seconds of game time.

Launch [Dock04-UI.cmd](../Dock04-UI.cmd) for a standalone preview with a test profile, no guards, a fixed clock, both sample quest items and a real lockbox. Press **I** to switch between the inventory and combat view. **F7** toggles the same tuning panel in the sandbox or the development compound. Use **Up / Down** to select, **Left / Right** to adjust, **Enter** to save all settings and **Backspace** to preview the original defaults. Save after resetting to make it permanent. The panel does not pause real raids.

The editor and standalone game share local integer percentages in `Saved/RiftUI/Tuning.ini`. The game checks for edits every quarter second and defers them during drags. Percentages are relative to the automatic layout except for veil and tile opacity. The inventory is capped at viewport size. These preferences affect local development views only. Changes to the controls or drawing code still need a build or live patch.

### Running the compound

For live UI work, open [Dock04-Live.cmd](../Dock04-Live.cmd) and press Play in Unreal Editor. The Entry viewport starts empty until Play builds the compound. The launcher selects Dock04Mode for this session only. After saving a HUD function edit, use the Live Coding button on the editor's bottom bar. Shift+F1 releases the mouse from Play. Verify the patch in the log and check the running viewport. Stop and replay for setup that runs only at spawn. For a matching baseline, close the editor and run Build.bat with PointBlankEditor Win64 Development and the project path, omitting -NoLiveCoding. Repeat for structural changes and before distributing a build. Check Saved/Logs/Dock04Live.log for linker errors even if the final status says the patch succeeded.

Double-click [Dock04.cmd](../Dock04.cmd) for daylight or [Dock04-Lockdown.cmd](../Dock04-Lockdown.cmd) for the closed shutter. Both use the PointBlankEditor development build. The [preview mode](../Plugins/PointBlankRange/Source/PointBlankRange/Dock04.cpp) builds the space at runtime in Unreal's Entry map. There is no separate binary map to open.

Use WASD to move, Left Shift to jog, C to crouch and right mouse to aim. Press 1, 2 or 3 to switch weapons. For co-op, run `.\Dock04.cmd host` or `.\Dock04.cmd lockdown host`. Teammates on the same build can use [the co-op join launcher](../Ranges/07-Coop-Join.cmd) with the host IPv4 address on port 7777.

Press **E** within reach of each marked objective. The distance is straight-line range. Follow the signs around corners.

### Access and transfer

The contract starts with 20 minutes. The crew starts behind the van in a screened alley west of the compound. Walk between the striped barriers and turn left for the customs side street or right for the yard. To return, follow the VAN signs around the loading wall. The amber rectangle behind the van is the boarding zone. Three crossings on each side connect the original compound to the [industrial district](../Plugins/PointBlankRange/Source/PointBlankRange/DockDistrict.inl).

Five staggered checkpoints break each street into shorter approaches. Turn between the striped walls and the booth, then choose either side of the booth to get through.

### Field inventory

Press **E** near a case, loose item or access key, or **I** anywhere. Drag an item from Vicinity to Backpack to take it. Hold the left mouse button to carry the item with the pointer. Release backpack cargo over the open scene or Vicinity when the amber DROP cue appears to drop it near your operator. Releasing a box item over the scene cancels the pickup. Equipment, the backpack margins and the top and bottom bars are safe from accidental drops. Close with **E**, **I**, right click or Close. The heist stays live while searching. The Redline gear screen groups Equipment and Backpack on the left and Vicinity on the right. The open center keeps the scene visible. Carried value counts your packed goods. Identified value counts recognized nearby loot. Van cargo shows the crew's secured goods. The combat and gear displays share ten slanted health segments, each worth ten HP with partial fill. Click a weapon or press **1**, **2** or **3** to switch using the usual equip rules. The highlighted slot shows the active weapon and each slot shows its loaded rounds. The daypack represents the fixed 4 x 3 grid. Body armor is an empty placeholder. Neither slot accepts loot.

The server shuffles the two bonus cases between freight and Teller B per heist. Each operator automatically rummages for 2.2 seconds when opening the inventory beside an unidentified case. Closing the bag or leaving reach before completion cancels the search. Click an unknown tile to retry. Once identified, the name, payout and slot cost remain visible to that operator for the raid. Cash and key items are already identified. Drag to a free rectangle in the backpack. Or **Ctrl + left-click** a revealed item in Vicinity to pack it automatically. This tries the normal orientation first, then a rotated fit. If neither fits, the item stays where it was and your packed items stay put. You can also drag a packed item to move it. Press **R** during a drag to rotate a rectangular item. Mint previews fit, red previews are blocked. A failed move leaves the original placement intact.

Each player has a 4 x 3 grid. Cash takes 3 x 2, freight goods 2 x 2 and jewels 1 x 1. The freight seal and manager card appear as highlighted quest items below the backpack when acquired. Hover either icon for its use. They are shared by the crew and take no cargo space. After reading the manifest, check the inventory for freight and code leads while security is locked. The HUD shows the mission phase and nearby actions, with bearings reserved for downed teammates. The server checks reach, availability and remaining space when you release the item.

### Numbered lockboxes

Look for teal cases with gold bands and PB numbers. Check receiving, the workshop, dispatch, the two service garages, administration, relay, customs, the motor pool, freight and the counting house. Each box holds two to four different items drawn once per raid. Everyone sees the same remaining contents. Each operator reveals one item every 1.4 seconds. Each numbered box has a 4 x 4 grid. A question mark expands to the item footprint when identified. Taking an item leaves its cells empty. Use Next to switch to nearby loose loot when both sources are present. Press **E** to reopen a lockbox even when empty. Drag a packed valuable onto free lockbox cells and release on STORE. The server checks ownership, reach, rotation and available space. A blocked placement leaves the item in your pack. Mission cargo stays separate. Release over the open world on DROP for a ground drop. You can drag a revealed item while searching the next one. Closing the inventory keeps completed reveals and interrupts the current item.

Hover for the name, footprint and value. Phones and passports occupy 1 x 2, cigars and silver 2 x 1, and ledgers 2 x 2. Other valuables take one cell. Drag it back to Vicinity to drop it. If no supported floor is available it returns to its box. At the van, press **E** in the rear loading zone to stow all small valuables without spending a mission case slot. Their value joins the crew payout on a successful extraction. You still need the main shipment.

| Test item | Value |
| --- | ---: |
| Burner phone | $350 |
| Smuggled cigars | $450 |
| Marked bills | $500 |
| Forged passport | $650 |
| Silver ingot | $800 |
| Cartel ledger | $900 |
| Offshore drive | $1,050 |
| Gold watch | $1,200 |
| Black market chip | $1,400 |
| Cut sapphire | $1,600 |

### Entry

Choose an entry method. Once the gate opens, the other access objectives clear.

- **Standard access.** Read the dispatch manifest. Collect the seal at the designated freight bay and copy the code in southern customs or the northern relay station. A teammate can switch off security at power independently.
- **Manager card.** Read the manifest and take the card from administration. Face the vault reader, hold **F** and release in the green band. A missed scan briefly locks the reader.
- **Crew C4.** At the van, the solo player or listen host holds **B** for a second to pay $6,000 from their own persistent balance. Any crew member can face the gate reader and hold **E** for two seconds. Moving away, taking damage or releasing early interrupts placement. The server spends the single charge when placement finishes. Three seconds later the gate opens and the noise alerts guards across the compound. Unspent stock stays with the purchasing profile between jobs.

### Getaway

1. The $18,000 shipment starts on a guard patrolling the counting house. The cartel opens the gate to start its own transfer at 12 minutes remaining if the crew has not already opened it.
2. On opening, the courier heads for the southern vehicle depot. An available escort leads the way and can break away to fight. Intercept the courier or follow the marker to the depot.
3. Press **E** and drag the cash into your backpack after an impact, a prolonged obstruction or delivery. If a carrier drops it again, the marker follows its new location.
4. Choose one optional case. Goods add $4,000. Jewels add $8,000. Cash and jewels fit together. To carry cash alongside freight goods, rotate the cash to 2 x 3 and put the goods in the two remaining columns. Press **G** to drop the shipment first or the bonus if carrying it alone. Recover dropped cases through Vicinity. A downed or disconnected carrier drops both. Unsupported drops return to the original pickup.
5. Press **E** at the van's rear once per case. A loaded bonus occupies the only optional slot. After the shipment is loaded, press **V** inside the pickup zone to shorten the remaining time to 15 seconds. Stay in the rear lane until departure. Check the boarding message. The clock never extends.

### Survival and payout

A teammate can press **E** within 2.2 metres with clear sight before the 25-second bleed-out expires. A revive restores 48 HP. Only a standing or crouching teammate can revive you. A solo down or the last active teammate going down immediately wipes the crew. Expired players can use **Tab** to spectate.

At zero, the shipment and at least one active passenger must be aboard. The server divides the loaded value by the connected crew size. Aboard operators receive a full share, dead operators receive half, and anyone left behind receives zero. Wipes and failed departures pay nothing. The host can press **F5** on the result screen to start a new job.

Cash and raid receipts persist locally in Saved/SaveGames/PB_Dock04_Local.sav. Use distinct alphanumeric names with `-DockProfile=Name` when running several clients on one machine. This prototype has no online account service, general equipment shop, persistent gear losses or rift. The van stays parked and a results screen represents departure.

### Robbery checks

Run standalone with `-Dock04Check -Dock04District -Dock04Pack -DockProfile=Test_Search` for search, cancellation, early pickup rejection, packing and delivery. Add `-SwapCases` for reversed contents and loss of reach. The regular raid driver accelerates searches.

Run Dock04Mode with `-Dock04Check -Dock04Raid -Dock04Route=1 -DockProfile=Test_Raid01` for customs and jewels, or route 2 for relay and goods. Add `-RaidWipe`, `-RaidMiss` or `-RaidRepeat` separately for standalone failure and replay checks. Add `-RaidClock` on a successful solo run for the full departure countdown. Use route 1 on all four peers for the crew test. The test uses actual interaction traces and RPCs, skips walking and combat AI, injects guard hits and advances deadlines. Only explicit Test_ profiles save during checks. The legacy checks below retain their original route and guard retry fixtures.

For district checks run `-Dock04Check -Dock04District` with an empty `-DockProfile=Test_Empty`. This probes the four approaches and tests the card. Run a successful robbery check with a separate Test_ profile before adding `-DistrictPaid` with that funded profile. Add `-DistrictLive` instead for courier delivery and recovery. Add `-DistrictSchedule` to advance the clock to the cartel handoff, or `-DistrictStop` to inject an interruption. Use `-Dock04Photos` with rendering enabled for captures. Keep standard play profiles separate from tests.

## Gunplay playtest

- From the main aisle, fire into the tan cargo, the green pallet screen opposite it and the concrete floor. Compare the chips, sparks, surface marks and short sound tails. The temporary greybox assigns material by authored finish. Shots leave up to 128 marks per peer. They are cosmetic and clear with the world.
- Compare a pistol tap, a short carbine burst and several spaced 7.62 shots. Watch the first-person weapon return and the ejected brass. Aim down sights to reduce the extra presentation kick. The camera spring still determines the server trace.
- Watch a guard absorb one torso hit, then try two quick hits. The second should redirect the shoulders while the first recovery step continues. A guard who still has an effective gun hand can fire back. Stairs restrict recovery travel.

## Guard playtest

Thirteen [security guards](../Plugins/PointBlankRange/Source/PointBlankRange/DockGuard.cpp) patrol the warehouse crossing, receiving, dispatch, street, assigned freight bay, power station, secure entrance, teller floor, shipment, administration, relay, customs and depot. Guards use pistol animations and physical hit reactions from the combat range. The server selects targets and evaluates shots.

- Wait at the van to watch patrols. Walk through the dock and break sight behind a rack after a guard raises his weapon. Watch for short bursts, movement behind the end of a rack and a return to patrol when contact lapses.
- Try the street next. The street and dispatch posts can cover the same approach. In co-op, split between power and freight and check that the defenders stay in their own areas.
- Each guard moves through patrol, suspicion, investigation, combat, search and return as evidence changes. Walking, running, crouched movement, objective interactions, impacts and gunshots have different sound ranges. Walls reduce hearing. Sound gives a rough location. Only sight identifies a target.
- Guards check exposed torso and eye positions up to 60 m away. Pistols engage within 45 m. Player traces reach 65 m here. Range 07 keeps its existing 30 m trace.
- A guard with a clear view and a functioning gun hand can fire through a nonfatal impact. The pistol follows the arm swing and the firing cone opens to 19° for a body hit or 25° for an arm hit, then tightens as the guard steadies. These angles describe spread around the moving aim direction. The usual burst and line-of-sight checks still apply.
- A confirmed sighting alerts only the local group. The warehouse, street and office, yard, and counting house each have separate groups. Guards usually hold a clear firing lane. Each has a randomly assigned willingness to flank. A guard with a clear shot has a 12–30% chance to consider flanking, with 12 percentage points added if they cannot see the player. A group waits 20–33 seconds before reconsidering. An accepted roll still needs a viable path. These are tuning values.
- One guard can keep firing while a willing partner moves. Covering fire can finish a burst at the last seen point for up to a second. Shots stop at obstacles. The flanker needs a sighting to fire. Losing support, sustained loss of contact or getting stuck can end the attempt.
- [Ground navigation](../Plugins/PointBlankRange/Source/PointBlankRange/DockNavigation.cpp) uses [Unreal’s graph search](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/AIModule/FGraphAStar) on a 50 cm grid generated from the runtime floor and blocking boxes. Patrol endpoints still define each assignment. The shutter and secure gate affect reachability. The guard sweeps the actual route against live collision and can plan around an obstruction. The inspection deck connects to that grid at both stair feet, leaving the underpass open.
- Freight, power and gate guards can take the high ground after seeing an operator or hearing a confirmed sighting on the radio. A guard with a clear shot usually keeps it. One guard at a time considers the stair cost, checks sight and weapon clearance along the rail and returns by stairs when contact expires. Noise alone does not trigger a climb.
- The scoring approach draws on [Epic’s EQS tests](https://dev.epicgames.com/documentation/unreal-engine/eqs-node-reference-tests-in-unreal-engine) and [the Mafia III enemy AI chapter](https://www.gameaipro.com/GameAIProOnlineEdition2021/GameAIProOnlineEdition2021_Chapter16_Open-world_Enemy_AI_in_Mafia_III.pdf). Guards compare reachable positions by travel cost, distance from their assignment, angle and visibility. Cover needs a protected torso and room to step out. Flanking requires a new shooting angle and clearance from the last reported contact.
- The van staging area is protected. Each confirmed hit costs 12 of 100 health. Reaching zero drops carried cases and starts the rescue window.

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

Use a 1 m planning grid, centimetres in Unreal, pivots at bottom center, and floor Z = 0. X leads from dock to cash. Positive Y leads to service. The yard and surrounding rooms occupy 157 × 174 m. The shed is 40 × 30 m with 8.4 m roof height. The level apron supports walk-in loading. Both skylights are 2.9 m wide.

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

Add `-Dock04Alerts` to the solo guard check to exercise muffled sound, a distant sighting, search and recovery, a coordinated flank and return to patrol. This scripted test seeds the first warehouse decision to exercise a flank and replenishes the operator’s health to let the full maneuver play out. Add `-Dock04Photos` to inspect the street, the main firing lane and the side approach.

Use `-Dock04Check -Dock04Feel -Dock04Photos` alone in a solo Dock 04 game for an automated first-person pass through all three weapons. Omit `-benchmark` and `-nosound` for the audio check. The local impact material can be generated in a fresh checkout missing the asset using `ArtSource/Effects/build_impact.py` in Unreal’s Python commandlet with `-AllowCommandletRendering -RenderOffscreen`.

Add `-Dock04Impacts` to the solo or four-peer guard check. A test guard takes a pistol hit to the body, a carbine hit near the shoulder and a final overhead trace to check collapse. Inspect `Impact shot` lines for time, spread, deviation and actual hit. Use `-Dock04Photos` in solo for a side view. Add `-Dock04Burst` for a second hit about 120 ms after the first and a check that the body is still compressing on the original reaction clock.

Use `-Dock04Check -Dock04Cargo` without the guard flag. Solo runs the objective chain, duplicate requests, drop, recovery and loading. The four-peer run seeds the unlock, races three remote claims, disconnects the winner and requires another player to recover the case. Run on local disposable clients only. The winning client quits automatically.

Use `-Dock04Check -Dock04Crate` in solo daylight or lockdown for the calibration mesh, capsule sweep and shot trace. This check adds the crate only to the test scene.

Add `-Dock04High` to the solo guard check to isolate a guard at each stair approach, seed a radio report from freight and check for a shot from the deck and return to patrol. Add `-Dock04Photos` for stair and rail views.

Use `-Dock04Check -Dock04Guards -Dock04Navigation` in solo daylight to sample 48 decision seeds at each of three target positions. This repeats the decision and path query without playing out every fight.

The following layout checks suppress guard spawning to keep traversal measurements comparable. Run the preview with `-Dock04Check` to check floor and capsule clearance, the closed counting house, power, freight, pallet cover and the shutter. The camera samples 19 locations. Add `-Dock04Walk` for a solo operator walk using the same server interaction requests as play. The test enters dispatch, visits freight and power, circles the teller screen, takes the shipment and exits via the side street.

At 60 simulated frames per second, the first full daylight run took 213.19 seconds with freight 03. Lockdown took 203.59 seconds with freight 01. The shorter bay route outweighed the shutter detour. This measures unobstructed traversal with known waypoints. A jog or coordinated team can finish faster.

Add `-Dock04Platform` to the solo walk flags to force freight 02 and cross the raised platform on return. The matched runs took 208.33 seconds in daylight and 216.96 in lockdown.

Use `-Dock04Check -Dock04Crew` for a four-player daylight entry test. Use `-Dock04Check -Dock04JobTest` for a separate shared objective test. It places the four operators at separate stations and moves the carrier to the van. It does not measure travel, human coordination or network performance.
