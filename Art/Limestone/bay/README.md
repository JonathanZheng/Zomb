# Dry nave wall

The [accepted v2 master](../v2/README.md) fixes the first six courses and the [comparison](../../../docs/limestone/README.md) records camera and test results. The wall occupies X 0 to 2400, Y -512 to -480, Z 0 to 1380 cm. No visible water source reaches the masonry. The mineral streaks represent old deposits.

## Source and rights

The mesh, procedural maps and studio renders are original project work. The design reference is the project's own v2 ImageGen sheet. Game modification and distribution and public source publication both use project material only. No third-party assets, scans or downloads. The import script adapts the project's oak importer.

## Build from the project root

Python needs NumPy, OpenCV and Pillow. Blender 5.3.1 runs in background mode. Export uses the default FBX axes and converts metres to centimetres at import. FBX intermediates go in the ignored Saved/Stone directory. The scripts and imported assets are the durable sources.

```sh
python3 Art/Limestone/bay/maps.py
blender -b --factory-startup --python-exit-code 1 -P Art/Limestone/bay/model.py
blender -b --factory-startup --python-exit-code 1 -P Art/Limestone/bay/model.py -- render
```

Use the Unreal 5.9 editor executable with the project file and these arguments on an empty destination. Move Content/Caen aside with the editor closed. The cathedral constructor can report missing Caen sections at startup until the commandlet creates them. Check all 24 import records, then test in a fresh game process. Legacy factories preserve relative source paths. Inspect the saved packages for local paths before publishing.

```sh
-unattended -nosound -nullrhi -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities \
-run=pythonscript -script="$PWD/Art/Limestone/bay/import_wall.py" \
"-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0,[ConsoleVariables]:Interchange.FeatureFlags.Import.PNG=0"
```

## Construction

- Each SM_Caen file ends in lift and bay indices, starting at 00. Each pivot lies on the nominal lower left front corner. Upper courses step over nominal bay edges. Both neighbours use the same seeded boundary. Lower changes of bay fall behind piers.
- Each ashlar has a back, returns and a triangulated face. A solid core closes the wall behind the recessed lime strips. The first section has 37,516 triangles. Export rejects nonmanifold edges and areas smaller than 1e-10 square metres. A fine grid at C4 B3 shapes the 17 by 13 cm loss to a maximum depth of 26 mm. Smaller chips reach about 14 mm. The interrupted cuts use a height amplitude of 0.42 mm.
- UV0 projects each face and return by dominant axis at 10 texels/cm. Random offsets and slight rotations vary the quarry cut. Overlap is deliberate for this repeating material. UV1 projects across the full elevation so soot, mineral traces, repair colour and boot dust cross the geometry. UV2 carries a scalar for fine dust in the recesses and at the fracture. No lightmaps. Patina R multiplies linear albedo at twice its stored value. G offsets roughness around 0.5. BC is sRGB, N uses DirectX tangent normals and ORM is linear with zero metal. Blender reverses green.
- Each mesh has a simple box and three LODs with target fractions 1, 0.47 and 0.21 at screen sizes 1, 0.51 and 0.24. The cathedral disables section collision and keeps the original single hidden query cube. Only this wall changes. Trims, glazing, towers, other walls and piers remain blockout geometry.
