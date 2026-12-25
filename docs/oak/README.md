# Oak board comparison

[Reference sheet v3](../../Art/Oak/v3/sheet-v3.png) | [Source and import](../../Art/Oak/board/README.md) | [Break and refit clip](break-refit.mp4)

## Shape and surface

[Neutral](neutral.jpg), [grazing](graze.jpg) and [damp](damp.jpg) Blender contact sheets show front, back, both turns, the chip, the load split and both torn ends. The intact rear lip stays visible above the chip. The split tapers into the right nail. The fracture has deeper and more pointed bundles than the sheet. The narrow end faces read darker under the side light. Softening the generated loops around the ends also softened some grain near the holes. The long faces retain different figure.

[Matched pairs](compare.jpg) show Blender above Unreal for the dry front, dry back, grazing front and damp front. Both cameras span 312 cm horizontally. Each row is 1800 x 324. The Unreal crop starts at row 344 of 1012. The front contour spans columns 35 to 1764 in Blender and 34 to 1765 in Unreal, with both spanning rows 40 to 283. The imported intact bounds are 5.16 x 299.98 x 42.14 cm, including the cup and worn edges. Viewing from +X with +Z up puts the knot on the left and split on the right as drawn, with the long end at +Y. The reverse turns about Z. No negative scale is used.

[Chip](chip.jpg) and [split](split.jpg) compare Blender on the left with Unreal on the right, dry above damp. Each camera is about 0.5 m from the detail with a 34 mm lens on a 36 mm sensor or equivalent horizontal field. The rigs use the same key directions. Cycles uses an area light and a grey world. The Unreal rig uses a white point light against black outside the cathedral. Light output and tone curves differ. Mean dry front RGB over columns 50 to 1749 and rows 60 to 259 is 126/101/80 in Blender and 113/87/63 in Unreal. The dry Unreal studio frame is darker. Neither pair is a calibrated colour match. Dampness softens the highlights on the face and brings out relief at the chip. The [wet reference](../../Art/Oak/v3/wet.png) has individual beads that the shader does not reproduce.

## West doors

[Installed boards](doors.jpg) show the approach and the split at about 50 cm. Rows show dry work light, damp work light, then dry emergency light. [Refitted upper board](refit.jpg) shows the reverse at the same scale in Blender, Unreal, work light and emergency light. Work lamps warm the colour. During an outage much of the grain disappears into shadow. Contact on the floor also reads weakly without shadows. Cathedral lighting is unchanged.

[Motion samples](sequence.jpg) and the clip exercise the actual Sync code with scripted health and a lateral camera move. The 72 frames cover intact, damaged, broken and refitted states. The fixture advances the presentation clock at 24 Hz and shortens the waits between health changes. Repair still uses the existing gameplay duration. This is a visual demonstration, separate from input automation. The lower piece has less room to swing. The long pieces fall on opposite sides. If repeated repairs put both on the same side the lower one stacks on the first. That alternate stacking case is outside the clip.

To reproduce the captures, use [render.py](../../Art/Oak/board/render.py) and temporarily copy [OakProof.cpp](../../Art/Oak/board/OakProof.cpp) into the private game module. Build ZombEditor and run the project with the flags below. Remove the temporary source copy and rebuild for play. The fixture hides the HUD and player and is for a dedicated capture process only.

```text
-game -unattended -nosound -RenderOffscreen -windowed -ForceRes -ResX=1800 -ResY=1012 -NoVSync
-ExecCmds="t.MaxFPS 60,Automation RunTests Zomb.Oak.Proof; Quit"
```

The numbered screenshots cover studio views 000 to 009, installed comparisons 010 to 015, motion 016 to 087 and the refitted face 088 to 089. The silent H.264 clip uses 1280 x 720. Screenshots were inspected directly and the encoded sequence checked by decoding frame samples.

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

Peak physical memory increased by 16.5 MiB. The p95 difference of -0.065 ms is too small to claim a speedup from one pair. This sample does not isolate GPU cost or test full-siege streaming pressure. Packaged native-resolution captures, a full LOD traverse, buffer inspection, independent art acceptance and viewer testing remain unverified.

## Local checks

- Portable encounter, layout and drill suites passed, including repair range boundaries.
- Mac Development builds of ZombEditor and Zomb passed with one parallel action.
- Both Zomb.Greybox tests passed with NullRHI at 60 fps. World traced both faces of all four boards and checked the damaged, breached and restored query responses. Play recorded a breach and a successful repair using input events.
- The offscreen Zomb.Oak.Proof fixture completed all 90 captures. The project build excludes this fixture.
