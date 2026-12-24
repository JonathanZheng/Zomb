# Zomb | Art Direction Document

[Game design](game.md) · [Technical design](technical.md)

**Required quality floor.** Match or exceed the photographic credibility of the [reference reel](https://www.instagram.com/reel/DhBUk_eAlGP/) in playable first person views. **Footage comparison pending.** Access was unavailable. No visual attributes or passing results are inferred from the link. Keep compositions and designs original. Use the rights checks below for human source material. The following look and acceptance tests are proposed.

## Read the building in darkness

Repeat pointed arches and rib vaults along the nave to frame the far gate. Give the west stair a heavy oak organ case and the east stair a pierced stone screen. Preserve negative space around each landing so a runner reads against a wall before entering the aisle. Keep the gallery sightline open between piers.

Cool light from high lancets grazes limestone. Warm work lamps pick out repair sockets and the breaker. On failure, low emergency lanterns catch stair nosings and cast silhouettes across the approaches. Limit exposure adaptation so the outage stays visible. Let dawn reach the upper ribs first. Keep fog thin enough to see a raised arm across the nave.

Use measured stone courses, lime mortar recessed at joints and worn stair centers. Confine damp specular reflections to leaks and tracked water. Show grain along the boards, bright torn fibers at breaks and dull iron around old nail holes. Vary roughness with contact and moisture. Check scale against hands and door hardware under neutral light before grading.

## Contact and consequence

Keep sights clear of sleeves and preserve the lower center for approaching hands. Seat the supporting palm under the pump, extract a spent shell on the rear stroke and settle the muzzle before control returns. Test wide and narrow fields of view against walls. Reduced motion removes camera bob while preserving weapon recovery.

Walkers transfer weight unevenly. Runners plant before changing direction. A brute leans into a board and follows through when it breaks. Match foot plants to stair treads and align impact poses with damage events. Wood splits at contact, masonry sheds grit and cloth tears over localized wounds. Keep blood gravity-directed and off the aiming point. A reduced gore option retains recoil, torn clothing and posture cues.

## Golden pass

Require **GPT-6.3 Astra in Persistent mode** for asset work. Start only after the [greybox encounter](game.md#first-greybox-encounter) passes. Process one asset at a time. Never generate a furnished room as a single image or model. Assemble accepted parts in Unreal.

1. **Lock the target.** Create one ImageGen master for the individual asset. Derive front, back, side and top orthographic views, quarter-turn rotations, close details and a dimensioned scale key from that master. Align shared landmarks on a grid. If thickness, fasteners or handedness disagree, correct the conflicting view against the master and measured dimensions before modeling. Freeze a versioned sheet.
2. **Clear human sources.** Source professional hand rigs and human meshes, then adapt proportions, wear, clothing and grips to the approved design. Document origin, license version, modification and game distribution permissions, applicable likeness releases and attribution. Check public redistribution of raw and derived files separately, including textures, rigs and reference uploads. Keep restricted sources out of public Git and external tools. Use a cleared substitute if required rights are missing.
3. **Match at 1:1.** In native Blender, match real dimensions, silhouette, seams and material boundaries. Save orthographic extents and perspective camera transforms, sensor, focal length, light positions, exposure and neutral grey reference. Recreate the rig in Unreal after [surface validation](technical.md#surface-and-light-validation). Compare both renders to the sheet at identical framing and pixel dimensions. Overlay contours and inspect full-size crops under neutral and grazing light. Check grain direction, roughness, highlights and contact shadows.
4. **Inspect the evidence.** Open the actual reference, Blender render, packaged Unreal frame and movement clip together. Orbit the object, approach and back away through LOD changes, then exercise its function. For the board, inspect both faces, break it and refit it under work lamps and emergency light. Repeat the saved west approach, gallery and stair views with previously accepted assets present.
5. **Decide and repeat.** Target a 1:1 match. Flag dimensions outside 1% or landmark drift over two pixels on a 2048-pixel comparison crop as automatic failures. Smaller visible discrepancies still require inspection. Log reference revision, build, camera, measured delta, cause and correction. Fix and recapture until matched. Document any intentional deviation with its rationale and explicit art signoff. Missing evidence, unresolved differences, unclear rights or a failed movement or greybox check blocks the next swap.

## Comparison protocol

When accessible, inspect the reel in motion and log representative frame positions, crop, compression and comparable features. Compare side by side at matched display size and aspect ratio without stretching. Mark absent features unscored. Keep footage out of the repository. Capture these original shots in a packaged build at the [highest supported native resolution](technical.md#native-fidelity-tests), 90 degree horizontal field of view, gameplay exposure and normal speed. Record build, hardware, preset and camera transforms for repeats.

| In-engine shot | Inspect against footage | Proposed internal gate |
| --- | --- | --- |
| West doors toward breaker, power on then off | Shadow detail, depth and exposure recovery | Four of five viewers locate the east stair within two seconds in both states |
| Gallery pan across nave during a runner dash | Motion stability, silhouette and parallax | Four of five identify the runner before it reaches cover |
| One metre from a brute breaking oak, then reload | Surface response, weight and hand contact | Review ten repetitions with no visible floating grip or premature fracture |
| Follow a walker up the east stair at dawn | Indirect light, edge shimmer and foot contact | For ten consecutive steps, track the walker’s planted sole marker relative to its tread each frame. Maximum horizontal displacement from initial flat contact through heel lift must be at most 3 cm per step. |

Have three reviewers independently score each comparable feature as below, equal or above the reel. Require at least two equal or better votes per feature and all internal gates. Missing footage or no comparable views leaves the quality decision open. Recheck failures with identical camera paths and the [desktop performance capture](technical.md#performance-contract).
