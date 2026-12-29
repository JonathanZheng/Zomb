# Zomb | Game Design Document

[Art direction](art.md) · [Technical design](technical.md)

**Brief.** Survive a photorealistic first person zombie siege while trapped inside a multi-storey building. The following solo cathedral scenario, rules and tuning values are proposals for a two-floor slice.

## The last working light

The west doors buckle. From the organ loft you can cover the nave, but the breaker is downstairs and the last shells are beside it. Leave the stair undefended to restore the lights, or spend those shells holding the dark?

Hold an entrance, listen for a second attack, choose what to carry upstairs and counterattack through the opposite stair. Sealed exterior grilles keep the player inside. Infected crawl through gaps beneath them. Nothing resets between waves.

## Two ways back

```text
                     WEST                               EAST
Upper floor    A == organ loft == open gallery == choir rail == B
                      |         drop to nave        |
Ground floor   A == west doors ===== nave ===== side gate == B
                 \== vestry ===== south aisle == breaker ==/
```

Matching A and B are enclosed west and east stairs. The gallery overlooks the central lane. Jump over its rail to drop into the nave without taking damage. Both ground routes connect at the stair landings. The vestry holds the shotgun and one cache. The breaker has the other. The loft holds an axe rack for orientation, with no spare ammunition.

The west stair offers a short retreat from the doors. The east stair gives a longer flanking route past the breaker. A carried plank prevents sprinting and two-handed attacks. Drop it to flee and it stays there. Retreat leaves the abandoned entrance exposed to continued attacks. A breached opening stays open until rebuilt by hand.

## First greybox encounter

Start with a walkable test of the [two routes](#two-ways-back). Following the playable experiments in [Building Afterlight with Astra](https://developers.openai.com/blog/building-afterlight-with-astra), settle the space by moving through it. Keep walls plain, use labelled blocks for supplies and model enemies as distinct silhouettes with attack tells. Use the intended camera, capsule, collision and weapon reach. Try a 24 m nave, 5 m rise and 2.4 m clear stairs. Mark metre intervals to diagnose cramped turns or misleading distances.

Use wave one as a drill. Spawn at the west doors facing two intact boards. Release two walkers at each third of the assault. Let the first pair break through, shoot one with the pistol and retreat up A with the other pursuing. Cross the gallery, descend B, collect a breaker plank and return along the south aisle. Drop the plank, clear the threshold with the axe or pistol and fit a board. Replay with work lights off as a diagnostic override. Normal wave one keeps power. The siege carries on into wave two at 115 s, so judge the drill from the logged times and reset.

Start the drill clock at t = 0 s when the first assault begins. The assault ends at 90 s. The full 25-second lull counts toward the repair window. Complete the uninterrupted three-second repair by 115 s inclusive. A finish at 100 s passes, as does a repair started at 112 s and completed at 115 s. Any later finish does not count as a repair.

Score the drill by hand at 115 s, after any damage due on that tick. The game itself only ends at death or dawn. A living player passes with a completed repair, even if that board has since broken. A living player who never completed one still passes as a **held entrance** while at least one board stands, damaged or not. The drill fails if the entrance is open and no repair was completed. Death always ends the run.

Record a held entrance separately from a repair. It passes the drill but leaves the breach, pursuit and repair untested, so repeat the run instead of counting it towards the tester gate below.

Advance only if both routes work in both directions for player and pursuers without snagging, hits agree with visible reach, and four of five unfamiliar testers can identify the breach, escape pursuit and complete the repair within that window without coaching in each lighting state. Record deaths, wrong turns, blocked capsules and missed cues. Change one cause and repeat failed runs. Keep the accepted run as a baseline. Replace one placeholder at a time, starting with a west door board, through the [golden pass](art.md#golden-pass) and [import checks](technical.md#surface-and-light-validation). Revert any swap that breaks the drill.

## What a defense costs

Start with 100 health, an axe, a loaded 12-round pistol, 24 spare rounds, two staged planks and two trap kits. Each single-use cache contains 12 rounds, four shells, two planks and a dressing worth 30 health, capped at 100. Opening a cache applies the dressing at once, so opening one unhurt wastes it. The shotgun starts with four shells, which fill its tube. Enemies drop no loot. There is no passive healing or resupply between waves. Carry one plank at a time. The two starting spares sit beside the west doors. Opening a cache places both spare planks beside it, even if you already carry one. Each stays there across waves until picked up individually.

* Each entrance starts with two boards of 60 durability each. Hits remove the outer board first. At zero boards the lane opens. Fit one plank per board with a three-second uninterrupted action while the threshold is clear. Damage cancels work without consuming stock.
* Spend one kit at a marked landing to place a single-use wire snare that stops a group for four seconds, or a powered arc plate that deals 100 damage to its occupants once. Both affect infected only. A dark plate retains its charge until power returns.
* A trip cuts work lights and plates. Hold the breaker for three uninterrupted seconds to restore both. Emergency lanterns and stair markings remain visible. A further trip while dark leaves it dark.

## A fight at arm's length

Pistol hits deal 25 damage, doubled on headshots. The pump shotgun delivers eight 25-damage pellets inside a cone with a half-angle of 3.5 degrees at the hip or 2 degrees when aimed. The crosshair shows that cone as a circle. The shotgun fires every 0.9 s and loads one shell every 0.6 s. Firing, changing weapon or taking a plank stops the reload and keeps the shells already loaded. The axe deals 50 per swing and staggers light enemies. Each swing spends 25 of 100 stamina. Sprint drains 20 per second and resting restores 20 per second. Keep a reserve to escape.

| Threat | Health | Player / board damage per hit | Tell and response |
| --- | ---: | ---: | --- |
| Walker | 50 | 10 / 10 | Dragging foot, raised hands. Line up a headshot. |
| Runner | 50 | 15 / 5 | Crouch and gasp before a dash. Sidestep or snare it. |
| Brute | 200 | 30 / 60 | Both arms lift before a committed slam. Clear the arc and fire close. |

## Five bell calls

Each assault lasts 90 seconds with a 25-second lull between assaults. Reserve brutes for the opening. Release each remaining enemy type in thirds at the opening, middle and final third, rounding remainders into the last group. Alternate non-brute arrivals between active entrances starting west. A brute keeps its lane to itself among those released with it, so nobody overtakes it to the boards. The seed only decides which arrivals in a group are runners. Attackers persist through lulls. A bell tolls over each entrance as attackers are released there, and again at the start of a lull for the wave to come. The side gate has the lower bell. A caption names the entrances and any brute.

| Wave | Walkers / runners / brutes | Decision |
| --- | --- | --- |
| 1 | 6 / 0 / 0 | West only. Learn repairs or fetch the shotgun. |
| 2 | 6 / 2 / 0 | Both lanes. Cover the side gate or trap the stairs. |
| 3 | 7 / 3 / 0 | Power trips at the bell. Recover light or save the route. |
| 4 | 6 / 2 / 1 | West brute first. Spend shells or concede a board. |
| 5 | 8 / 4 / 2 | Power trips again. One brute per lane. Hold anywhere. |

At the end of wave five, dawn ends the siege if health is positive. Resolve simultaneous damage first. Zero health ends the run and restart restores all initial state. No kill quota.

## Playtest gates

Offer remapping, hold or toggle interactions, adjustable field of view, reduced shake and flashes, scalable captions with direction, and shape-coded power and breach cues. Mirror critical sounds visually and allow pause.

With ten first-time players, record route, breach, repair, power and death events. Aim for eight to identify both stairs by wave three, six to reclaim power or a cache after retreat, and three to six to survive. Repeat muted with reduced motion and check that eight can locate the first breach unaided. If everyone camps upstairs, inspect stair traffic and cache use before changing enemy health.
