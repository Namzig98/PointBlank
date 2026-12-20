# First-person lower body

The idle and walk use the leg motion in ShotgunAnims/ShotgunAimIdle.fbx and ShotgunAnims/ShotgunAimWalk.fbx. The sprint uses DefaultAnims/Sprint.fbx. All three come from [ZenXChaos/ThirdPersonShooter-AnimationSets](https://github.com/ZenXChaos/ThirdPersonShooter-AnimationSets) under the [Unlicense](UNLICENSE.md). The source archive targets Unity Humanoid. No character mesh, upper-body motion or weapon was imported. The two shuffles are original cycles in PlayerGaitBake.cpp. The third-party license covers the source motions only. Manny and the UE template files remain Epic assets.

| Source | SHA-256 of the extracted FBX |
| --- | --- |
| ShotgunAimIdle | D2B16185102B5E40459643D0B4910BC9E9FCA9EF0E3F7281E53FA8F06EB58370 |
| ShotgunAimWalk | EB396B80A0084190C14AF36452E0D3B8AC91134D5107A3C0896514455CD5EFC7 |
| Sprint | EEEC87165F93D0CEAC2820AA3BED0459B1999E53D6ED148D64E057DD4D532000 |

## Rebuilding the assets

The eleven sequences in Content/FirstPerson are ready to play. Only rebake to change the motion.

1. Compile sample.cpp with the Autodesk FBX SDK bundled with UE 5.9. For MSVC use /EHsc /MD /DFBXSDK_SHARED, the SDK include directory and lib/vs2017/x64/release/libfbxsdk.lib. Put the engine Binaries/Win64 directory on the process PATH for libfbxsdk.dll.
2. Create Saved/GaitWork and Saved/GaitReview. Run sample.exe once per FBX and redirect stdout as plain ASCII to Saved/GaitWork/ShotgunAimIdle.txt, ShotgunAimWalk.txt and Sprint.txt respectively. Each 30 Hz row contains the frame and nine Z-up marker positions in cm.
3. Build PointBlankEditor. Launch the project with -game -BakePlayerGait -NoLiveCoding. The editor-only baker removes forward travel, aligns left swing and fits the source ankle and knee markers to Manny. It writes seven local tracks per sequence under Saved/GaitReview and skips existing outputs. Review the exports before copying them into Content/FirstPerson.
4. Launch with -game -RangeCheck -PlayerBodyCheck -benchmark -fps=60 -RenderOffscreen. The check exercises Range 07 with the rifle, checks leg lengths and separation, and captures Gait images in Saved/Screenshots/WindowsEditor. Run -PostureCheck instead of -PlayerBodyCheck for stance transitions and crawl.

## Motion and validation

PlayerGait.h records the intended displacement over two steps and each shoe's support fraction. PlayerGaitBake.cpp shapes the swing from source markers, fits the knee and ankle to Manny and bakes a constant-speed support segment for each foot. Contact centers are at 25% and 75% of the cycle. The body uses the distance the capsule moved, independent of the view and weapon sway. At 430 cm/s the 220 cm sprint cycle takes about 0.51 seconds. The lateral shuffle travels 118 cm per cycle. These are in-place animations for a flat floor.

Straight backpedaling reverses the walk. The diagonal clips use the same source markers with direction-specific foot paths. Missing diagonals fall back to cardinal blends. A missing sprint falls back to walking, missing lateral or walk clips fade to idle, and an unavailable idle or invalid pose container uses a fixed stance.

Add -GaitReview to the player body check for long left and right passes, rapid reversals and a sprint along the hall. The check logs world positions of the ankle and ball bones from the current pose and captures StrideView frames. Run `python ArtSource/PlayerGait/measure.py Saved/Logs/PointBlank.log` before starting another session. The drift column measures total planar distance divided by time for both ball markers within 2 cm of their neutral floor height. Each shoe contributes independently. This includes touchdown and lift-off, and does not measure contact at the boot mesh or heel.
