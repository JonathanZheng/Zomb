"""Headless Blender source. Bake mesh exports in Saved/Stone and render the first lift."""
from pathlib import Path
from math import sin, cos, exp, ceil
from random import Random
import sys

import bpy
import bmesh
from mathutils import Vector

root = Path(__file__).resolve().parent
sys.path.insert(0, str(root))
from courses import blocks

out = root.parents[2] / "Saved/Stone"
out.mkdir(parents=True, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.unit_settings.system = "METRIC"


class Bay:
    def __init__(self, lift, bay):
        self.origin = (bay * 600, lift * 230)
        self.rng = Random(300 + lift * 4 + bay)
        self.vertices, self.faces, self.offsets = [], [], []
        for key, a, b, low, high in blocks(lift, bay):
            self.block(key, a, b, low, high)

    def point(self, x, depth, z):
        self.vertices.append(((x-self.origin[0]) / 100, depth / 100, (z-self.origin[1]) / 100))
        self.offsets.append(self.offset)
        return len(self.vertices) - 1

    def slab(self, front, back):
        # Front and back grids share their perimeter with all four returns.
        for grid in (front, back):
            for lo, hi in zip(grid, grid[1:]):
                for i in range(len(lo)-1):
                    self.faces.append((lo[i], lo[i+1], hi[i+1], hi[i]))
        for f, b in [(front[0], back[0]), (front[-1], back[-1])] + [
                ([r[j] for r in front], [r[j] for r in back]) for j in (0, -1)]:
            for i in range(len(f)-1):
                self.faces.append((f[i], b[i], b[i+1], f[i+1]))

    def lime(self, a, b, low, high, depth):
        self.slab(*[[[self.point(x, d, z) for x in (a, b)] for z in (low, high)]
                    for d in (depth, 30.5 if depth > 3 else 31.)])

    def block(self, key, a, b, low, high):
        r = self.rng.uniform
        hero = key == (0, 0, 3, 2)
        self.offset = (r(0, 1), r(0, 1), r(-.28, .28) if key != (0, 0, 3, 3) else .116)
        # Each block carries its left and lower mortar, including the staggered courses.
        self.lime(a-.35 if a else 0, a+.35, low+.35, high-.35, .8 if hero else r(.66, 1.12))
        self.lime(a, b, low-.35 if low else 0, low+.35, r(.69, 1.04))
        if b == 2400:
            self.lime(b-.35, b, low+.35, high-.35, .84)
        if high == 1380:
            self.lime(a, b, high-.35, high, .84)
        # Continuous thick heart behind mortar closes even a missing shoulder.
        self.lime(a, b, low, high, 3.2)
        face = 0 if hero else .4 if key == (0, 0, 3, 1) else r(.015, .46)
        step = 6 if low < 460 else 14

        def samples(w, special):
            n = ceil((w-2) / step)
            values = [.21] + [1 + (w-2)*i/n for i in range(n+1)] + [w-.21]
            if special:
                values = [.2] + list(range(1, 19)) + [v for v in values if v > 18.6]
            return values

        front, back = [], []
        for v in reversed(samples(high-low, hero)):
            f, g = [], []
            for u in samples(b-a, hero):
                edge = min(u, v, b-a-u, high-low-v)
                x, z = a+u, high-v
                if edge < .3:
                    x += r(-.055, .055)
                    z += r(-.055, .055)
                d = face + r(0, .045)
                if edge < .3:
                    d += r(.02, .22) + r(0, 1.15) * self.rng.random() ** 12
                if hero and u < 18 and v < 15:
                    t = 1 - (u/17)**1.3 - (v/13)**1.1 + r(-.06, .06)
                    if t > 0:
                        d = min(2.6, 2.9 * t ** .65 + r(-.23, .23))
                f.append(self.point(x, max(0, d), z))
                g.append(self.point(x, 32 if edge > .3 else 31.86, z))
            front.append(f)
            back.append(g)
        self.slab(front, back)

    def mesh(self, name):
        mesh = bpy.data.meshes.new(name)
        mesh.from_pydata(self.vertices, [], self.faces)
        bm = bmesh.new()
        bm.from_mesh(mesh)
        bmesh.ops.triangulate(bm, faces=bm.faces[:])
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
        assert all(e.is_manifold for e in bm.edges)
        assert min(f.calc_area() for f in bm.faces) > 1e-10
        bm.to_mesh(mesh)
        bm.free()
        uv = mesh.uv_layers.new(name="Quarry")
        glaze = mesh.uv_layers.new(name="Wall")
        for face in mesh.polygons:
            side = max(range(3), key=lambda i: abs(face.normal[i]))
            for j in face.loop_indices:
                i = mesh.loops[j].vertex_index
                x, d, z = self.vertices[i]
                du, dv, angle = self.offsets[i]
                s, t = [(d, z), (x, z), (x, d)][side]
                uv.data[j].uv = ((s*cos(angle)-t*sin(angle))/2.048+du,
                                 (t*cos(angle)+s*sin(angle))/2.048+dv)
                glaze.data[j].uv = ((x+self.origin[0]/100)/24, (z+self.origin[1]/100)/13.8)
        mesh.uv_layers.active_index = 0
        obj = bpy.data.objects.new(name, mesh)
        scene.collection.objects.link(obj)
        print(name, len(mesh.polygons), "triangles")
        return obj


def export():
    for lift in range(6):
        for bay in range(4):
            obj = Bay(lift, bay).mesh(f"SM_Caen_{lift}{bay}")
            obj.select_set(True)
            bpy.context.view_layer.objects.active = obj
            bpy.ops.export_scene.fbx(filepath=str(out / (obj.name + ".fbx")), use_selection=True,
                                     path_mode="STRIP", mesh_smooth_type="FACE", bake_anim=False)
            bpy.data.objects.remove(obj, do_unlink=True)


if "--" not in sys.argv:
    export()
else:
    exec((root / "studio.py").read_text())
