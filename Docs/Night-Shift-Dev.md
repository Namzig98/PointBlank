# Night Shift sandbox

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
