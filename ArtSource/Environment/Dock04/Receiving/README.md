# Receiving gallery

PB03 original PointBlank geometry extending the inside faces beside SM_PB_Bay_01. Place SM_PB_Receiving at the layout origin with identity transform, no collision, no navigation and the same six material overrides as the portal. The warehouse wall, signage, door collision and lamps stay in the existing layout. The gauges and fans are static.

The FBX uses metres, applied transforms, -Y forward, Z up and unit conversion. Unreal 5.9 import and repeat import at scale 1 verified bounds in centimetres from (15, -1410, 0) to (80.5, 1422.5, 710). Mesh contains 36,324 triangles. Blender checks manifold edges and tangents. The service opening between Y 1020 and 1380 stays clear for the existing 270 cm height. The 458 cm setback on each side keeps both wings off the main portal. Overlapping projected UVs are for tint materials and dynamic lighting. No baked lightmap unwrap or authored LODs.

Run Blender 5.2 in background with --python-exit-code 1 -P build_receiving.py to rebuild the scene and FBX and render Saved/ReceivingReview.png. Regeneration replaces manual edits. Use UnrealEditor-Cmd against the project with these arguments to import the generated FBX.

~~~
-run=pythonscript -script=ArtSource/Environment/Dock04/Receiving/import_receiving.py -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities -DisablePlugins=AndroidFileServer -ini:Engine:[SystemSettings]:Interchange.FeatureFlags.Import.FBX=False -nullrhi -unattended -nosound
~~~

Review both wings from (490, 750, 154) and (490, -800, 154), yaw 180, pitch 20. Compare day, emergency and alternate lighting. Check the two door openings, labels, shoulder clipping against trim and service navigation.
