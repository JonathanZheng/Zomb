# Pistol | Dry exterior v1

[Measured master and views](sheet.svg) · [Raster sheet](sheet.png) · [Steel and polymer close studies](details.png)

**Proposed game prop for independent review.** The left profile in A controls the silhouette. Use B for the right face, C for widths and D and E for the ends. ImageGen supplied the two dry material studies only. It declined the full prop images, so the master is an original vector drawing. The photographic target required by the [golden pass](../../../docs/art.md#golden-pass) remains open.

![Dry sidearm with both profiles, top, ends, turns, camera view and two state studies](sheet.png)

## Register the exterior

The closed prop with the magazine seated measures **180 long × 32 wide × 127 high in mm**, including the sights and heel. Use 18 × 3.2 × 12.7 cm in game. The [camera prop](../../../Source/Zomb/Private/ZombPlayer.cpp#L46-L48) consists of oversize blocks. Preserve its role and check the new silhouette against the [held poses](../../../Source/Zomb/Private/ZombPlayer.cpp#L164-L167) without scaling to those blocks.

Measure from the front plane towards the heel and down from the rear sight crown. Left and right belong to the holder. In C the holder's left is at the bottom. At native size A starts at pixel (95, 211), B at (1425, 211) counting left and C at (95, 876) on the centreline. All three use 3.5 px/mm. Ends use 1.5 px/mm. Ignore stroke widths.

| Visible form | Registration in mm |
| --- | --- |
| Slide | 174 long, 26 wide. Roof at 6, bottom at 31. Chamfer both upper edges to an 18 wide flat. Keep a continuous shadow gap to the frame at 31.6. |
| Sights and rear face | Front post spans 8 to 16, rear block 154 to 171. One warm white dot on the back of the post and two on the rear block. Recess the separate dark back plate beneath the notch. |
| Asymmetry | Six swept grooves per side at the rear. Only the right face opens onto the top at 74 to 107. Keep the small lever and round release on the left. No inscriptions. |
| Lower silhouette | Dust cover 24 wide. Guard drops to 67 and narrows to 12 wide. Round the transitions into the grip. Let the palm swell reach 30 across and narrow to 26 beneath the rear overhang. |
| Heel | The foot spans 131 to 180, reaches 32 across and follows the sloped seam from 121 to 118 down. Leave the underside visible as the magazine clears. |

## What moves in view

* **A and B, seated.** Keep the frame as the parent. Give the slide, both sights and back plate a shared transform. Give the magazine and its foot another. Preserve the real opening through the guard and the stepped rim around the panel. Use geometry for the grooves, port lip, controls and moving seams.
* **J, empty.** Show the slide group displaced 32 mm towards the camera along the prop's long axis. The nose now projects beyond the slide. Show a dark opening on the right and keep the grip and guard still. Retain this silhouette at zero rounds until the reload returns the slide. No separate empty weapon mesh.
* **K, detached.** K spreads the magazine sideways for legibility and shows the closed slide of a partial reload. In movement follow the grip slope down and clear the heel before moving sideways. On an empty reload keep J's slide pose during the exchange. The foot leaves with the magazine. Keep the [12-round game count](../../../docs/game.md#what-a-defense-costs) unchanged.
* **F to H, camera cues.** The two oblique drawings share A's outlines with simplified depth, particularly around the guard and heel. H is a close crop of the view above and left of the rear plate. Judge the notch, dots, top plane and highlight along the left shoulder here. These are illustrations without calibrated perspective or hands. Use A to E for fit.

## Dry finish

![Longitudinal steel grain and broken edge wear at left, pebbled polymer at right](details.png)

Use the steel sample for the direction and broken reflection of the fine tooling. Restrict its bright wear to a short rub around the lower left nose in A. Leave the other edges dark with just enough rounding to catch a moving highlight. Keep the side flats cooler than the polymer. Vary the fine grain across the grip, soften it under the palm and keep the smooth border. Discard the regular dot pattern in the drawing. Both samples are enlarged surface studies with no fixed scale. Keep environmental wetness at zero.

At the [0.35 m inspection distance](../../../docs/art.md#realism-at-arms-length), check the moving gap under the slide, changing highlights across the six cuts and the separate heel under neutral and grazing light. Check H for sight occlusion and shimmer through recoil and both reloads. These tests, physical fit, gameplay framing and performance are unverified.

## Source and license

Original project drawing and notes. The PNG sheet is a librsvg export of the SVG. The built-in OpenAI ImageGen tool created the dry sample pair from text alone. Both game adaptation and public source distribution use project-created material. No third-party asset license, downloads, restricted inputs or fees for external assets.

**ImageGen prompt for details.png**

A landscape 2:1 materials library diptych for a photoreal video game. Two equal macro photographs side by side, no words. LEFT: charcoal blued steel flat machined sample, broad horizontal planar face with faint fine longitudinal tool marks and a soft narrow diagonal chamfer catching neutral light, small interrupted slivers of rubbed silver at the high corner, subtle handling scratches. RIGHT: warm graphite black injection molded polymer sample, a gently rounded plain smooth border around a recessed panel of dense irregular very fine pebbled stipple with slight contact polish on the high points. Both are pure dry abstract material samples, edge to edge, crisp natural macro detail, neutral studio daylight, no logos, text, markings, no decoration.
