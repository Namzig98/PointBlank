# Rift Heist · Live production board

**Current milestone** — [One complete 30-minute session](Roadmap.md). **Next playable** — NS-01. No implementation has started on Night Shift. The [current garage build](Garage.md) still launches the district.

[Design](Game-Design.md) · [Decisions](Decisions.md) · [Review procedure](Technical-Standards.md#playable-review) · [Historical board and test evidence](Playtest-History.md)

## Now · NS-01 · Can a small robbery carry the game?

**Ready for greybox.** Level Design owns the layout. The coordinator owns the integrated build. QA reviews independently. Anthony decides whether the new route replaces Payroll after playing it.

**Player brief** — The van is hidden in a blind alley. Around the bend you hear the counting room above the machinery. Take the fast loading entrance or slip through staff, cross the pallet aisles, steal payroll and get back to the van when the shutter drops. The same room should feel different on the way out.

**First pass** — One rough, walkable Unreal layout using the existing kit. Use the [floor plan](Payroll-Night-Shift.md) as a proposal. Start with alley, loading floor, counting room and staff return. Keep the current district selectable. Reuse the safe, guards, alarm, loot and van. Defer extra rooms, new AI, art, the pocket world and shop changes. If the score needs a temporary substitute, label it and test only navigation in that pass.

**First assignment** — NS-01A, pb_level, read-only in Plugins/PointBlankRange/Source/PointBlankRange and Docs. Return a dependency list and a sketch of the first playable route before splitting layout work. Trace the current Payroll objective, guard routes, spawn and extraction coordinates before editing. Record the working base including local changes. Propose the smallest isolated layout switch and name its owner. No binary claims yet. The coordinator adds exact paths to the dispatch before assigning writers.

| Test | What counts as a pass | Evidence still needed |
| --- | --- | --- |
| Entry | Spawn is out of sight. An uncoached player finds both entrances and explains their tradeoff. | First choice and seconds from van, plus eye-level view of the bend |
| Room | No shot from spawn to score. A solo player reaches the safe by either route and can identify the way back. | Two continuous runs and a note on the longest stretch without a decision |
| Lockdown | The direct return closes. A player outside can rejoin through staff. Nobody needs a reset or waypoint. | Same view before and after closure, plus host and guest observations |
| Finish | A real payroll pickup reaches the van, pays once and survives a restart. The district still launches. | Settlement and restart logs, fallback launch result |

**Decision after review** — Keep if players understand the job and choose different approaches for a reason. If they get lost, change one sightline or landmark and replay. If both routes play identically, change the route before adding rooms. Write down the result even if the layout is discarded.

## Next · waiting on evidence

| ID | Owner | Starts when | Deliverable |
| --- | --- | --- | --- |
| NS-02 | Gameplay | NS-01 route retained | Compare a loud run and a purchased-pick run. Tune only the highest-impact issue with pressure or loot choice. |
| RF-01 | Multiplayer | The robbery works alone and the rift experiment is selected | Prove shared entry, optional loot and a safe return in one small test space. Preserve the current Dollhouse path. |
| VS-01 | QA | The chosen robbery and rift are integrated | Run the [session acceptance checks](Roadmap.md#session-review) solo and with four players. |

## Current baseline

The existing district has a garage, Killhouse, Payroll, Daylight and a shared Dollhouse encounter. Prior scripted checks covered drill response, lockdown, single-use picks and settlement. They skip travel and cannot establish pacing. See [previous results](Playtest-History.md#safe-and-security-playtest). Earlier Ready, Review and Blocked labels in that archive are historical.

**Next handoff** — Replace this line with the tested revision and local changes, evidence location, highest-impact finding, decision and next owner. Move completed reports to history. Keep only the current brief and immediate dependencies here.
