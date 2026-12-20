# PointBlank

**Living game design draft · Four-player co-op extraction shooter**

The crew has the diamonds. The getaway van is waiting. The device says there's a second vault on the other side of the wall, in a version of the building where the alarm hasn't gone off yet.

**Do we take the money home or rob the same place twice?**

[Core loop](#core-loop) · [Reality splits](#reality-splits) · [Worlds](#worlds) · [Progression](#progression) · [First mission](#first-mission) · [Open decisions](#open-decisions)

## Core direction

Four players take contracts, fight their way through hostile territory, recover valuables and extract. Successful jobs pay cash that buys weapons, gear and access to bigger opportunities. Early missions should feel like a conventional tactical shooter. Players gradually discover that time and alternate realities can branch, leading to increasingly strange heists, from gingerbread gunfights in Candyland to alien technology in Area 52.

Keep the operators, weapon handling and physical consequences believable as the world gets stranger. A squadmate calling for covering fire while carrying a priceless candy crown should sound just as serious as one hauling gold.

The sections below are **proposals for playtesting**. The first mission, story beats, economy, split rules and world order are still open.

## Core loop

1. **Prepare.** Meet at the safehouse, choose a contract and spend cash on equipment.
2. **Infiltrate.** Pick an entry route, deal with resistance and locate the target.
3. **Secure the objective.** Recover jewelry, drugs, black market cases or other contract items. Decide how much optional loot the crew can carry.
4. **Choose an exit.** Extract to bank the haul. Once splitting is available, the crew can risk its haul for another opportunity.
5. **Reinvest.** Replace supplies, improve the safehouse and unlock new jobs. The next run starts with more options.

The choice to stay should be tangible. A two-person haul leaves only two guns free. A wounded teammate might make the short route to the van worth more than another vault.

## The reveal

**Early contracts.** Start with jewelry stores, warehouses, armored vehicles and private banks. Let the crew learn the value of cash and trust the rules of the world. Keep alternate realities out of the opening tutorial.

**Small contradictions.** A security feed shows the crew entering a room they haven't reached. A photograph of all four operators is dated thirty years ago. Leave the clues unmarked so players can compare what they noticed.

**The first split.** A client pays unusually well for a sealed device at a research facility. At extraction the lights cut out. The van is gone, roots have broken through the concrete and the guards' bodies have aged decades. The crew needs the device to find a way home.

**The second job.** The client realizes the same vault can be robbed in multiple timelines. What began as an escape mechanic becomes a business model.

## Reality splits

### Tactical splits

Move between versions of the same location to solve a problem. Preserve enough landmarks for players to reason about what changed.

- **Present** — A guarded bank with a locked vault.
- **Past** — The bank is under construction. A maintenance passage is exposed.
- **Future** — The abandoned manager's office contains the combination, but scavengers occupy the lobby.
- **Alternate** — The building is a military installation with a different security system.
- **Corrupted** — The vault corridor repeats until the crew finds the discrepancy.

Start with one shared squad transition. If independent splitting proves fun, one pair could operate a switch in the past while the other pair moves through the resulting opening in the present.

### Deep splits

At an extraction point, offer a harder destination in exchange for putting everything still carried at risk. Supplies, injuries and loot carry forward. Show the crew what it stands to lose before it commits.

Illustrative payout curve for testing, with no prices or multipliers locked in yet.

| Depth | Example destination | Loot value |
| --- | --- | ---: |
| 0 | Conventional job | 1× |
| 1 | Alternate present | 1.5× |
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

Test finite ammunition, persistent injuries, reviving, carrying teammates and dropped equipment. Small valuables fit in pockets. Heavy objects slow the carrier or occupy both hands. The biggest prizes take two players to move.

Successful extraction secures valuables for sale. A wipe loses unsecured mission loot. Whether purchased equipment is also lost remains open. A free basic kit would keep a broke crew playable.

## First mission

**The Jewelry Store** should answer two questions. Is a single grounded robbery worth replaying? Does offering one more vault make a crew hesitate at the exit?

### First playable build

- [ ] Keep the existing ranges available for combat and animation tests.
- [ ] Establish a networked session with up to four players. Verify remote movement, weapons and shared mission state from another client.
- [ ] Block out a street, getaway van, showroom, security office, staff entrance and vault.
- [ ] Give the crew a required jewelry case and optional display-case loot.
- [ ] Add interaction, carrying, dropping and recovering loot. Two players grabbing the same item must never duplicate it.
- [ ] Add armed guards, player damage, downing, rescue and a reinforcement trigger.
- [ ] Extract at the van or fail on a squad wipe. Award cash once and let players buy equipment for the next job.

### First reality experiment

Build a second version of the same store before investing in another world. Keep the familiar storefront, change the vault route and put a second prize behind it. Offer the split at the van during development so it can be tested repeatedly. Save the story reveal for later in the campaign.

Playtest with crews who leave immediately, crews who split and crews who wipe carrying both prizes. Check whether players understand what they risked, who carried each item and why the final payout changed.

### Current prototype

PointBlank already has nine test ranges, local first-person movement, three weapons, body animation, physical hit reactions, regional injuries and enemy squad behavior. The [character inspection camera](Character-View.md) shows the local pawn. Remote co-op presentation, heist objectives, extraction and persistent progression remain development work.

## Open decisions

1. **Who splits?** Always travel together, allow independent travel immediately, or unlock it later? How does a split vote resolve a tie?
2. **What does death cost?** Lose the full kit, keep purchased gear, or allow insurance and recovery? Can a survivor extract a teammate's bag?
3. **How big does the economy get?** Keep grounded prices throughout or let payouts grow exponentially as reality unravels? Does a crew split cash or receive individual rewards?
4. **How much horror?** Occasional unsettling moments, dedicated horror worlds, or an underlying mystery throughout the campaign?
5. **Who chooses the destination?** Random encounters, deliberate selection, or branching routes with better information as technology improves?

**Suggested starting point for discussion.** Travel together at first, test equipment recovery, begin with grounded prices, alternate eerie and absurd encounters, and let crews earn more control over branching destinations.
