# Studio roster

Anthony directs the project. Studio Production coordinates the departments. Profiles live in the project's .codex/agents directory. Select roles for the current playable goal. The live board records assignments. No role runs on a timer.

| ID | Department | Codex profile | Assignment |
| --- | --- | --- | --- |
| 00 | Studio Production | [pb_studio](../../.codex/agents/pb_studio.toml) | Coordinate scope, milestones, dependencies and integration. |
| 01 | Gameplay Engineering | [pb_gameplay](../../.codex/agents/pb_gameplay.toml) | Own local movement, combat, physical reactions, interactions and survival rules. |
| 02 | Multiplayer Engineering | [pb_multiplayer](../../.codex/agents/pb_multiplayer.toml) | Own Unreal sessions, authority, replication and shared transitions. |
| 03 | Environment Art | [pb_environment](../../.codex/agents/pb_environment.toml) | Build modular Blender architecture and set dressing for Dock 04 and the garage. |
| 04 | Character Art | [pb_characters](../../.codex/agents/pb_characters.toml) | Design operators, enemies, clothing and skeletal meshes. |
| 05 | Weapons and Props | [pb_props](../../.codex/agents/pb_props.toml) | Own weapon meshes, attachments, equipment and loot. |
| 06 | Animation Engineering | [pb_animation](../../.codex/agents/pb_animation.toml) | Own locomotion, hand placement, reloads and physical-animation transitions. |
| 07 | Level Design | [pb_level](../../.codex/agents/pb_level.toml) | Own map layout, routes, encounter spaces and extraction placement. |
| 08 | Technical Art | [pb_techart](../../.codex/agents/pb_techart.toml) | Own Unreal imports, material systems, lighting and visual performance. |
| 09 | Systems Design | [pb_systems](../../.codex/agents/pb_systems.toml) | Own persistent inventory, cash, headquarters, research and progression. |
| 10 | UI and UX | [pb_ui](../../.codex/agents/pb_ui.toml) | Own HUD, menus, interactions and accessibility. |
| 11 | Audio Design | [pb_audio](../../.codex/agents/pb_audio.toml) | Own weapon, environment and horror soundscapes. |
| 12 | Quality Assurance | [pb_qa](../../.codex/agents/pb_qa.toml) | Independently verify regressions, performance and multiplayer integrity. |

## Starting a session

Open the current PointBlank checkout in Codex. Ask for the named agent and paste a scoped brief. A separate department chat can use the same profile instructions if custom agents are unavailable. Carry decisions through the board and commit history. Chats do not automatically share context.

> Read the current brief on the live board. State the player decision, smallest playable pass, dependencies, review point and stopping condition. If I request a team, assign only the specialists needed for this pass and keep QA independent. Return one integrated result.

The lead owns the build and final decision record. On a level pass, Level Design owns dimensions, doors and cover. Gameplay owns interactions, Multiplayer owns authority and shared transitions, and Systems owns persistence. Agree on coordinates, units, identifiers and the owner of each shared interface before parallel writes. Art and UI can review the first playable from the player's camera. Defer final dressing until the route survives playtesting. QA reports findings to the owner and retests the combined change.

> Use pb_qa to review the current branch against its board acceptance checks. Report observed results and untested risks separately.

## Brief and handoff

- Brief — task ID, owner, starting SHA, player goal, allowed paths, excluded work, dependencies, earliest playable check, time or iteration budget, evidence required and stop condition.
- Return — task ID, branch and SHA, changed paths, results with reproduction details, open risks, requested review and next owner.
- The coordinator records who has the binary lock, updates the board after review and releases ownership after integration or cancellation.
