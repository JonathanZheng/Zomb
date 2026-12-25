# Nave | Limestone wall bay v1

Proposed dry reference. Independent review and greybox acceptance remain open.

[Measured elevations](sheet-v1.png) · [Turns and details](details.png) · [Two bays](run.png) · [Dry master](master.png) · [Separate leak study](damp.png)

## Fit and scale

Use one **600 cm wide × 230 cm high × 32 cm deep** lift. The [nave wall](../../../Source/Zomb/Private/CathedralLayout.cpp#L454-L458) spans X 0 to 2400, Y -512 to -480 and Z 0 to 1380 cm. Four bays across and six lifts high fill that envelope. The [piers](../../../Source/Zomb/Private/CathedralLayout.cpp#L269-L280) centre on X 600, 1200 and 1800 and cover 36 cm either side to Z 840. Keep the existing window trim and routes clear. The opposite gallery wall has different heights.

Front faces into the nave. Count blocks B1 onward from the left of the front and courses C1 upward. The elevation plate uses 2 px/cm throughout, with a metre bar in four 25 cm steps. Bed heights include mortar. Read the following grid in cm from the base and left edge. Head joints are rounded to the nearest cm.

| Course | Rise | Upper bed Z | Internal head joints X |
| --- | ---: | ---: | --- |
| C7 | 37 | 230 | 96, 140, 241, 314, 350, 458, 488, 542 |
| C6 | 36 | 193 | 84, 170, 274, 328, 418, 446, 513 |
| C5 | 35 | 157 | 101, 153, 250, 307, 411, 463, 553 |
| C4 | 33 | 122 | 79, 145, 271, 328, 432, 474 |
| C3 | 31 | 89 | 91, 159, 224, 318, 366, 460, 507 |
| C2 | 30 | 58 | 62, 144, 247, 289, 356, 443, 483 |
| C1 | 28 | 28 | 95, 156, 237, 326, 374, 421, 473, 511 |

Allow about 9 to 12 mm of gritty lime mortar recessed 5 to 8 mm. The worn shoulders widen the shadow. Vary arris loss locally. Keep the lowest stones smoother at boot height, with dust in the pits.

## Registration and repeat

Use the grid for dimensions and the dry master for surface character. The master is slightly tall. Its bed lines at y 0, 133, 263, 390, 510, 620, 729 and 832 px map to the measured courses from the top. Rear X is 600 minus front X. Top has front below. Each end shows one stone per course. Both 45 degree projections use the same front and end strips.

Keep the pale upper-right chip on C2 B7 at X 478, the shallow scoop on C5 B5 near X 390 and the diagonal dressing on C6 B3. The C7 B6 fissure runs from about X 420 to 447 at the bed. These are face losses only. The reverse stays sound. The separate damp edit shows a drip at that bed and a trace down C6 into C5. Keep all sheltered copies dry. Judge dry and grazing light first.

The two-bay study puts the join at x 900 px. Snap on pier centres and maintain bed levels. For each neighbour shuffle block widths within each course, changing the head positions on both faces together. Replace C7 B6 and C2 B7 with intact faces. Move or omit the tooling on C7 B2, C6 B3, C5 B4, C3 B6 and C2 B5. Change the pitted C3 B8 and rubbed C1 B2 and B3. Above the piers carry alternate courses across the join by splitting a single matching face at the boundary. Avoid repeating the pair as a tile.

## Source and limits

Codex with OpenAI ImageGen generated the original master from text and edited that image for damp. No outside asset, scan or paid input. Both game adaptation and public inclusion use project-generated work with no third-party asset license required. Swift and AppKit assembled the plates from master crops. Rear and top use rearranged samples within the registered joint grid. Ends sample outer blocks. Turns use parallel projection with a darker return. Details enlarge 205 px square crops.

Some pores recur on the secondary faces and the side strips reuse front grain. Tool strokes are unusually parallel in places. The enlarged details soften and the damp edit changes fine grain away from the leak. Use it only for moisture placement. Mortar depth is a design target. These studies cannot establish relief in grazing light, true material response or repetition from gameplay cameras.

## ImageGen prompts

**Dry master**

Very wide landscape 2.61:1. A single edge to edge orthographic conservation survey photograph, straight on, of a six metre wide by 2.30 metre high section of ancient cathedral interior ashlar limestone wall. Wall fills entire frame, no surroundings, no floor, no border. Exactly seven complete horizontal courses of roughly equal height, about nine or ten stones across each course with varied lengths in irregular running bond. Very thin recessed warm grey gritty lime mortar 9 mm, level beds. Large hand dressed pale buff grey fine oolitic limestone blocks with slightly varied warm and cool hues, centuries of wear, small chipped arrises with fresh pale interiors, scattered shallow diagonal chisel strokes and uneven hand tooling clearly legible on some blocks, fine pores and local pitting, smoother rubbed lower faces, restrained soot in crevices, faint old dry water traces. One small hairline fissure in an upper stone. Entirely bone dry matte. Neutral soft daylight from upper left, even exposure, high fidelity sharp real tactile photography. No stylization, no bevels, no decorative features, no writing.

**Damp edit from the dry master**

Keep this exact photograph pixel registered. Do not change a single stone, crop, lighting or colour. Only add a narrow dark damp trail emerging directly from the existing diagonal crack on the sixth block of the top course at 72 percent across. Small broken glints and a hanging drip along the bed below that crack, capillary spread in mortar, thin irregular darkened runnel down the next two courses fading out. Keep all other stone dry.
