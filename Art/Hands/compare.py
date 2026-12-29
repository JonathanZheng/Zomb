"""Blender: the untouched scan seen as the Unreal comparisons see it.
blender -b -P compare.py -- arm.glb out.png neutral|work|outage"""

import bpy, sys, math
from mathutils import Matrix, Vector

glb, out, look = sys.argv[sys.argv.index("--") + 1 :]
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=glb)
o = [x for x in bpy.data.objects if x.type == "MESH"][0]
o.parent = None
o.matrix_world = Matrix(
    (
        (-4.73227, -10.64762, 20.40793, 23.85569),
        (22.99522, -3.12547, 3.70154, 6.53217),
        (1.03710, 20.71496, 11.04829, -68.99693),
        (0, 0, 0, 1),
    )
)  # to hand space, cm
sc = bpy.context.scene
sc.render.engine = "BLENDER_EEVEE"
sc.render.resolution_x = 1280
sc.render.resolution_y = 720
sc.view_settings.view_transform = "AgX"
sc.world = bpy.data.worlds.new("w")
sc.world.use_nodes = True
# lights as (place, watts, colour, size), then the grey of the world. The last two are close to the game's, by eye.
SETS = dict(
    neutral=([((-30, -55, 60), 150000, (1, 1, 1), 30), ((45, -20, 50), 60000, (1, 1, 1), 30), ((0, 70, 40), 40000, (1, 1, 1), 30)], 0.10),
    work=([((20, -10, 220), 1100000, (1, 0.80, 0.55), 40), ((-120, 90, 160), 350000, (1, 0.80, 0.55), 40)], 0.06),
    outage=([((150, -90, 60), 150000, (0.35, 0.55, 1), 60), ((-60, 130, 50), 36000, (1, 0.62, 0.30), 15)], 0.006),
)
lights, grey = SETS[look]
sc.world.node_tree.nodes["Background"].inputs[0].default_value = (grey, grey, grey, 1)
flip = lambda v: Vector((v[0], -v[1], v[2]))
eye, at, up = flip((-4, -20, 60)), flip((-4, 0, 0)), flip((0, -1, 0))
f = (at - eye).normalized()
r = f.cross(up).normalized()
u = r.cross(f)
cam = bpy.data.objects.new("c", bpy.data.cameras.new("c"))
sc.collection.objects.link(cam)
sc.camera = cam
cam.data.angle = math.radians(42)
cam.data.clip_start = 1
cam.data.clip_end = 1000
cam.matrix_world = Matrix((r, u, -f)).transposed().to_4x4()
cam.location = eye
for p, e, color, size in lights:
    l = bpy.data.objects.new("l", bpy.data.lights.new("l", "AREA"))
    l.data.energy = e
    l.data.color = color
    l.data.size = size
    l.location = flip(p)
    l.rotation_euler = (-l.location).to_track_quat("-Z", "Y").to_euler()
    sc.collection.objects.link(l)
sc.render.filepath = out
bpy.ops.render.render(write_still=True)
