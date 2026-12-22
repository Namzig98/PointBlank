# Night Shift guard behavior

## What to test

Enter with a teammate. Have one player show briefly in freight and fall back while the other slips through staff. Compare quiet walking, sprinting past a doorway, and staying in sight through a whole burst. Listen for a pause after a burst and watch the two upper windows. Try clearing packing before drilling. Check that guards follow the stairs or doors, and that breaking sight lets you move away.

## Population

The server counts the crew on departure. Leaving the raid or getting downed does not change that count. No recurring waves or refill of dead posts.

| Operators | Starting guards | Maximum over the raid |
| --- | --- | --- |
| 1 | 7 | 9 |
| 2 | 9 | 11 |
| 3 | 11 | 13 |
| 4 | 13 | 15 |

The drill can reassign two available ground guards. Lockdown allows one dispatch of two more people through the marked service entrance behind sorting. They spawn inside a sealed rear passage, turn the corner and walk in. A player within 12.5 m of the door or 15.5 m of either post, a visible spawn or occupied spawn cancels the entire dispatch. A cancellation consumes the opportunity. In Night Shift a sensor cut leaves the guards, drill response and dispatch active. Alarm and drill rules elsewhere are unchanged.

## Decisions

- A guard hearing footsteps turns toward the strongest audible one. Walls reduce hearing range. Repeated noise can prompt investigation. A short glimpse can raise suspicion without authorizing a shot.
- A sprint over 315 cm/s carries 21.5 m in the open and 14.5 m through obstructions. It puts listeners on guard for eight seconds. A loud pistol or rifle report carries 28.5 or 35.5 m through obstructions. Guards can hear a teammate firing too.
- Gunfire and a discovered casualty warrant 24 seconds of attention. Investigators raise their weapons and narrow their search around an opening into the noisy room. A quiet footstep cannot overwrite this. Sound alone cannot start a burst. NightHearing in DockNightBehavior.inl contains the bearings to update if the warehouse partitions or shutter locations change.
- A free guard checks for a visible fallen colleague within 18 m, using the ragdoll location, facing, cover and smoke. A witness alerts nearby visible colleagues to the casualty once. The shooter still has to be located.
- Sight needs time to confirm. Peripheral views, partial cover, crouching and distance increase the delay. A guard who breaks sight checks the last reported angle. A teammate hearing a radio report receives a position after a hesitation. They need their own sight to acquire a target.
- A guard moving to investigate fresh gunfire or crossing to cover accelerates into a short run when facing the move. Side and backward steps stay controlled. Night Shift uses the installed Manny directional walks and jogs under the existing weapon and impact layers. The server sends velocity and each machine samples the gait locally.
- A guard with a clear shot usually holds. A nearby responder can take a staircase to reach an upstairs contact or use an unobstructed window. Incoming and returning guards use different lanes. On loss of contact, defenders can search and walk back to their assigned posts.
- Aiming settles with uninterrupted sight, lags a moving target and deteriorates under impact. Gaps between bursts and per-operator limits on overlapping fire give the crew time to move. Blind suppression uses the previous sighting and does not aim through smoke.

## Integration points

Use the authority-side ADock04State in the PointBlankRange plugin. FDockStimulus in DockStimulus.h carries a world position, radius in centimetres, through-wall range and duration in seconds. EmitStimulus broadcasts local events. A Flash uses facing, distance and occlusion. A Smoke event adds a timed spherical sight blocker. A suppressed weapon should route its hit through ResolveShot with Suppressed set once, instead of also calling Strike. This reduces report range while leaving impacts and near misses detectable. The current playable loadout has no new grenade or suppressor items, visual effects or player impairment.

## Reproduction

Run Ranges/Test-NightShift.ps1 with -Awareness for the Security to Lockers shooting test. Use -Stairs for the solo behavior fixture or -Stairs -Crew for four local operators. Use -Roster -Players 2 and -Roster -Players 3 for intermediate counts. Use -Contact for a separate approach with normal guard behavior. These fixtures use disposable profiles. The stair test freezes other actors and places the operator at controlled points. It cannot establish the difficulty of a full fight.
