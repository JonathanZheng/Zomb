# Nave | Worn limestone flags v1

[Dry master](master.png) · [Walking east](walk.png) · [Native close views](details.png) · [Separate leak study](damp.png)

![Measured plan, turns and sections](sheet.png)

## Read the cuts

Use [CathedralLayout](../../../Source/Zomb/Private/CathedralLayout.cpp#L420-L462) for space and routes, the measured sheet for cuts and relief, the master for dry colour, polish and landmark placement, and the close views for grain and the **missing** corner. The walking view governs light across the wear only. Keep the [wall](../../Limestone/v2/) and [pier](../../Pier/v1/) dimensions wherever the photographs disagree.

Place the master once at X 1008 to 1392, Y -130 to 126 cm. North is up. The design scales the generated field to **384 × 256 cm** at 4 px/cm to fit five courses around the centreline and keep the longest stone under two metres. Ignore partial seams within 5 cm of the image edges. The plan governs installed joints. The sheet shows the sample boundary only. Run flags through that boundary as drawn and shift the row 1 head at local X 276 to 280 cm. Front looks north, rear south, west side east. Both obliques show the detached 10 cm stone layer.

Read lengths inside each flag and widths down the right in cm, including half a joint per edge. Row 3 runs from Y -28 to 28. Keep its west hairline from local (4,102) to (52,158), the lost northwest tip of its second stone at (194,102), and the finer replacement at its east end. Keep the small shell in row 5 unique. Elsewhere use mostly 64 to 137 cm lengths with shorter closures. Bed in 3 cm lime above 27 cm backing. Keep the existing 40 cm floor mass. Collision stays one flat plane at Z 0. Cut joints, chips, wear and low points into visible geometry at or below that plane.

| Detail | Target in mm |
| --- | --- |
| Dusty lime | 4 to 7 wide, 1 to 3 recessed. Fill flush at thresholds |
| Adjacent faces | Usually 0 to 2 offset. Absolute walking lip 5 including local losses |
| Chip | 80 × 60 footprint, 4 deep at broken tip, feather to zero. No loose shard |
| Track | 2 to 3 deep over 900 across. Carry the hollow out through both ends with no closed basin |
| Sill pocket | 6 to 8 deep in the two large basins, 3 to 4 in the small ones. Ease down over the full footprint without a raised rim |

**Surface rule overrides every photograph.** Leave many flags nearly unpitted. Group a few irregular pores loosely, with fewer on worn tracks. Omit evenly scattered round holes, seeds and repeated shells. Keep corners square except for occasional broken edges. The white glare in rows 1 and 3 and in the walking view comes from reflected light. Exclude it from base colour and painted polish. Start dry roughness at 0.80 to 0.90 on untouched stone and 0.60 to 0.70 along the most worn track. Check under neutral and grazing light in engine.

The close views read clockwise from upper left as gritty joint, concave break, plinth return and worn path. Keep square planes with isolated nicks. Retain fine interrupted dressing near edges and smooth the peaks under boots. Use the wall's fine limestone grain with a slightly darker, greyer body. Carry dirt across mortar and onto the next face.

## Ground floor

![Bond, wear and water exclusions](plan.png)

Each pixel spans 2 cm. Lay the 2400 × 960 nave and 2400 × 480 south aisle continuously through both forks. Scribe the edge rows around the six 96 × 70 feet at X 600, 1200 and 1800, absolute Y 410 to 480. Follow the two 16 × 16 clipped corners with fitted returns. Stop against the screen at X 600 to 1800, Y 480 to 514. Merge narrow offcuts into the adjacent flag.

Use the whole drawing as one bond. Step beds by 5 to 15 cm at irregular head joints. Vary courses from 40 to 80 cm before fitting around the screen. Stagger adjacent heads at least 15 cm except at the broken tip, where X 1210 meets X 1202 across Y -28. Carry the same bond through the master edges and bay lines. Aim for about ten replacements in the ochre patches, eight hairline cracks and twelve settled flags across the whole floor. Keep repairs in the same colour family and let settled edges drain outside the four basins. Offset and turn grain per slab, keep one quarry tone and paint long scuffs and dust in floor coordinates. Never stamp the master. From the gallery check for repeated cracks, aligned head joints, alternating colour and identical polish at each pier. Break any cadence by moving individual joints and changing tooling.

Burnish the Y 0 route most strongly. Narrow the rub around X 225 and 2175 into the Y 380 stair mouths and widen it at each turn. Scuff the west board pickup at Y -250 and fan the lighter Y 740 aisle track towards the vestry (90,740), breaker (2310,740) and plank stops at Y 866. Keep grit tight against the screen and plinths.

## Water exclusions

Dry means both masks zero. Only the four dark blue shapes may pool. Each requires a visible broken north lancet and rain spilling from its sill. Use one for the leak study. Let the fringe follow hollows across joints and put ripples under falling drops. Dimensions below are outer limits in cm. Clip the damp footprint at the wall and keep the entire spread north of Y -320, clear of pier feet.

| Centre X, Y | Standing water | Total damp envelope including pool |
| --- | --- | --- |
| 810, -425 | 180 × 90 | 250 × 150 |
| 990, -440 | 70 × 40 | 110 × 75 |
| 1410, -442 | 60 × 36 | 100 × 70 |
| 1590, -420 | 160 × 95 | 230 × 150 |

Light teal marks damp stone. Allow the two fans inside the west doors and side gate only during a breach with visible rain. No pool or collecting hollow at either door. Leave intact bays, the southern nave, the covered south aisle and vestry dry.

Peach protects both end strips 390 cm deep including repair thresholds and stair forks, the full Y -208 to 208 lane and the Y 620 to 860 return. Extend protection through both exterior 900 × 416 approaches. No collecting depressions or standing water there. Keep roughness at least 0.5 even when damp. A breached door may dampen its threshold. Keep both enclosed stairs including turns and landings dry. End trails before them.

Apply the [water rules](../../../docs/art.md#water-and-revealing-light) to visible floor pixels in **each saved view** at peak wetness of a full fixed-seed siege. Keep standing water below 15% and all visible wetness including pools and overlapping trails below 35%. The review estimates peaks around 7% and 22% from nine projected views. These are estimates only. Measure in engine including both breached doors and shrink the masks wherever either limit is reached. Use [separate masks](../../../docs/technical.md#surface-and-light-validation) outside source textures. Linear wetness 0 to 1 darkens by porosity and lowers roughness. Only standing water flattens normals and blends Specular toward 0.255. Keep metallic unchanged.

## Evidence and limits

Original project reference. OpenAI ImageGen produced the master (1536 × 1024) and three independent edits using only that master. Details (1254 square) are native generations, walking view 1672 × 941 and leak 1536 × 1024. Original measured drawings use project dimensions and traced joint positions, drawn with ReportLab and rasterised with PyMuPDF. No third-party assets or separate asset licenses. Project use and public redistribution under the OpenAI output terms.

The master and walking view make the spall look raised. Remove it. Pits are unusually even and the shell conspicuous. The close joint has seed-like debris, the oblique rub softens in front and the pier facet is too broad. The walking view stretches the nave, repeats piers and shifts seams. The leak has bead-like drops and a pool edge too closely aligned with the slab. Window, wall and pier profiles in these edits are incidental. The drawings simplify joint wander. Gallery repetition, relief in motion, collision, mask coverage and lighting remain untested. Independent review requested corrections to the bond, surface and water plan. Recheck pending.

## ImageGen prompts

**master**

Landscape 3:2 archival colour photograph, strictly vertical straight down, rectified, of a 4.8 by 3.2 metre patch of authentic ancient cathedral nave paving. Floor alone fills image. Five or six continuous horizontal courses varying in height, staggered joints, each row has four to six large oblong hand squared limestone flags mixed lengths. Flat planes, sharp square irregular edges, extremely thin uneven recessed dusty grey lime joints just 5 mm. Same warm grey buff fine limestone throughout, slightly darker and greyer than creamy Caen wall stone. No alternating colours or bevels. Centuries of boots have very subtly dished and burnished a broad horizontal walking track across several stones in the middle, faintly catching diffuse left window light, grey dirt and scuffs flowing across joints. One fine diagonal fracture on left, one small angular corner spall at a T near centre, one discreet less worn repair on right. Dry grit in seams, tiny fossil pits and faint interrupted tooling survive at margins. Bone dry. Quiet natural documentary realism, incredibly sharp, neutral soft daylight, no dramatic lighting, no borders, objects, words or graphics.

**details**

A square contact sheet, four equal new ultra-sharp close conservation photographs, clean 2x2 grid edge to edge without borders or text. This exact dry floor, matching warm grey limestone, fine pores, optical macro detail, crisp natural focus, subtle neutral side daylight. Upper left: just 18 cm field across a narrow irregular T joint, 5 mm gritty recessed grey lime with trapped dust and a couple tiny seeds. Upper right: 32 cm field oblique close up of central T corner fracture from source but chip is MISSING leaving a shallow jagged concave triangular scar and raw pale grain beneath dark surface, no raised fragment. Lower left: look almost horizontally over the dished walking strip, 110 cm field, skim light describing a subtle smooth shallow hollow worn across a worn seam with a faint diagonal hairline fracture, satin boot rub dry and bone matte at edges. Lower right: 145 cm field architectural detail looking down at floor cut tight around base of square pale cream limestone cathedral pier projecting 70 cm from a pale ashlar wall, straight sided with flat 45 degree clipped front corner, no mouldings, grey dust and black scuffs gathered against both wall and foot. No bevelled paving, no moisture.

**walk**

New landscape conservation photograph of exactly this cathedral floor seen in deep perspective from the LEFT end looking RIGHT down the worn stripe, at walking human eye height 155 cm, lens pitched down 22 degrees. Long seams converge to distant end of nave. Floor fills 90 percent. Large long flat warm grey limestone slabs with nearly flush tight seams, no bevels. Fine diagonal crack runs across foreground flag, small missing triangular chip on left seam in middle distance, burnished shallow wear catching soft light from high left, pale polygonal pier feet along margins at 6 metre intervals. Broad empty 9.6 m wide medieval nave, no furniture or people. No wetness. Subtle real dry matte stone, crisp grain, natural neutral light, no grading.

**damp**

Landscape single documentary photograph of this same flat grey limestone paving near the north wall of a medieval cathedral. Show a small leak with visible cause. Upper left a broken leaded window with missing panes, streaks of rain coming through it, dripping from projecting stone sill 2 metres up a creamy limestone ashlar wall, tiny distinct droplets falling in air all the way to one small irregular shallow puddle only 60 cm across in worn dish near wall. One delicate ripple under drip. A thin ragged edge of damp stone crossing tight seam. Mostly DRY floor fills lower two thirds, just 5 percent of floor wet, no other sheen. Cool overcast daylight, authentic understated colour, 3/4 perspective, exact fine stone texture and tightly fitted squared large flags of reference, no lettering.
