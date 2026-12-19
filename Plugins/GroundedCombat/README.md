# Grounded Combat • PointBlank / UE 5.9.0

The project plugin adds C++ actor components to the Blueprint component picker after restarting the editor. Its Win64 editor binary targets the installed UE 5.9.0 build. Rebuild from source for other engines or packaging. No MCP or Physics Control plugin is required.

## First playable hookup

1. Use a replicated pawn. Add Procedural Recoil to the shooter and Physics Hit Reaction to a replicated target. The target component uses the first skeletal mesh on the actor. Give it sole ownership of physics blending. Make that mesh block the server weapon trace, enable Query and Physics collision, ignore the pawn capsule, and use a trace channel that ignores the capsule. On a dedicated server keep the mesh pose and bones refreshed.
2. Create a Data Asset of class Combat Calibers if you want to change the defaults. Assign the same asset to both components on all peers. Keep indices stable. ID 0 is 9x19, 1 is 5.56x45, 2 is 7.62x39. Values are animation tuning parameters. Kick uses cm, rotation uses degrees, frequency is angular frequency in inverse seconds and impulse uses kg cm/s.
3. On local fire call Predict Shot immediately and play a 1–3 frame additive fire clip. Cache Weapon Offset and Camera Offset in the AnimBP update or character tick. In the AnimGraph apply the additive clip, then Transform (Modify) Bone on a weapon control bone, then hand IK. Use Add to Existing and a weapon-aligned space with +X forward. Use Local to Component and Component to Local around skeletal controls. Apply Camera Offset relative to the unmodified camera pose every frame. If the weapon inherits camera rotation subtract that inherited rotation from the weapon delta. Never accumulate the offsets into controller input.
4. The owning pawn sends a fire request to its server weapon logic. Validate ownership, ammo, cadence and aim there. Call Confirm Fire on the server for remote montages via On Remote Fire. Perform the trace on the server. Pass the server result to Apply Server Hit on the struck target. Never accept a client hit result. The function checks mesh, bone, blocking hit, caliber and trace direction. It returns a damage scale, zero for rejected hits. Decide fatal or disabled status in server health logic before calling. Armor scales damage and stagger independently.
5. Bind On Fallback to a cheap additive flinch, On Stumble to a recovery step, and On Collapse to character movement and collision handling. Stumble is cosmetic. Use server logic for any displacement or incapacitation. Call Recover on the server after repositioning the capsule for a revive and trigger a get-up montage through your character state.

## Target setup and limits

Build a 12-body Physics Asset for the chosen skeleton with pelvis, two spine bodies, head, paired upper arms, forearms, thighs and shins. Use constrained joints and exclude gear and digits. Feet need named bones or sockets even without bodies. Set Pelvis, Left Foot, Right Foot and Foot Half Size to match. The solver tests projected whole-body center of mass against the hull of two parallel sole rectangles, assuming grounded feet. It has no contact sensing or terrain adaptation. Pelvis flinches use the fallback to keep the root stable.

The world budget admits seven temporary reactions within 28 m by default. It ranks projected actor centers at hit time for local player zero. A new higher priority hit ends the weakest reaction early. A new limb replaces the previous branch. Full collapses are separate from this cap. Noninteractive bodies settle locally. Interactive collapses send a pelvis position at up to 5 Hz and apply soft corrections. Keep the owning actor relevant and awake. There is no corpse pool or full-body reconciliation.

## Verification

Run the GroundedCombat group in Session Frontend → Automation. The tests cover profile lookup, spring peak, frame subdivision, settling and support geometry.

Before tuning, run four-player PIE with a dedicated server and then a listen host. Verify one local kick per shot, remote montage pitch, late join during collapse, revive, and pellet bursts against eight targets. Test the 28 m boundary and compare animation-only fallback with simulated reactions. Profile Chaos and network traffic with Unreal Insights, including repeated interactive collapses. Validate async physics on the actual skeleton. This plugin supplies no mesh, animation clips, level, input bindings, health system or weapon RPC.
