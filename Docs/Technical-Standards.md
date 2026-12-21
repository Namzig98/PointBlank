# Engineering and integration

Use Unreal Engine 5.9 and the [Windows setup](../README.md). Keep GroundedCombat reusable and PointBlankRange behavior reproducible. Record the baseline hash and working tree status before edits.

## Branches

- main holds stable snapshots. development is the integration branch. Start a short task branch from the latest development revision, for example environment/PB-04-crate. Use separate worktrees for simultaneous writers. Check ignored engine dependencies in each fresh tree.
- Review one scoped change at a time. Resolve source conflicts with owners. For conflicting binary saves choose an owner to reapply the change from the agreed base. Never silently discard one version.
- The coordinator checks expected files, task evidence and regressions before integration. Promote tested work to main and synchronize development after direct documentation updates. No force pushes.

## Minimum checks

After building, run relevant checks from the project root. Archive Saved/Logs/PointBlank.log after each launch before the next overwrites it. Review failed ensures and inspect Saved/Screenshots/WindowsEditor/ for clipping. Record SHA, range, flags, hardware, frame rate, expected behavior and observation. See [animation checks](Animation-Checks.md).

~~~powershell
.\Play.cmd -RangeCheck -MovementCheck -benchmark -fps=60
.\Play.cmd -RangeCheck -WeaponCheck -HandsCheck -benchmark -fps=60
.\Play.cmd -RangeCheck -RegionCheck -benchmark -fps=60
.\Play.cmd -RangeCheck -PlayerBodyCheck -benchmark -fps=60
~~~

Repeat movement at 30 and 120 fps for movement changes. Run affected range launchers and verify all nine still open before a milestone. Keep logs outside tracked files.

Standalone tests cover the local mannequin. Network work requires a separate remote client. Compare server and client possession, movement, hit outcomes and shared state. Grow to four players for milestone acceptance. Use disposable saves for duplicate claims, interrupted travel, death and settlement tests. Record regressions with repro steps and severity.
