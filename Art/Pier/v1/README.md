# Nave | Dry limestone pier and rib v1

[Master](master.png) · [Measured sheet](sheet.png) · [Left and right turns](turns.png) · [Base and bed](lower.png) · [Bell and springing](upper.png)

Use the [layout](../../../Source/Zomb/Private/CathedralLayout.cpp#L215-L295) for registration, the sheet and dimensions below for cuts, the master only for the three named losses and foot grime and the details for grain. The surface key overrides all shaft wear in the master and turns. Sheltered stone stays dry with both water masks at zero.

![Measured cuts and assembly](sheet.png)

## Register the modules

All dimensions in cm except surface losses and mortar. Centre each piece on X 600, 1200 or 1800. Place its rear datum at absolute Y 480, with depth increasing into the nave. Mirror placement across Y 0. Each pivot sits at the lower bed on that datum. Front means looking from the nave. The back is the flat mating plane, shown detached. At the gallery it can be exposed. Dress it flat and carry the beds around.

| Piece | Floor Z | Width × depth | Cut |
| --- | --- | --- | --- |
| Plinth | 0 to 106 | 96 × 70 | Clip both front corners 16 × 16. Bed at 42. Start moulding at 86. |
| Shaft | 106 to 806 | 72 × 54 | Clip 12 × 12 for a 48 face and 42 returns. Use panel 06, including joints. |
| Capital | 806 to 838 | 110 × 86 | Centre at absolute Y 448. Clip 18 × 18. Rear extends 11 behind datum. |
| Transverse rib | axis 838 to 1331.19 | 42 × 44 | Cut 8 × 8 from both soffit corners. Maintain 26 flat underneath. |

Model the roll, hollow, bead and bell as smooth curves as drawn in panel 03. Omit the extra thin fillets around the photographic roll and bead. For the foot, read half width and front projection together. Ease from 48/70 at Z 86 to 43/63 at 91 and scoop to 38/57 at 96. Round the lip to radius 4 with maximum 41/60 at 100. Return through 38/57 at 104 to 36/54 at 106. Follow this around the two facets. For the capital use a radius 3 neck bead centred at Z 809, then a concave bell from 36/54 at 812 to 50/70 at 830. Set a 2 high fillet below the 6 high abacus. Retain the solid shaft collision through Z 840. End visible stone at each mating bed. Keep all collision on the existing masses.

Snap the [limestone lifts](../../Limestone/v2/README.md) behind the north piers every 600 along X and 230 up Z. Hide the capital tail in the wall. Leave the south gallery open above the rail, with no continuous ashlar backing. End ribs at X 20 and 2380 belong to the end walls and are outside this pier module.

Use shaft schedules B, A, C from west to east on the north and C, B, A on the south. A uses 17 rises of 39 and one of 37. B repeats 34, 42, 40, 38, 41, 39 three times with a final 37 replacing the last 39. C reverses B. Each totals 700. Panel 01 shows A.

## Strike the arches

Use a single circular arc on each side, pointed only where the halves meet. Cut both edges of every voussoir concentrically. The greybox chords are clearance references only. Start with a horizontal bearing. Divide the axis angle from that bearing to the near edge of the key equally between the wedges. Run every internal bed through the circle centre, normal to the curve. Cut the key as one stone across the apex. Dimensions below govern over line weights.

**04 | Transverse rib.** In the YZ plane strike the positive Y half from Y -142, Z 740 and mirror for the other half. Use radii 586, 608 and 630 for soffit, axis and outer edge. Lay the first stone flat on the abacus at Z 838 from absolute Y 435.75 to 480.33, axis 458.05. The red plan outline shows this seat. Use 16 wedges each side and key joints crossing the axis at Y ±27. Crown axis Z 1331.19, outer tip 1353.79. Fit the vault web to the curved back, keeping the diagonal ribs and ridge separate.

**05 | South openings.** Keep X 600 to 1040 and 1360 to 1800, sill to Z 112 and lintel from 378 to 460. Set 22 wide trim at Y 473. For each X centre (820 and 1580), strike the right half from 20 left of centre at Z 185 and mirror for the left. Use radii 214, 226 and 238. Lay flat at Z 256 across offsets 181.88 to 207.16. Use seven wedges per half with key beds at axis offsets ±16. The crown axis at Z 410.11 puts the outer tip at 422.16 against the lintel face.

Tie the inner seats into the centre block with limestone corbels at X 1040 and 1360. Each projects 46 into the opening and tails 20 into the block. Cut the underside from the wall at Z 204 to the nose at 246, then a 10 high lip. Depth runs Y 462 to 514. The seats cover X 1001.88 to 1027.16 and 1372.84 to 1398.12. At the outer shafts use 40 wide bearing stones at X 604 to 644 and 1756 to 1796, Z 246 to 256 and the same depth. Bond into the shaft and sill wall plane.

**Clearance check.** For each [greybox rib box](../../../Source/Zomb/Private/CathedralLayout.cpp#L42-L51), offset the axis toward the opening by half its depth and extend both ends by 1 along the chord. The farthest point from the new circle centre on each resulting straight edge is an endpoint. All endpoint distances are below the new soffit radius by at least 2.64 on the main rib and 0.93 on the low arches. The new curves therefore leave the old opening clear. Their crown axes rise by 11.19 and 16.11 respectively. The low arches are decorative over a continuous wall sill. Supports stay within the pier row depth over this blocked strip, away from both stairs and the south return route.

Opposing feet leave 820 clear, adjacent feet 504 and shafts 528. At the [gallery](../../../Source/Zomb/Private/CathedralLayout.cpp#L316-L322), the low arch ends below the slab underside at 460. Above the rail at 592 the 528 gaps remain open to the capitals at 806. The cap tail ends at Y 491 over the curb, short of the walking side at 498. Even its underside clears the deck by 306. These are drawing checks only.

## Surface key

Ignore all photographic shaft stains and the clean, even finish. Match the wall's aged pale cream limestone. Build uneven soot, dry runs and grime in a separate layer across beds and around corners. Feather them out within faces. Never end a stain at a joint or arris. Vary tone subtly within each stone, without alternating block colours. Recess faces independently by 0 to 5 mm inside the 72 × 54 envelope. Scatter shallow losses along beds and worn corners. Mix faint interrupted tooling directions from stone to stone. Keep planar beds with 3 to 6 mm lime lines recessed 0 to 5 mm, locally 8 mm where fill is lost. Let some joints almost disappear. Rub exposed arrises by 1 to 2 mm intermittently. Break up sparse shallow dressing strokes, varying direction. Avoid a continuous bevel or colour changes by course.

Reserve the right lip loss at Z 100 (about 120 mm wide and 22 mm deep), left bed flake at 574 and right facet bite near 689 for the north centre pier. Limit shaft chips to 6 mm deep. On the west pair omit the lip loss and nick one abacus corner 9 mm deep. On the east pair move small losses to the side returns. Vary contact independently on opposite faces. Feather boot dust over the lower 15 cm with occasional scuffs past the first bed. Polish the approached edge from 95 to 145 cm. Carry smoke from wall to bell and rib in uneven veils across joints. Shift its centre and width at each bay. Apply those fields across assembled stones independently of block colour.

## Evidence and limits

OpenAI ImageGen used the project's [limestone master](../../Limestone/v2/master.png) as the sole input to the pier master. Each photographic pair is a separate native generation from that pier master. No enlarged crops. The dimensioned drawings are original vector constructions rendered with librsvg. All sources are project work for game adaptation and public redistribution. No outside asset, fee or third-party asset license.

The photographs compress shaft height and exaggerate the bell. The turns show depth but the angles are approximate, bed counts drift and the background repeats a conspicuous wall break. Several grey patches stop at joints and must be discarded. The close views invent fossils and small nicks, and the spring mortar looks too wide. The upper view omits the diagonal ribs. Panel 03 controls the mouldings over the small elevations. Independent review, physical scale, grazing light, gallery sightline, collision and movement checks remain open.

## ImageGen prompts

**master**

Use this wall photograph as limestone and masonry reference. Tall extremely narrow portrait 1:3 heritage survey photograph of ONE entire slender medieval Gothic cathedral engaged wall pier from floor through capital with only first short start of ONE transverse arch projecting toward camera. Shift lens, straight verticals, slightly off front 30 degrees showing depth. Same dry pale cream limestone wall behind, fine near flush joints. Shaft 72 cm wide and eight metres tall, nineteen tall single stone courses, plain broad flat front with two broad flat chamfered corners and flat returns, no colonnettes. Tall polygonal plain plinth 96cm wide one metre high, simple worn torus and hollow at its top, grey rubbed boot grime and one chipped lip. Compact plain polygonal flared moulded capital with thin neck ring and flat abacus 110cm wide. One narrower chamfered stone rib above. Soft irregular smoke soot crossing joints above, scattered tiny chips, faint interrupted tooling, smooth hand wear. Neutral diffuse side daylight, photographic clarity, matte, dry. No decoration, no people, no text, no repeated marks or bevelled blocks.

**lower**

New native macro conservation photography of the same pier. Two equal square photographs side by side, wide diptych. Left: oblique closeup of the front right facet at top of plinth, the broken projecting torus and chipped hollow below it exactly as pictured, field 47 cm. Right: 25 cm field of a single horizontal hairline pale lime bed joint crossing the flat shaft and turning onto chamfer, one tiny missing flake and a veil of subtle grey hand grime crossing the joint. Show dry fine creamy limestone grains, small fossils, broken traces of hand dressing in different directions almost worn smooth, light dust, crisp granular fracture, exquisite optical sharpness throughout. Neutral soft raking daylight. No labels or borders.

**upper**

Two new sharp close photographs of the very TOP of this exact dry pier taken from scaffolding. Wide diptych side by side equal square panels. Left panel: tight oblique detail of the plain capital from double neck bead across broad concave polygonal bell to overhanging thin flat abacus, one front corner, light chipped edges. Right panel: look slightly DOWN across the top slab where the single 42 cm wide chamfered rib rises from a fine bed of pale mortar and curls forwards away from wall. Show first two wedge stones with thin radial joint. Smoke grey dry soot feathering across joints on rib and wall. Dry matte pale cream fine limestone like original, subtle pores, faint fragmentary tools, irregular wear and grime, neutral diffuse daylight. Crisp conservation record. No writing.

**turns**

Portrait diptych of two full height photographs side by side of this same very tall and slender wall pier, base to first few stones of projecting rib. Move camera far around the pier. LEFT photograph taken from the LEFT at 55 degrees showing the full depth of the left return. RIGHT photograph from the RIGHT at 55 degrees showing full depth of right return. Real converging perspective along wall with angled courses, opposite vanishing points. Both show broad flat front, narrow chamfers and deep flat side, flared plain capital, same right front chipped base torus (near on right view, far on left). Keep eighteen courses and dry continuous foot grime over joints, smoke veils at top, identical pale fine limestone. Natural diffuse side light, high resolution conservation survey. No text.
