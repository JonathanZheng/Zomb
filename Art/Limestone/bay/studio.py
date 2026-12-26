"""Studio pair with Unreal LightingProof. Execute from model.py with -- render."""
from math import radians


def material():
    mat = bpy.data.materials.new("Limestone")
    mat.use_nodes = True
    tree = mat.node_tree
    bsdf = tree.nodes.get("Principled BSDF")
    wire = tree.links.new

    def node(kind):
        return tree.nodes.new("ShaderNode" + kind)

    def texture(suffix):
        sample = node("TexImage")
        sample.image = bpy.data.images.load(str(root / "maps" / ("T_Caen_"+suffix+".png")))
        if suffix != "BC":
            sample.image.colorspace_settings.name = "Non-Color"
        if suffix == "Patina":
            coords = node("UVMap")
            coords.uv_map = "Wall"
            sample.extension = "EXTEND"
            wire(coords.outputs[0], sample.inputs[0])
        return sample.outputs[0]

    def channels(suffix):
        split = node("SeparateColor")
        wire(texture(suffix), split.inputs[0])
        return split.outputs

    def calc(operation, a, b):
        op = node("Math")
        op.operation = operation
        wire(a, op.inputs[0])
        if isinstance(b, float):
            op.inputs[1].default_value = b
        else:
            wire(b, op.inputs[1])
        return op.outputs[0]

    glaze = channels("Patina")
    gain = node("VectorMath")
    gain.operation = "SCALE"
    wire(texture("BC"), gain.inputs[0])
    fines = node("UVMap")
    fines.uv_map = "Fines"
    axis = node("SeparateXYZ")
    wire(fines.outputs[0], axis.inputs[0])
    wire(calc("MULTIPLY", glaze[0], calc("MULTIPLY", axis.outputs[0], 2.)), gain.inputs["Scale"])
    wire(gain.outputs[0], bsdf.inputs["Base Color"])
    wire(calc("ADD", channels("ORM")[1], calc("SUBTRACT", glaze[1], .5)), bsdf.inputs["Roughness"])
    normal = channels("N")
    xyz = node("CombineColor")
    for i in range(3):
        wire(calc("ADD", calc("MULTIPLY", normal[i], -1.), 1.) if i == 1 else normal[i], xyz.inputs[i])
    bump = node("NormalMap")
    bump.inputs["Strength"].default_value = .68
    wire(xyz.outputs[0], bump.inputs["Color"])
    wire(bump.outputs[0], bsdf.inputs["Normal"])
    return mat


obj = Bay(0, 0).mesh("Master")
obj.data.materials.append(material())
scene.render.engine = "CYCLES"
scene.cycles.samples = 5
scene.cycles.max_bounces = 2
scene.cycles.use_denoising = True
scene.render.resolution_x = 2880
scene.render.resolution_y = 1864
scene.render.resolution_percentage = 100
scene.render.threads_mode = "FIXED"
scene.render.threads = 4
scene.view_settings.view_transform = "Standard"
scene.view_settings.exposure = .34
scene.world = bpy.data.worlds.new("Grey")
scene.world.color = (.19, .19, .19)
camera = bpy.data.objects.new("Camera", bpy.data.cameras.new("Lens"))
scene.collection.objects.link(camera)
scene.camera = camera
camera.data.sensor_width = 36
camera.data.lens = 18
camera.rotation_euler = (radians(90), 0, 0)
sun = bpy.data.objects.new("Key", bpy.data.lights.new("Sun", "SUN"))
scene.collection.objects.link(sun)
sun.data.angle = radians(.54)
for label, pitch, yaw, energy in [("neutral", -20, -65, 3.2), ("rake", -8, -11, 12)]:
    sun.rotation_euler = Vector((cos(radians(yaw))*cos(radians(pitch)),
                                 -sin(radians(yaw))*cos(radians(pitch)),
                                 sin(radians(pitch)))).to_track_quat("-Z", "Y").to_euler()
    sun.data.energy = energy
    if "move" in sys.argv:
        from move import path
        scene.render.resolution_x = 720
        scene.render.resolution_y = 405
        scene.cycles.samples = 2
        scene.cycles.use_denoising = False
        scene.render.use_persistent_data = True
        for frame, (x, distance, z, angle) in enumerate(path()):
            camera.location = (x/100, -distance/100, z/100)
            camera.rotation_euler.z = -radians(angle)
            scene.render.filepath = str(out / f"{label}_{frame:04}.png")
            bpy.ops.render.render(write_still=True)
        continue
    for suffix, eye in [("", (3, -3, 1.15)), ("_chip", (1.8, -.5, 1.42))]:
        camera.location = eye
        scene.render.filepath = str(out / (label+suffix+".png"))
        bpy.ops.render.render(write_still=True)

if "move" not in sys.argv:
    # Local equivalent of the work sconce, pendant and emergency fill. Blender
    # point lights have a different falloff law. Leave full GI to the engine.
    sun.hide_render = True
    camera.location = (3, -3, 1.15)
    for state, ambient, lights in [
            ("front", (.085, .077, .065), [((.44, -1.25, 2.2), 245), ((3, -4.8, 3.94), 500)]),
            ("dark", (.017, .018, .026), [((.44, -6.88, .86), 48)])]:
        scene.world.color = ambient
        points = []
        for position, power in lights:
            lamp = bpy.data.objects.new("Lamp", bpy.data.lights.new("Lamp", "POINT"))
            scene.collection.objects.link(lamp)
            lamp.location = position
            lamp.data.energy = power
            lamp.data.color = (1, .76, .5) if state == "front" else (1, .6, .3)
            points.append(lamp)
        scene.render.filepath = str(out / (state+".png"))
        bpy.ops.render.render(write_still=True)
        for lamp in points:
            lamp.hide_render = True
