# Zomb | Art Direction Document

[Game design](game.md) · [Technical design](technical.md)

**Required quality floor.** Match or exceed the photographic credibility of the [reference reel](https://www.instagram.com/reel/DhBUk_eAlGP/) in playable first person views. **Footage comparison pending.** Access was unavailable. No visual attributes or passing results are inferred from the link. Keep compositions and designs original. Use the rights checks below for human source material. The following look and acceptance tests are proposed.

## Read the building in darkness

Repeat pointed arches and rib vaults along the nave to frame the far gate. Give the west stair a heavy oak organ case and the east stair a pierced stone screen. Preserve negative space around each landing so a runner reads against a wall before entering the aisle. Keep the gallery sightline open between piers.

Cool light from high lancets grazes limestone. Warm work lamps pick out repair sockets and the breaker. On failure, low emergency lanterns catch stair nosings and cast silhouettes across the approaches. Limit exposure adaptation so the outage stays visible. Let dawn reach the upper ribs first. Keep fog thin enough to see a raised arm across the nave.

Use measured stone courses, lime mortar recessed at joints and worn stair centers. Trace every damp reflection to a [visible water source](#water-and-revealing-light). Show grain along the boards, bright torn fibers at breaks and dull iron around old nail holes. Vary dry roughness with contact and wear, then add moisture as a separate layer. Check scale against hands and door hardware under neutral light before grading.

## Realism at arm's length

Zombies and every other asset must look highly realistic at the closest distance play allows. Until the greybox fixes those distances, inspect hands at 0.35 m and everything else at 0.5 m. Each row must pass dry, in full-size crops and in motion. Judge materials against rights-cleared photographs or scans as well as the generated sheet. All distances and counts here are proposals.

| Subject | Required detail | Fails if |
| --- | --- | --- |
| Zombie skin | Pores, creases and veins in the surface, uneven pallor and bruising, softer light through ears and nostrils | It reads as wax, plastic or grey paint, or pores vanish at the inspection distance |
| Eyes and teeth | Separate cornea, iris and wet lid line. Individual teeth with gums, stains and a dark mouth interior | Eyes glow without a light source, gaze is fixed through a head turn, or teeth form one strip |
| Wounds | Layered skin edge, tissue and clotted blood with real depth. Fresh blood glossy, dried blood dull | A wound is a flat decal in side view, or it stretches when the limb bends |
| Hair | Broken hairline, clumps and stray strands that keep their volume as the head turns | Scalp shows through card gaps, or edges crawl or flicker on approach |
| Zombie cloth | Weave, seams, hems and thickness at tears. Weight and folds follow the pose | Cloth passes through the body, or looks painted on |
| Deformation | Clean shoulders, elbows, hips, neck and jaw through raised arms, lunge, crouch, bite and fall | Joints collapse, twist or lose volume in any frame of those clips |
| Silhouette | Distinct walker, runner and brute outlines with uneven posture and wear | Fewer than four of five viewers can name each type from a black cutout at 15 m, or two identical bodies share a saved view |
| Player hands | Nails, knuckle creases, tendons and grime that change with grip. Firm contact on every held item | Fingers float or sink into the weapon, or skin smears at the wrist |
| Stone | Tool marks, chipped edges and recessed mortar, with wear where people walk | Edges are razor sharp, or a texture repeat is visible in a saved view |
| Oak | Grain follows each board and wraps onto the end grain. Breaks show fibers with depth | Grain ignores the cut, or both faces share one texture |
| Iron | Forged edges, scale, rust at joints and polish only where touched | It looks uniformly shiny, or rust reads as bare metal |
| Furnishing cloth | Visible weave, frayed edges, thickness and folds that respond to gravity | Edges are paper thin, or the weave shimmers during a slow approach |

Put large and medium forms in geometry and only fine relief in normal maps. Meet the [texture density test](technical.md#surface-and-light-validation) at these distances.

## Water and revealing light

Water sharpens good surfaces. It cannot rescue weak ones. Accept every asset fully dry first, under neutral light with fog, grading and wetness off. Then sweep a grazing light across it, still dry. Only then judge the wet version. A dry failure stays a failure however good the wet frame looks.

**Give water a cause.** Rain falls outside and enters only through a broken lancet, roof hole or open doorway. Leaks run down from a visible crack, darken the stone along their path, drip from an edge and collect at a low point. Puddles sit in worn slabs with thin, irregular damp edges. Infected arriving from outside carry soaked hems, streaked skin and short wet trails. Everything sheltered stays dry.

**Change the right properties.** Porous stone, oak and cloth darken as they soak. Damp surfaces become smoother but keep their relief. Only standing water levels it out. Skin gains beads and streaks, and bare iron gains a film without darkening like stone. Water never makes a surface metallic. Drips land where ripples appear.

**Aim light across form.** Use low lancet light to graze stone courses, wet stair edges and oak grain. Use a restrained rim from windows or lanterns to separate heads, shoulders and hands from dark piers. Each highlight needs a plausible source. Reflections should break up with ripples and roughness. Do not use mirror floors.

**Protect the fight.** Keep the stair landings, repair thresholds and floor behind approaching threats mostly matte. As a starting proposal, limit standing water to 15% and all visibly wet floor to 35% of the floor in each saved view. Rain, drips and highlights must not cover attack tells, the reticle or stair markings. No cue may depend on seeing a reflection.

The look and cost of this water are untested proposals. Accept them only through the [wet and dry comparison](#comparison-protocol) and [cost measurements](technical.md#surface-and-light-validation).

## Contact and consequence

Keep sights clear of sleeves and preserve the lower center for approaching hands. Seat the supporting palm under the pump, extract a spent shell on the rear stroke and settle the muzzle before control returns. Test wide and narrow fields of view against walls. Reduced motion removes camera bob while preserving weapon recovery.

Walkers transfer weight unevenly. Runners plant before changing direction. A brute leans into a board and follows through when it breaks. Match foot plants to stair treads and align impact poses with damage events. Wood splits at contact, masonry sheds grit and cloth tears over localized wounds. Keep blood gravity-directed and off the aiming point. A reduced gore option retains recoil, torn clothing and posture cues.

## Golden pass

Split asset work by tool. **Codex on GPT-6.3 Astra** makes the ImageGen reference sheets. **Claude agents** do the modelling, Unreal import and comparison. Send a sheet error back to Codex for a new version instead of guessing in the model.

Start only after the [greybox encounter](game.md#first-greybox-encounter) passes. Process one asset at a time. Never generate a furnished room as a single image or model. Assemble accepted parts in Unreal.

1. **Lock the target.** Create one ImageGen master for the individual asset. Derive front, back, side and top orthographic views, quarter-turn rotations, close details and a dimensioned scale key from that master. Align shared landmarks on a grid. If thickness, fasteners or handedness disagree, correct the conflicting view against the master and measured dimensions before modeling. Show the asset dry under neutral light, with any wet state on a separate view. Freeze a versioned sheet before handing it to Claude.
2. **Clear human sources.** Source licensed professional hand rigs and human meshes for player hands and zombies, then adapt proportions, wear, clothing and grips to the approved design. Document origin, license version, modification and game distribution permissions, applicable likeness releases and attribution. Check public redistribution of raw and derived files separately, including textures, rigs and reference uploads. Keep restricted sources out of public Git and external tools. Use a cleared substitute if required rights are missing.
3. **Match at 1:1.** In native Blender, match real dimensions, silhouette, seams and material boundaries. Save orthographic extents and perspective camera transforms, sensor, focal length, light positions, exposure and neutral grey reference. Recreate the rig in Unreal after [surface validation](technical.md#surface-and-light-validation). Compare both dry renders to the sheet at identical framing and pixel dimensions. Overlay contours and inspect full-size crops under neutral light, then grazing light. Check the matching [realism rows](#realism-at-arms-length). Check grain direction, roughness, highlights and contact shadows.
4. **Inspect the evidence.** Open the actual reference, Blender render, packaged Unreal frame and movement clip together. Orbit the object, approach and back away through LOD changes, then exercise its function. Once the dry version passes, repeat with its approved wet state. For the board, inspect both faces, break it and refit it under work lamps and emergency light. Repeat the saved west approach, gallery and stair views with previously accepted assets present.
5. **Decide and repeat.** Target a 1:1 match. Flag dimensions outside 1% or landmark drift over two pixels on a 2048-pixel comparison crop as automatic failures. Smaller visible discrepancies still require inspection. Log reference revision, build, camera, measured delta, cause and correction. Fix and recapture until matched. Document any intentional deviation with its rationale and explicit art signoff. Missing evidence, unresolved differences, unclear rights or a failed dry, movement or greybox check blocks the next swap.

## Comparison protocol

When accessible, inspect the reel in motion and log representative frame positions, crop, compression and comparable features. Compare side by side at matched display size and aspect ratio without stretching. Mark absent features unscored. Keep footage out of the repository. Capture these original shots in a packaged build at the [highest supported native resolution](technical.md#native-fidelity-tests), 90 degree horizontal field of view, gameplay exposure and normal speed. Record build, hardware, preset and camera transforms for repeats.

| In-engine shot | Inspect against footage | Proposed internal gate |
| --- | --- | --- |
| West doors toward breaker, power on then off | Shadow detail, depth and exposure recovery | Four of five viewers locate the east stair within two seconds in both states |
| Gallery pan across nave during a runner dash | Motion stability, silhouette and parallax | Four of five identify the runner before it reaches cover |
| One metre from a brute breaking oak, then reload | Surface response, weight and hand contact | Review ten repetitions with no visible floating grip or premature fracture |
| Follow a walker up the east stair at dawn | Indirect light, edge shimmer and foot contact | For ten consecutive steps, track the walker’s planted sole marker relative to its tread each frame. Maximum horizontal displacement from initial flat contact through heel lift must be at most 3 cm per step. |
| Wet nave, slow strafe then walker, runner and brute approach, power on then off | Surface detail, reflection stability and separation of threats from floor | With water on and off, four of five viewers name each threat before its first attack tell ends. Three reviewers find no crawling highlights or uniform gloss |

For wet shots, capture the same seed, camera path and lights with water on and off. Use different viewers for each version so memory does not help. If the wet version scores lower on threat recognition, reduce water or move the light.

Have three reviewers independently score each comparable feature as below, equal or above the reel. Require at least two equal or better votes per feature and all internal gates. Missing footage or no comparable views leaves the quality decision open. Recheck failures with identical camera paths and the [desktop performance capture](technical.md#performance-contract).
