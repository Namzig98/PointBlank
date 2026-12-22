# The Dollhouse playtest

> This guide covers the district prototype before the [Night Shift redesign](Payroll-Night-Shift.md). Build PointBlankEditor before launching [`Dollhouse.cmd`](../Dollhouse.cmd).

Run `Dollhouse.cmd` for a guard-free solo preview with a disposable profile. You start beside the artifact with the shipment in your backpack. For the full heist start a garage job. Ignore the artifact to extract normally.

## The experiment

1. Press **E** at the counting-room artifact. The whole crew splits immediately. The six-minute clock starts, even if nobody has loaded the van. Your original contract still applies.
2. Move on green. Amber gives three seconds to stop. During the red scan, hold still and hold fire for 2.5 seconds. Looking around is safe. Detection costs one guard hit per scan and draws nearby guards. The van alley shields you.
3. Take either staircase to the freight gantry. One living teammate must stand in the illuminated ring for a complete scan without detection. The next cycle starts 14 seconds later. A successful reading releases the extraction lock for everyone. Scans continue on the way out.
4. Take the service passage or detour for the specimen. Load physical shipments with **E** at the rear of the van. On Wiretap the uplink transmits the intel automatically. The motion scan and the upload are separate requirements. Press **V** aboard to call departure. Running down the clock with containment still locked loses the job.

## Optional cargo

The specimen uses six backpack cells and the second van slot. If the team has already stowed goods or jewels, the host can press **T** aboard to unload that case. A carried case can be dropped with **G**. Use **E** by the specimen, pack it, return to the rear of the van and use **E** to stow it. Check van value before departure. The specimen adds $16,000 before the crew split. These controls, values and timings are provisional.

## Regression checks

Run `Ranges\Test-Garage.ps1 -Rift` for the accelerated solo capture and settlement test. Run `Ranges\Test-Garage.ps1 -Crew -Rift` for the four-process garage round trip with a server-controlled player interacting at the artifact and completing a gantry scan. Both use disposable profiles. Fixtures reposition players and skip combat. The network fixture compares the deadline reported when each process seals receiving.

### Full loop

From PowerShell run `Ranges\Test-Slice.ps1` and then `Ranges\Test-Slice.ps1 -Crew`. The latter runs a listen host and three local clients. Each run uses new test profiles and launches twice to check saved balances, equipment and receipts.

| Trip | Expected result | Solo | Per operator in a crew of four |
| --- | --- | ---: | ---: |
| Ordinary robbery | Shipment aboard | $18,000 | $4,500 |
| Successful split | Shipment and specimen aboard | $34,000 | $8,500 |
| Missed departure | Both prizes lost | $0 | $0 |
| Wipe | Both prizes lost | $0 | $0 |
| Payroll | Motor pool case aboard | $18,000 | $4,500 |
| Wiretap | Transmission complete | $24,000 | $6,000 |
| Restart after buying a field pack, a single-use pick and spare ammunition | Six receipts | $89,900 | $19,400 |

The host exercises the garage stations, dispatch, seal, power, access code, cargo and departure. In co-op a guest triggers each split while the host takes the scan. Each client must see the shutter and the same deadline when the exit releases. On the two failed co-op trips one operator bleeds out before the split. The fixture skips travel on foot and firefights, injects injury and ammunition state, and shortens the departure wait. The reader uses the normal scan clock.

For the first blind playtest, record time at dispatch, artifact, reader, van and garage. Ask what drew attention overhead, what the crew thought it would lose, and whether anyone wanted to leave early. Record where players stopped to argue or got lost before changing the timer.
