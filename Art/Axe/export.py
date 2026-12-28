"""Preserve the fitted head and grip as one rigid tool. Run in Blender."""
from pathlib import Path
from math import radians

import bpy
from mathutils import Matrix

out = Path(__file__).resolve().parent
obj = bpy.data.objects["wooden_axe"]
bpy.ops.object.select_all(action="DESELECT")
obj.select_set(True)
bpy.context.view_layer.objects.active = obj
obj.data.transform(Matrix.Rotation(radians(90), 4, "Z"))
obj.data.materials.clear()
obj.name = obj.data.name = "SM_WoodenAxe"
obj.modifiers.new("Triangles", "TRIANGULATE").keep_custom_normals = True
bpy.ops.export_scene.fbx(filepath=str(out / "SM_WoodenAxe.fbx"), use_selection=True,
                         path_mode="STRIP", bake_anim=False, mesh_smooth_type="OFF")
