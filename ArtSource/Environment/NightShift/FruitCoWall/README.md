# Fruit Co wall scale study

The Receiving south wall uses a 550 cm span, 20 cm depth and 375 cm height. Its floor pivot is at (-2425, 500, 0) cm with unit scale. The adjacent 140 cm wide opening runs from X = -2150 to -2010 with 230 cm headroom. The Tripo model has different proportions, so the study fits each axis separately. Depth includes the bolts and rails. The main brick surface sits a few centimetres inside the collision box.

## Rebuild

1. Run Blender 5.2 in background with `--python-exit-code 1 --python fit_wall.py -- <original FruitCoWall_01.glb>` from this directory. This specific Tripo file has one primitive. Its invalid three-component tangent field is omitted from the transfer and Unreal generates tangents. The source images stay embedded.
2. Run the Unreal 5.9 Python commandlet with `-run=pythonscript -script=<absolute path to import_wall.py> -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities -unattended -AllowCommandletRendering -RenderOffscreen`. Add `-VerifyWall` to check the saved mesh and box without importing.
3. Use the standalone editor Night Shift preview with `-StockWarehouse -FruitWallPreview`. This isolates the panel from the existing art overlay. The original block still handles collision and navigation. Add `-FlipWall` to turn the panel 180 degrees.
4. For matched cameras add `-ReceivingReview -WallScaleCheck -DockProfile=NS01_WallStudy -UseFixedTimeStep -FPS=30 -NoAsyncShaderCompile -NoTextureStreaming`. Omit `-FruitWallPreview` to capture the blockout. Copy NS06_Wall images out of Saved/Screenshots/WindowsEditor between runs.

## Warehouse installation

Night Shift loads the approved mesh by default. The original ScaleReview/FruitCoWall asset path is explicitly included in the cook. DockFruitWalls.inl instances whole 550 cm panels and adds painted steel end sections. A single component holds the panels, with the original solids retained for collision. Use -StockPartitions to compare against the older dressed warehouse, or -StockWarehouse for the blockout. The standalone study above still isolates a single bay. The import script creates a project material with Nanite and instancing enabled. No manual reduction, LOD authoring or texture downsizing was done.
