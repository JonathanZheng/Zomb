# Hands and forearms

One free model under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). The licence allows changes, use in the game and publishing in this repository, as long as the author is credited. The start and pause screens show the same credit.

| Used for | Model | Author | SHA-256 of the GLB |
| --- | --- | --- | --- |
| Both arms | [Arm](https://sketchfab.com/3d-models/arm-76c7f128c3fd427ca939c3050ae95e26) | [Just8](https://sketchfab.com/Just8) | `4a83510c763e00382225999013017ba5343a00ee272828393fbf4e5ebf9d4dc1` |

The source is a single scanned right arm in one pose, without a skeleton. The sleeve, its button and its cloth textures are made by the scripts here and are not part of that model.

## Changes

- Removed one of the two rounds of subdivision. The quads that are left are the author's own, so the joints keep clean loops.
- Scaled the arm to a hand 19 cm long and cut it off under the sleeve.
- Added a skeleton with three joints in each finger and the thumb, a wrist, an elbow and an upper arm. Every joint has a helper bone that turns half way, so bent fingers and wrists keep their thickness.
- Packed the skin into one 2048 map, removed most of the light baked into its colour and darkened it to a tan. Added grime in the creases, on the pads, under the free edge of the nails and in the fold around them, and fine relief for pores and creases.
- Mirrored the arm for the left hand. The two have different grime, freckles, scratches and redness over the knuckles, and a differently folded sleeve. The left has a healing graze on the back.
- Simulated a pushed up canvas work sleeve for each arm.
- Fitted a grip for every held item. A solver turns the joints until the pads touch and nothing sinks in, within the range of a real hand. The results are in `HandGrips.h`.

Each arm has 16,414 triangles of skin and 29,252 of sleeve. The files in `Content/Hands` take 37 MB in Git LFS.

## Rebuild

Download the GLB from the link above and check its hash. Keep it and the generated files out of Git. Use Python with NumPy, SciPy, Numba and OpenCV, Blender 5.3 and the Unreal 5.9 editor executable. Run from the repository root with absolute paths in `$arm`, `$blender` and `$editor`, and import into an empty `/Game/Hands`. Unreal keeps the old mesh if one is there.

```sh
art="$PWD/Art/Hands" project="$PWD/Zomb.uproject" stage="$PWD/Saved/Hands"
unreal() { "$editor" "$project" -unattended -nosound -AllowCommandletRendering -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities -run=pythonscript "$@"; }
mkdir -p "$stage" && cd "$stage"
python3 "$art/topology.py" "$arm"
python3 "$art/atlas.py" && python3 "$art/sleeve_sim.py" && python3 "$art/assets.py"
"$blender" --background --factory-startup --disable-autoexec --python-exit-code 1 -P "$art/export.py" -- src stage
ZOMB_STAGE="$stage/stage" unreal -script="$art/import_hands.py" \
  "-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0,[ConsoleVariables]:Interchange.FeatureFlags.Import.PNG=0"
```

The grips only need fitting again when a weapon or the skeleton changes. The solver takes about a minute.

```sh
ZOMB_STAGE="$stage/wep" unreal -script="$art/export_weapons.py"
python3 "$art/grips.py" "$art/../../Source/Zomb/Private/HandGrips.h"
```

The hand's origin is the wrist. X points to the knuckles, Y to the little finger and Z out of the back of the hand, in centimetres. Left hand grips are solved with a right hand on a mirrored object, and `ZombHand.cpp` mirrors them back.
