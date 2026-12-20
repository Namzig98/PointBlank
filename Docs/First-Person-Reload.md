# First-person reload setup

[Range 07 pistol](../Previews/Range07-Pistol.cmd) equips the pistol at startup. Press **V** to preview or fire and press **R**. The supplied [AS_FP_Pistol](../Content/FirstPerson/AS_FP_Pistol.uasset) has 157 keys at 100 Hz over 1.56 seconds. It was authored in camera space using the range hand solver with dedicated approach, finger, elbow, release and recovery curves. At playback the clavicles follow the difference between the authored weapon path and the live gun transform, including motion when exiting ADS.

To regenerate a candidate in an editor build, launch with `-game -RangeCheck -WeaponCheck -RangeBay=7 -BakeFPPistol "-ini:Game:[PointBlank.FirstPersonReload]:Pistol=None"` and a fresh `-UserDir`. The baker writes `Saved/AS_FP_Pistol.uasset` under that directory and refuses to overwrite an existing file. Review the candidate before replacing any edited asset.

The range uses a poseable mesh. Bake Control Rig or DCC animation to a non-additive Unreal Animation Sequence on the exact skeleton used by `SKM_Manny_Simple`. The bridge reads the sequence at runtime. It does not run a Control Rig, Anim Blueprint, montage, notify track or independent playback clock.

## Author in the player camera

1. Recreate the view rig in Sequencer. Use the camera as the parent of both the weapon and Manny. Manny's relative location is **(-23, 0, -164) cm** with **-90° yaw** and unit scale. The hip view uses an 84° field of view. Match the current weapon's grip and the procedural 0.87 hand scale, including fingers.
2. Keep the spine and all ancestors of the clavicles in reference pose. Bake both `clavicle_l` and `clavicle_r` branches through the fingertips, including necessary twist, translation and scale keys. Preview the baked sequence with Manny's runtime translation retargeting. Bake IK results onto deform bones. Other branches and root motion are ignored.
3. Use [PoseWeapon](../Plugins/PointBlankRange/Source/PointBlankRange/WeaponView.cpp) for the weapon, magazine and slide paths. The magazine is relative to the gun. These objects stay under code control. Match both hands to them in camera view. Do not bake a second weapon motion into the arms component.
4. Match the procedural hip grip at both ends. The bridge uses smoothstep from 0 to 12% of the reload and back to procedural from 86 to 100%. Between these windows the sequence owns both arm branches. There's no automatic grip correction during this interval. Check hand contact while moving and when leaving ADS.

| Slot and config key | Runtime duration | Contact cues in normalized time |
| --- | --- | --- |
| 1 Pistol | 1.56 s | Latch 9.5–18%, pull 26.8–40.3%, final push 71.5–78.5%, slide 78.5–91.4% |
| 2 Compact | 1.98 s | Reach over the receiver, extract 21.5–39.5%, seat by 71.5% |
| 3 Rifle | 1.86 s | Start rocking at 24.6%, pull 26.8–40.3%, straighten by 71% |

All slots exchange magazines out of view at 45.8–47.7% and return the replacement from 53–71.5%. The sequence's whole length maps to the slot duration. Trim any extra lead-in and tail frames.

## Assign and check

The pistol key is already in `Config/DefaultGame.ini`. The compact and rifle paths below are placeholders. Use the object path from Copy Reference, without the class prefix or surrounding quotes.

```ini
[PointBlank.FirstPersonReload]
Pistol=/Game/FirstPerson/AS_FP_Pistol.AS_FP_Pistol
Compact=/Game/FirstPerson/AS_FP_Compact.AS_FP_Compact
Rifle=/Game/FirstPerson/AS_FP_Rifle.AS_FP_Rifle
```

Restart the game to read the settings. Omit a key or set it to `None` to keep that slot procedural. Invalid paths, mismatched skeletons, additive clips and sequences shorter than two sampled keys fall back with a warning. A matching skeleton alone cannot establish that the clip fits the first-person rig. For packaged builds include these config-only assets in the cook.

With `-game -RangeCheck -WeaponCheck -RangeBay=7 -HandsCheck -GripTrace`, look for `First-person reload` and `Reload sample` in the log. `GripTrace` describes the procedural solver. `PistolTrace` measures the final blended finger chains in weapon space in editor builds. Add `-MovingReloadCheck` to start the reload from ADS with a simulated movement offset. Inspect both blend windows and magazine contact in the player camera.
