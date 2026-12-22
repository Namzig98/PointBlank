# Night Shift sandbox

## Survival review

In the Combat Lab choose **F2** for live fire. **F4** toggles a fresh vest. **End** refills the vest, one trauma kit and health. Compare the first four protected hits with the fifth. Press **H** once behind cover. Firing or getting hit interrupts treatment without spending the kit. Close passes add pressure and a breath that settle in cover. No aim penalty or passive damage.

For a solo mission use `-NightSurvivalReview` with the isolated Night Shift preview. It adds a vest and one trauma kit to that deployment. Crew rescue still requires a nearby teammate with clear sight pressing **E** within 25 seconds.

## Combat Lab

Launch [CombatLab.cmd](../CombatLab.cmd) for a continuous solo practice session with the live Night Shift player, weapons, guards and impacts. No extraction timer, mission progression or payout. Training gear and damage stay in this process. Number keys 1, 2 and 3 switch weapons. The lab keeps reserve ammo available and preserves magazine reloads.

For a spray check, select **2** and hold fire on a blank wall without moving the mouse. The 5.56 climbs, sweeps right, crosses left and finishes right. Wait 0.45 seconds after the last shot to restart the pattern. Select **3** and hold the trigger to check the 7.62. It should fire once. Release and click again after at least 140 ms for the next round.

| Key | Action |
| --- | --- |
| F1 | Close target in the alley. AI starts frozen, physical reactions stay active. |
| F2 | One live guard at Loading. |
| F3 | Seven warehouse guards on normal posts. |
| F4 | Toggle armor. |
| F5 | Reset encounter in place, retain selected weapon, tuning and freeze state. The lab automatically resets after a down or a clear. |
| F6 | Compare production defaults with tuned values. |
| F8 | Hide or show panel. Scene keys stay active. |
| Insert / End | Freeze AI decisions or refill health and ammo. |
| Page Up / Down | Cycle current weapon, guards and audio. |
| Arrows | Up/down select. Left/right change the live multiplier by 0.05. |
| Enter / Home / Backspace | Save tuned values, reload file or reset current page in memory. |

Try two short bursts in the same stance. Use F6 between them. The white tick on each meter is the stock value. Weapon settings are separate for each gun. Impact reaction changes the body response while guard spread and tracking affect enemy shots. Audio settings adjust the mix. Editing while comparing returns to tuned mode.

The launcher creates `Saved/Dock04/Combat.ini`. The lab checks every 0.4 seconds. External edits replace the tuned snapshot including unsaved values. Invalid or partial files leave the previous tuning active. Enter saves all pages even when comparing stock. Save before closing. Normal raids use the approved defaults in CombatLab.h. The lab uses absolute multipliers, so loading the same settings twice never doubles them. Backspace restores the current page to the approved values. For an isolated solo heist review, add `-NightAllWeapons` to the Night Shift preview command to include both rifles and the pistol.

Run `Ranges/Test-CombatLab.ps1` with a separate test file to check the loop.

## Mission sandbox

Start [NightShiftDev.cmd](../NightShiftDev.cmd) after building the editor. Solo development builds only. This launcher issues a disposable loadout, skips settlement and keeps tuning separate from the regular Garage and Night Shift. For real progression use [Play.cmd](../Play.cmd).

Close the backpack to use shortcuts. **F8** hides the panel and releases number keys to normal weapon selection. **F7** switches to the existing HUD tuner. **F5** reloads a fresh raid in the same process, keeping live settings.

| While the panel is visible | Action |
| --- | --- |
| 0, 1, 2, 3 | Van, intercom, staff, loading |
| 4, 5, 6 | Security panel, payroll, upstairs |
| 7 | Return to van, reset guards and security, cancel drilling. Retain loot and the raid clock. |
| 8, 9 | Raise alarm, add a guard on visible warehouse floor if clear |
| Insert | Freeze or resume guard decisions. Security timers and physics continue. |
| Delete | Cancel drill and relock unclaimed payroll |
| End | Restore health, weapons, ammo and pick |
| Left Shift + 1, 2, 3 | Equip pistol, carbine or rifle |
| Up / Down, Left / Right | Select setting, adjust value |
| Enter, Home, Backspace | Save, reload, restore defaults in memory |

Edit `Saved/Dock04/NightShift.ini` while playing. The panel checks every half second. Keep all ten keys within the listed ranges. A rejected file leaves the active values intact. External edits replace unsaved panel changes. Save after resetting to persist defaults.

Patrol and Run affect guard travel. Sight and Hearing change detection range. Reaction scales recognition and initial shot delay, so lower is faster. Alarm controls time until lockdown, Delivery controls the receiving window and Drill controls safe duration. Change those before starting each timer. Camera adjusts exposure. Loot scales optional finds including carried finds, excluding the payroll. Changes stay local to the sandbox.

Run `Ranges/Test-NightDev.ps1` for an isolated input, restart and live config smoke test. It uses `NightShiftTest.ini` and writes a screenshot to `Saved/Screenshots/WindowsEditor/NightDev.png`.

For a quick comparison press Insert, 5, then F to drill. Resume guards to test the response. Use 7 to reset security or F5 for a completely fresh attempt. Check balance again on normal settings through the Garage.
