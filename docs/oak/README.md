# Oak board comparison

[Reference sheet v3](../../Art/Oak/v3/sheet-v3.png) | [Source and import](../../Art/Oak/board/README.md) | [Break and refit clip](break-refit.mp4)

## Shape and surface

[Neutral](neutral.jpg), [grazing](graze.jpg) and [damp](damp.jpg) Blender contact sheets show front, back, both turns, the chip, the load split and both torn ends. The intact rear lip stays visible above the chip. The split tapers into the right nail. The fracture has deeper and more pointed bundles than the sheet. The narrow end faces read darker under the side light. The long faces retain different figure.

[Board ends](ends.jpg) shows both ends of both faces from 50 cm with the 34 mm lens. The rows are front dry, front damp, back dry and back damp. Blender is on the left and Unreal on the right. [Middle against end](middle.jpg) puts the front arches beside the split end at the same distance, dry then grazing, for Unreal and then Blender. Pores stay sharp and separate around the nails and the split. Short checks open from the cut and the iron stain runs along the grain. The curled marks and the soft bands of the earlier maps are gone, and no join is visible between the end views and the middle. The front end has more regular rows of pores than the middle, where they are broader and more broken. Under grazing light the relief looks slightly granular in Unreal.

Fine contrast is the standard deviation of 8-bit luma after subtracting a 2.5 texel Gaussian blur. Pore width is the distance at which that detail falls to half correlation across the grain. Each region of `T_Oak_BC.png` is 512 texels long and leaves out the hole, the split and the rounded edges.

| Region | Contrast at cdaf026 | Contrast now | Width at cdaf026 | Width now |
| --- | ---: | ---: | ---: | ---: |
| Front left end | 4.77 | 9.10 | 1.26 | 0.94 |
| Front middle | 8.60 | 9.09 | 1.16 | 1.08 |
| Front right end | 4.46 | 9.02 | 1.30 | 1.00 |
| Back left end | 3.71 | 7.99 | 1.27 | 0.97 |
| Back middle | 7.93 | 8.17 | 1.14 | 1.07 |
| Back right end | 3.96 | 7.81 | 1.27 | 1.03 |

[Matched pairs](compare.jpg) show Blender above Unreal for the dry front, dry back, grazing front and damp front. Both cameras span 312 cm horizontally. Each row is 1800 x 324. The Unreal crop starts at row 344 of 1012. The front contour spans columns 35 to 1764 in Blender and 34 to 1765 in Unreal, with both spanning rows 40 to 283. The imported intact bounds are 5.16 x 299.98 x 42.14 cm, including the cup and worn edges. Viewing from +X with +Z up puts the knot on the left and split on the right as drawn, with the long end at +Y. The reverse turns about Z. No negative scale is used.

[Chip](chip.jpg) and [split](split.jpg) compare Blender on the left with Unreal on the right, dry above damp. Each camera is about 0.5 m from the detail with a 34 mm lens on a 36 mm sensor or equivalent horizontal field. The rigs use the same key directions. Cycles uses an area light and a grey world. The Unreal rig uses a white point light against black outside the cathedral. Light output and tone curves differ. Mean dry front RGB over columns 50 to 1749 and rows 60 to 259 is 125/101/79 in Blender and 112/87/63 in Unreal. The dry Unreal studio frame is darker. Neither pair is a calibrated colour match. Dampness softens the highlights on the face and brings out relief at the chip. The [wet reference](../../Art/Oak/v3/wet.png) has individual beads that the shader does not reproduce.

## West doors

[Installed boards](doors.jpg) show the approach and the split at about 50 cm. Rows show dry work light, damp work light, then dry emergency light. [Refitted upper board](refit.jpg) shows the reverse at the same scale in Blender, Unreal, work light and emergency light. Work lamps warm the colour. During an outage much of the grain disappears into shadow. Contact on the floor also reads weakly without shadows. Cathedral lighting is unchanged.

[Motion samples](sequence.jpg) and the clip exercise the actual Sync code with scripted health and a lateral camera move. The 72 frames cover intact, damaged, broken and refitted states. The fixture advances the presentation clock at 24 Hz and shortens the waits between health changes. Repair still uses the existing gameplay duration. This is a visual demonstration, separate from input automation. The lower piece stops at 33 degrees with its torn tip 0.4 cm above the floor. The falling long pieces still pass through the hanging upper piece and the door jamb for part of the drop. The long pieces fall on opposite sides. If repeated repairs put both on the same side the lower one stacks on the first. That alternate stacking case is outside the clip.

To reproduce the captures, use [render.py](../../Art/Oak/board/render.py) and temporarily copy [OakProof.cpp](../../Art/Oak/board/OakProof.cpp) into the private game module. Build ZombEditor and run the project with the flags below. Remove the temporary source copy and rebuild for play. The fixture hides the HUD and player and is for a dedicated capture process only.

```text
-game -unattended -nosound -RenderOffscreen -windowed -ForceRes -ResX=1800 -ResY=1012 -NoVSync
-ExecCmds="t.MaxFPS 60,Automation RunTests Zomb.Oak.Proof; Quit"
```

The numbered screenshots cover studio views 000 to 009, installed comparisons 010 to 015, motion 016 to 087, the refitted face 088 to 089, the ends 090 to 097 and the middle and grazing views 098 to 101. Each one waits until every mip level of the four maps is in memory. The log lists the levels. The silent H.264 clip uses 1280 x 720. Screenshots were inspected directly and the encoded sequence checked by decoding frame samples.

## Frame and memory sample

Apple M3, 16 GB, macOS 26.5.1, Unreal 5.9 Development editor in game mode, Metal, default project settings, stationary west spawn with HUD, work lights, dry boards and no drill started. One run per build with identical arguments. Use the final 800 frames of the 1200-frame CSV to exclude startup. The peak is the maximum of Unreal's PhysicalUsedMB counter over the entire capture.

```text
-game -unattended -nosound -RenderOffscreen -windowed -ForceRes -ResX=1280 -ResY=720 -NoVSync
-csvCaptureFrames=1200 -ExitAfterCsvProfiling
```

| Scene | Median ms | p95 ms | Peak MiB |
| --- | ---: | ---: | ---: |
| Greybox at d98ac94 | 8.330 | 9.204 | 3599.5 |
| Oak at adf9c2e | 8.311 | 9.139 | 3616.0 |
| Oak with the new maps | 8.179 | 9.273 | 3628.1 |

Peak physical memory is 28.6 MiB above the greybox, with the four maps always resident. The p95 differences are within 0.14 ms, too small to read as a change from single runs. The last row also gives a GPU time of 7.652 ms median and 8.542 ms p95. No GPU time was recorded for the greybox, so the cost of the oak alone is not isolated. Full-siege memory pressure is untested. Packaged native-resolution captures, a full LOD traverse, buffer inspection, independent art acceptance and viewer testing remain unverified.

## Local checks

- Portable encounter, layout and drill suites passed, including repair range boundaries.
- Mac Development builds of ZombEditor and Zomb passed with one parallel action.
- Both Zomb.Greybox tests passed with NullRHI at 60 fps. World traced both faces of all four boards and checked the damaged, breached and restored query responses. It also traces below the old lower edge and at the old upper edge of both halves of each damaged board. Those eight checks failed before the hit boxes followed the sag. Play recorded a breach and a successful repair using input events.
- The offscreen Zomb.Oak.Proof fixture completed all 102 captures. In its walk up to the door at 4 m/s, streamed maps were two mip levels short at 1 m and completed 0.12 to 0.37 seconds after arrival. With streaming disabled for these maps every level is present throughout. The project build excludes this fixture.
