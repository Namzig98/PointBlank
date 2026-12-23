# Garage playtest

Build PointBlankEditor before launching [`Garage.cmd`](../Garage.cmd). For the [Night Shift greybox](Payroll-Night-Shift.md) alone, run [`NightShift.cmd`](../NightShift.cmd). Each Night Shift shortcut launch creates a separate solo profile with starter gear and skips planning on the first trip. Press **F5** after results to use that profile's garage. Select Night Shift at the planning table in the regular garage for co-op. Normal inventory loss and payouts apply there.

Run `Garage.cmd` for solo or `Garage.cmd host` for a four-seat listen server. Other machines with the same build can run `Play.cmd`, then use the Unreal console command `open <host-ip>`. Join before the crew launches.

From the entrance, head right for planning and the weapon wall. Supplies are on the left near the entrance. Continue past the counter to the van. Walk up to a station and press **E**. Click a row to inspect it, then click the action button on the right to confirm. The wheel or **Up/Down** changes selection and **Enter** confirms. Right-click, click **Close**, or press **E** or **Esc** to leave.

1. The host picks a contract at the planning table. The van shows the selected job before deployment. Selecting a contract or revising its entry plan resets everyone's ready status. Each Ready or Cancel action refers to the plan and kit visible when you pressed it. A delayed vote cannot ready you for a different loadout or job.
2. Buy and equip at the weapon wall and supply counter. Enter on owned kit moves it between stash and loadout. Changing kit cancels your ready status. Equipping a rifle stashes the other one.
3. Everyone readies at the van. The host selects Launch heist. Check the destination on the loading screen. The crew count shows how many players have finished loading. Everyone starts together once the characters, gear and scene are ready. The job clock starts then, so waiting for a teammate costs no heist time. If you see **Profile unavailable**, press **F6** to retry.
4. Secure the shipment and load the van. Use **V** to call departure once loaded. Get aboard before the deadline. The host presses **F5** at the results screen to bring the crew home.

If registration fails, the game retries once. Use **F6** to retry the same profile again. A failed settlement gets one automatic retry and the host can press **F5** to retry before returning. **Left Shift + F5** abandons any payment that still cannot be saved. Do this only if the crew accepts losing that payment.

## NS-07 planning and replacement

At the planning table select Night Shift and click Staff, Loading or Reefer, or cycle with Q and R. The diagram is schematic. Enter publishes the host choice and resets ready votes. Check the crew plan at the van. All approaches remain open.

Open L and drag owned rows onto Equip or Stash. Release elsewhere to cancel. Save the equipped set with Ctrl + 1 or 2. At either shop, Shift + 1 or 2 buys missing pieces at the displayed total and equips that set immediately. This spends cash. Plain 1 or 2 in the locker only uses owned items.

## Personal loadout

Press **L** anywhere in the Garage to open or close the personal loadout. You can also switch directly from a shop. The pistol and drill are always available. Equipped value is the current catalog cost of optional gear, before contract-specific loaners.

| Control | Effect |
| --- | --- |
| Wheel or arrows, then Enter or click the action | Equip or stash owned gear. Selecting a rifle returns the other rifle to the stash. |
| Ctrl + 1 or Ctrl + 2 | Save the current equipment selection in one of two personal slots. Saving replaces the previous selection. |
| 1 or 2 | Apply the entire selection if all items are still owned. Missing gear leaves the current kit and cash unchanged. |
| Backspace | Stash all optional gear. |
| Shift + Enter or Shift + click the shop action | Buy an unowned item directly into the stash at its shop. Regular confirmation buys and equips. |

A preset stores a selection only. Spent or lost items must be repurchased. Only changing the carried kit cancels personal readiness. Saving a preset and buying into storage preserve readiness. Purchases require proximity to the correct shop on the server.

## Replacement Garage handoff

Place static actors in the always-loaded level and assign **Actor Tags** in Unreal. Use `Garage.Armory`, `Garage.Supplies`, `Garage.Planning` and `Garage.Deploy` at reachable interaction points. Multiple anchors per service are supported. At world startup each peer caches these positions. The closest point within 185 cm horizontally and 140 cm vertically is active. Use matching map actors on the server and clients.

With zero recognized tags the current greybox locations apply. With any recognized tag only tagged services are enabled. This prevents invisible shops at legacy coordinates. The markers only supply interactions. Replacing greybox generation, crew starts, travel URLs and layout-specific smoke test waypoints remains part of the map integration.

## NS-13 · Supplier discounts

Use Garage.cmd to keep progress across sessions. Personal Night Shift extractions earn 10% off at one, 20% at three and 30% at five. The discount applies to both rifles and body armor, including replacements through a preset. After one success a 7.62 costs $6,480 and armor costs $3,420. A quiet payroll alone pays $5,100. Add a $750 side order and at least $630 in extras solo to afford the rifle immediately.

Only a successful boarding counts. Failures keep prior discounts. Tutorial clears do not count. Older profiles keep cash, kit and records but start at zero credited extractions because prior job counts include failures. Gear at risk and net on the report use list prices. The actual bill uses current supplier prices.

## NS-08 · Night Shift results

Bring the payroll back and board the van to earn your cut. Two approaches can earn another $600 per passenger.

- **Clean getaway** pays if the crew avoids the alarm. A $600 pick costs as much as one operator's bonus. One pick can open the safe for an entire crew.
- **Heavy haul** pays if the crew triggers the alarm and still loads at least $3,000 of extra valuables. The target is shared, even for four players. A quiet haul qualifies for Clean getaway only.

The van total counts cargo. Crew paid adds the actual cuts saved, including bonuses. On a successful job a killed operator gets half the base share, including their portion of valuables. A living operator left behind gets nothing. Neither receives a bonus. A failed job pays nobody.

The moving marker shows when the first alarm sounded. **Net after kit costs** subtracts the shop price of gear used or lost from the payout. This is a replacement estimate. The bank never charges that cost a second time. **New best** marks a personal gross cut above the previous record. Back in the Garage, the last net and best cut appear alongside an affordable item when one is available. The suggestion spends nothing. Use the same profile to chase the record.

## First-pass economy

The host keeps existing local cash. A new operator starts with a pistol and a carbine. The pistol is always available. Each other item has one ownership slot. Each equipped weapon gets one full magazine and two magazines in reserve. Spare ammo adds three more per weapon on deployment. Body armor reduces each of the first four guard hits from 12 to 8 damage. A recovered vest is ready again next raid. Press **H** once to use a trauma kit for up to 50 HP. Firing or taking a hit interrupts the two-second treatment and keeps the kit. Near misses do not interrupt it. A purchased emergency injector automatically intercepts one lethal hit. The field pack adds a fourth row to the backpack.

Gear leaves the saved stash when issued for Night Shift. Tutorial uses loaner gear and spends a purchased pick only on a successful opening. A successful survivor brings back unspent gear. A wipe, missed departure, death or disconnect after issue forfeits carried gear. Existing crew payout rules still apply. Loot converts to cash through van settlement. The stash stores equipment ownership, without individual loot objects or duplicate weapons.

This prototype assumes trusted LAN players. Guest balances and gear live on the host, keyed by a persistent random ID in the guest's local profile. Keep using the same host and separate profiles on a shared machine. IDs are unauthenticated. There is no host migration or crash recovery for deployed gear.

<a id="tutorial-and-two-missions"></a>

## Tutorial and Night Shift

Choose any row at the planning table. The suggested order introduces the [core loop](Game-Design.md#core-loop) once before putting the loadout at risk.

| Job | Objective | What to bring home |
| --- | --- | --- |
| Tutorial (Killhouse) | Clear both guards with the loaner kit. Each briefing holds the next door for ten seconds. Try the security panel and open the safe in the final room using the standard drill or a purchased slim lockpick. Stay close while the contents appear one at a time. Drag the marked bills into the backpack or Ctrl-click them. Press **E** to close. Return to the rear of the van, press **E** to load, then **V** and stay aboard for five seconds. | $1,500 once per operator on their first successful boarding. Replays pay nothing. Drilling is free. |
| Night Shift | Follow the alley to loading or staff. The stairs off freight lead to two optional loot boxes. At the counting safe, press **F** to drill or use a purchased pick. Press **E** to search, then move the 3 × 2 payroll case into the pack. Return via staff if the shutters drop. Press **E** at the van rear, then **V** and stay aboard. | $4,500 per deployed operator plus shared optional loot and a possible $600 bonus. No rift in this route test. |

The Killhouse has a five-minute limit. Guards deal half their usual damage. The crew shares the door timers and only one operator needs to stow the marked bills. Practice loot does not pay extra. Night Shift has a ten-minute deadline. Dispatch offers only these two jobs.

## Safe playtest

In the Killhouse, use **E** on the teal CUT panel in the first combat room or leave it on. In Night Shift, cutting the panel bypasses sensors. Loud actions can still raise the alarm. Guards can still hear you and fight.

- The yellow dashes mark camera coverage. Break sight or step away before four seconds of exposure.
- Buy and equip the **$600 single-use slim lockpick** at Supplies to use the quiet shortcut. Press **E** to start the dial and **E** again in green. Only a successful opening consumes the opener’s pick, including in training. A miss keeps the pick but raises suspicion for six seconds. A second report during suspicion sounds the alarm.
- Tap **F** to start the 22-second drill. You can move, aim and fire while it runs. Hold **F** close and facing the motor to cut the time to about 16 seconds if uninterrupted. One person can brace it. Let go or turn to cover the room and the drill keeps running at its normal speed. When the timer ends, return to the safe and press **E** to search. In Night Shift, drilling raises the alarm and redirects available guards even if the sensors are offline. The alarm can bring guards into the yard. They avoid the van and visible or occupied spawn points.
- With security powered, 12 seconds of alarm brings lockdown and closes shutters. Cutting the Night Shift panel prevents lockdown or reopens the route. It does not erase an alarm. The Killhouse swaps the cash-room entrance for a teal side exit. Use the staff route in Night Shift. Any occupied shutter waits until its opening clears.
- A first Killhouse clear pays enough to buy a pick for a replay. Safes contain bonded gold (3×3, $4,500), a rifle case (4×1, $2,400), a sapphire (1×1, $1,600) and marked bills (1×1, $500). All four need 15 cells. A standard pack has 12 and a field pack has 16. Leave room for the bills during training.

## Checks

After building PointBlankEditor, run `Ranges/Test-Slice.ps1`. Add `-Crew` for four local processes. Add `-GuardSeed 9980` to match the guard temperaments in the [slice checks](Slice-Checklist.md). Each section uses disposable profiles. These runs verify behavior across map travel and process restarts. They do not measure the pacing of an uninterrupted session.

| Focused command | Coverage |
| --- | --- |
| `Ranges/Test-Garage.ps1` | Station input, tagged anchor override, purchases, presets, stash, missing gear, insufficient funds and launch checks. With `-Crew` guests save and receive presets. A guest readies, cancels and replays an old vote. The host checks personal kit changes, duplicate input, route changes and launch rules. |
| `Ranges/Test-Slice.ps1 -Tutorial` | Two runs, three timed doors each, live guards, drill, lockdown, pack capacity, a purchased pick, first-clear payout and save reload. |
| `Ranges/Test-NightShift.ps1` | Both warehouse routes, safe, payroll, reroute, extraction, single settlement and reload. Guests observe shared sensors and shutters. |
| `Ranges/Test-NightShift.ps1 -Failures` | Force a wipe and a missed departure on disposable raids. Verify lost gear, no payout, two receipts and persistence. |
| `Ranges/Test-NightDev.ps1` | Standalone [sandbox](Night-Shift-Dev.md), live configuration and shortcut isolation. |

The route tests use fixed simulation steps for speed. Pass `-FixedCrew:$false` to the Night Shift crew test for real-time networking. Use [the guard checks](Night-Shift-Guards.md) separately for stairs, awareness and reinforcement behavior.
