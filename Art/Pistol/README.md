# Service pistol

[Service Pistol](https://polyhaven.com/a/service_pistol) from Poly Haven, free under [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/). Game use passes for modification and distribution in the game. Public repository use separately passes for the mesh, maps and derived Unreal assets, including standalone redistribution. No attribution required. The model replaces the proposed reference sheet.

The [file manifest](https://api.polyhaven.com/files/service_pistol) identifies the 4k Blender package. Verify each file before opening it.

| File | Bytes | MD5 |
| --- | ---: | --- |
| service_pistol_4k.blend | 594822 | 50c729ccee0f59aedad4887b3eb31b3c |
| textures/service_pistol_metal_4k.exr | 1759003 | de5dea378b382bd4e26f3aa41321c533 |
| textures/service_pistol_diff_4k.jpg | 11653606 | 147ba0b3ec4483d4ebf60f9d91e95351 |
| textures/service_pistol_nor_gl_4k.exr | 12366432 | 33a8a19319a7de0601c26855ad1351fb |
| textures/service_pistol_rough_4k.exr | 12600095 | 634d093eddcf7064ddae4e0bfe4a7f0a |

## Rebuild

Run from the repository root with the verified package in an isolated staging directory. Use Blender 5.3 in background mode, Python with NumPy and OpenCV, and the Unreal 5.9 editor executable. Import into an empty destination. Keep generated FBX and PNG intermediates out of Git. Blender embeds the original file path in FBX metadata.

```sh
blender --background --factory-startup --disable-autoexec "$stage/service_pistol_4k.blend" --python-exit-code 1 -P Art/Pistol/export.py
python3 Art/Pistol/maps.py "$stage"
"$editor" "$PWD/Zomb.uproject" -unattended -nosound -nullrhi -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities \
  -run=pythonscript -script="$PWD/Art/Pistol/import_pistol.py" \
  "-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0,[ConsoleVariables]:Interchange.FeatureFlags.Import.PNG=0"
```

Variant A retains the original 22.19 cm length. The slide, hammer, trigger and magazine move separately around the shared frame origin. The magazine uses the empty shell to avoid showing a fixed number of rounds. The frame and barrel stay together. All five meshes have three LODs targeting 100%, 50% and 20% of their triangles. The importer uses explicit normals and reports missing smoothing groups.

The resident 2048 square maps use sRGB base colour, DirectX tangent normals and linear roughness and metallic in red and green. They derive from the verified 4096 square maps.
