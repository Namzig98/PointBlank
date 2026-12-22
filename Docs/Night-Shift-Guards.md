# Night Shift guard behavior

## What to test

Enter with a teammate. Have one player show briefly in freight and fall back while the other slips through staff. Compare quiet walking, sprinting past a doorway, and staying in sight through a whole burst. Listen for a pause after a burst and watch the two upper windows. Try clearing packing before drilling. Check that guards follow the stairs or doors, and that breaking sight lets you move away.

## After contact breaks

Once brief suppression finishes, a defender can seek nearby shelter and hold the last confirmed angle for roughly three to six seconds. A recent hit, pressure, lower nerve and an existing retreat increase the odds. A guard who cannot see over the cover can step up to 2.45 m to the edge. If the route fails, ordinary search resumes. A new sighting, changed bearing or urgent order can interrupt the watch. This choice uses the guard’s own observation and the same rule in scripted and DQN modes.

## Population

The server counts the crew on departure. Leaving the raid or getting downed does not change that count. No recurring waves or refill of dead posts.

| Operators | Starting guards | Maximum over the raid |
| --- | --- | --- |
| 1 | 7 | 9 |
| 2 | 9 | 11 |
| 3 | 11 | 13 |
| 4 | 13 | 15 |

The drill can reassign two available ground guards. Lockdown allows one dispatch of two more people through the marked service entrance behind sorting. They spawn inside a sealed rear passage, turn the corner and walk in. A player within 12.5 m of the door or 15.5 m of either post, a visible spawn or occupied spawn cancels the entire dispatch. A cancellation consumes the opportunity. In Night Shift a sensor cut leaves the guards, drill response and dispatch active. Alarm and drill rules elsewhere are unchanged.

## Crouched stealth and loss of contact

Each guard checks their own animated head position against the operator's gameplay camera, regardless of which way the player looks. A three-centimetre sight clearance rejects seams and grazing views. A separate torso trace selects the aim point only after visual contact. The guard rechecks visibility before aimed fire. Reports and noise can turn another guard toward an opening but cannot fill the recognition meter behind cover.

Close peripheral vision widens gradually. Within 18 m, guards also check shoulder, hip and leg samples. An exposed outline can draw attention without granting an aimed shot. A close audible step can interrupt older information even during heightened vigilance. Turning to a sound still requires a fresh sight check to identify a player.

Each guard keeps up to six recent observations for twelve seconds. Repeated sightings at the same opening can speed recognition. During a search, guards can check the direction of travel estimated from two consecutive sightings and then revisit a distinct credible cue. The separate alert and combat timers still govern how long a guard stays alert. [Guard Lab](Guard-Lab.md) shows the three most recent observations.

While crouched, the operator sees the strongest current visual recognition across guards. The server sends the indicator only to the owner. Hidden describes visual exposure, so footsteps, alarms and other sounds can still draw attention.

- **In view** fills for each observer and operator independently. Distance, crouching, peripheral vision and partial obstruction buy time. Incoming fire and a recent confirmed sighting speed recognition.
- **Searching** means a guard is checking a remembered sighting. Breaking sight before confirmation gives the guard a rough location for five seconds. Partial progress starts fading after a short grace period.
- **Spotted** requires confirmation. The existing weapon reaction time follows recognition.
- **Suppressing** means a guard has a brief opportunity to fire at the last confirmed position. A steady guard can attempt one or two shots within 1.65 seconds of the sighting. Pressure, cover, occlusion, weapon readiness and crowd limits can prevent shots. A sound or glimpse alone cannot authorize this.

Night Shift and both lab modes share these rules. Night Shift runs the server-side NS11B2 model from [plugin resources](../Plugins/PointBlankRange/Resources/Dock04/GuardNS11B2.txt). It chooses whether to seek shelter after a burst or check a remembered angle after a pause. A second server-side [NS11D1 model](../Plugins/PointBlankRange/Resources/Dock04/GuardNS11D1.txt) chooses how defenders respond to losing confirmed contact. The guard can investigate, watch the angle, reposition, retreat or enlist a nearby guard. One later decision can also end the search after at least 4.5 seconds without sight and with low pressure. Existing safety and path checks still apply. A missing or incompatible model falls back to the scripted decisions. In development use -GuardBaseline for comparison or -Dock04Guards to log choices. [Guard Lab](Guard-Lab.md) uses its own reloadable candidate.

## NS-11 · Reading a guard

Watch a patrol finish a stop before crossing the aisle. Some guards pause over a task, some glance toward a neighboring station, and some keep checking the approach. The direction of the turn affects what they can actually see. A guard who sees a disabled security panel up close becomes suspicious without raising the alarm.

| Disposition | Calm behavior | Opportunity |
| --- | --- | --- |
| Nervous | Hesitates, fires pairs and ducks often | Move during a long pause |
| Hothead | Commits quickly to four shots and stays exposed longer | Wait out the burst behind cover |
| Protective | Fires three shots and may investigate a nearby coworker's shout | Watch the doorway nearest the caller |
| Cautious | Fires pairs, takes longer at stops and sometimes checks a second angle | Change position before peeking again |

Repeated close shots or seeing a coworker fall can shake any guard. Their bursts shorten, they pause longer and abandon new flanks until they recover. A short lull alone may be insufficient. Gun accuracy and damage do not increase with courage.

Nearby speech uses temporary subtitles. Reports follow a delay and refer to the position seen at the time, rounded to a metre. A guard taken down before speaking cannot make the report. A call for help gives one eligible protective guard the caller's direction. They still need to see the player.

## Decisions

- A guard hearing footsteps turns toward the strongest audible one. Walls reduce hearing range. Repeated noise can prompt investigation. A short glimpse can raise suspicion without authorizing a shot.
- A sprint over 315 cm/s carries 21.5 m in the open and 14.5 m through obstructions. It puts listeners on guard for eight seconds. A loud pistol or rifle report carries 28.5 or 35.5 m through obstructions. Guards can hear a teammate firing too.
- Gunfire and a discovered casualty warrant 24 seconds of attention. Investigators raise their weapons and narrow their search around an opening into the noisy room. A quiet footstep cannot overwrite this. Sound alone cannot start a burst. NightHearing in DockNightBehavior.inl contains the bearings to update if the warehouse partitions or shutter locations change.
- A guard, including one already fighting, checks for a visible fallen colleague within 18 m, using the ragdoll location, facing, cover and smoke. A witness alerts nearby visible colleagues to the casualty once. The shooter still has to be located.
- Sight needs time to confirm. Peripheral views, partial cover, crouching and distance increase the delay. A guard who breaks sight checks the last reported angle. A teammate hearing a radio report receives a position after a hesitation. They need their own sight to acquire a target.
- Open cross-floor gunfire points guards toward the report. A direct hit or a nearby round crossing levels takes priority over secondhand reports for up to 1.45 seconds while the guard turns. A fresh sighting ends that priority.
- A guard moving to investigate fresh gunfire or crossing to cover accelerates into a short run when facing the move. Side and backward steps stay controlled. Night Shift uses the installed Manny directional walks and jogs under the existing weapon and impact layers. The server sends velocity and each machine samples the gait locally.
- A guard with a clear shot usually holds. A nearby responder can take a staircase to reach an upstairs contact or use an unobstructed window. Incoming and returning guards use different lanes. On loss of contact, defenders can search and walk back to their assigned posts.
- Aiming settles with uninterrupted sight, lags a moving target and deteriorates under impact. Gaps between bursts and per-operator limits on overlapping fire give the crew time to move. Blind suppression uses the previous sighting and does not aim through smoke.

## NS-11 · Cover and attention

The player can move during a guard's retreat. Watch whether the guard finishes the retreat and checks the old angle, giving a player who changed doors an advantage. Pressuring a nervous guard should buy more time than pressuring a hothead.

- Keep a shelter route across brief losses and reacquisitions of sight. A new hit from behind, a large change in the threat bearing, an obstruction or a higher priority order can interrupt it.
- Once at cover, pause according to nerve and recent incoming fire. A calm guard can check a remembered firing lane with one short unobstructed move. A shaken guard waits. Neither gains a target from the move.
- When shelter is unreachable, keep the weapon up through the existing pause between bursts. Favor finishing recognition of one visible operator when two pass each other. A close threat can interrupt. Rate-limit repeat contact captions separately from reports.

### Research and limits

These are authored gameplay rules. The papers motivate the tests. The timing and distances are local tuning choices.

- [Learning to Shoot in First Person Shooter Games](https://arxiv.org/html/1806.05117) reports an advantage for persisting with a shooting action over multiple time steps. Applying that idea to a retreat is our design hypothesis.
- [Evolutionary NPC behavior review](https://www.sciencedirect.com/science/article/pii/S187595212400243X) groups planning, positioning, state changes and target selection separately. Check arrival, subsequent posture and target recognition separately in the same encounter.
- [The Progress and Trend of Intelligent NPCs in Games](https://www.researchgate.net/publication/388357388_The_Progress_and_Trend_of_Intelligent_NPCs_in_Games) discusses the tradeoffs between authored and adaptive behavior. Keep alert and safety rules explicit. Use local pressure and personality for timing.
- [Immersive Game Worlds](https://ieeexplore.ieee.org/document/10559740) compares learned and scripted shooter behavior. Evaluate plausibility separately from hit rate. The initial cover pass used authored rules. NS-11B subsequently added offline training. Only the publisher summaries were available for the IEEE and Elsevier papers.

## Integration points

Use the authority-side ADock04State in the PointBlankRange plugin. FDockStimulus in DockStimulus.h carries a world position, radius in centimetres, through-wall range and duration in seconds. EmitStimulus broadcasts local events. A Flash uses facing, distance and occlusion. A Smoke event adds a timed spherical sight blocker. A suppressed weapon should route its hit through ResolveShot with Suppressed set once, instead of also calling Strike. This reduces report range while leaving impacts and near misses detectable. The current playable loadout has no new grenade or suppressor items, visual effects or player impairment.

## Reproduction

In development builds, pass -GuardSeed=2694 to repeat the personality assignment. Patrol direction and individual decisions still vary. Add -Dock04Guards for the assignment, shaken and burst logs.

Run Ranges/Test-NightShift.ps1 with -Awareness for the Security to Lockers shooting test. Use -Stairs for the solo behavior fixture or -Stairs -Crew for four local operators. Use -Roster -Players 2 and -Roster -Players 3 for intermediate counts. Use -Contact for a separate approach with normal guard behavior. These fixtures use disposable profiles. The stair test freezes other actors and places the operator at controlled points. It cannot establish the difficulty of a full fight.
