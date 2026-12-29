"""Export the moving parts with a common pivot. Run in Blender with -- GUN.glb SHELL.glb OUT."""
import sys
from math import pi
from pathlib import Path

import bmesh
import bpy
from mathutils import Matrix

# The gun faces -X at real scale. Turn it round, centre it and put the front
# bead 5.5 cm above the pivot, which is near the middle of its length.
GUN = Matrix.Translation((-.08, -.00224, -.1033)) @ Matrix.Rotation(pi, 4, "Z")
# One loose shell stands on its rim, 0.195 units wide. A 12 gauge rim is 2.22 cm.
SHELL_BASE = (-.6195, -.7145, -.752)
SHELL = Matrix.Rotation(pi / 2, 4, "Y") @ Matrix.Scale(.0222 / .195, 4) @ Matrix.Translation(SHELL_BASE).inverted()
PARTS = {
    "Body": ("R870_Base_R", "R870_ABL_", "R870_Safety_", "R870_GunButt_WM2_", "R870_BarrelMag_B20M4_WM_", "R870_MagB_"),
    "Pump": ("R870_HandGuard_WM2_", "R870_mechanism_"),
    "Carrier": ("R870_Carrier_",),
    "Trigger": ("R870_Trigger_",),
}
SLOTS = {"Base": "Body", "mechanism": "Bolt", "HandGuard": "Pump", "GunButt": "Stock", "BarrelMag": "Barrel",
         "12gauge": "Shell"}


def load(path):
    """Import a model, name its materials after their maps and return its meshes."""
    bpy.ops.import_scene.gltf(filepath=path)
    for material in bpy.data.materials:
        for key, name in SLOTS.items():
            if key in material.name:
                material.name = "Shotgun" + name
    return [obj for obj in bpy.context.selected_objects if obj.type == "MESH"]


def piece(label, sources, place):
    """Join copies of the sources into one mesh, with a material slot for each set of maps."""
    bpy.ops.object.select_all(action="DESELECT")
    for source in sources:
        mesh = source.data.copy()
        mesh.transform(place @ source.matrix_world)
        copy = bpy.data.objects.new("Part", mesh)
        bpy.context.scene.collection.objects.link(copy)
        copy.select_set(True)
        bpy.context.view_layer.objects.active = copy
    if len(sources) > 1:
        bpy.ops.object.join()
    obj = bpy.context.view_layer.objects.active
    obj.name = obj.data.name = "SM_Shotgun" + label
    return obj


def trim(obj, keep):
    """Delete the faces whose centre fails the test."""
    data = bmesh.new()
    data.from_mesh(obj.data)
    drop = [face for face in data.faces if not keep(face.calc_center_median())]
    bmesh.ops.delete(data, geom=drop, context="FACES")
    data.to_mesh(obj.data)
    data.free()
    return obj


def build(gun, shells):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sources = load(gun)
    pieces = [piece(label, [next(o for o in sources if o.name.startswith(name)) for name in names], GUN)
              for label, names in PARTS.items()]
    source = next(o for o in load(shells) if "12gauge" in o.name)
    # A fired hull is the same shell with the crimp at the mouth gone.
    for label, length in (("Shell", .1), ("Hull", .0555)):
        pieces.append(trim(piece(label, [source], SHELL),
                           lambda c: abs(c.y) < .0125 and abs(c.z) < .0125 and -.001 < c.x < length))
    return pieces


if __name__ == "__main__":
    gun, shells, out = sys.argv[sys.argv.index("--") + 1:]
    for obj in build(gun, shells):
        bpy.ops.object.select_all(action="DESELECT")
        obj.select_set(True)
        bpy.context.view_layer.objects.active = obj
        obj.modifiers.new("Triangles", "TRIANGULATE").keep_custom_normals = True
        bpy.ops.export_scene.fbx(filepath=str(Path(out) / (obj.name + ".fbx")), use_selection=True,
                                 path_mode="STRIP", bake_anim=False, mesh_smooth_type="OFF")
