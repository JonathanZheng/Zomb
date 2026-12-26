# West doors | Dry oak and forged iron v1

[Inside master](master.png) · [Two turns](turns.png) · [Close studies](details.png) · [Measured sheet](sheet.svg)

Proposed for independent review. The [game layout](../../../Source/Zomb/Private/CathedralLayout.cpp#L120-L165) and [door assembly](../../../Source/Zomb/Private/ZombCathedral.cpp#L188-L320) govern the opening, grille, uprights, repair and hits. Use the drawing for everything measured, including the rear and the order of parts. Use the master for colour, the left foot stain and the taper of the straps. The turns show depth only. Use the close views for surface and seating. The [existing board](../../Oak/board/) and [oak reference](../../Oak/v3/) govern both lighter boards, including holes, grain, ends and break.

![Front, exterior, section, plan, ironwork and breach sequence](sheet.svg)

## Fit in centimetres

Look west from the nave. X increases into the nave, +Y is left and Z starts at the level floor. Centre the 300 square opening on the origin. Stone runs from X -32 to 0, returns start at Y ±150 and the face trim spans |Y| 150 to 166. Keep the threshold level and dry. No rain or leak appears in the study.

* Hang two 146 × 184 × 8 leaves from Z 2 to 186 at X -18 to -10. Allow 3 at each jamb and 2 at the meeting edges. Follow elevation A for the unequal plank widths. House two 12 high transverse ledges flush into each rear face and clinch the strap nails through them. Keep the backs distinct from the fronts.
* Turn each leaf 90° towards the exterior about X -18, Y ±147. Use a 3 diameter pin in a 6 diameter rolled eye, 18 tall, centred at Z 30 and 170. Wrap the 1.2 thick strap around the hinge edge to the nave face. Recess it flush behind the fixed uprights, leaving 0.5 clearance. Taper from 10 to 4 over 103 with a round tip. Offset individual nail centres as drawn. Keep scale in hollows, oxidation at seams and a thin polished line at the bearing.
* Ten 8 × 6 × 106 bars stand at X -16, Y -135 through 135 every 30, Z 247. The 9 × 300 × 10 rail centred at X -16, Z 193 leaves 2 over the oak. These stay fixed. The grille must read against the approach even when both leaves turn away.
* Keep the two fixed 7 × 8 × 192 uprights centred at (-6, ±130, 96). Recess the socket plates into their front faces at X -2.5. Board centres are (0, 0, 132) and (0, 0, 74), spanning Z 111 to 153 and 53 to 95. Drive through the oak into the socket from +X. Use a tapered square shank with 5.5 purchase and a low irregular rose head seated directly in crushed fibres. No loose square washer. Allow a replaceable liner in the upright for the two hole registrations.
* Use the actual board transforms. At normal yaw the long and short pivots are (Y, ΔZ) (+130.4, 0) and (-129.9, +0.35). Reverse Y on a 180° refit. For the exposed heads follow SyncBoard, including the reversed short head offset of -1.3 in Y and -0.45 in Z and loose head at -130.7, -0.45. Detail F shows the nominal centre. The square ends touch both jamb planes exactly. Leave the ends and board hit boxes alone. Keep sockets behind the board with no projecting lips. Check both corners against trim through sag and release, particularly the lower stub crossing the jamb in 03.

## Breach and return

Start with the lower board reversed. At 30 health or less use the paired cuts at 180 from the long end. At zero the upper short piece swings down 86° and comes forward 7, the lower swings 33°. Long pieces fall outside the picture along the wall at X 42, Y ±178. Keep the spare positions (112, -216) and (112, -282) free. Replace a broken board whole, alternating faces.

Follow [the lower board gate](../../../Source/Zomb/Private/ZombCathedral.cpp#L359-L368) for leaf motion. Open on its loss and close on refit. The fixed posts carry the repairs independently of the leaves. Preserve the 32 × 300 × 300 player barrier, infected response, grille and board traces, and approach routes. Add no leaf collision. Solid leaves can hide targets visible through greybox gaps despite unchanged traces. Check sight and hit agreement, hinge clearance, fragment overlap, pursuit and refit in the drill before adopting this design. These are proposed poses only.

## Differences to discard

The master exaggerates the nail size, puts plates on the outside, hides the uprights and gives the lower board too little height. Its seam drifts right and the threshold looks raised. The turns change the bar count, knuckles, grain and reveal. The socket study separates parts to show the bore and exaggerates its size. Use the small existing holes. The macro iron has rather even peppering. Vary scale loss around contact, retain the old dark deposit across the left foot seams and avoid repeating the same knot on replacement faces.

## Source and prompts

Original project work with Codex and OpenAI ImageGen. Only input was the project's [dry board front](../../Oak/v3/front.png). The master alone supplied both additional photographic plates. Each close study was generated at its own scale. The vector drawing is original, laid out from the master and code. Project use, modification and distribution in game and publication of these sources are permitted by the project. No third-party assets, downloads or restricted material.

**master.png**

Make one square ultra credible documentary photograph. Interior looking square on at a complete ancient battered double oak half-door shut in a massive plain square pale limestone opening, daylight diffused from left. Opening 300 wide 300 high fills frame, show all threshold and lintel. Bottom 62 percent occupied by two solid closed leaves of uneven-width vertical reclaimed weather-grey dark oak planks meeting at center. Above these low doors the entire upper third is OPEN to a dark exterior stone passage through a fixed iron grille of ten plain square vertical bars hanging from lintel down to a single horizontal rail just above door tops. On each door two simple flat tapering blacksmith strap hinges extending from chunky pintles at stone jambs horizontally about halfway across leaf at very top and very bottom. Between strap rows exactly TWO massive lighter brown horizontal oak repair boards like supplied reference 300x42 cm each running all the way jamb to jamb laid across both doors, centers at 44% and 25% of opening height above floor with a narrow gap. Each board has ONE dark irregular low rosehead spike through each end 20 cm inboard in a thin flat iron socket plate behind board. No other crosspieces, handles, ornaments, signage or hardware. Muted true colour dry forensic architectural record, pores, flattened grain, one old black stain across plank seams at left foot, patchy forging scale, dust in corners, no wetness, no vignette.

**turns.png**

Wide diptych of two real architectural site photographs. Rephotograph this exact closed gate from two genuinely oblique three-quarter angles, at 45 degrees left and 45 degrees right from inside. Move the camera physically. Show strong foreshortening, one near jamb large and far jamb small, actual side wall thickness, exposed 5 cm board edges, hinge knuckle depth and grille parallax. Left panel from left looking right, right panel from right looking left. Both include entire square opening and some worn level floor, no step. Preserve dark foot grime on viewer left in BOTH, ten grille bars, two lighter full-width planks, four hinges. Dry neutral, pale stone. No labels.

**details.png**

Create a square 2 by 2 plate of FOUR new native high magnification real macro photographs shot on site of this exact dry doorway. Fill each quadrant edge to edge without text. Deep focus, crisp pores, real relief, restrained varied black oxide, directional neutral window light. Top left: tight diagonal view down the left tapering hinge from the thick round pintle showing rolled eye seam and individual hand peened fasteners. Top right: extreme macro single irregular four-facet low domed blacksmith nail 24 mm across directly sunk into lighter horizontal oak fibres, crushed wood rim, black tannin halo, NO washer. Bottom left: oblique looking ALONG the end of the lighter horizontal repair plank pulled forward a few centimetres from dark vertical door planks to reveal a flat flush black iron socket plate with a single empty square hole behind the matching empty bore in board, see square cut end grain. Bottom right: floor level grazing view across door foot showing bottom gap, dry dark grime crossing plank seams at left, eroded end fibres over dusty worn pale limestone. No labels.
