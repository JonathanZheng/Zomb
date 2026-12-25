"""Run in background Blender on OakBoard.blend with -- output_directory."""
from pathlib import Path
import sys

import bpy
from mathutils import Vector

dest = Path(sys.argv[sys.argv.index("--")+1])
dest.mkdir(exist_ok=True)
scene = bpy.context.scene
scene.render.engine = "CYCLES"
scene.cycles.samples = 10
scene.cycles.use_denoising = True
scene.cycles.max_bounces = 2
scene.view_settings.view_transform = "Standard"
scene.world = bpy.data.worlds.new("Grey")
scene.world.use_nodes = True
scene.world.node_tree.nodes["Background"].inputs[0].default_value = (.18,.18,.18,1)
bpy.ops.object.camera_add()
cam = scene.camera = bpy.context.object
bpy.ops.object.light_add(type="AREA")
lamp = bpy.context.object
lamp.data.size = 2
for obj in scene.objects:
    if obj.name.endswith(("_Left", "_Right")):
        obj.location.z += .6

for light in ("neutral", "graze", "damp"):
    bpy.data.materials["M_Oak"].node_tree.nodes["Dampness"].outputs[0].default_value = float(light=="damp")
    for shot, suffix, target, offset, width, height, span in [
        ("front", "", (0,0,0), (4,0,0), 1800,324,3.12),
        ("back", "", (0,0,0), (-4,0,0), 1800,324,3.12),
        ("left", "", (0,-.28,0), (3,-2,.8), 1200,420,0),
        ("right", "", (0,.28,0), (3,2,.8), 1200,420,0),
        ("chip", "", (0,0,.19), (.5,0,.09), 880,400,0),
        ("split", "", (0,1.41,0), (.4,.31,.05), 880,650,0),
        ("front-end-left", "", (0,-1.28,0), (.5,0,0), 880,650,0),
        ("front-end-right", "", (0,1.28,0), (.5,0,0), 880,650,0),
        ("back-end-left", "", (0,1.28,0), (-.5,0,0), 880,650,0),
        ("back-end-right", "", (0,-1.28,0), (-.5,0,0), 880,650,0),
        ("front-middle", "", (0,.3,0), (.5,0,0), 880,650,0),
        ("back-middle", "", (0,.3,0), (-.5,0,0), 880,650,0),
        ("tearL", "_Left", (0,.31,0), (.4,.32,.05), 800,800,0),
        ("tearR", "_Right", (0,.31,0), (.4,-.32,.05), 800,800,0),
    ]:
        for obj in scene.objects:
            if obj.type == "MESH":
                obj.hide_render = obj.name != "SM_OakBoard" + suffix
        cam.data.type = "ORTHO" if span else "PERSP"
        cam.data.ortho_scale = span or 1
        cam.data.lens = 45 if width == 1200 else 34
        cam.location = Vector(target) + Vector(offset)
        cam.rotation_euler = (-Vector(offset)).to_track_quat("-Z","Y").to_euler()
        sign = -1 if offset[0] < 0 else 1
        direction = -1 if shot in ("tearR","left") else 1
        delta = (3*sign, .55*direction, 1.6) if light!="graze" else (.6*sign, 3*direction, .95)
        lamp.location = Vector(target) + Vector(delta)
        lamp.rotation_euler = (-Vector(delta)).to_track_quat("-Z","Y").to_euler()
        lamp.data.energy = 112 if light!="graze" else 235
        scene.render.resolution_x, scene.render.resolution_y = width,height
        scene.render.filepath = str(dest / f"{light}-{shot}.png")
        bpy.ops.render.render(write_still=True)
