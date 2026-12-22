# NS-11D · Guard Lab

Run [GuardLab.cmd](../GuardLab.cmd) after building PointBlankEditor Development. This starts a disposable solo Night Shift session with stock combat settings. Night Shift uses fixed copies of the tested NS11B2 cover and NS11D1 search networks. Training and reloading a candidate here leave those copies unchanged. The launcher trains missing models on first use with Python and NumPy. No external service, GPU or Unreal training plugin is required.

| Control | Effect |
| --- | --- |
| F1 | Loading duel against one guard |
| F2 | Lower floor facing an upstairs guard with their back turned. Fire near them to start |
| F3 | Warehouse patrols |
| F5 | Restart current encounter |
| F6 | Swap scripted and DQN decisions and restart with the same seed |
| F7 | Advance the seed and restart |
| Home | Reload the local model and restart. Invalid weights fall back to scripted behavior |
| Insert / End / F4 | Freeze AI / refill equipment / toggle vest |
| F8 | Toggle all lab panels and overlays |
| F9 | Close approach, the default scene. Walk up behind the guard, then retry while crouched |
| F10 | Break contact. Start behind a receiving stack, stand with C and crouch again after recognition reaches 100% |
| Page Up / Page Down | Cycle living posts in the inspector |
| Backslash | Toggle only the inspector and its debug lines |

The right panel follows one guard. White shows their look direction, gold their focus and mint the planned path. The six visibility samples estimate exposed regions from the operator capsule and eye position. Recognition requires fresh eye visibility. Watch the last three memories age and compare a sound with a confirmed sighting. The left panel shows trial-wide decision counts. F6 changes both cover and search decisions. Both modes use the same perception and memory. The left panel shows the latest post number and action after route validation. The line below compares the DQN and scripted proposals on the same observation. A proposal may fall back to ordinary search if a route fails. The panel is trial-wide even while inspecting a different guard.

## Compare searches

Run `GuardLab.cmd -Tactics -Seed 3045` or press F10. The guard waits while you read the panel, until you stand, move, fire or unfreeze manually. Stand until spotted, duck behind the stack and wait for any burst to end. Watch the search decision, then stay hidden to see whether the guard reconsiders. Press F6 to replay the same setup with the other policy. Try F3 to include nearby teammates. A hit or fresh pressure can change the choice. Matching decisions are expected in some situations.

NS11D1 adds a separate Double DQN for search. It runs on eligible defenders after confirmed contact breaks, with one further decision available after 4.5 seconds if the search remains active without fresh cues. Inputs are time since contact, pressure, stress, nerve, recent injury, cover status, available help, another investigator, recent sight and pressure history, remembered distance and search progress. The two hidden layers each have 32 units. The six outputs are investigate or continue, watch from cover, try a different firing lane, retreat into shelter, call an investigator and hold, or disengage. Runtime constraints exclude unavailable options before choosing the highest score. Coordination shares a coarse angle. Disengagement requires stale evidence and low pressure. The guard still needs personal visual confirmation before aimed fire.

The model trains on abstract episodes of up to six 1.5-second decisions. Rewards and costs encode design assumptions about exposure, regaining contact, pressure, personality, time and duplicated work. The simulator approximates the scripted response and has no Unreal geometry. Its scores cannot establish player preference. Neither model trains online. Night Shift validates the frozen search model on load. Use -GuardBaseline in development to run with both learned policies disabled.

The close approach check uses real movement input. The sight fixture adds five controlled probes at 1.5 m covering front, side, silent rear, nearby footsteps during an investigation and a turn toward the same sound.

Use the same position, weapon, exposure time and approach on each run. After a guard ducks, switch doors. Watch whether they check the old angle, stay out too long or keep reversing. Have a second person switch modes and hide the panel before asking which guard seemed more human. The seed fixes guard dispositions, initial patrol direction, individual decision random streams and shot dispersion. Physics and human input can still diverge.

## Injured withdrawal

Use F9 and hit a knee until that leg stops supporting the guard. Watch the inspector and the mint path. Retry with both legs disabled. The guard first checks nearby protection, then tries short retreats if exposed. There is no forced movement through a blocked route or out of existing shelter. Pulling requires at least one usable arm.

Run `Ranges/GuardLab.ps1 -Legs` for the standalone regression. It injects knee contacts into the guard hit handler with a simulated entry velocity. Each case starts in the same exposed aisle. It checks for travel during the injured gait and arrival at a sheltered goal. GuardDrag.png and GuardCrawl.png show the poses from the side.

Grounded guards who still hold a weapon can pause for a single shot when they see you and the muzzle clears cover. They resume crawling between attempts. A dropped weapon stays dropped. Losing both functional arms is fatal. Every accepted limb hit adds the caliber's limb loss to a persistent total, including hits on disabled limbs. The initial fatal threshold is 3.2. There is no damage over time. The `-Legs` fixture also checks firing with one remaining arm, loss of both arms and repeated knee damage. See GuardGroundFire.png for the left-handed pose.

## Training and verification

Run from the project root in PowerShell.

```powershell
python -B Tools/GuardLab/encounters.py
python -B Tools/GuardLab/train.py --out Saved/GuardLab/History
python -B Tools/GuardLab/tactics.py --out Saved/GuardLab/Tactics
.\Ranges\GuardLab.ps1 -Tactics -Check
.\Ranges\GuardLab.ps1 -Sight
.\Ranges\GuardLab.ps1 -Check -Seed 2694
.\Ranges\GuardLab.ps1 -Check -Seed 7674
```

Training writes policy.txt and report.json under Saved/GuardLab/History for cover and Saved/GuardLab/Tactics for search. The tactics check replays the receiving encounter in both modes and compares all six probe scores with Python. After the replay, controlled inputs exercise the trained policy and action handlers against warehouse routes. The logged probeMask records which actions ran, with 63 signifying all six. This checks decisions and initial plans, not completed navigation through every encounter. The earlier eight-input model stays in its own directory. Use -Train on the launcher to retrain or -Baseline to start with scripted choices. To update a running lab, run the training script separately and press Home. Checks run offscreen with fixed 30 Hz steps, compare one inference vector with Python, play the Loading duel twice for up to 15 simulated seconds per side, then exercise the scene and seed keys. Inspect NS11B lines in Saved/Logs/NS01_Dev_GuardLab_*.log and GuardLabA/B in Saved/Screenshots/WindowsEditor. A switch request is a preference. Shelters count arrivals, peeks count planned routes and blocked counts failed route requests.

## Sight and memory

Crouch at Loading. Leave the guard's view before the amber meter fills, then watch the searching state clear. A quick repeat peek can build on partial recognition. Hold the angle until spotted and duck away when the first shot lands. The guard can fire briefly at that last confirmed spot. Switching doors during the burst should work. F6 compares the two decision systems with identical perception rules.

The -Sight check uses the real crouch and guard ticks and teleports the player between an exposed position and the alley. It captures SightGlimpse, SightSearch, SightHidden, SightSpotted and SightSuppress and checks the last confirmed point. The same check freezes AI movement and manually samples sight at a low crate, first crouched and then standing. A second guard checks the exposed flank and reports contact. The screened guard must still lack a visual target. Finally, 121 samples below the mezzanine compare the old torso or pawn-view ray with the new sight test. These are geometry checks. A human-controlled doorway crossing and online replication need separate testing.

## Existing cover network

A small Double DQN with two 16-unit hidden layers chooses between staying and changing position. After a burst it can hold the lane or request cover. After recovering it can wait or check a remembered angle. The game owns perception, movement, obstruction checks, damage, pressure, personalities and mandatory responses. If the guard can see over a prop but the muzzle is blocked, both lab modes can seek another firing lane. No training takes place inside the live raid.

The first eight inputs are cover state, visual contact, incoming pressure, stress, current nerve, sighting freshness, recent witnessed casualty and remembered normalized range. The three history inputs measure recent time in sight (two-second exponential smoothing), peak pressure fading over four seconds, and the most recent glimpse fading over four seconds. Synthetic lane entry approximates that glimpse. These are explicit memories supplied to a feed-forward network. The network never receives a hidden operator's live position. Model format NS11B2 contains 498 float32 values ordered by layer, input-major matrix followed by biases. The loader rejects wrong counts, nonfinite numbers and magnitudes above 100.

The simulator uses four synthetic encounter families (Loading, mezzanine, coworker loss, crossfire), 24 one-second decisions each. A seed fixes the outside events. This abstraction has no Unreal geometry, bullets or actual squad. Its scripted comparator approximates the game, including a return to searching after visual memory expires. A reward trades watching a lane against exposure, prolonged hiding and rapid reversals. The reward and these scenarios are design choices. Evaluate new settings on fresh seeds and collect blind preferences before considering any rollout.
