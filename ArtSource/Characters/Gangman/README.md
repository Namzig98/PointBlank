# Gangman · NS-03

## Character

The director supplied Tripo Gangman.glb, SHA-256 9DD8911D9DFBC896CBC74C7927515C023080C17CE9B759E204C950C9AF53DFB2. Keep the download and the 59,696-triangle first pass untouched. The production source here is SK_PB_Gangman.blend (Blender 5.2.2). It includes all three 4096 × 4096 maps. Toggle overlays to inspect the rig.

The close mesh uses the original UVs with local repairs, joint cuts and a resculpted brow, cheek ridge, nose and jaw. Preserve the vertex colors for facial shading on export. The source has 56,634 vertices and 113,264 triangles after tessellation, with up to four influences per vertex. The importer builds two distance meshes at 28,314 and 14,156 triangles. The visible mesh selects detail independently of the animation driver.

NS-06 adds 21 modeled gold links weighted to the upper chest using the existing material and skeleton. The necklace is fixed to the uniform for movement.

The hands use overlapping closed palm and digit surfaces with a separate skin material. Each finger has three weighted joints. Wrist cuffs, holster, vest and watch remain part of the body. No face controls.

## Unreal

The color map includes the shaped hairline, eyes, brows, moustache and cloth shading. Keep the UVs aligned with the sculpted eyelids and garment folds. Unreal uses BC7 for base color and scales tangent normal X and Y to 46 percent before normalization to subdue surface noise. Review the result under game lighting. Close any preview using these packages before reimporting.

The rig uses the local project's SKM_Manny_Simple reference exported from Unreal, with 88 Blender bones and an FBX root. For FBX export use a copy of the scene, scale mesh and armature data by 100 and set the unit scale to 0.01. Export the selected root armature and mesh only, Y forward and Z up, face smoothing, no leaf bones or animation. Check for 183.8 cm full height in Unreal. The import script targets its own skeleton and materials. It regenerates the material graphs. Green and blue on RM supply roughness and metallic. The normal texture has its green channel flipped in Unreal.

From the project root, with UE_ROOT pointing at UE 5.9, reimport with PowerShell if the FBX changes.

~~~powershell
& "$env:UE_ROOT/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$PWD/PointBlank.uproject" -run=pythonscript "-script=$PWD/ArtSource/Characters/Gangman/import_guard.py" "-EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities" -unattended -nosound -AllowCommandletRendering -RenderOffscreen -NoLiveCoding "-ini:Engine:[SystemSettings]:Interchange.FeatureFlags.Import.FBX=False"
~~~

ADockGuard drives the skin locally using the stock mesh as pose leader. The visible component has collision disabled so bullet traces, injuries, grip transfers and physics stay on the original driver. The existing movement clips and pistol pose play in Unreal. The FBX is a bind mesh. Use -StockGuards for the original appearance. The nine practice ranges use separate actors.

## Review

Launch NightShift.cmd for normal play. For a disposable development review, use the following from the project root. Repeat with -StockGuards. The check temporarily disables operator tick, follows post 0, places the player in sight, captures patrol, combat and grip, then checks a head hit and exits. Use a different profile on each run.

~~~powershell
$profile = "NS01_Gangman_" + [guid]::NewGuid().ToString('N')
& "$env:UE_ROOT/Engine/Binaries/Win64/UnrealEditor.exe" "$PWD/PointBlank.uproject" "/Engine/Maps/Entry?game=/Script/PointBlankRange.Dock04Mode?Garage" -game -NightPreview -GangmanCheck "-DockProfile=$profile" -NoLiveCoding -NoRayTracing -RenderOffscreen -windowed -ResX=1280 -ResY=800 -nosound -unattended -ExecCmds="t.MaxFPS 30"
~~~

The captures are in Saved/Screenshots/WindowsEditor. AI decisions and shot timing vary. Review the silhouette, hands, muzzle and contact with the ground. This is a scripted check, separate from director acceptance and a multiplayer playthrough.
