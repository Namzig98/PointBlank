# Interface

Every Dock 04 screen is drawn by `ADock04HUD::DrawHUD` through `UDockRedlineWidget`. Start in [DockHUD.inl](../Plugins/PointBlankRange/Source/PointBlankRange/DockHUD.inl).

| File | Screen |
| --- | --- |
| DockRedline.inl | Colors, art list and shared parts (keycaps, meters, clock digits) |
| DockHudJob, Clock, Alarm, Prompt, Operator | Combat HUD, one file per part of the screen |
| DockPackHUD, DockEquipment | Bag and loot |
| DockGarageHUD, DockPlanning, DockGearSlots | Garage stations. Click areas live in `DockStationUI` in DockGarage.inl |
| DockResults | Payout |

## Rules

- Amber is money or something to do. Mint is safe or secured. Red is danger and nothing else.
- Rack teal panels, floor-line amber, van white and beacon red come from the [Style B concepts](Art-Direction.md).
- Sofia Sans Extra Condensed is for the clock, money and job titles. Barlow Condensed is for everything you read. Both use the SIL Open Font License. The licences sit beside the fonts.
- Write what happens in plain words. No slashes between labels, no capitals for body text.
- The shutter at the top of the screen is the alarm. It drops as lockdown gets closer. Do not reuse hazard stripes for ordinary panels.

"Your cut" repeats the settlement rule in `ADock04State::TickEscape`. Change both together. `ACoopOperator::Condition` copies health to teammates for display only.

## Rebuilding art

`python ArtSource/HUD/plan.py` redraws the floor plan and the three routes from `FruitCo::Blocks`. Run it after a layout change and check the room labels in DockPlanning.inl. `python ArtSource/HUD/parts.py` redraws the icons, pegboard and stripes. Both need Pillow.
