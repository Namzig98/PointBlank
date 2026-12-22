# Rift Heist

PointBlank is the Unreal project and repository name. [Production roadmap](Roadmap.md) · [Current assignment](Task-Board.md) · [Night Shift floor plan](Payroll-Night-Shift.png)

**Living game design draft · Four-player co-op extraction shooter**

The crew has the diamonds. The getaway van is waiting. The device says there's a second vault on the other side of the wall, in a version of the building where the alarm hasn't gone off yet.

**Do we take the money home or rob the same place twice?**

[Art direction](#art-direction) · [Vertical slice](#30-minute-vertical-slice) · [Release roadmap](#release-roadmap) · [Core loop](#core-loop) · [Reality splits](#reality-splits) · [Worlds](#worlds) · [Progression](#progression) · [First mission](#first-mission) · [Open decisions](#open-decisions)

## Core direction

Four players take contracts, fight their way through hostile territory, recover valuables and extract. Successful jobs pay cash that buys weapons, gear and access to bigger opportunities. Early missions should feel like a conventional tactical shooter. Players gradually discover that time and alternate realities can branch, leading to increasingly strange heists, from gingerbread gunfights in Candyland to alien technology in Area 52.

Keep the operators, weapon handling and physical consequences believable as the world gets stranger. A squadmate calling for covering fire while carrying a priceless candy crown should sound just as serious as one hauling gold.

**Design status.** The decisions below guide the next build. Story beats, individual worlds, numerical examples and playtest ideas remain proposals. The [current prototype](#current-prototype) lists what is playable today.

## Art direction

**Confirmed visual identity — Style B, semi-realistic stylized 3D.** Keep the operators and gunplay grounded. Let a player recognize the same loading dock in two realities before they notice what replaced the sky. Use the four images below as visual targets for the vertical slice. The scene details illustrate possibilities and do not add gameplay requirements.

### Visual rules for development

- **Characters.** Preserve human proportions, weight and believable joints for physical hit reactions. Sculpt readable facial planes, group hair into locks and give clothing broad folds. Use silhouette and kit to distinguish teammates from cartel fighters even in shadow. The burgundy-shirted gunman reappears among the crew in some concepts. Do not reuse his enemy design for a teammate.
- **First-person view.** Spend the most detail on the hands, weapon mechanisms, sights and material transitions. Check the grip, sight picture and view of the target during movement, reloads and recoil.
- **Surfaces.** Use clean modular shapes, small bevels, broad color blocks and selective painted wear. Keep metal, concrete, cloth and painted wood distinct. Avoid dense surface noise, extreme faceting, heavy outlines and toy-like proportions.
- **Light and scale.** Use warm ochre, faded teal and directional sun in The Compound. Change the light source, reflections and surrounding scale in The Dollhouse. Keep normal player scale and physics. Preserve readable threats, cover and exits through the transition.
- **Review in Unreal.** Compare the same gameplay camera in daylight and lockdown. Check the van, cover edges and character silhouettes at combat distance without HUD markers. Reuse geometry and material sets, then profile lighting, shadows and texture memory on target hardware before increasing detail. These concepts do not establish performance budgets.

### The Compound — warehouse firefight

![An operator fires from teal shelving as a cartel gunman takes cover by the cash counter in Dock 04.](Art/Style-B/Compound-Firefight.png)

Use this as the primary character and weapon reference. The aisle frames the getaway van. Warm light picks out the cash and the opposing silhouettes.

### Starting headquarters — garage

![An open white van, folding table, map and illuminated armory in a garage at dusk.](Art/Style-B/Garage.png)

Warm work lights separate the armory, planning table and cargo bay. Keep the starter space modest enough that each upgrade visibly changes the room.

### The Dollhouse — emergency lockdown

![A teammate points toward the van as a shutter descends under red beacons and a giant inspection lamp.](Art/Style-B/Dollhouse-Lockdown.png)

Keep Dock 04 and the forklift recognizable. Cold laboratory light reveals the enclosure while red beacons draw attention to the closing route. The white van must remain easy to find.

### The Dollhouse — observation glass

![Four operators watch a giant scientist lift a white van with tweezers beyond the glass.](Art/Style-B/Dollhouse-Glass.png)

Use this wide view to judge scale. Familiar objects such as the van make the size of the laboratory clear. Let players notice the glass and ceiling before revealing the observer. The wide camera and tweezers are illustrative.

## Design decisions

**Confirmed scope.** Build a 30-minute vertical slice with The Dollhouse as the first rift. Target 2–3 hours of initial Early Access progression and 8–10 hours for full release. Replayable expeditions extend beyond both targets. The first rift should inspire awe and leave the crew uneasy as they work out what they are seeing.

### Districts and crew

The crew starts as hired guns taking cartel jobs and eventually builds an independent criminal empire across realities. Use small, dense districts with handcrafted landmarks, modular interiors and variable encounters. Reserve fully procedural layouts for selected stranger dimensions later. Cartel operations provide the opposition. Avoid endless police waves.

Everyone occupies the same level and reality. Greed, fear and curiosity can pull operators apart within it. Keep a clear main score and give side trips a purpose. For example, a mechanic's garage could open a closer pickup route while a nearby workshop holds parts for the crew's next upgrade. Returning crews should have a short path back to dimensional play.

### Extraction and splitting

Every mission has a deadline. An AI driver handles the upgradeable van. Pickup conditions vary by location. At zero the van leaves and anyone outside is left behind. Cargo space is limited. No nesting backpacks or stashing extra loaded bags to bypass capacity.

The van's dimensional upgrade lets the crew voluntarily risk its haul for another reality. An artifact can also trigger an accidental transition for the whole squad. Keep all surviving participants in one reality. The decision procedure for voluntary travel is still open.

### Death and loot

A raid spans the entire expedition. Teammates can revive a downed operator. Anyone who bleeds out loses all carried gear and personal loot and stays dead through subsequent splits. A wipe loses the unsecured haul. No dog tags or recovery paperwork.

Backpack contents are personal. Van cargo is shared equally before death penalties. If the crew extracts, dead players receive a reduced cut. Half of a normal share is a test value only. Keep previously banked progress safe.

### Headquarters and economy

Support personal and shared headquarters. Resource investment visibly upgrades facilities. Players who change groups should never have to grind through the same upgrade twice. Exact ownership and upgrade rules remain open.

Payouts grow exponentially as realities get stranger. Conventional weapons keep grounded prices. Advanced equipment can be rebuilt from blueprints using scarce materials. Exceptional artifacts cannot be manufactured. This keeps a rare find worth protecting even when replacing a conventional rifle is cheap.

### Blueprint research proposal

If one player extracts an original alien rifle and researches it, every participant in that expedition, including fallen teammates, permanently learns the blueprint. Knowledge follows each player between hosts. Later guests do not inherit it. Each player pays their own cash and recovered materials to build a copy. Manufactured copies cannot unlock research for another crew.

**Open choice.** Disassembly would consume the original in exchange for the squad blueprint. Alternatively, research could leave the original intact. Test whether sacrificing the first rifle makes a memorable decision or discourages players from trying it.

## Playtest proposals

The following examples explore the agreed direction. Specific encounters, equipment, timings and upgrade paths remain adjustable.

## Core loop

```mermaid
flowchart TD
    G[Garage • choose job and kit] --> P{First run?}
    P -->|Optional warmup| K[Killhouse • clear rooms, manage security, crack safe, pack, load]
    K -->|Extract • first clear pays once| G
    P -->|Live contract| D[Choose entry • reach dispatch]
    D --> A[Payroll • Customs to motor pool]
    D --> B[Daylight • breach or unlock vault]
    A --> C[Pack shipment • choose extra loot]
    B --> C
    B -->|Inspect artifact, even before pickup| R[Dollhouse • freeze during scans]
    R --> S[Clear gantry • recover cash • optional specimen]
    S --> V[Load van • get aboard]
    C --> V
    V -->|Extract| M[Bank share • buy or stash gear]
    M --> G
    V -->|Miss departure| L[Lose unsecured haul and deployed gear]
    D -->|Crew wipe during live job| L
    L --> G
```

1. **Prepare.** Meet at the safehouse, choose a contract and spend cash on equipment.
2. **Infiltrate.** Pick an entry route, deal with resistance and locate the target.
3. **Secure the objective.** Recover jewelry, drugs, black market cases or other contract items. Decide how much optional loot the crew can carry.
4. **Choose an exit.** Extract to bank the haul. Once splitting is available, the crew can risk its haul for another opportunity.
5. **Reinvest.** Replace supplies, improve the safehouse and unlock new jobs. The next run starts with more options.

The choice to stay should be tangible. A two-person haul leaves only two guns free. A wounded teammate might make the short route to the van worth more than another vault.

## The reveal

**Early contracts.** Start with the cartel warehouse. Jewelry stores, armored vehicles and private banks could follow. Let the crew learn the value of cash and trust the rules of the world. Keep alternate realities out of the opening tutorial.

**Small contradictions.** Let footsteps stop a beat after the last operator stops walking. Put a shipping label reading “RETURN TO ENCLOSURE” on a cartel crate. Leave clues unmarked and keep the timer, loot and teammate information reliable. Save unmistakable evidence for the rift.

**The first rift — The Dollhouse.** Interacting with the counting-room artifact immediately fractures the district for the whole crew. Ignore it for an ordinary robbery. After the blackout the counting room becomes a test chamber. The route through freight reveals the enclosure and its observer.

**Proposed payoff.** A huge lens moves overhead. An eye comes into focus. The intercom reports, “Trial 847. Subjects have become aware of the enclosure.” Let players keep moving throughout. Leave the observer's identity and purpose unresolved. Later jobs let the crew exploit the phenomenon deliberately.

## Reality splits

### Tactical splits

Move between versions of the same location to solve a problem. Preserve enough landmarks for players to reason about what changed.

- **Present** — A guarded bank with a locked vault.
- **Past** — The bank is under construction. A maintenance passage is exposed.
- **Future** — The abandoned manager's office contains the combination, but scavengers occupy the lobby.
- **Alternate** — The building is a military installation with a different security system.
- **Corrupted** — The vault corridor repeats until the crew finds the discrepancy.

Transition the squad together. Operators who separated inside the bank may need to regroup when familiar routes change.

### Deep splits

At an extraction point, offer a harder destination in exchange for putting everything still carried at risk. Supplies, injuries and loot carry forward. Show the crew what it stands to lose before it commits.

Illustrative payout curve for testing, with no prices or multipliers locked in yet.

| Depth | Example destination | Loot value |
| --- | --- | ---: |
| 0 | Conventional job | 1× |
| 1 | The Dollhouse | 1.5× |
| 2 | Abandoned world | 2.5× |
| 3 | Impossible architecture | 4× |
| 4 | Candyland | 7× |
| 5 | Area 52 | 12× |
| 6 | Unstable reality | 20× |
| 7+ | Unknown | To test |

### Instability

Each split and some high-value artifacts increase instability. A possible escalation goes from audio glitches and flickering lights to displaced objects, overlapping timelines, changing rooms and finally a timed emergency extraction.

Occasional discrepancies between clients could create memorable conversations. One operator hears a fifth voice or sees someone behind a teammate. Keep essential information such as downed teammates, extraction deadlines and secured loot reliable. Players need to distinguish intentional weirdness from a broken co-op session.

## Worlds

These are pitches for distinct encounters. Each world should change at least one decision the crew makes during a robbery.

### The Underworld

Rob casinos, shipping depots, mansions and banks. Security, criminal crews and armed responders establish the baseline. A pocketful of diamonds is easy to carry. A duffel of cash makes the escape harder.

### The Dollhouse

**Confirmed first rift.** The Compound sits inside an enormous laboratory enclosure. Keep players, weapons and physics at their usual scale. Reuse the warehouse and build an oversized laboratory around it. Every operator sees the same experiment.

**Slice proposal.** A laboratory shutter blocks the familiar loading route and exposes a specimen case across the yard. The crew can head straight back to the van by a service passage or risk the longer route for the case. Give the case enough bulk to force a cargo decision. One scripted change tests the idea without a new enemy type or simulation system.

### The Forgotten World

Vegetation has swallowed a familiar city. Emergency broadcasts still play. Scavengers and automated defenses guard abandoned supplies. The crew finds evidence of its own earlier visit.

### The Infinite Office

Steal a case from floor thirteen of a twelve-story building. Elevators travel sideways, staircases grow when unobserved and employees keep typing through gunfire. The team needs to hold a route open while someone retrieves the case.

### Candyland

Raid the Candy King's vault for a crown, sugar crystals or forbidden recipes. Gingerbread infantry break apart where hit. Jawbreaker armor, gummy brutes and chocolate bunny snipers defend the approach. Hard candy cover shatters, frosting is slippery and chocolate slows anyone hauling loot. A wedding cake could be the boss.

### Area 52

Steal an antigravity core from a facility reverse-engineering alien technology. A containment breach pits security against escaped creatures. Teleporters and gravity changes complicate the route back with a two-person payload.

### The Toybox

Action-figure-sized operators assault a pillow fort defended by toy soldiers and RC vehicles. Rappel down furniture, avoid the household pet and extract by toy helicopter.

### The Reflection

Hunt alternate versions of the squad equipped like the players. A failed run might leave behind a body carrying a recognizable lost rifle. Decide whether recovering it is worth approaching a familiar ambush.

### The End of Everything

An endless mode where worlds collide. A bank opens into Candyland and an alien ship has crashed through the office. Rival factions fight over an artifact that exists outside time.

## Progression

- **Personal equipment.** Weapons, attachments, armor, helmets, backpacks, ammunition and medical supplies. Later contracts could unlock anomalous gear.
- **Shared safehouse.** Grow a garage into a playable headquarters. An armory and gunsmith expand loadouts. Storage, medical facilities, intelligence and extraction services change preparation. A lab, stabilizer and trophy room reflect discoveries.
- **Reality technology.** Research destination previews, deeper splits, reduced instability, targeted travel and emergency recall. Avoid removing the risk that makes extraction meaningful.
- **Discoveries.** Record enemies, worlds and artifacts. Consider preserving knowledge after a wipe so a failed expedition can still reveal a lead.

### Risk and recovery

Test finite ammunition, persistent injuries and carrying downed teammates. Heavy objects could occupy both hands or require two carriers. A free basic kit could keep a broke crew playable.

## First mission

**The Compound**, a cartel warehouse in an industrial district, should answer two questions. Is a single grounded robbery worth replaying? Does offering one more score make a crew hesitate at the exit?

**Next prototype — Night Shift.** Test a compact version of Payroll inside one working warehouse. Start at a van concealed in an alley. The loading door gives fast access to the pallet aisles. The staff route passes security and lockers before reaching the supervisor’s office. Both routes lead to the counting room. Lockdown changes the return trip. See the [layout and test plan](Payroll-Night-Shift.md).

**What the crew risks.** A $600 single-use pick buys a quiet opening. The free drill takes 22 seconds and attracts guards even with security disabled. A successful pick spends only the opener’s tool. A miss keeps the tool and risks attention. Optional valuables compete for backpack space.

**Rift proposal.** A strange object among confiscated goods could pull the crew into a separate space when handled. Explore for saleable items or take a breach back early. An automatic return keeps the original robbery moving. Test this after the grounded route works. The existing Dollhouse uses the shared laboratory and scan mechanic.

**Heist pacing.** Aim for an 8–12 minute first robbery. Keep the current 20-minute deadline as a ceiling. The [earlier district study](Dock04.md#twenty-minute-heist-target) documents the longer route.

### Original prototype checklist

These were the initial requirements. See [playtest history](Playtest-History.md) for evidence and the [live board](Task-Board.md) for remaining work.

- Keep the existing ranges available for combat and animation tests.
- Establish a networked session with up to four players. Verify remote movement, weapons and shared mission state from another client.
- Block out a warehouse, loading dock, office, side street and van pickup points.
- Give the crew a primary cash shipment and optional valuables in nearby buildings.
- Add interaction, carrying, dropping and loading loot into limited van storage. Two players grabbing the same item must never duplicate it.
- Add armed guards, player damage, downing, rescue and a reinforcement trigger.
- Test timed departure, missed pickups, death penalties and squad wipes. Award cash once and let players buy equipment for the next job.

## 30-minute vertical slice

Use the [production roadmap](Roadmap.md) for test order and the [live board](Task-Board.md) for assignments. The [compact warehouse study](Payroll-Night-Shift.md) explores a replacement for Payroll. The table below describes the current build and its intended pacing.

**Playable scope.** One garage, a short optional Killhouse and two missions in the same district. The [planning table](Garage.md#tutorial-and-two-missions) offers all three from the start. The order below is a proposed first session. Mission clocks are limits, not target durations.

| Session time | Beat | What should feel different |
| --- | --- | --- |
| 0–4 min | Garage → Killhouse | Three ten-second briefings introduce entry, room clearing and searching. Clear two guards, choose whether to disable security, defend a 22-second drill against staggered reinforcements, adapt to lockdown shutters, pack marked bills, load and board. The first successful extraction pays $1,500 per passenger. Buy a $600 single-use slim lockpick to open one safe quietly. |
| 4–12 min | Payroll | Enter dispatch, get Customs clearance, steal the motor pool shipment and leave through a side route. Live guards, detours and real gear loss replace safe practice. |
| 12–14 min | Garage | Spend a share of the $18,000. Decide which equipment to risk next. |
| 14–23 min | Daylight | Dispatch identifies the freight seal and code office. Work through vault security or bypass it. Intercept the moving cash and decide whether to inspect the artifact. |
| 23–29 min | Optional Dollhouse | The crew splits on inspection. Learn the observer’s timing, pass the gantry scan and weigh another $16,000 against missing the van. Ignoring the artifact allows a shorter grounded run. |
| 29–30 min | Garage | Check the payout and choose what to bring back next time. |

The special preview starts beside the artifact and is separate from this route. Test whether new players find the next action without coaching and whether the first payout changes their next loadout. Record actual times before tuning the clocks.

### Slice playtest checks

Checked items passed the [scripted solo and four-player runs](Dollhouse.md#full-loop). Live pacing and player reactions remain open.

- [x] Complete a grounded extraction and a Dollhouse return, solo and with a four-player crew. Verify everyone sees the same route change and deadline.
- [x] Carry injuries, remaining ammunition and unsecured cargo through the rift. Dead operators stay dead. Check a missed departure and a wipe with both prizes aboard.
- [x] Verify each payout occurs once and persists through the next purchase and session.
- [ ] Ask crews what made them look up, what they risked and whether they would split again. Watch for genuine disagreement over keeping the first haul.

## Release roadmap

The progression targets and first rift are confirmed. Counts, unlock timing, later destinations and update order are planning estimates. Use playtests to decide how much content the foundation supports.

### Early Access

| Milestone | Deliverable |
| --- | --- |
| 1. Multiplayer foundation | Test movement, weapons, enemy reactions, downing, revival and spectating in the existing ranges. |
| 2. First heist | Build The Compound, limited cargo, an AI driver, timed pickup and mission results. |
| 3. Persistent progression | Save cash, gear loss and purchases. Add a garage and vary loot, enemies and objectives. |
| 4. Vertical slice | Complete the 30-minute loop through The Dollhouse. Test the risk decision before adding another world. |
| 5. Expand to 2–3 hours | Add controlled splits, research, equipment and a compact second dimension. Candyland is the proposed later showcase. |
| 6. Release checks | Test solo and co-op balance, remote performance, save integrity, item duplication, onboarding and the full progression path with outside crews. |

**Proposed content budget.** One grounded district, two alternate dimensions total including The Dollhouse, 5–6 weapons, 3–4 enemy archetypes, 15–25 loot types, three artifacts and 5–8 atmospheric events. Use one evolving garage with three tiers each for the armory, vehicle bay and research bench. Reuse humanoid combat and existing geometry where practical.

**Proposed first playthrough.** Spend the opening 30 minutes learning the robbery and buying upgrades. Introduce subtle anomalies, then reach The Dollhouse around 45–60 minutes. Recover technology and earn voluntary travel during the second hour. Use the final stretch for a second world and a high-value trophy heist. Let returning crews use their unlocked drive without repeating the introduction. These are pacing goals, never mandatory waits.

### From Early Access to 1.0

| Proposed expansion | Cumulative progression |
| --- | --- |
| A second criminal district, more weapons and new contract variations | 3–4 hours |
| Area 52, alien technology and advanced research | 5–6 hours |
| The Infinite Office, stronger psychological horror and expanded facilities | 6–8 hours |
| A concluding heist, final progression balance and repeatable endgame expeditions | 8–10 hours |

Defer full procedural architecture, complex bosses, player-driven vehicles and offline organization management beyond Early Access. The world pitches above are a pool of ideas, not a release checklist.

### Current prototype

PointBlank already has nine test ranges, local first-person movement, three weapons, body animation, physical hit reactions, regional injuries and enemy squad behavior. The [character inspection camera](Character-View.md) shows the local pawn. The local prototype also includes co-op, heist objectives, extraction and persistent purchases. The [garage](Garage.md) and [Dollhouse](Dollhouse.md) guides describe that working copy. Their gameplay changes are separate from this documentation update.

## Open decisions

1. **Research.** Confirm squad eligibility and whether research consumes the original.
2. **Departure.** Who authorizes a voluntary split? What happens on a tie, and what cut does a stranded player receive?
3. **Pacing.** Test a mission clock, pickup restrictions and time spent spectating after an early death. Can returning crews reach a split quickly?
4. **Progression.** Set the death payout and decide how shared upgrades carry over to a personal headquarters.
5. **Atmosphere and routes.** How often should horror surface, and how much control should crews have over their next destination?

## Later possibilities

Keep passive businesses, cross-reality empire management and encounters with alternate operators carrying lost gear outside the first build. Prove the timed warehouse robbery and one alternate warehouse first.
