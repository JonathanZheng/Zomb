# Wooden axe

[Wooden Axe](https://polyhaven.com/a/wooden_axe) from Poly Haven, free under [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/). Game use passes for modification and distribution in the game. Public repository use separately passes for the original mesh, textures and derived assets, including standalone redistribution. No attribution required.

Verify the 4k Blender package against the [manifest](https://api.polyhaven.com/files/wooden_axe) before opening.

| File | Bytes | MD5 |
| --- | ---: | --- |
| wooden_axe_4k.blend | 191358 | 192bdbc1be0c999270c763765ff5f09d |
| textures/wooden_axe_diff_4k.jpg | 9197934 | 07b8277c9a8ce90b6b5cbf4de98f2f70 |
| textures/wooden_axe_metal_4k.exr | 2339209 | be1522762d16bb9b6cb0adc13e55b47c |
| textures/wooden_axe_nor_gl_4k.exr | 15358565 | 430d0c126764bdc10bd926d2f9e1ad58 |
| textures/wooden_axe_rough_4k.exr | 7643542 | b554bcaf7bdabddb300103c865b5ee63 |

## Rebuild

Run from the repository root with the verified package in an isolated staging directory. Use Blender 5.3 in background mode, Python with NumPy and OpenCV, and the Unreal 5.9 editor executable. Import into an empty destination. Keep generated FBX and PNG intermediates out of Git. Blender embeds the original file path in FBX metadata.

```sh
blender --background --factory-startup --disable-autoexec "$stage/wooden_axe_4k.blend" --python-exit-code 1 -P Art/Axe/export.py
python3 Art/Axe/maps.py "$stage"
"$editor" "$PWD/Zomb.uproject" -unattended -nosound -nullrhi -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities \
  -run=pythonscript -script="$PWD/Art/Axe/import_axe.py" \
  "-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0,[ConsoleVariables]:Interchange.FeatureFlags.Import.PNG=0"
```

The fitted head, handle and end cap move as one rigid mesh. A 90 degree turn around Z aligns the cutting edge with Unreal forward. The imported height is 63.03 cm and the head spans 21.43 cm. Three levels of detail target 100%, 50% and 20% of the triangles. The FBX importer uses explicit normals and warns about missing smoothing groups.

The resident 2048 square textures derive from the verified 4096 square maps. Base colour uses sRGB, tangent normals use DirectX orientation and the linear mask stores roughness in red and metallic in green.
