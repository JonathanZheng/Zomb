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
                      |         sight only          |
Ground floor   A == west doors ===== nave ===== side gate == B
                 \== vestry ===== south aisle == breaker ==/
```

Matching A and B are enclosed west and east stairs. The gallery overlooks the central lane. Its parapet prevents drops. Both ground routes connect at the stair landings. The vestry holds the shotgun and one cache. The breaker has the other. The loft holds an axe rack for orientation, with no spare ammunition.

The west stair offers a short retreat from the doors. The east stair gives a longer flanking route past the breaker. A carried plank prevents sprinting and two-handed attacks. Drop it to flee and it stays there. Retreat leaves the abandoned entrance exposed to continued attacks. A breached opening stays open until rebuilt by hand.

## What a defense costs

Start with 100 health, an axe, a loaded 12-round pistol, 24 spare rounds, two staged planks and two trap kits. Each single-use cache contains 12 rounds, four shells, two planks and a dressing worth 30 health, capped at 100. The shotgun starts with four shells. Enemies drop no loot. There is no passive healing or resupply between waves. Carry one plank at a time. The two starting spares sit beside the west doors. Opening a cache places both spare planks beside it, even if you already carry one. Each stays there across waves until picked up individually.

* Each entrance starts with two boards of 60 durability each. Hits remove the outer board first. At zero boards the lane opens. Fit one plank per board with a three-second uninterrupted action while the threshold is clear. Damage cancels work without consuming stock.
* Spend one kit at a marked landing to place a single-use wire snare that stops a group for four seconds, or a powered arc plate that deals 100 damage to its occupants once. Both affect infected only. A dark plate retains its charge until power returns.
* A trip cuts work lights and plates. Hold the breaker for three uninterrupted seconds to restore both. Emergency lanterns and stair markings remain visible. A further trip while dark leaves it dark.

## A fight at arm's length

Pistol hits deal 25 damage, doubled on headshots. The pump shotgun delivers eight 15-damage pellets with broad spread and an interruptible shell reload. The axe deals 50 per swing and staggers light enemies. Each swing spends 25 of 100 stamina. Sprint drains 20 per second and resting restores 20 per second. Keep a reserve to escape.

| Threat | Health | Player / board damage per hit | Tell and response |
| --- | ---: | ---: | --- |
| Walker | 50 | 10 / 10 | Dragging foot, raised hands. Line up a headshot. |
| Runner | 50 | 15 / 5 | Crouch and gasp before a dash. Sidestep or snare it. |
| Brute | 200 | 30 / 60 | Both arms lift before a committed slam. Clear the arc and fire close. |

## Five bell calls

Each assault lasts 90 seconds with a 25-second lull between assaults. Reserve brutes for the opening. Release each remaining enemy type in thirds at the opening, middle and final third, rounding remainders into the last group. Alternate non-brute arrivals between active entrances starting west. Attackers persist through lulls. Bells and a caption announce the next pressure point.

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
