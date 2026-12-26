# Dry limestone in the nave

[Accepted master](../../Art/Limestone/v2/README.md) · [Model, rights and rebuild](../../Art/Limestone/bay/README.md) · [Studio movement](studio.mp4) · [Walk with both power states](walk.mp4)

## Material and fit

The first six courses use the measured head positions, with the C4 B3 upper left loss at X 180 and Z 142 cm. The pale run above it, C3 B5 repair and C6 B4 soot are unique to the first bay. Soot and mineral traces cross the beds. The stone stays dry, including under the sill. This wall has no visible route for water.

![Master and matched neutral and grazing exposures](studio.jpg)

![Full resolution crop of the loss in Blender and Unreal](corner.jpg)

A regular fracture grid produced conspicuous triangles under low light. The revised mesh varies sample positions on a 4.5 mm grid and blends normals across shallow angles. Fines at the lips help keep joints visible when shadow detail falls below a pixel. The fracture and grain remain procedural. Individual fossils and smaller chips differ from the master.

## In the cathedral

![Blockout and wall, west bay with power and without, then the break](game.jpg)

![West approach, gallery, stair and west approach without power](views.jpg)

![Local lamp study at left and in-game context at right](lamps.jpg)

Blender approximates the local sconce, pendant and reserve light at the same coordinates. Unreal includes the sill, lancets, floor, haze and bounced light. The local light study cannot duplicate Lumen or the engine's light falloff. Use the gameplay frames to judge visibility.

## Capture recipe

Follow the [lighting harness setup](../lighting/README.md#running-it-again) with a Development editor build, one parallel build action and the plans in [bay](../../Art/Limestone/bay). Run bench.txt followed by studio.txt in the same plan at 2880 × 1864. Bench uses 50% screen percentage, the studio uses 100%. The first lift is isolated for studio shots. Sun pitch and yaw are -20 and -65 degrees for neutral and -8 and -11 for grazing. Unreal intensities are 2.1 and 8.4, Blender strengths 3.2 and 12 with Standard display, +0.34 exposure and linear grey world 0.19. The isolated pass disables fog and dynamic GI.

Both cameras use a horizontal 90 degree field of view, equivalent to an 18 mm lens with 36 mm sensor width. For the front view, eye XYZ is (300, -180, 115) cm, pitch 0 and yaw -90 degrees. The 600 × 230 cm face crops to 2880 × 1104 pixels. The detail view looks the same way from (180, -430, 142). The contact sheet crops the centre without resizing. The distant eyes are 8.5, 16 and 29 metres from the wall. The red figures are the timing walkers, outside the isolated wall.

![Studio pullback](distance.jpg)

Generate the second plan with `python3 Art/Limestone/bay/move.py` and run it at 1280 × 720. The walk traverses 650 cm at eye height 142 cm with a curved retreat around the pier, first on mains then in an outage. The isolated camera turns around the chip and pulls back to 31.5 m. Run the Blender render command with `-- move` for the same transforms. The paired movie shows Blender on the left at two samples per pixel and Unreal on the right, neutral then grazing at 24 frames/s.

## Timing

Apple M3, 16 GB, AC power, UE 5.9 Development editor, offscreen. Each row uses one 12 s sweep with three stationary walkers. The comparison uses gameplay colours on the other surfaces. A single pair cannot isolate thermal drift or background load. No packaged or full siege timing.

| Wall | Power | FPS | p50 / p95 / p99 ms | GPU p50 ms | Peak MiB |
| --- | --- | ---: | --- | ---: | ---: |
| Blockout | On | 85.76 | 11.64 / 13.47 / 14.57 | 11.19 | 4846 |
| Blockout | Off | 85.64 | 11.64 / 13.24 / 14.02 | 11.27 | 4852 |
| Ashlar | On | 84.41 | 11.79 / 13.42 / 14.13 | 11.35 | 4984 |
| Ashlar | Off | 84.33 | 11.78 / 13.55 / 14.19 | 11.34 | 4990 |

Median frame time increased by 0.15 ms with power and 0.14 ms without. Peak memory increased by 138 MiB. The 24 sections total 406,676 triangles at full detail.

## Checks and limits

Phase correlation on the central 2760 × 1084 pixels of each full-bay render placed Unreal within 0.5 pixels of Blender on each axis. The strongest horizontal gradients within eight pixels of the five measured bed heights fell within three pixels of their targets. Under grazing light, Unreal averages about 20 grey levels darker on the 0 to 255 scale. Its chip casts a weaker contact shadow than Cycles. Some arrises look softer and more regular than the reference. Independent visual acceptance remains open.

No conspicuous duplicated mark stood out in the west approach, gallery or stair views. These are wall-facing views using the eye positions in bench.txt. Some areas are obscured by piers or too dark to judge in an outage. The material repeats at a micro scale. UV0 scale and orientation were checked through matching relief, without a separate checkerboard capture.

The two 97-frame walks and both 60-frame pullbacks were decoded and sampled as contact sheets. I saw no obvious moving gap, abrupt brightness jump, clipped pier or light leak. For the walk I also projected points on the first bay at 1 cm intervals onto each frame, omitting points within ten pixels of the image edge. The absolute difference from the mean of adjacent frames had p50 / p95 values of 0.56 / 3.56 grey levels on mains and 0.23 / 1.15 in the outage. Parallax, occlusion and changing texture resolution all contribute. This cannot rule out fine shimmer.

No damp pass, packaged capture, independent art vote or reel comparison.
