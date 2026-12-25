# West door | Oak repair board

The board uses the [v3 reference](../v3/README.md). The [capture notes](../../../docs/oak/README.md) cover the comparison and the remaining checks. Independent art acceptance is pending.

## Source and rights

The project owns the ImageGen views, which are the only image sources. They are the v3 views and the four [end views](ends/README.md). The geometry, material, texture processing and renders are original project work. Both in-game modification and distribution and publication of these source files are permitted by the project. No third-party art or restricted assets are included. The original board and maps were built with Claude Opus 5.6. Codex revised the geometry, textures and materials, imported them and built the capture rig. Claude Opus 5.6 blended the end views and laid the pores along the rest of the board. Tools used locally include Blender 5.3.1, Python, NumPy, SciPy, OpenCV, Pillow and Unreal 5.9.

## Rebuild

Run from this directory. Use an empty staging directory outside the home folder for the Blender save. The script removes the factory file browser home bookmark and saves relative texture paths. Inspect metadata before publishing.

```sh
python3 textures.py
work=$(mktemp -d)
cp -R maps "$work/"
blender -b --factory-startup --python-exit-code 1 -P model.py -- "$work"
cp "$work"/*.fbx "$work"/OakBoard.blend .
blender -b --factory-startup OakBoard.blend -P render.py -- "$work"/views
```

Set `project` to the project descriptor and pass these arguments to the Unreal editor executable from the project root. The legacy factories keep source paths relative. Interchange can embed local texture factory paths. Run on a clean destination and check the assets for absolute paths.

```sh
"$project" -unattended -nosound -nullrhi -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities \
  -run=pythonscript -script="$PWD/Art/Oak/board/import_oak.py" \
  "-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0,[ConsoleVariables]:Interchange.FeatureFlags.Import.PNG=0"
```

## Geometry

| Mesh | Source triangles | Pivot in Unreal cm |
| --- | ---: | --- |
| SM_OakBoard | 28,476 | Centre |
| SM_OakBoard_Left | 28,526 | Long end nail (0, 130.4, 0) |
| SM_OakBoard_Right | 21,462 | Short end nail (0, -129.9, 0.35) |

Both cuts share one fracture surface at 180 cm. Triangulation precedes the Boolean operations. Export checks reject open edges and triangles under 1e-10 square metres. The FBX carries explicit normals. Unreal reports missing smoothing groups during import. Each asset gets one box and three LODs with target triangle fractions 1, 0.28 and 0.06 at screen sizes 1, 0.45 and 0.18. West door shots use a separate 5 x 300 x 42 cm query box. At 30 health or less, one box per half replaces it and sags with the wood. The visible pieces have collision disabled.

## Material

The unrolled strip of four faces uses 13.44 atlas texels per cm. The sheet supplies about 7.2 pixels per cm and the end views about 22.

`textures.py` keeps the v3 figure, colour, knot hearts and chip. It averages away the small generated curls, then lays pieces of the end views over the long faces. The pieces run lengthwise, part around the knots and are stronger in the dark bands of the figure. The outer 60 cm use the end views directly, registered to the nail holes and handed over fibre by fibre. The narrow edges take their pores from the front. Relief, roughness and occlusion follow the new colour.

The 4096 x 2048 maps are base colour (sRGB), DirectX normal and linear masks (occlusion, roughness, detail weight). Blue is never metallic. The separate linear 1024 tile repeats every 32 cm with RG normal and B brightness. End grain has zero detail weight. All four maps stay in memory, because a player walking up to the board outran texture streaming. Cavity darkening is also baked into the colour for direct lamps.

Dampness defaults to zero. At one, linear colour is multiplied by 0.62 and roughness drops by 0.22 with a wet floor of 0.5. Relief stays intact. The installed boards stay dry. The proof rig sets dampness for comparison only.
