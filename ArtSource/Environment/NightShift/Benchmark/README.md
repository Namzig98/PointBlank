# NS-06 | Receiving and Security

Use NightShift.cmd in this checkout to see the benchmark. The goal is to pick out the security entrance before crossing the receiving floor and to distinguish searchable cases from fruit stock. Use -StockWarehouse for the NS-05 visual baseline, -StockTaskLights for the material and mesh pass without supplemental task lights, and -StockGuards for the stock guard.

## Source

Run Blender 5.2.2 in background with build_kit.py to rebuild FruitCo_Kit.blend and the twelve SM_PB FBX modules. Their object positions in the blend separate them for editing. The FBX files are written one by one at their own origin, in metric units with -Y forward and +Z up, applied scale, surface UVs and painted vertex colors. Each module is an original assembly with a base pivot. Lightmap UVs and auto collision are off for this dynamic-light presentation layer.

Run import_kit.py via the UE 5.9 Python commandlet with PythonScriptPlugin, EditorScriptingUtilities and the legacy FBX importer. Warehouse.ush is embedded in the master at import. The code selects world-space joints, ribs or weathering using the Finish parameter. M_PB_Freight takes its color from the mesh. The assets live in /Game/PointBlank/Environment/NightShift.

DockReceivingArt.inl instances the kit over existing Fruit Co. blocks. Preserve the original solid boxes, group addresses, panel and shutter transforms. All fitting components have collision and navigation disabled. Six case shells retain the room trim, number and name. The amber latches mark searchable containers. The scale, desk and sign have no interaction.

## Review

Use -NightPreview -ReceivingReview -UseFixedTimeStep -FPS=30 -DockProfile=NS01_Review_ followed by a unique suffix on the profile name in standalone Development. Use 1440 × 900 and disable motion blur. The five screenshots go to Saved/Screenshots/WindowsEditor with the NS06 prefix. The camera check uses the existing mission and freezes patrols. It moves the operator to Lockers only for the last inventory shot. Keep a copy of each run before repeating it.

The [offline library](../../../../Docs/Art/NS06/Tripo/Library.html) contains the 2D handoff. The Concepts folder contains original generated design proposals. Warehouse and Inventory are Blender references to current assets. The source for the inventory renders is ArtSource/RangeWeapons/ns06_props.py. Use one Upload.png per item. Recheck orientation, scale, pivot, topology and collision after any external reconstruction.

## Floor finish

Run import_floor.py through the UE Python commandlet with rendering enabled to build M_PB_FruitFloor from Floor.ush. It is independent of import_kit.py. The base finish follows all Tile groups. The plan coordinates in centimetres place traffic paint at the ground floor dock, the sealed tile inside Security and the mat at the desk. Keep these coordinates aligned with DockFruitCo.inl when the layout changes. The grate uses the same material with Grate set to 1.

Add -FloorReview to the standalone receiving review above for four floor cameras. Repeat with -StockFloors to restore the former slab, drain finish and raised lane markings. Copy the NS06_Floor images between runs.
