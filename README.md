# PointBlank

Unreal Engine 5.9 combat prototype for testing how procedural hit reactions, motion capture, ragdoll physics and squad decisions work together. This checkpoint includes the two C++ plugins, the processed motion tracks and nine playable test ranges.

![Running trip sequence](Docs/Running-Trip.png)

## Run on Windows

1. Install Unreal Engine 5.9 with Templates and Feature Packs and the Visual Studio C++ toolchain for Unreal.
2. Clone the repository. If the engine is outside the usual Epic Games folders under Program Files or your user profile, set UE_ROOT to the UE_5.9 directory.
3. Close Unreal Editor before building. From the repository root, run the following in PowerShell.

~~~powershell
.\Setup.ps1
.\Ranges\08-Squad.cmd
~~~

Setup restores the 146 stock assets listed in TemplateAssets.txt from your installation, leaves existing assets alone and builds PointBlankEditor. Run Setup.ps1 again after C++ changes. The project runs in standalone game mode through Unreal Editor.

## First-person movement

Use WASD relative to the camera. Q and E also strafe. Hold Left Shift to jog forward. Right mouse zoom takes priority and steadies the weapon. G toggles target armor. R reloads after firing. V previews the reload even with a full magazine. F5 clears momentum, cancels reloads, refills all slots and resets the targets in place. The log records the reset duration in milliseconds. Use -RangeCheck -QuickResetCheck to exercise V and F5 six times.

Try Range 07. Walk up to the low barrier, hold forward and add a strafe, then switch sides. Release the keys to feel the short braking step. Try the same sequence while zoomed.

The flat-floor range pawn uses a swept capsule and world-space velocity. [RangeMovement.h](Plugins/PointBlankRange/Source/PointBlankRange/RangeMovement.h) sets movement speeds, acceleration, braking and the camera and weapon offsets. [RangeMovement.cpp](Plugins/PointBlankRange/Source/PointBlankRange/RangeMovement.cpp) handles wall contact and the scripted movement check. There is no jump, terrain traversal or network prediction in this pass.

To check timing and wall contact, run the following from the project directory after building. Repeat with 30 and 120 fps and inspect Saved/Logs/PointBlank.log for Movement samples and failed ensures.

~~~powershell
.\Play.cmd -RangeCheck -MovementCheck -benchmark -fps=60
~~~

## First-person weapon skins

1 selects the pistol, 2 the compact and 3 the wood-finished rifle. Hold right mouse to aim down the sights. R reloads a partial or empty magazine with unlimited reserve. Switching slots cancels a reload and preserves the current round count. [Preview-Weapons.cmd](Previews/Preview-Weapons.cmd) runs all three in sequence. See [source and license](ArtSource/RangeWeapons/README.md).

### Arm and hand animation

[PlayerHands.cpp](Plugins/PointBlankRange/Source/PointBlankRange/PlayerHands.cpp) poses the local mannequin against the final weapon transform, including recoil. The right hand keeps its firing grip while the left hand transfers from the support position to the magazine. The pistol and wood rifle load from below. The compact uses a top grip. The old and new magazines share a mesh that is reused below the camera.

[WeaponView.cpp](Plugins/PointBlankRange/Source/PointBlankRange/WeaponView.cpp) controls the aim spring, weapon-specific grip transitions and magazine timing. To exercise an interrupted aim raise and log grip checks, run the following in PowerShell after building.

~~~powershell
.\Play.cmd -RangeCheck -WeaponCheck -HandsCheck -benchmark -fps=60
~~~

[HandFits.h](Plugins/PointBlankRange/Source/PointBlankRange/HandFits.h) stores weapon-specific grip frames and joint angles. If a mesh changes, check each of its three poses in the preview. The test flags wrist bends above 45 degrees and checks the middle knuckle against its target on each frame, checks that the sights settle, attempts to fire during the reload and verifies the magazine returns to its seated position. Finger clipping still needs visual review.

## Test ranges

Choose a launcher in [Ranges](Ranges). Use F5 to reset the targets.

| Range | What to try |
| --- | --- |
| 01 Momentum | Watch how the body absorbs repeated impacts. |
| 02 Crossing run | Compare a hit on a planted leg with one on the swinging leg. |
| 03 Limbs | Change caliber and check grip, hand switching and loss of mobility. |
| 04 Landing | Watch the transition into physics and ground contact. |
| 05 Supported rise | Compare a successful brace with a failed recovery. |
| 06 Crawl | Watch elbow plants and leg drag during prone turns. |
| 07 Solo cover | Keep pressure on a firing position, then pause. |
| 08 Squad | Look for covering fire, relief and flanking. |
| 09 Critical hits | Compare the timing of different collapse reactions. |

![Firing, shelter and return fire](Docs/Cover-Response.png)

[Previews](Previews) contains scripted runs that exit automatically. Start with Preview-Survival.cmd for the solo cover sequence. See [animation checks](Docs/Animation-Checks.md) for measurements, screenshots and test limitations.

## Code

- [GroundedCombat](Plugins/GroundedCombat) provides recoil, caliber profiles, hit reactions and automation tests.
- [PointBlankRange](Plugins/PointBlankRange/Source/PointBlankRange) drives the range, movement, injury states, pose evaluation, cover selection and squad behavior. CaptureTracks.h contains sampled motion data. Raw recordings are excluded.

This checkpoint targets the local mannequin ranges. Multiplayer behavior, other skeletons and uneven terrain still require testing.
