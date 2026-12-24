# Zomb | Art Direction Document

[Game design](game.md) · [Technical design](technical.md)

**Required quality floor.** Match or exceed the photographic credibility of the [reference reel](https://www.instagram.com/reel/DhBUk_eAlGP/) in playable first person views. **Footage comparison pending.** Access was unavailable. No visual attributes or passing results are inferred from the link. Keep compositions and designs original. Use only free assets under the [source rules](#golden-pass). The following look and acceptance tests are proposed.

## Read the building in darkness

Repeat pointed arches and rib vaults along the nave to frame the far gate. Give the west stair a heavy oak organ case and the east stair a pierced stone screen. Preserve negative space around each landing so a runner reads against a wall before entering the aisle. Keep the gallery sightline open between piers.

Cool light from high lancets grazes limestone. Warm work lamps pick out repair sockets and the breaker. On failure, low emergency lanterns catch stair nosings and cast silhouettes across the approaches. Limit exposure adaptation so the outage stays visible. Let dawn reach the upper ribs first. Keep fog thin enough to see a raised arm across the nave.

Use measured stone courses, lime mortar recessed at joints and worn stair centers. Trace every damp reflection to a [visible water source](#water-and-revealing-light). Show grain along the boards, bright torn fibers at breaks and dull iron around old nail holes. Vary dry roughness with contact and wear, then add moisture as a separate layer. Check scale against hands and door hardware under neutral light before grading.

## Realism at arm's length

Zombies and every other asset must look highly realistic at the closest distance play allows. Until the greybox fixes those distances, inspect hands and anything held at 0.35 m, and everything else at 0.5 m. Judge materials against free, rights-cleared photographs or scans as well as the generated sheet. All distances and counts here are proposals.

Each row must pass dry, in full-size crops and in motion. Dry means the environmental wetness mask is zero. Eyes, mouths and fresh blood keep their own gloss. Three independent agents who did not make the asset judge the saved crops and clips against each row. Two fail votes on any row reject the asset. Viewer tests use people.

| Subject | Required detail | Fails if |
| --- | --- | --- |
| Zombie skin | Pores, creases and veins in the surface, uneven pallor and bruising, softer light through ears and nostrils | Reviewers judge it as wax, plastic or grey paint, or pores vanish at the inspection distance |
| Eyes and teeth | Separate cornea, iris and wet lid line. Individual teeth with gums, stains and a dark mouth interior. The approved eyeless brute is exempt from the eye requirements, not the teeth and gum ones | Eyes glow without a light source, gaze is fixed through a head turn, or teeth form one strip |
| Wounds | Layered skin edge, tissue and clotted blood with real depth. Fresh blood glossy, dried blood dull | A wound is a flat decal in side view, or it stretches when the limb bends |
| Hair | Broken hairline, clumps and stray strands that keep their volume as the head turns | Scalp shows through card gaps, or edges crawl or flicker on approach |
| Zombie cloth | Weave, seams, hems and thickness at tears. Weight and folds follow the pose | Cloth passes through the body, or has no visible thickness or folds |
| Deformation | Clean shoulders, elbows, hips, neck and jaw through raised arms, lunge, crouch, bite and fall | Joints collapse, twist or lose volume in any frame of those clips |
| Silhouette | Distinct walker, runner and brute outlines with uneven posture and wear | Fewer than four of five viewers can name each type from a black cutout at 15 m, or a body repeats in a saved view while another variant of that type is unused there |
| Player hands | Nails, knuckle creases, tendons and grime that change with grip. Firm contact on every held item | Fingers float or sink into the weapon, or skin smears at the wrist |
| Firearms | Machined steel with fine tool marks, worn edges, grip texture, and separate moving parts with real gaps | Steel looks like cast iron or plastic, edges are razor sharp, or a moving part is only painted on |
| Axe | Ground edge with nicks, a darker forged head, and handle grain polished where it is gripped | Head and edge share one finish, or the handle joins the head without a seam |
| Shells | Brass base with rim and primer, ribbed case and crimped end, with handling scuffs | Loaded and spent shells look the same, or brass reads as yellow paint |
| Lancet glass | Uneven old panes held in lead strips, with grime at the edges and thickness at breaks | Panes are perfectly flat, or broken edges have no thickness |
| Breaker, lamps and traps | Working switches, wiring, fasteners and wire tension. Lamp light comes from a visible bulb or element | Controls are flat decals, wires end in nothing, or on and off states look alike |
| Stone | Tool marks, chipped edges and recessed mortar, with wear where people walk | Edges are razor sharp, or a texture repeat is visible in a saved view |
| Oak | Grain follows each board and wraps onto the end grain. Breaks show fibers with depth | Grain ignores the cut, or both faces share one texture |
| Iron | Forged edges, scale, rust at joints and polish only where touched | It looks uniformly shiny, or rust reads as bare metal |
| Furnishing cloth | Visible weave, frayed edges, thickness and folds that respond to gravity | Edges are paper thin, or the weave shimmers during a slow approach |

Start with a proposed eight walker, four runner and two brute variants, matching the largest single wave. A variant needs a different head and a different outfit or wound set. A recolor does not count. Spawn the least used variant first, because survivors can push the count past eight.

Put large and medium forms in geometry and only fine relief in normal maps. Meet the [texture density test](technical.md#surface-and-light-validation) at these distances.

## Water and revealing light

Water sharpens good surfaces. It cannot rescue weak ones. Accept every asset fully dry first, under neutral light with fog, grading and wetness off. Then sweep a grazing light across it, still dry. Only then judge the wet version. A dry failure stays a failure however good the wet frame looks.

**Give water a cause.** Rain falls outside and enters only through a broken lancet, roof hole or open doorway. Leaks run down from a visible crack, darken the stone along their path, drip from an edge and collect at a low point. Puddles sit in worn slabs with thin, irregular damp edges. Infected arriving from outside carry soaked hems, streaked skin and short wet trails. Everything sheltered stays dry, including both enclosed stairs. Trails fade within a proposed 60 seconds and end before the stairs. Overlapping trails never exceed the limits below. This drying is only visual and does not reset the siege.

**Change the right properties.** Porous stone, oak and cloth darken as they soak. Damp surfaces become smoother but keep their relief. Only standing water levels it out. Skin gains beads and streaks, and bare iron gains a film without darkening like stone. Water never makes a surface metallic. Drips land where ripples appear.

**Aim light across form.** Use low lancet light to graze stone courses, dry worn stair treads and oak grain. Use a restrained rim from windows or lanterns to separate heads, shoulders and hands from dark piers. Each highlight needs a plausible source. Reflections should break up with ripples and roughness. Do not use mirror floors.

**Protect the fight.** Mark the stair landings, repair thresholds and approach lanes on the greybox floor, and measure against those areas. They allow no standing water and keep a proposed minimum roughness of 0.5, even where they are damp. Rain through a breached west door can dampen its threshold but cannot pool there. Elsewhere, limit standing water to a proposed 15% and all visibly wet floor to 35% of the floor in each saved view. Measure every limit at the wettest point of a full fixed-seed siege. Rain, drips and highlights must not cover attack tells, the reticle or stair markings. Their sound must not mask the runner's gasp or the bells. No cue may depend on seeing a reflection.

The look and cost of this water are untested proposals. Accept them only through the [wet and dry comparison](#comparison-protocol) and [cost measurements](technical.md#surface-and-light-validation).

## Contact and consequence

Keep sights clear of sleeves and preserve the lower center for approaching hands. Seat the supporting palm under the pump, extract a spent shell on the rear stroke and settle the muzzle before control returns. Test wide and narrow fields of view against walls. Reduced motion removes camera bob while preserving weapon recovery.

Walkers transfer weight unevenly. Runners plant before changing direction. A brute leans into a board and follows through when it breaks. Match foot plants to stair treads and align impact poses with damage events. Wood splits at contact, masonry sheds grit and cloth tears over localized wounds. Keep blood gravity-directed and off the aiming point. A reduced gore option retains recoil, torn clothing and posture cues.

## Golden pass

Use **Codex on GPT-6.3 Astra** for all work where possible, including ImageGen reference sheets, modelling, Unreal import, comparison and reviews. Use **Claude** only when Codex usage runs out or Codex cannot do the task. Agents must never review their own work. Correct sheet errors in a new version instead of guessing in the model.

**Use only free assets.** Every third-party mesh, rig, animation, scan, texture, decal and sound must cost nothing to obtain. Never buy or propose a paid asset, subscription or trial. If nothing free fits, make it ourselves. Record two separate checks for each source. The first decides whether we may use it. The second decides only whether its files may enter the public repository:

* **Game use, required before any use.** Verify a license that permits modification and distribution inside the game. A zero price is not a license.
* **Public repository, required before a raw or derived file is committed.** Verify separate permission to publish it. A free download can still forbid this. The [Fab Standard License](https://www.fab.com/eula), for example, bars standalone redistribution even at no charge. An asset that passes only the game use check may ship in the build, but its raw and derived files stay out of public Git.

Start only after the [greybox encounter](game.md#first-greybox-encounter) passes. Process one asset at a time. Never generate a furnished room as a single image or model. Assemble accepted parts in Unreal.

1. **Lock the target.** Create one ImageGen master for the individual asset. Derive front, back, side and top orthographic views, quarter-turn rotations, close details and a dimensioned scale key from that master. Align shared landmarks on a grid. Correct visible differences in thickness, fasteners or handedness against the master and design dimensions before modelling. Show the asset dry under neutral light, with any wet state on a separate view. Freeze a versioned sheet before modelling.
2. **Clear human sources.** Apply the free asset checks above to everything. Source free, licensed, professionally made hand rigs and human meshes for player hands and zombies, then adapt proportions, wear, clothing and grips to the approved design. Document origin, license version, modification and game distribution permissions, applicable likeness releases and attribution. Check public redistribution of raw and derived files separately, including textures, rigs and reference uploads. Keep restricted sources out of public Git and external tools. The only exception is for the two [approved Fab zombie models](asset-sources.md#recommendation). Codex or Claude agents may import both models into Unreal, place and adjust them in the game, and review screenshots, renders and clips for quality. Keep raw and derived files out of public Git and all other external tools. Both are marked NoAI: never put their meshes, textures, previews or renders in an image generator or a training set. If game use rights or a required likeness release are missing, use a free cleared substitute or make it ourselves. Missing public redistribution rights only keep the files out of public Git.
3. **Compare at 1:1.** In native Blender, use the design dimensions and match the silhouette, seams and material boundaries. Save orthographic extents and perspective camera transforms, sensor, focal length, light positions, exposure and neutral grey reference. Recreate the rig in Unreal after [surface validation](technical.md#surface-and-light-validation). Compare both dry renders to the sheet at identical framing and pixel dimensions. Overlay contours and inspect full-size crops under neutral light, then grazing light. Check the matching [realism rows](#realism-at-arms-length). Check grain direction, roughness, highlights and contact shadows.
4. **Inspect the evidence.** Open the actual reference, Blender render, packaged Unreal frame and movement clip together. Orbit the object, approach and back away through LOD changes, then exercise its function. Once the dry version passes, repeat with its approved wet state. For the board, inspect both faces, break it and refit it under work lamps and emergency light. Repeat the saved west approach, gallery and stair views with previously accepted assets present.
5. **Decide and repeat.** Target a 1:1 match. Use measurements and overlays to locate differences. Reject visible mismatches in shape, landmark placement or materials. Allow small size differences that players cannot see at playable distances if fit, collision and interaction still agree. Log reference revision, build, camera, measured delta, cause and correction. Fix visible mismatches and repeat the captures. Document any intentional deviation with its rationale and explicit art signoff. Missing evidence, unresolved visible differences, unverified game use rights or a failed dry, movement or greybox check blocks the next swap.

## Comparison protocol

When accessible, inspect the reel in motion and log representative frame positions, crop, compression and comparable features. Compare side by side at matched display size and aspect ratio without stretching. Mark absent features unscored. Keep footage out of the repository. Capture these original shots in a packaged build at the [highest supported native resolution](technical.md#native-fidelity-tests), 90 degree horizontal field of view, gameplay exposure and normal speed. Record build, hardware, preset and camera transforms for repeats.

| In-engine shot | Inspect against footage | Proposed internal gate |
| --- | --- | --- |
| West doors toward breaker, power on then off | Shadow detail, depth and exposure recovery | Four of five viewers locate the east stair within two seconds in both states |
| Gallery pan across nave during a runner dash | Motion stability, silhouette and parallax | Four of five identify the runner before it reaches cover |
| One metre from a brute breaking oak, then reload | Surface response, weight and hand contact | Review ten repetitions with no visible floating grip or premature fracture |
| Follow a walker up the east stair at dawn | Indirect light, edge shimmer and foot contact | For ten consecutive steps, track the walker’s planted sole marker relative to its tread each frame. Maximum horizontal displacement from initial flat contact through heel lift must be at most 3 cm per step. |
| Wet nave, slow strafe then walker, runner and brute approach, power on then off | Surface detail, reflection stability and separation of threats from floor | Threat recognition passes the rule below. Three reviewers find no crawling highlights or uniform gloss |

For wet shots, capture the same seed, camera path and lights with water on and off. Use the wettest point of a full siege for the wet version.

Test threat recognition with one group of five viewers for wet and another for dry. Each viewer sees both power states, with the order alternated. Use two fixed seeds with different threat orders, one for each viewing, and the same pair for the wet and dry groups. A viewer passes a state by naming all three threats before each one's first attack tell ends. At least four of five must pass in every combination of water and power. If the wet group scores lower than the dry group in either power state, repeat both groups once with new viewers. Reduce water or move the light if any combination falls below four, or if the wet group scores lower again.

Have three independent agents who did not make the work score each comparable feature as below, equal or above the reel. Require at least two equal or better votes per feature and all internal gates. Missing footage or no comparable views leaves the quality decision open. Recheck failures with identical camera paths and the [desktop performance capture](technical.md#performance-contract).
