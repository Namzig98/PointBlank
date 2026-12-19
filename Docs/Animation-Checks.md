# PointBlank animation and cover checks

Run [the automatic demonstration](../Previews/Preview-Survival.cmd) for a 19-second Range 07 sequence. It drives the perception events and an upper-arm hit directly. It takes three screenshots and exits. Use [solo cover](../Ranges/07-Solo-Cover.cmd) to try real shots or [squad](../Ranges/08-Squad.cmd) to watch teammates coordinate.

## Cover under pressure

![First shot, shelter and return fire](Cover-Response.png)

The target checks more of its silhouette when comparing places to rest. Repeated near misses can interrupt a burst. The target remembers the dangerous opening, looks for another angle and can resume firing once the pressure falls. The memory expires so a target with one usable opening can eventually try it again. Injuries and pressure also reduce the likelihood of volunteering for a flank.

In a 60 fps run the first shot came at 4.12 s. At 5.83 s all nine sampled body points were occluded, and the next shot came from the other side at 10.07 s. After the scripted arm hit the target moved toward shelter at 0.45 s and was back behind cover at 0.97 s. Timings vary. A blocked point does not prove every part of the mesh is hidden.

## Running trip

![Stumble, handoff and tumble](Running-Trip.png)

[Running preview](../Previews/Preview-Stride.cmd) | [Frame distances](Running-Trip.csv)

The mesh keeps its reference frame during release. The pelvis follows its measured velocity and gravity while the upper body continues its outgoing rotation. The limbs transition to simulation at different rates. Immediate collapses can inherit recent limb movement without waiting for an authored fall.

The table shows the largest distance between consecutive samples during the first five physics frames of the second stride case. The mannequin was moving at 300 cm/s at impact. The values come from finalized world-space bone positions at 60 fps. They measure motion, including intentional travel, and are specific to this trial.

| Marker | Original | Updated |
| --- | ---: | ---: |
| Pelvis | 6.0 cm | 3.2 cm |
| Chest | 14.8 cm | 3.7 cm |
| Head | 32.2 cm | 6.0 cm |
| Left hand | 38.8 cm | 5.6 cm |

## Additional checks

- [Supported rise](../Previews/Preview-Support.cmd) showed a successful recovery after 2.22 seconds of support. The heavier hit, removal of the rail and a follow-up hit interrupted recovery.
- [Knee drop](../Previews/Preview-Drag.cmd) showed both elbows absorbing contact, followed by alternating pulls and 85.5 cm of crawl travel by the last sample.
- [Critical reactions](../Previews/Preview-Critical.cmd) retained immediate head collapse, delayed heart collapse, and downed neck and spine reactions.

These checks used the UE 5.9 range mannequin in standalone game mode with offscreen rendering. Terrain, other skeletons, multiplayer replication and variable frame pacing still need playtesting.

