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

## Test ranges

Choose a launcher in [Ranges](Ranges). Use R to reset the targets.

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
