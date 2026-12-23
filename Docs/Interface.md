# Interface

Every Dock 04 screen is drawn by `ADock04HUD::DrawHUD` through `UDockRedlineWidget`. Start in [DockHUD.inl](../Plugins/PointBlankRange/Source/PointBlankRange/DockHUD.inl).

| File | Screen |
| --- | --- |
| DockRedline.inl | Shared drawing helpers for keys, slash meters, titles and clock digits |
| DockRedlineWidget.cpp and DockArrival.cpp | The game instance prepares the art and fonts before release. The widget uses Slate layout scaling for legible text. |
| DockHudJob, Clock, Alarm, Prompt, Operator | Combat HUD, one file per part of the screen |
| DockPackHUD, DockEquipment | Bag and loot |
| DockGarageHUD, DockPlanning, DockGearSlots | Garage stations. Click areas live in `DockStationUI` in DockGarage.inl |
| DockResults | Payout |

## Rules

- Nothing on screen is a box. Everything is lettering, a cut from the logo slash, or a real object: the map, the kit roll, the duffel, the lockbox, the receipt.
- The slash does the work a panel or a bar used to do. `Slashes()` is the only meter, one cut for each thing you can lose. `Lockup()` builds a title the way the logo is built. The torn edge splits a menu from the scene behind it.
- `Dim()` puts a soft shade behind a group of readouts. Draw it once, before the text. If you can see its edge it is too small.
- Cream, rift orange and coal are the logo's colors. Orange is danger in the field and the current choice in a menu. Gold is money. Mint is safe.
- The rift at the top of the screen is the alarm. It tears wider as lockdown gets closer. Do not use it for anything else.
- RiftHeadline is for titles, the clock, money and counts. Barlow Condensed is for everything you read. Light text gets an outline and a hard shadow by itself. Dark text is treated as ink on paper and gets neither.
- Write what happens in plain words. No slashes between labels, no capitals for body text.
- Check new work over a bright yard and a dark room, at 720p and on an ultrawide.

"Your cut" mirrors `ADock04State::TickEscape`. Share extras across the registered crew at settlement. A dead operator gets half the base share and no bonuses if the crew succeeds. The Tutorial pays on first boarding only. `ACoopOperator::Condition` copies health to teammates for display only. The revive prompt and the host use `FindReviveTarget` to pick the nearest visible teammate within reach whose time has not run out. Keep the HUD and the interaction in sync when changing any checks.

Launch with [Garage.cmd](../Garage.cmd) for a full session or [NightShift.cmd](../NightShift.cmd) for a solo preview. In the Garage, everyone readies up. Only the host can launch the job. At extraction, **E** stows extras inside the boarding area. Payroll needs a clear approach within 2.25 m of the rear doors. Compare both sides in the [Windows tests](UI-02-Verification.md#staging-and-co-op).

## Rebuilding art

All of these are in `ArtSource/HUD`. props.py and plan.py need Pillow, NumPy and OpenCV. parts.py needs Pillow.

| Script | Makes |
| --- | --- |
| lean.py | RiftHeadline.ttf, which is Anton leaned 7 degrees to match the logo. Needs fontTools. Renamed because the SIL Open Font License asks for it |
| props.py | The logo, slash, rift, torn edge, keys, duffels, lockbox, kit roll, receipts and stamp. The slash is traced from logo.png |
| plan.py | The folded map and the three marker routes, from `FruitCo::Blocks`. Run it after a layout change and check the room names inside it |
| parts.py | The small white icons |

Barlow Condensed, Anton and Caveat Brush all use the SIL Open Font License. Each licence sits beside its font.
