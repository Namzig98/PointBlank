# PB-04 · Dock 04 calibration crate

Original geometry and materials authored for PointBlank in Blender 5.2.2 LTS. All markings are geometric, including the illustrative barcode. No third-party assets or external textures. The single mesh has loose parts for local editing. Select a part with L in Edit Mode.

## Export

- Metric scene, 1 Blender unit = 1 metre. Bottom-centre pivot at the world origin. X and Y span ±50 cm, Z spans 0 to 100 cm. Stack or snap on a 100 cm grid.
- FBX 7.4 binary, selected mesh only, scale 1, Apply Unit enabled, FBX Units Scale, −Y forward, Z up, apply mesh modifiers, face smoothing, triangulation, no animation.
- UV0 uses overlapping planar projections for tiling surfaces. For baked light, unwrap a separate non-overlapping UV1 and validate padding first.

## Materials

Use the following slot order. Base colours are linear RGB. Reuse equivalent project materials and disable automatic material and texture imports.

| Slot | Name | RGB | Metallic | Roughness |
| --- | --- | --- | --- | --- |
| 0 | M_PB_Ochre | .490 .272 .109 | 0 | .72 |
| 1 | M_PB_Petrol | .033 .144 .152 | .25 | .46 |
| 2 | M_PB_Iron | .043 .057 .064 | .68 | .46 |
| 3 | M_PB_Zinc | .520 .503 .416 | .58 | .46 |

## Verification and handoff

Factory-startup Blender FBX reimport at scale 1 yielded one mesh, 6,296 triangles, 210 outward closed shells, zero non-manifold edges, positive UV area on all triangles and the four slots above. Dimensions were 1 × 1 × 1 m with unit scale, zero translation and floor at Z = 0. The neutral review render includes a separate metre stick in 10 cm increments.

PB-05 imported and reimported `/Game/PointBlank/Environment/Dock04/SM_PB_Crate_01` with scene-unit conversion enabled and import scale 1. The import checks bounds, slot order and a single 100 cm collision box centred at Z = 50 cm. Runtime review uses temporary colour overrides for the four slots. Final surface materials and baked UV1 are pending.

To repeat, use UnrealEditor-Cmd with the absolute project path and `-run=pythonscript -script=<absolute path to import_crate.py> -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities -ini:Engine:[SystemSettings]:Interchange.FeatureFlags.Import.FBX=False -nullrhi -unattended`. This replaces only the calibration asset. Use the [Dock 04 review flags](../../../Docs/Dock04.md#unreal-checks) to check floor alignment, visibility traces and the pawn capsule.
