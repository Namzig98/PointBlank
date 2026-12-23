# Slice rendering

The Garage, Tutorial and Night Shift are built from code. SceneFinish.cpp sets the shared sky, fog and film response. Dock04.cpp selects surface families and authored light locations. The original meshes, hit volumes, acoustic tags and encounter rules remain the source of gameplay. Use `-StockRendering` for a comparison with the earlier materials, lights and post process on the same build. It keeps the Windows graphics settings and the existing first-frame Garage exposure aid.

Windows uses movable lights, cascaded directional shadows, local shadow maps and short world-space contact shadows. The [Windows review](../../Docs/VS-01.md#windows-shadows) records two virtual shadow map passes that faulted during travel. Before changing the Windows override, repeat the return from Tutorial and both trips to the warehouse with the same hardware and graphics settings.

## Sources

- The two lighting environments are the DaylightAmbientCubemap and SunsetAmbientCubemap from the installed Unreal Engine 5.9 Sky templates. They are used in-engine. See the cook entry in DefaultGame.ini. They are Epic engine content.
- build_fields.py creates six original seamless normal and mask pairs. The largest tile is 1,024 square. The rest are 512 square. The normal maps are imported as linear normals. In the linear mask maps red carries value, green varies roughness and blue records local wear.
- import_surfaces.py builds M_PB_Surface for static geometry, M_PB_Hardware for moving parts and eleven derivatives of the existing art graphs. Derivatives preserve vertex and procedural color, floor paint, signs and the Operator A color bake. The face has generic fine surface variation. No normal bake from the proxy source is used. The existing Gangman and masonry maps remain intact.
- Projection uses world centimetres for static geometry, the mesh coordinate system for moving hard surfaces and the original UVs for the glove and head. The shader uses the surface gradient of the projected coordinates to avoid stretching when the same cube is scaled into a wall or floor. Dedicated effects, screen UI and text keep their own materials.

## Rebuild from source

Use the generated Unreal packages in `/Game/PointBlank/Rendering` for a normal build. To generate them from scratch, work in an isolated art checkout with that output directory empty and the original materials available. The scripts do not regenerate other artists' meshes. The importer skips completed materials and stops at an unknown output name. The intermediate images go to Saved/Art/Surfaces. Keep the current working packages until the replacement has passed a matched playtest.

~~~powershell
python ArtSource/Rendering/build_fields.py
$editor = "$HOME/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe"
$project = (Resolve-Path PointBlank.uproject).Path
$script = (Resolve-Path ArtSource/Rendering/import_surfaces.py).Path
& $editor $project -run=pythonscript "-script=$script" "-EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities" -DisablePlugins=AndroidFileServer -AllowCommandletRendering -RenderOffscreen -unattended -NoP4
~~~

The field generator uses NumPy, SciPy and Pillow. The UE commandlet uses the installed Python and editor scripting plugins. Check the log for `PB Surface complete` and shader errors. Changes to a parent graph need a new derivation and matched review.

## Playable comparison

Run the same staged `Ranges/Test-NightShift.ps1 -Session -FullHD -GuardSeed 9980 -WindowsGame <exe>` twice, once with `-StockRendering`. Use separate `-LiveRaid -Realtime -NoCaptures -Audio` passes for timing. Add `-DefaultRHI` to test normal hardware settings. Keep the same flags on both sides. `python Tools/Measure-SliceRender.py <stock-id> <updated-id>` reads the two local logs and any staged frames. Inspect the frames at original size. The luminance readings include foreground objects and some prompts. A measured value alone does not judge the look.

[Moving highlights](https://gamedevsuperpowers.com/lessons/surface-finish/) inform the check for changes in a surface as the player turns. Follow [Unreal's material guidance](https://dev.epicgames.com/documentation/en-us/unreal-engine/physically-based-materials-in-unreal-engine) for coatings and bare metal and the [Lumen performance guide](https://dev.epicgames.com/documentation/en-us/unreal-engine/lumen-performance-guide-for-unreal-engine) when comparing reflection costs. Inspect the shadow under the van, the front sight against both entrances, the lighting on the upper rail, the red curtain beams, and the guard silhouette against the stacks.
