# Style B review

The [approved visual direction and four original PNGs](Game-Design.md#art-direction) guide all departments. Keep realistic proportions and weapon mechanics, sculpted facial planes, broad cloth folds and selective material wear. Preserve distinct operator and cartel silhouettes. The burgundy gunman in the garage concept is a continuity error.

| Reference | Use |
| --- | --- |
| [Firefight](Art/Style-B/Compound-Firefight.png) | Check grips, sights, cover and readable clothing at fighting distance. |
| [Garage](Art/Style-B/Garage.png) | Separate warm work areas from cool exterior light. |
| [Lockdown](Art/Style-B/Dollhouse-Lockdown.png) | Use red signals to mark the shutter and cold overhead light to reveal scale. |
| [Glass](Art/Style-B/Dollhouse-Glass.png) | Scale the lab around the yard. Preserve operator physics. |

## Game UI references

For loading, [Relay Ridge](https://opengame.io/gui?set=relay-ridge&screen=refinery-checkpoint-loading) and [Alder County Winter](https://opengame.io/gui?set=alder-county-winter&screen=cold-valley-connecting-loading-screen) informed the destination hierarchy and placement of live status. The game uses our Style B Garage and Compound paintings with the Rift Heist wordmark, a short objective, animated slashes and a crew count. Keep the text readable at 960 × 540. The Garage and Tutorial currently share an illustration. Preserve both PNG paths when reorganizing art, as the build stages them directly.

When designing game UI, use the OpenGame Game UI Database MCP server `opengame-gui` at `https://gui.opengame.io/mcp`. Use `search_screens` by game, screen type or art style, then inspect relevant images with `get_screen`. Keep project assets and gameplay state local. These are generated references, not evidence of how the original games behave.

For inventory, see [Rail Yard Extraction](https://opengame.io/gui?set=rail-yard-extraction&screen=grid-based-tactical-gear-and-stash-screen) for compact gear labels and [Alder County Winter](https://opengame.io/gui?set=alder-county-winter&screen=grid-slot-tactical-backpack-inventory) for translucent storage panels. Check readability during live play.

## Review sequence

Environment submits a neutral mesh preview with scale reference. Technical Art checks import and captures Dock 04 from one gameplay camera in daylight and lockdown. Record exposure, resolution, hardware, GPU frame time and texture memory. Hide the HUD and ask a reviewer to locate the van, distinguish factions and point to usable cover. Verify warning lights preserve silhouettes. QA records issues. Anthony resolves changes to the visual direction before wider production.
