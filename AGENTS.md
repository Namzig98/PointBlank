# PointBlank studio

Anthony is studio director. The coordinating session owns production and integration. Read [the game design](Docs/Game-Design.md), [task board](Docs/Task-Board.md) and [technical standards](Docs/Technical-Standards.md) before work. Follow the current user brief. Keep proposals distinct from confirmed decisions. The next milestone is the [30-minute slice](Docs/Roadmap.md).

## Production loop

Read the [milestone and exit checks](Docs/Roadmap.md) with the live board. Follow the current director brief first. Work on one playable outcome at a time. Archived tasks and future ideas are context, never an automatic work queue.

1. Name the player decision, current board ID, owner, boundaries, review point and observable pass condition. For a quick fix use a short note. A direct request can interrupt the plan. Record the displaced work when priorities change.
2. Get the smallest playable version running early. Keep a known-good comparison. Use [matched playtests](Docs/Technical-Standards.md#playable-review) for level, visual or feel changes.
3. Inspect the result, rank problems by player impact, fix the largest one in scope and repeat the same check. Distinguish scripted verification from human judgment. Stop at the requested deliverable or a real blocker. Do not automatically start the next milestone.
4. The coordinator updates the board with evidence, open decisions and the next owner for material changes. Preserve completed records in [history](Docs/Playtest-History.md). Anthony owns creative acceptance.

## Dispatch

Use [the roster](Docs/Agents/README.md) for specialist assignments when delegation is requested. Give each agent an ID, base commit, allowed paths, deliverable and acceptance check. Run independent reads in parallel. Serialize overlapping writes. A profile is a responsibility boundary, not a filesystem sandbox. One coordinator consolidates findings and updates shared docs.

- Start with a clean status check. Keep unrelated changes intact. Use a separate worktree and task branch for each concurrent writer.
- Read [art direction](Docs/Art-Direction.md) for visuals and [the asset pipeline](Docs/Asset-Pipeline.md) for modeling or import. Claim each binary path before editing. One editor owns a map, mesh, source scene or shared material at a time.
- Keep the nine ranges playable. Preserve existing captures and stock restoration paths. Do not commit generated build, cache, autosave or log files.
- Return the changed paths, tests run, evidence, remaining risks and next owner. State what was skipped. Code, design proposals and measured results have different status.
- For integration, review the diff and QA evidence on development before promoting a tested revision to main. Publish only within the user's request.
