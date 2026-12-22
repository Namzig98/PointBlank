# Fruit Co overhead kit

The Night Shift art build uses this kit by default. These are original models made for the project from the Roof-Truss and Fluorescent-Batten concept sheets. The reference folder is Docs/Art/NS06/Tripo/Concepts. The display layout in FruitCo_Overhead.blend keeps the eight objects apart for inspection.

## Module dimensions

| Stem | Placement |
| --- | --- |
| RoofPan | 600 by 400 cm, base at 902 cm, ribs facing down |
| WebTruss | 400 cm along local X, 131 cm tall, wraps the existing roof chords |
| Soffit | 200 by 170 cm, scaled along Y to span nine courses in Security and Lockers |
| Batten | 184 cm long with two tube guards and suspension points at X = +/-56 cm |
| FireMain | 400 cm run, pipe centre 31 cm above the sprinkler datum |
| Vent | 400 cm flanged duct with an underside grille |
| Feeder | 400 cm ladder tray carrying five cables |
| Riser | 400 cm vertical shutoff assembly, wall brackets facing local +Y |

## Rebuild and review

Run Blender 5.2 in background with build_overhead.py. The generator uses centimetre dimensions converted to metric meshes, applies bevels and triangulation, and exports each object separately at its origin with -Y forward and Z up. The objects have one UV layer, one vertex colour layer and one material slot. Reserve a blue value of one for emissive tubes.

Run import_overhead.py with the UE 5.9 Python commandlet, PythonScriptPlugin and EditorScriptingUtilities, rendering enabled and Interchange.FeatureFlags.Import.FBX set to 0. The importer builds M_PB_Service from Service.ush and checks the primary span of each SM_PB mesh in /Game/PointBlank/Environment/NightShift. No auto collision or lightmap UVs. All the new meshes are visual instances. The original structural blocks still drive navigation, player collision and traces.

DockOverhead.inl handles placement and lighting. Rectangular lights face down and do not cast dynamic shadows. DockNightLayout.inl keeps the yard and control cab on their original lights. The default setup includes the two task fixtures above Receiving and Security. Use -StockOverhead to compare against the previous installation while retaining the Fruit Co walls and floors.

For fixed cameras run standalone with -NightPreview -ReceivingReview -OverheadReview -UseFixedTimeStep -FPS=30 and a unique -DockProfile=NS01_Ceiling_ suffix. Copy the NS06_Roof captures from Saved/Screenshots/WindowsEditor before repeating. Omit -OverheadReview for the standard approach, checkpoint, desk, case and inventory views.
