"""Build the oak board, its broken halves, the FBX files and the Blender source.

Run: blender -b --factory-startup --python model.py -- WORK_FOLDER
WORK_FOLDER must hold a copy of maps/. The .blend records its own folder, so
work outside the home folder and copy the results back here.

Blender axes match the engine after import: front +X, up +Z, and the sheet's
left end at -Y. Sizes below are cm. S runs 0 to 300 from the left end.
"""
import math
import sys
from pathlib import Path

import bmesh
import bpy
import numpy as np
from mathutils import Matrix, noise

WORK = Path(sys.argv[sys.argv.index("--") + 1])
D, W, H, PAD = 13.44, 4096, 2048, 32  # Matches the atlas in textures.py.
NAILS = ((19.6, 0.0, 19.3), (279.9, 0.35, 278.6))  # S at the front, Z, S at the back.
BREAK = 180.0


def wave(*p, scale, seed=0.0):
    return noise.noise((p[0] / scale + seed, p[1] / scale - seed, p[2] / scale + 2 * seed))


def atlas(s, row):
    return (PAD + s * D) / W, 1 - row / H


def build(name, verts, faces, uvs):
    """Make a closed mesh from (s, x, z) points in cm with outward normals."""
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata([(x / 100, (s - 150) / 100, z / 100) for s, x, z in verts], [], faces)
    layer = mesh.uv_layers.new(name="UVMap")
    layer.data.foreach_set("uv", [c for face in uvs for uv in face for c in uv])
    mesh.materials.append(MATERIAL)
    bm = bmesh.new()
    bm.from_mesh(mesh)
    bmesh.ops.triangulate(bm, faces=bm.faces[:])
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(mesh)
    bm.free()
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    return obj


def grid(rows, cols, closed):
    span = cols if closed else cols - 1
    return [(r * cols + c, r * cols + (c + 1) % cols, (r + 1) * cols + (c + 1) % cols, (r + 1) * cols + c)
            for r in range(rows - 1) for c in range(span)]


def boolean(obj, cutter, operation, name=None):
    if name:
        obj = obj.copy()
        obj.data = obj.data.copy()
        obj.name = obj.data.name = name
        bpy.context.collection.objects.link(obj)
    mod = obj.modifiers.new("cut", "BOOLEAN")
    mod.operation, mod.object, mod.solver = operation, cutter, "EXACT"
    with bpy.context.temp_override(object=obj, active_object=obj, selected_objects=[obj]):
        bpy.ops.object.modifier_apply(modifier=mod.name)
    bm = bmesh.new()
    bm.from_mesh(obj.data)
    bmesh.ops.triangulate(bm, faces=bm.faces[:])
    bm.to_mesh(obj.data)
    bm.free()
    return obj


def outline():
    """Section points as (x, z, corner, atlas row), counterclockwise from the lower front."""
    pts, r = [], 0.55
    arc = [math.radians(a) for a in (18, 45, 72)]
    zs = np.unique(np.round(np.r_[np.linspace(-20.45, 20.45, 27), -19.9, -19.2, -18.3, 18.7, 19.3, 19.8, 20.15], 2))

    def front(z):
        return 639 + (21 - z) * D

    def back(z):
        return 8 + (z + 21) * D

    def top(x):
        return 572 + (x + 2.5) * 67 / 5

    def low(x):
        return 1203 + (2.5 - x) * 67 / 5

    pts += [(2.5, z, 0, front(z)) for z in zs]
    for a in arc:
        x, z = 1.95 + r * math.cos(a), 20.45 + r * math.sin(a)
        pts.append((x, z, 1, front(z) if a < 0.78 else top(x)))
    pts += [(x, 21, 0, top(x)) for x in np.linspace(1.95, -1.95, 10)]
    for a in arc:
        x, z = -1.95 - r * math.sin(a), 20.45 + r * math.cos(a)
        pts.append((x, z, 1, top(x) if a < 0.8 else back(z)))
    pts += [(-2.5, z, 0, back(z)) for z in np.linspace(20.45, -20.45, 17)]
    # The strip starts at the back face, so this corner stays on it.
    for a in arc:
        x, z = -1.95 - r * math.cos(a), -20.45 - r * math.sin(a)
        pts.append((x, z, 1, back(z) if a < 0.8 else low(x)))
    pts += [(x, -21, 0, low(x)) for x in np.linspace(-1.95, 1.95, 7)]
    for a in arc:
        x, z = 1.95 + r * math.sin(a), -20.45 - r * math.cos(a)
        pts.append((x, z, 1, low(x) if a < 0.8 else front(z)))
    return pts


def shape(s, x, z, corner):
    """Large and medium wear: rounded ends, uneven edges, the chip and the bruise."""
    end = min(s, 300 - s)
    if end < 0.55:
        inset = 0.5 * (1 - math.sqrt(max(0, 1 - ((0.55 - end) / 0.55) ** 2)))
        x -= math.copysign(min(inset, abs(x)), x)
        if abs(z) > 19:
            z -= math.copysign(inset, z)
    if end < 0.02:
        ragged = 0.16 * wave(z, x, s, scale=1.6, seed=3.1) + 0.10 * wave(z, x, s, scale=0.7, seed=7.7)
        s += (1 if s < 150 else -1) * max(0, 0.10 + ragged)
    # A slight cup and bow keep long highlights from running ruler straight.
    x += 0.10 * wave(s, z * 2.5, x * 0.1, scale=38, seed=1.3) + 0.035 * wave(s, z * 3, 0, scale=7, seed=5.2)
    z += 0.09 * wave(s, 0, z * 0.02, scale=24, seed=2.4) + 0.05 * wave(s, x, z, scale=5, seed=8.8)
    if corner:
        wear = 0.13 + 0.30 * max(0, wave(s, x, z, scale=9, seed=4.4)) + 0.16 * wave(s, x, z, scale=1.7, seed=6.1)
        x -= math.copysign(wear, x)
        z -= math.copysign(wear, z)
    # Chip through the front upper edge only. The rear lip stays whole.
    d = abs(s - 149.4) / 4.6
    if d < 1 and z > 15:
        a, b = 2.5 - x, 21 - z
        k = math.sqrt(1 - d * d) * (1 + 0.45 * wave(s, x, z, scale=0.9, seed=9.5)) - (a / 2.7 + b / 1.25)
        if k > 0:
            x -= 0.46 * k * 2.7
            z -= 0.54 * k * 1.25
    # Bruised lower left front corner.
    q = math.sqrt((s / 5.2) ** 2 + ((z + 21) / 3.0) ** 2 + ((2.5 - x) / 3.0) ** 2)
    if q < 1:
        k = (1 - q) * (1 + 0.7 * wave(s, x, z, scale=0.8, seed=2.9))
        s, x, z = s + 1.7 * k, x - 1.5 * k, z + 1.6 * k
    return s, x, z


def board():
    ring = outline()
    along = np.unique(np.round(np.r_[0, 0.08, 0.22, 0.55, np.linspace(1, 6, 9), np.linspace(6, 294, 125),
                                     np.linspace(144, 155, 23), np.linspace(294, 299, 6),
                                     299.45, 299.78, 299.92, 300], 3))
    verts = [shape(s, x, z, c) for s in along for x, z, c, _ in ring]
    n, faces, uvs = len(ring), grid(len(along), len(ring), True), []
    for f in faces:
        rows = [ring[i % n][3] for i in f]
        for k in range(4):  # The unrolled strip has its one seam at the lower back edge.
            if max(rows) - rows[k] > 600:
                rows[k] = 1270 + rows[k] - 8
        uvs.append([atlas(along[i // n], row) for i, row in zip(f, rows)])
    for end, start in ((0, 0), (1, (len(along) - 1) * n)):
        loop = [start + i for i in range(n)]
        faces.append(tuple(loop))
        flat = []
        for i in loop:
            _, x, z = verts[i]
            across = min(max((x + 2.5) / 5, 0.02), 0.98)
            flat.append(((PAD + end * 1440 + (21 - z) / 42 * 1400) / W, 1 - (1310 + across * 167) / H))
        uvs.append(flat)
    return build("SM_OakBoard", verts, faces, uvs)


def dark(u, v):
    """Iron stained patch for the inside of the holes and the old split."""
    return (2952 + u * 400) / W, 1 - (1322 + v * 140) / H


def closed(name, sections, uv):
    """Skin equal length closed sections and cap both ends."""
    rows, cols = len(sections), len(sections[0])
    faces = grid(rows, cols, True) + [tuple(range(cols)), tuple((rows - 1) * cols + c for c in range(cols))]
    verts = [p for section in sections for p in section]
    return build(name, verts, faces, [[uv(i // cols, i % cols) for i in f] for f in faces])


def nail_hole(index):
    s0, z0, s1 = NAILS[index]
    sections = []
    for x in (-3.2, -2.5, -1.2, 0.5, 1.7, 2.25, 2.6, 3.2):
        t, ring = (x + 3.2) / 6.4, []
        half = 0.40 + 0.18 * t + (0.22 if x > 2.4 else 0)
        for k in range(14):
            a = 2 * math.pi * k / 14
            rad = half / max(abs(math.cos(a)), abs(math.sin(a))) * 0.88
            rad *= 1 + 0.42 * wave(math.cos(a) * 2, math.sin(a) * 2, x, scale=1.1, seed=3 + index * 5)
            ring.append((s1 + (s0 - s1) * t + rad * math.cos(a), x, z0 - 0.45 * (1 - t) + rad * 1.15 * math.sin(a)))
        sections.append(ring)
    return closed(f"hole{index}", sections, lambda r, c: dark(abs(c - 7) / 7, r / 7))


def split():
    s0, z0, _ = NAILS[1]
    sections = []
    for s in np.linspace(s0, 302.5, 34):
        t, ring = (s - s0) / (300 - s0), []
        half = 0.035 + 0.17 * t
        for x, side in ((-3.3, -1), (-1.1, -1), (1.1, -1), (3.3, -1), (3.3, 1), (1.1, 1), (-1.1, 1), (-3.3, 1)):
            mid = z0 - 0.15 * t - 0.75 * (2.5 - x) / 5 + 0.13 * wave(s, x, 0, scale=2.6, seed=1.9)
            ring.append((s, x, mid + side * half * (1 + 0.5 * wave(s, x, side * 9, scale=1.0, seed=6.6))))
        sections.append(ring)
    return closed("split", sections, lambda r, c: dark(r / 33, (c % 4) / 3))


def fracture():
    """One torn surface shared by both halves, so they fit each other."""
    rng = np.random.default_rng(180)
    z, x = np.linspace(-21.91, 21.89, 211), np.linspace(-3.3, 3.3, 28)
    Z, X = np.meshgrid(z, x, indexing="ij")

    def bundles(count, wide, thin, width):
        cz, cx = rng.uniform(-22, 22, count), rng.uniform(-3.2, 3.2, count)
        warp = 0.35 * np.sin(Z * 1.7 + X * 2.1) + 0.2 * np.sin(Z * 4.3 - X * 3.7)
        d = np.sqrt(((Z[..., None] + warp[..., None] - cz) / wide) ** 2 + ((X[..., None] - cx) / thin) ** 2)
        order = np.argsort(d, axis=2)
        near = np.take_along_axis(d, order[..., :2], axis=2)
        return order[..., 0], np.clip((near[..., 1] - near[..., 0]) / width, 0, 1)

    owner, inner = bundles(46, 1.35, 0.9, 1.1)
    length = rng.uniform(-3.5, 4.5, 46)
    long = rng.permutation(46)
    length[long[:7]] = rng.uniform(8, 21, 7)
    length[long[7:12]] = -rng.uniform(7, 15, 5)
    fine, tip = bundles(420, 0.55, 0.33, 0.9)
    small = rng.normal(0, 1.25, 420)
    base = 3.6 * np.sin(Z * 0.21 + 0.8) + 1.8 * np.sin(Z * 0.63 + 2) + 0.7 * X
    S = BREAK + base + length[owner] * inner ** 0.8 * (0.55 + 0.45 * tip) + small[fine] * tip
    S += rng.normal(0, 0.16, S.shape)
    rows, cols = S.shape
    m = rows * cols
    verts = [(S[i, j], x[j], z[i]) for i in range(rows) for j in range(cols)]
    verts += [(-20, x[j], z[i]) for i in range(rows) for j in range(cols)]
    torn = grid(rows, cols, False)
    faces = torn + [tuple(m + i for i in f) for f in torn]
    rim = [(i, 0) for i in range(rows)] + [(rows - 1, j) for j in range(1, cols)]
    rim += [(i, cols - 1) for i in range(rows - 2, -1, -1)] + [(0, j) for j in range(cols - 2, 0, -1)]
    ids = [i * cols + j for i, j in rim]
    faces += [(a, b, m + b, m + a) for a, b in zip(ids, ids[1:] + ids[:1])]

    def uv(i):
        s, x, z = verts[i]
        return atlas(s - 60, 1512 + (z + 22) * 10.4 + (x + 3.3) * 9.5)

    return build("tear", verts, faces, [[uv(i) for i in f] for f in faces])


def material():
    mat = bpy.data.materials.new("M_Oak")
    mat.use_nodes = True
    nodes, link = mat.node_tree.nodes, mat.node_tree.links.new
    out = nodes["Principled BSDF"]

    def image(name, data, vector=None):
        n = nodes.new("ShaderNodeTexImage")
        n.image = bpy.data.images.load(str(WORK / "maps" / name))
        n.image.colorspace_settings.name = "Non-Color" if data else "sRGB"
        if vector:
            link(vector, n.inputs["Vector"])
        s = nodes.new("ShaderNodeSeparateColor")
        link(n.outputs["Color"], s.inputs["Color"])
        return n.outputs["Color"], s.outputs

    def calc(op, a, b):
        n = nodes.new("ShaderNodeMath")
        n.operation = op
        for socket, value in zip(n.inputs, (a, b)):
            if isinstance(value, (int, float)):
                socket.default_value = value
            else:
                link(value, socket)
        return n.outputs[0]

    uv = nodes.new("ShaderNodeUVMap")
    scale = nodes.new("ShaderNodeVectorMath")
    scale.operation = "MULTIPLY"
    scale.inputs[1].default_value = (W / D / 32, H / D / 32, 1)
    link(uv.outputs[0], scale.inputs[0])
    base, _ = image("T_Oak_BC.png", False)
    _, orm = image("T_Oak_ORM.png", True)
    _, n = image("T_Oak_N.png", True)
    _, detail = image("T_OakDetail.png", True, scale.outputs[0])
    # Close range grain is masked off end grain by the ORM blue channel.
    gain = calc("ADD", 1, calc("MULTIPLY", calc("SUBTRACT", detail[2], 0.5), calc("MULTIPLY", orm[2], 1.1)))
    tint = nodes.new("ShaderNodeVectorMath")
    tint.operation = "SCALE"
    link(base, tint.inputs[0])
    damp = nodes.new("ShaderNodeValue")
    damp.name = damp.label = "Dampness"
    damp.outputs[0].default_value = 0
    link(calc("MULTIPLY", gain, calc("SUBTRACT", 1, calc("MULTIPLY", damp.outputs[0], .38))), tint.inputs["Scale"])
    link(tint.outputs[0], out.inputs["Base Color"])
    wet = calc("SUBTRACT", orm[1], calc("MULTIPLY", damp.outputs[0], .22))
    link(calc("MAXIMUM", wet, calc("MULTIPLY", damp.outputs[0], .5)), out.inputs["Roughness"])
    strength = calc("MULTIPLY", orm[2], 0.8)
    red = calc("ADD", n[0], calc("MULTIPLY", calc("SUBTRACT", detail[0], 0.5), strength))
    green = calc("ADD", n[1], calc("MULTIPLY", calc("SUBTRACT", detail[1], 0.5), strength))
    pack = nodes.new("ShaderNodeCombineColor")
    link(red, pack.inputs[0])
    link(calc("SUBTRACT", 1, green), pack.inputs[1])  # The maps use DirectX green.
    link(n[2], pack.inputs[2])
    bump = nodes.new("ShaderNodeNormalMap")
    link(pack.outputs[0], bump.inputs["Color"])
    link(bump.outputs[0], out.inputs["Normal"])
    return mat


bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.scene.unit_settings.system = "METRIC"
MATERIAL = material()
solid = board()
cutters = [nail_hole(0), nail_hole(1), split()]
for cutter in cutters:
    boolean(solid, cutter, "DIFFERENCE")
tear = fracture()
left = boolean(solid, tear, "INTERSECT", "SM_OakBoard_Left")
right = boolean(solid, tear, "DIFFERENCE", "SM_OakBoard_Right")
for cutter in cutters + [tear]:
    bpy.data.objects.remove(cutter, do_unlink=True)

for obj, nail in ((left, NAILS[0]), (right, NAILS[1])):  # Each half turns about its nail.
    pivot = (0, (nail[0] - 150) / 100, nail[1] / 100)
    obj.data.transform(Matrix.Translation([-c for c in pivot]))
    obj.location = pivot
for obj in (solid, left, right):
    mesh = obj.data
    # Triangulate before export so both engines see the same torn surface.
    bm = bmesh.new()
    bm.from_mesh(mesh)
    bmesh.ops.triangulate(bm, faces=bm.faces[:])
    for _ in range(5):
        tiny = [f for f in bm.faces if f.calc_area() < 1e-10]
        if not tiny:
            break
        for f in tiny:
            if f.is_valid:
                bmesh.ops.collapse(bm, edges=[min(f.edges, key=lambda e: e.calc_length())])
    bmesh.ops.remove_doubles(bm, verts=bm.verts[:], dist=0.000002)
    bmesh.ops.delete(bm, geom=[e for e in bm.edges if e.is_wire], context="EDGES")
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
    bm.to_mesh(mesh)
    bm.free()
    mesh.shade_smooth()
    mesh.set_sharp_from_angle(angle=math.radians(38))
    mesh.calc_loop_triangles()
    bm = bmesh.new()
    bm.from_mesh(mesh)
    print("MESH", obj.name, [round(v * 100, 1) for v in obj.dimensions], "cm", len(mesh.loop_triangles), "triangles",
          sum(t.area < 1e-10 for t in mesh.loop_triangles), "degenerate",
          sum(not e.is_manifold for e in bm.edges), "open edges", round(bm.calc_volume() * 1e6), "cm3")
    assert all(e.is_manifold for e in bm.edges)
    assert all(t.area >= 1e-10 for t in mesh.loop_triangles)
    bm.free()
    place = obj.location.copy()
    obj.location = (0, 0, 0)
    for other in bpy.context.scene.objects:
        other.select_set(other == obj)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.export_scene.fbx(filepath=str(WORK / f"{obj.name}.fbx"), use_selection=True, path_mode="STRIP",
                             mesh_smooth_type="OFF", bake_anim=False, add_leaf_bones=False)
    obj.location = place
left.location.z -= 0.6  # Show the mated halves below the intact board in the source file.
right.location.z -= 0.6
bpy.ops.wm.save_as_mainfile(filepath=str(WORK / "OakBoard.blend"), compress=False, relative_remap=True)
# The factory file browser stores the user's home in a fixed-width bookmark.
# Strip this metadata without changing any data block offsets.
path = WORK / "OakBoard.blend"
home = bytes(Path.home())
path.write_bytes(path.read_bytes().replace(home, b"\0" * len(home)))
