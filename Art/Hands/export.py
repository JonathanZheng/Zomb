"""Blender: build both skinned arms and write one FBX each. blender -b -P export.py -- <arm npz folder> <output folder>"""

import bpy, sys, numpy as np
from mathutils import Vector

src, out = sys.argv[sys.argv.index("--") + 1 :][:2]


def build(side):
    z = np.load(f"{src}/arm{side}.npz")
    left = side == "Left"
    flip = np.array([1, 1 if left else -1, 1])  # UE to Blender flips Y, the left arm flips again
    names = [str(b) for b in z["bones"]]
    W = z["W"].copy()
    f = names.index("forearm")
    for t in ("twist1", "twist2"):
        W[:, f] += W[:, names.index(t)]
        W[:, names.index(t)] = 0
    n0 = len(z["V"])
    used = np.unique(z["Q"])
    remap = np.full(n0, -1)
    remap[used] = np.arange(len(used))
    ns = len(used)
    nl = len(z["SV"])
    V = np.concatenate([z["V"][used], z["SV"], z["BV"]]) * flip
    bn = np.zeros_like(z["BV"])
    fc = z["BF"]
    bfn = np.cross(z["BV"][fc[:, 1]] - z["BV"][fc[:, 0]], z["BV"][fc[:, 2]] - z["BV"][fc[:, 0]])
    for i in range(3):
        np.add.at(bn, fc[:, i], bfn)
    bn /= np.linalg.norm(bn, axis=1, keepdims=True)
    N = np.concatenate([z["N"][used], z["SN"], bn]) * flip
    tri = lambda q: np.vstack([q[:, [0, 1, 2]], q[:, [0, 2, 3]]])
    faces = np.concatenate([tri(remap[z["Q"]]), tri(z["SQ"]) + ns, fc + ns + nl])
    mat = np.r_[np.zeros(len(z["Q"]) * 2, int), np.ones(len(z["SQ"]) * 2 + len(fc), int)]
    uv = np.concatenate([z["UV"][tri(z["C"])], z["SUV"][tri(z["SQ"])], z["BU"][fc]])
    K = np.concatenate([np.ones((ns, 2)), z["SK"], np.tile([0.9, 0.0], (len(z["BV"]), 1))])
    if not left:
        faces = faces[:, ::-1]
        uv = uv[:, ::-1]
    me = bpy.data.meshes.new("SK_Hand" + side)
    me.from_pydata(V.tolist(), [], faces.tolist())
    me.polygons.foreach_set("material_index", mat)
    me.polygons.foreach_set("use_smooth", np.ones(len(faces), bool))
    l = me.uv_layers.new(name="UVMap")
    t = uv.reshape(-1, 2).copy()
    t[:, 1] = 1 - t[:, 1]
    l.data.foreach_set("uv", t.ravel())
    c = me.color_attributes.new("Color", "FLOAT_COLOR", "CORNER")
    k = K[faces.ravel()]
    c.data.foreach_set("color", np.c_[k[:, 0], k[:, 1], np.zeros(len(k)), np.ones(len(k))].ravel())
    me.normals_split_custom_set_from_vertices(N.tolist())
    me.validate(clean_customdata=False)
    me.update()
    for m in ("HandSkin", "HandSleeve"):
        me.materials.append(
            bpy.data.materials.get(m + side if m == "HandSkin" else m) or bpy.data.materials.new(m + side if m == "HandSkin" else m)
        )
    o = bpy.data.objects.new("SK_Hand" + side, me)
    bpy.context.collection.objects.link(o)
    ar = bpy.data.objects.new("Arm" + side, bpy.data.armatures.new("Arm" + side))
    bpy.context.collection.objects.link(ar)
    bpy.context.view_layer.objects.active = ar
    bpy.ops.object.mode_set(mode="EDIT")
    P = z["bp"] * flip
    par = [str(p) for p in z["par"]]
    keep = [n for n in names if not n.startswith("twist")]
    for n in keep:
        b = ar.data.edit_bones.new(n)
        b.head = P[names.index(n)]
        b.tail = b.head + Vector((1.0, 0, 0))
    for n in keep:
        p = par[names.index(n)]
        if p:
            ar.data.edit_bones[n].parent = ar.data.edit_bones[p]
    bpy.ops.object.mode_set(mode="OBJECT")
    WW = np.zeros((len(V), len(names)))
    WW[:ns, : W.shape[1]] = W[used]
    WW[ns:, f] = 1
    up = names.index("upperarm")
    WW[ns : ns + nl, up] = z["SU"]
    WW[ns : ns + nl, f] = 1 - z["SU"]
    for i, n in enumerate(names):
        if n not in keep:
            continue
        g = o.vertex_groups.new(name=n)
        w = WW[:, i]
        for v in np.where(w > 0)[0]:
            g.add([int(v)], float(w[v]), "REPLACE")
    o.parent = ar
    o.modifiers.new("Armature", "ARMATURE").object = ar
    return o, ar


if __name__ == "__main__":
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.scene.unit_settings.scale_length = 0.01
    for side in ("Right", "Left"):
        o, a = build(side)
        bpy.ops.object.select_all(action="DESELECT")
        o.select_set(True)
        a.select_set(True)
        bpy.context.view_layer.objects.active = a
        bpy.ops.export_scene.fbx(
            filepath=f"{out}/SK_Hand{side}.fbx",
            use_selection=True,
            path_mode="STRIP",
            bake_anim=False,
            add_leaf_bones=False,
            mesh_smooth_type="OFF",
            colors_type="LINEAR",
            use_tspace=True,
            armature_nodetype="NULL",
        )
        print("EXPORTED", side, len(o.data.vertices), len(o.data.polygons))
