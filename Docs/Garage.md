# Garage playtest

Build PointBlankEditor before launching [`Garage.cmd`](../Garage.cmd). For the [Night Shift greybox](Payroll-Night-Shift.md) alone, run [`NightShift.cmd`](../NightShift.cmd). Each shortcut launch creates a separate solo profile with starter gear and skips planning on the first trip. Press **F5** after results to use that profile's garage. Select Night Shift at the planning table in the regular garage for co-op. Normal inventory loss and payouts apply there.

Run `Garage.cmd` for solo or `Garage.cmd host` for a four-seat listen server. Other machines with the same build can run `Play.cmd`, then use the Unreal console command `open <host-ip>`. Join before the crew launches.

From the entrance, head right for planning and the weapon wall. Supplies are on the left near the entrance. Continue past the counter to the van. Walk up to a station and press **E**. Click a row to inspect it, then click the action button on the right to confirm. The wheel or **Up/Down** changes selection and **Enter** confirms. Right-click, click **Close**, or press **E** or **Esc** to leave.

1. The host picks a contract at the planning table. The van repeats the job and closed approaches before deployment. Selecting a contract resets everyone's ready status.
2. Buy and equip at the weapon wall and supply counter. Enter on owned kit moves it between stash and loadout. Changing kit cancels your ready status. Equipping a rifle stashes the other one.
3. Everyone readies at the van. The host selects Launch heist.
4. Secure the shipment and load the van. Use **V** to call departure once loaded. Get aboard before the deadline. The host presses **F5** at the results screen to bring the crew home.

## First-pass economy

The host keeps existing local cash. A new operator starts with a pistol and a carbine. The pistol is always available. Each other item has one ownership slot. The host manages C4. Each equipped weapon gets one full magazine and two magazines in reserve. Spare ammo adds three more per weapon on deployment. **H** spends a trauma kit when injured. A purchased emergency injector automatically intercepts one lethal hit. The field pack adds a fourth row to the backpack.

Gear leaves the saved stash when issued in the Compound. A successful survivor brings back unspent gear. A wipe, missed departure, death or disconnect after issue forfeits carried gear. Existing crew payout rules still apply. Loot converts to cash through van settlement. The stash stores equipment ownership, without individual loot objects or duplicate weapons.

This prototype assumes trusted LAN players. Guest balances and gear live on the host, keyed by a persistent random ID in the guest's local profile. Keep using the same host and separate profiles on a shared machine. IDs are unauthenticated. There is no host migration or crash recovery for deployed gear.

<a id="tutorial-and-two-missions"></a>

## Tutorial and Night Shift

Choose any row at the planning table. The suggested order introduces the [core loop](Game-Design.md#core-loop) once before putting the loadout at risk.

| Job | Objective | What to bring home |
| --- | --- | --- |
| Tutorial (Killhouse) | Clear both guards with the loaner kit. Each briefing holds the next door for ten seconds. Try the security panel and open the safe in the final room using the standard drill or a purchased slim lockpick. Stay close while the contents appear one at a time. Drag the marked bills into the backpack or Ctrl-click them. Press **E** to close. Return to the rear of the van, press **E** to load, then **V** and stay aboard for five seconds. | $1,500 once per operator on their first successful boarding. Replays pay nothing. Drilling is free. |
| Night Shift | Follow the alley to loading or staff. The stairs off freight lead to two optional loot boxes. At the counting safe, press **F** to drill or use a purchased pick. Press **E** to search, then move the 3 × 2 payroll case into the pack. Return via staff if the shutters drop. Press **E** at the van rear, then **V** and stay aboard. | $18,000 before division, plus optional loot. No rift in this route test. |

The Killhouse has a five-minute limit. Guards deal half their usual damage. The crew shares the door timers and only one operator needs to stow the marked bills. Practice loot does not pay extra. Night Shift has a twenty-minute deadline. Older contracts are archived for regression checks.

## Safe playtest

In the Killhouse, use **E** on the teal CUT panel in the first combat room or leave it on. In Night Shift, cutting the panel bypasses sensors. Loud actions can still raise the alarm. Guards can still hear you and fight.

- The yellow dashes mark camera coverage. Break sight or step away before four seconds of exposure.
- Buy and equip the **$600 single-use slim lockpick** at Supplies to use the quiet shortcut. Press **E** to start the dial and **E** again in green. Only a successful opening consumes the opener’s pick, including in training. A miss keeps the pick but raises suspicion for six seconds. A second report during suspicion sounds the alarm.
- Press **F** to start the included powered drill. Defend it for 22 seconds. You can move, aim and fire while it runs. When the timer ends, return to the safe and press **E** to search. In Night Shift, drilling can redirect two living guards. Only lockdown can bring in more, once, through the marked rear service shutter. Other maps retain their staged drill waves. Active security also triggers an alarm.
- After 12 seconds of alarm, lockdown calls backup and closes shutters. The Killhouse swaps the cash-room entrance for a teal side exit. Use the staff route in Night Shift. Any occupied shutter waits until its opening clears.
- A first Killhouse clear pays enough to buy a pick for a replay. Safes contain bonded gold (3×3, $4,500), a rifle case (4×1, $2,400), a sapphire (1×1, $1,600) and marked bills (1×1, $500). All four need 15 cells. A standard pack has 12 and a field pack has 16. Leave room for the bills during training.

## Checks

Run `Ranges\Test-Garage.ps1` after building PointBlankEditor. It uses a fresh test account, teleports to stations, shortens both raids and captures the garage, bay, backpack and results. Add `-Crew` for four local processes with rendering off. That check drives station calls on the host and exercises client registration, server travel and settlement. Neither check plays through guard combat.

Run `Ranges\Test-Slice.ps1 -Tutorial` for the public tutorial selection, timed doors, guard encounters, lockbox inventory, extraction, replay and fresh-process save check. Add `-Crew` for four local operators. The original full regression fixture also exercises the archived contracts.
