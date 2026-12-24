# West door | Oak repair board model

**Work in progress. The model and maps exist, but nobody has rendered them, compared them with the sheet or imported them into Unreal.**

Made by Claude Opus 5.6 from the [v3 sheet](../v3/README.md) with Blender 5.3.1, Python, NumPy, SciPy, OpenCV and Pillow. Every pixel comes from the project's own ImageGen views in `../v3`. Nothing was downloaded.

| File | Contents |
| --- | --- |
| [textures.py](textures.py) | Bakes `maps/` from `../v3` in about a minute |
| [model.py](model.py) | Builds the meshes, FBX files and `OakBoard.blend` in about 3 seconds |
| `maps/T_Oak_BC.png` | Base colour, sRGB, 4096 x 2048 |
| `maps/T_Oak_N.png` | Normal, linear, DirectX green |
| `maps/T_Oak_ORM.png` | Linear. Red occlusion, green roughness, blue mask for the detail grain (zero on end grain, not metallic) |
| `maps/T_OakDetail.png` | Linear 1024 tile covering 32 cm. Red and green normal, blue brightness around 0.5 |
| `SM_OakBoard.fbx` | Intact board, 28,316 triangles, pivot at the centre |
| `SM_OakBoard_Left.fbx`, `SM_OakBoard_Right.fbx` | Broken halves cut by one shared surface near 180 cm, 27,768 and 20,554 triangles, pivots at their nail holes |

## Rebuild

`OakBoard.blend` stores its save folder and the home folder, so build with both set to a neutral path and copy the results back. Check it for local paths before committing:

```sh
python3 textures.py
mkdir -p /tmp/oakboard && cp -R maps /tmp/oakboard/
HOME=/tmp/oakboard blender -b --factory-startup --python model.py -- /tmp/oakboard
```

## Settings to keep

* Blender axes are front +X, up +Z, with the sheet's left end at -Y. Unreal should flip Y on import, which puts that end at +Y without mirroring the board. Confirm this on the first import.
* Long grain surfaces use 13.44 atlas pixels per cm. The four long faces unroll as one strip, so grain crosses each edge. The sheet has only about 7.2 pixels per cm, so the 4096 map is enlarged. The detail tile adds real grain from the close views at 32 pixels per cm.
* Detail tile UV is the atlas UV times (9.524, 4.762). The Blender material uses 1.1 for its brightness and 0.8 for its normal, both times the ORM blue channel.
* Nail pivots from the board centre in Blender cm: left (0, -130.4, 0), right (0, 129.9, 0.35).

## Known faults

* The right half has one open edge, and the meshes have 1, 6 and 6 near zero area triangles.
* The generated front and back views still show a fine wormy pattern near both ends.
* There are no LODs or collision boxes yet.
