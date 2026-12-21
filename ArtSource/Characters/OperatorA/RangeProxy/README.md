# Operator A inspection proxy

Range 07 uses this provisional head in the local **K** character view. Drag with the middle mouse button to orbit. **J** switches to the raw first-person rig. Returning to first person hides the entire proxy.

The input is the artist's `OperatorA.fbx` object `Low` and the 2048 × 2048 sRGB `ColorBake.png` from the same source folder. Keep the high-poly scene and editable proxy in the original `OperatorA.blend`. Only the color bake is connected. The fitted asset has no face, eye or jaw controls.

| Input | SHA-256 |
| --- | --- |
| OperatorA.fbx | B5633DF83F554EDEA85F6A472D8DF3D884102D9EEC48A3EE29A95B7E4EEACF7B |
| ColorBake.png | 51BDD1DFD074212F122C80F37F449C1E2385AABE076CE880797485C27251956C |

## Refitting

1. From the project root create `Saved/OpHead`. Copy the approved color bake there as `T_PB_OperatorA_Color.png`.
2. Run Blender 5.2 in background with `--factory-startup -P ArtSource/Characters/OperatorA/RangeProxy/fit.py -- <source-fbx> <absolute-output-folder>`. The output folder is the same `Saved/OpHead`. The script works in centimetres with Z up. It creates a separate skeleton and skin weights for the collar, two neck joints and head. No Manny geometry is exported with the proxy.
3. Run the UE 5.9 Python commandlet on `import_head.py` with `-EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities -AllowCommandletRendering -RenderOffscreen -ini:Engine:[SystemSettings]:Interchange.FeatureFlags.Import.FBX=False`. It replaces the proxy and color texture in `/Game/PointBlank/Characters/OperatorA` and reuses the dedicated material and skeleton.
4. Build PointBlankEditor and run `-game -RangeBay=7 -RangeCheck -CharacterViewCheck -HeadFitCheck -benchmark -fps=60`. Inspect `OperatorA{slot}_{time}.png` under Saved/Screenshots/WindowsEditor. Slots 0, 1 and 2 are the pistol, carbine and rifle. Times are hundredths of a second into each pass.

The proxy reads pose changes relative to Manny's reference transforms. The original head is collapsed after pose evaluation when the proxy is available. The stock skeleton, weapon rig and target meshes stay independent.

## Co-op

All four operators use the same appearance. Each machine fits the head to the local evaluation of the co-op pistol clips, crouch and aim. This uses the existing movement and weapon replication without sending head transforms. The world body and head share owner visibility. Look at another player to see their face. **Tab** looks through a teammate's eyes and **Home** returns to your own.

Use `Ranges/07-Coop-Studio.cmd` for the four-player drill. For a repeatable two-player visual check, run the Range 07 listen server and one joining client with `-CoopHeadCheck` on both, with rendering enabled. The check drives the host through movement, turns, vertical aim, crouch and reload, then changes both view targets and returns. Inspect `CrewHeadHost*.png` and `CrewHeadClient*.png` in the screenshot directory. Both test processes exit at completion.
