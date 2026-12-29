# Pump shotgun

Two free models, both under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). The licence allows changes, use in the game and publishing in this repository, as long as the authors are credited. The start and pause screens show the same credit.

| Used for | Model | Author | SHA-256 of the GLB |
| --- | --- | --- | --- |
| Gun | [Remington 870 Wingmaster (1978) DeLuxe](https://sketchfab.com/3d-models/remington-870-wingmaster-1978-deluxe-2ed20e236b9742dab476216f6d98b6a3) | [deadcomrade](https://sketchfab.com/deadcomrade) | `51e857c5e4bb405ae9484b022e7acae14ce04ca06f5eebccadbf706f37248f6e` |
| Shells | [Ithaca Model 37 Riot Shotgun](https://sketchfab.com/3d-models/ithaca-model-37-riot-shotgun-8caca0af16a74184bb63758f7b58c22a) | [8sianDude](https://sketchfab.com/haoliu95) | `3ac3d7998fad54ccf05939841ac8375df907cba141c272594c60fb2fa8ff6d3b` |

## Changes

- Kept the first of the two guns in the file at its original 100.2 cm length. Joined it into four meshes that move separately: the body, the pump with its bolt, the carrier and the trigger.
- Took one loose shell and scaled its rim to 2.22 cm. The spent hull is the same shell with the crimp at the mouth removed.
- Gave every mesh three levels of detail, at 100%, 50% and 20% of its triangles.
- Reduced the 4096 square maps to 2048 or less and packed roughness and metallic into one map.
- Erased the maker's name, model names, emblem, address and serial numbers from the receiver, barrel, bolt and butt plate, and the maker and product name from the shell.
- Darkened the bare grey steel of the receiver, trigger guard and barrel to a blued finish, as on the real gun. The source steel looked white under a lamp. The bolt, carrier and bead keep their colours.

What remains is generic: the gauge on the shell, `12 GA. 2 3/4"` on the hull and `12 GA` on the head. The shape and the chequering are still those of the real gun. The credit has to name the models, so it still contains the brand names.

## Rebuild

Download both GLB files from the links above and check their hashes. Keep them and the generated files out of Git. Use Python with NumPy and OpenCV, Blender 5.3 and the Unreal 5.9 editor executable. Run from the repository root and import into an empty `/Game/Shotgun`.

```sh
stage="$PWD/Saved/Shotgun" && mkdir -p "$stage"
python3 -I Art/Shotgun/maps.py "$gun" "$shells" "$stage"
blender --background --factory-startup --disable-autoexec --python-exit-code 1 -P Art/Shotgun/export.py -- "$gun" "$shells" "$stage"
ZOMB_STAGE="$stage" "$editor" "$PWD/Zomb.uproject" -unattended -nosound -AllowCommandletRendering -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities \
  -run=pythonscript -script="$PWD/Art/Shotgun/import_shotgun.py" \
  "-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0,[ConsoleVariables]:Interchange.FeatureFlags.Import.PNG=0"
```

Unreal records where each file came from, so stage them inside the project, where `Saved` is ignored by Git. The gun points along +X. The pivot is near the middle of its length, 5.5 cm below the top of the front bead.
