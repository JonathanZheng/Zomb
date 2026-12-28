"""Export the first variant with a common frame pivot. Run in Blender."""
from pathlib import Path

import bpy

out = Path(__file__).resolve().parent
parts = {
    "Frame": "pistol_a",
    "Slide": "slide_a",
    "Trigger": "trigger_a",
    "Hammer": "hammer_a",
    "Magazine": "magazine_empty",
}
bpy.ops.object.select_all(action="DESELECT")
for label, source in parts.items():
    obj = bpy.data.objects["service_pistol_" + source]
    mesh = obj.data.copy()
    transform = obj.matrix_world.copy()
    if label == "Magazine":
        transform.translation = (0, 0, 0)
    mesh.transform(transform)
    mesh.materials.clear()
    mesh.name = "SM_Pistol" + label
    piece = bpy.data.objects.new(mesh.name, mesh)
    bpy.context.scene.collection.objects.link(piece)
    piece.select_set(True)
    bpy.context.view_layer.objects.active = piece
    piece.modifiers.new("Triangles", "TRIANGULATE").keep_custom_normals = True
    bpy.ops.export_scene.fbx(filepath=str(out / (piece.name + ".fbx")), use_selection=True,
                             path_mode="STRIP", bake_anim=False, mesh_smooth_type="OFF")
    piece.select_set(False)
