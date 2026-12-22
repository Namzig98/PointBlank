# Dock 04 receiving portal

Original PointBlank source. The center of the threshold is the origin. Place at the layout origin with identity rotation and unit scale. The facade faces +X. It projects 18 to 98 cm into the warehouse, reaches 456.315 cm either side and 820 cm high. The opening stays clear for 700 × 460 cm. Keep the existing structural collision, lamps, lettering and shutters. Disable collision and navigation on this decorative mesh. The switch is a painted detail.

The mesh has 19,016 triangles. Assign tinted materials by slot name in Unreal. Blender includes preview materials.

| Slot | sRGB |
| --- | --- |
| M_PB_Teal | 25646A |
| M_PB_Shade | 152A31 |
| M_PB_Ochre | E49D38 |
| M_PB_Wheat | F1D8A1 |
| M_PB_Steel | 789093 |
| M_PB_Oxide | 914630 |

Run Blender 5.2 in background with --python-exit-code 1 -P build_bay.py to regenerate both source scene and FBX. This replaces any manual edits to those files. The oblique preview goes to Saved/BayReview.png. The geometry uses projected, overlapping UVs for solid colors and dynamic lighting. A unique unwrap is needed for baked lightmaps. No authored LODs.

Use UnrealEditor-Cmd with the project and these flags from the project root to import or reimport the mesh. The script checks the bounds and slots before saving.

~~~
-run=pythonscript -script=ArtSource/Environment/Dock04/Bay/import_bay.py -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities -ini:Engine:[SystemSettings]:Interchange.FeatureFlags.Import.FBX=False -nullrhi -unattended -nosound
~~~
