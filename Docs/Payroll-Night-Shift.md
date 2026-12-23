# Night Shift

Night Shift is the warehouse job for the [30-minute slice](Game-Design.md#30-minute-vertical-slice). It replaces the earlier district contracts.

**Fruit Co. playtest** — [Launch solo](../NightShift.cmd) or choose Night Shift in the [garage](Garage.md). The crew starts in a blind lane behind the neighbouring building. The loading yard sits 1.2 m below the 54 by 40 m warehouse. Upper offices, the rack hall control cab and the indoor roof over the cold rooms sit 4 m above the main slab. The six searchable boxes are in the reefer trailer, lockers, cold store, dispatch, manager's office and upper condenser deck.

The user-supplied [layout GLB](../ArtSource/Environment/NightShift/Dock04_FruitCo_Layout.glb) and the Dock 04 Fruit Co. level map PDF informed this revision. Rebuild the generated instance list with `python ArtSource/Environment/NightShift/convert.py` from the checkout root, then rebuild PointBlankEditor. The converter reads this specific uncompressed, translation-only box export. A general Blender re-export may require changes to vertex grouping, transforms and node names. The Unreal mission builds the environment at runtime using shared instanced meshes. The van, ramp, safe, shutters, lighting and interaction props use gameplay geometry. Review their positions and the navigation links after a layout change.

The receiving support was shifted and two props shortened for door clearance. A low counter screens the crouched approach to the security panel. The extra locker guard follows the delivery call around the corner into Receiving so he cannot watch the locker exit from the original marker. Three pallets of outbound fruit break the line of sight from Packing through the Dispatch doorway at crouching height. The violet device is a visual placeholder. The previous greybox diagram and its timing estimates do not describe this version.

## Playtest controls

The [VS-01 crew playtest](VS-01-Playability.md) introduced these controls. The clock, the lockpick and the payout rules are unchanged.

- **Q** tosses one loose bolt per operator per Night Shift. Aim at a clear surface outside the protected alley, up to 10 m away. A blocked release costs nothing. A valid throw spends the bolt even if nobody hears it. A nearby idle guard with a clear path for the sound can investigate the landing. The noise carries no player identity. Guards already in combat or working another assignment keep that priority.
- **Middle mouse** calls out the point you can see. A crew mark stays at that spot for four seconds, including when the guard moves away. It fades early if its caller goes down. Cover and smoke hide it. Marking also works in the Tutorial.
- **F** mounts the drill in either mission. Tap to defend the room for 22 seconds or hold while close and facing the motor to help it along. The motor pitch rises and the estimate changes while someone braces it. One person at a time, about 16 seconds for an uninterrupted hold. Shooting, aiming, taking damage, opening the bag, turning or stepping away interrupts the bonus. The drill continues. A teammate can take over.

## NS-02 route experiment

**Quiet** — Bring a $600 slim pick. At the last bend before the court, press E on the receiving intercom to fake a delivery. Let the staff move, crouch through Staff and use E at Security to disable the beams, safe contact and camera. At payroll, press E to start the pick and E again on green. Success spends one pick. Pack the 3 × 2 payroll and leave while the detour holds. The call is shared, lasts 180 seconds and cannot be renewed. Guards can see and hear you while responding.

**Loud** — Break the red beams at Loading or fire an unsuppressed weapon in the building. A confirmed sighting, drilling or opening a wired safe also triggers the alarm. With power on, the shutters close after 12 seconds when clear. Race the ripening room shutter or circle through the packing rooms and bonded cage. Press F at payroll and defend the drill for 22 seconds. Surviving guards can respond even after a sensor cut. Return via the service corridor and Staff or use the parked reefer. The Security panel still accepts E during the alarm and lockdown. Its display changes from ONLINE to OFFLINE. Cutting power disables sensors and any live dye pack, cancels a pending lockdown and opens closed shutters. Guards remain on alert. Stained bills stay stained.

**High** — Climb the side steps into the reefer at Dock 02. Cross the rear of the rack hall to the north stair and take the condenser deck. The yellow rail marks a one-way drop into the counting room. Use `Ranges/Test-NightShift.ps1 -High` to test this entrance.

All approaches start with $4,500 in payroll per deployed operator ($18,000 for four) before optional loot, damage to the bills and bonuses. The standalone NightShift.cmd test profile supplies one practice pick. Standard garage play requires purchase and deployment. No new persistent currency or unlocks. The room ideas below include proposals beyond the playable test.

## NS-05 · Priority freight

One of the five non-office containers has a $3,600 shipment each raid. Press **E** at the Dispatch board beside the dye warning to read the original destination and claim a crew pass. Reefer, Cold Store and Roof shipments need the pass or disconnected security. Locker and Dispatch shipments are open. The manager’s $4,200 bundle is independent. Searching reveals the rare item. Each bonus takes 2 × 2 cells. Together with the 3 × 2 payroll they exceed a basic bag, so split the haul, bring a field pack or unload early. The van still needs payroll.

For this balance test, each deployed seat adds $4,500 to payroll. Each boarded operator earns $4,500 plus an even share of the stowed extras among the crew present at settlement. NS-08 adds one $600 bonus per boarded operator for avoiding the alarm or extracting at least $3,000 in extras. Either priority freight or the manager’s bundle clears that threshold. The [results report](Garage.md#ns-08--night-shift-results) separates this from cargo. The existing death and missed-extraction penalties apply. The van screen in the Garage shows the value of equipment at risk. The report separates gross cargo from personal payout and shows the first alarm, survival, equipment used or lost and abandoned personal finds. Unsearched items are not counted as personal loss.

## NS-04 · Working shift

The front packs taped parcels under produce and counts cash in the back. Calm guards pause facing work surfaces, entrances and the floor below. Their actual facing changes what they can see. Watch a full stop before choosing a crossing. A delivery call, suspicion or a drill can interrupt the routine.

Dispatch has a clue to the manager’s upstairs lockbox. Its optional 2 × 2 bundle is worth $4,200 at default settings. Packing it removes the dye pack, even if the bundle is dropped later. Cutting security before the dye fires also disarms it. Otherwise 90 seconds after the alarm the bills stain and fall to $250. Rummaging or trying to cram it into a full bag does not stop the clock. Leave two adjacent columns free for a rotated payroll in the basic bag. Load both at the van. Only the payroll completes the job.

With power on, lights pulse and warning horns accelerate before the shutters close. Confirmed contact, unsuppressed shots and drilling still alert guards after a cut. Alerted guards react faster, move faster to investigate and pause less between bursts. Up to three available guards can take routes to the drill. If the last approach is blocked, the lookout at Service can fill in. The service entrance can send its single pair on lockdown or an alerted payroll breach, subject to the same distance, occupancy and visibility checks.

## Route checks

Use `./Ranges/Test-NightShift.ps1 -Panel` to check the local switch through alarm and lockdown, including a repeat press. From PowerShell, use `./Ranges/Test-NightShift.ps1 -FullRoster` for the 13-guard solo regression or `./Ranges/Test-NightShift.ps1 -Crew -FixedCrew:$false` for four local processes at normal speed. Accelerated network playback can stall during travel. These checks isolate the drill and payout first, then deploy patrols for the quiet route. Add `-Cut` to the solo or crew route test to isolate a manager pickup before the normal walk. It teleports only the test operator to the office and back before the first trip. The standard route leaves the pack armed to exercise expiry. Use `-Pressure` separately for live drill response, `-Stairs` for elevated fire and `-Awareness` for doorway reactions.

## Original proposal

### The job

The night shift is counting the cartel's payroll. Steal the cash before it leaves the building. The crew can finish the whole job without learning what is in the bonded cage.

The van backs into a blind alley. From the rear doors you can hear a forklift reversing around the corner and music coming through the staff entrance. Walk five seconds to the bend and see a worker wheeling a wrapped pallet through the loading door. The first decision is whether to follow it or try the staff entrance. No guard sees the spawn.

## What each room does

| Space | What draws you in | What can go wrong |
| --- | --- | --- |
| Loading and main floor | A lit counting window above the stacks shows where the money goes. Offset pallets break up the crossing. | A guard can cut through packing while the crew watches the window. Keep the forklift parked for the first test. |
| Security and lockers | Cut the panel and search coats for a watch or a phone. A radio lets you hear where guards are moving. | A door opens into the shared locker aisle while someone is rummaging. |
| Supervisor's office | Look through wired glass into counting. A desk ledger and the second counting-room entrance reward the detour. | A runner may carry a loose cash bag through here toward the staff door. The required payroll stays in the safe. |
| Workshop and packing | Open a tool case, take a compact gem or follow the conveyor to the cage. | Rattling machinery masks footsteps. A return door connects to the main floor behind the crew. |
| Counting room | Take the payroll. Spend a $600 single-use pick, cover a 22-second drill or turn your back on the door to brace it. | The crew must cover the office and cage after the central shutter drops. Guards use only open routes. |
| Bonded cage | Optional confiscated goods include a device that looks almost like a valuable. | It casts a second shadow. Handling it pulls the whole crew through. |

Leave the office route available from the start. A player who plans ahead can clear the return path before starting the drill. Lockdown seals the loading door and the central counting entrance. Staff stays accessible from every room, even if someone was left in the alley. Keep both sides of each shutter clear of loot spawns.

## The accident

Picking up the odd object triggers the split immediately. No confirmation or trip to the van. Walking past it and rummaging in adjacent slots are safe. Let its reflection move a beat late so attentive crews can learn the tell. Use a single activation per raid.

Cut the warehouse music mid-bar. The crew is now behind the glass of the Dollhouse, looking down at a miniature version of the room they just left. An enormous hand rearranges the pallets. A lit doorway at the far end of the exhibit shows the original cage through the glass. The way home is visible from arrival.

- **Leave immediately.** Reach the breach through the short display aisle. One interaction recalls the crew together after a brief shared countdown.
- **Explore.** Walk around the back of the exhibit into a conservation room. A small impossible watch fits one cell. A specimen needs six. Both sell through the existing van settlement. Test the choice by putting a valuable piece of ordinary loot in the bag first.
- **Stay too long.** After a provisional 90 seconds the breach collapses and returns everyone with what they managed to pack. The heist clock keeps running. An early return saves time. Defer instability, extra currencies and escalating modifiers.

Return surviving operators to separate clear positions near the device. Preserve injuries, ammunition, inventory, downed states, spent tools, security and opened containers. Pause local guard movement while everyone is away so guards cannot camp the return point. Keep the van, cargo and payout in the original world. A crew that enters early still needs the payroll. Never require a scan to regain access to the van in this version.

## First playable test

Build the warehouse as a separate greybox with existing props. Start with the alley, loading floor, counting room and staff loop. Test the drill, single-use pick and shutter detour before adding the packing loop and the pocket environment. Keep the Killhouse for controls. Leave Daylight on its existing layout until the shorter job works.

1. Run solo through loading with a drill. Confirm the player sees the score early, hears approaching guards and finds staff without a waypoint.
2. Send four players through different entrances. Trigger lockdown with one outside. Verify everyone can rejoin and carry the haul out.
3. Compare a clean exit, an early breach return and a forced return with dimensional loot. Verify no duplicate payouts, stranded players or resurrected guards.
4. Record time to the first decision, longest stretch without a choice, and the moment the crew decided to leave. The ten-minute deadline includes extraction. If players are bored between rooms, shorten the walk before adding enemies.

## NS-13 · Side orders

Press **I** to see two requested goods below the backpack. The server chooses from ordinary finds after placing the manager’s cut, premium freight and traced parcel. It prefers goods in separate containers. Search as usual. A mint outline marks a match once identified. Ordinary draws use five tickets for common goods below $700, three for uncommon goods below $1,200 and one for rare goods. Each bin draws without replacement.

Anyone can stow either item at the van. Both lines must read **IN VAN**. Complete payroll and board to collect $750 per surviving passenger in addition to normal loot value and any $600 approach bonus. Duplicate items pay their ordinary value only. A partial order never blocks departure. The order resets on the next raid.

## NS-12 · One more stop?

The crew has ten minutes including extraction. Dispatch reveals a traced parcel in Reefer, Lockers, Cold Store or Roof, separate from priority freight. The crew pass opens seals but leaves the tracker armed. Searching is safe. Packing the parcel with live sensors raises the alarm. Cut the panel first to protect the quiet run.

The parcel takes a 2×2 space and adds $3,000 when stowed. Payroll takes 3×2. Turn payroll upright beside the parcel to fit both in the basic 4×3 bag, leaving only two cells free. Stow valuables early or split the load with a teammate to keep space for other finds. The existing $600 premium pays once per boarded operator for a quiet win or at least $3,000 extra cargo.

After an alert, available staff can cover Dispatch when the safe opens. On pickup, two more can cover Security and either Loading if the panel is cut or the Staff corridor under lockdown. These orders last up to 55 seconds including travel and break on contact. No player coordinates are shared. The van alley stays outside the intercept.

The first full alert can also bring one pair into the container yard, even if the panel has been cut. They enter from behind the stacked containers, moving to lanes facing Staff and Loading. The call is skipped permanently if either spawn point is occupied, exposed or within 15.5 metres of any operator. Their navigation ends at least 17.45 metres from the rear of the van and they break off fire before the alley bend. Quiet and suspicious states leave the yard empty. Watch for the rear lamps and listen for the driver’s signal. Calling departure shortens the remaining clock to at most 15 seconds.
