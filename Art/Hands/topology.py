"""Undo two rounds of subdivision in the scan. topology.py arm.glb writes src/lod.npz and src/map*.png."""

import collections, json, os, struct, sys
import cv2, numpy as np

data = open(sys.argv[1], "rb").read()
size = struct.unpack("<I", data[12:16])[0]
gltf = json.loads(data[20 : 20 + size])
start = 28 + size


def accessor(i):
    a = gltf["accessors"][i]
    v = gltf["bufferViews"][a["bufferView"]]
    width = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4}[a["type"]]
    kind = {5126: "<f4", 5125: "<u4"}[a["componentType"]]
    offset = start + v.get("byteOffset", 0) + a.get("byteOffset", 0)
    return np.ndarray((a["count"], width), kind, data, offset, (v.get("byteStride") or 4 * width, 4)).copy()


def quads(faces, weld):
    """The file lists the two triangles of each quad one after the other. Returns positions and UV corners."""
    out, corners = [], []
    for a, c in zip(faces[::2], faces[1::2]):
        wa, wc = weld[a], weld[c]
        i = next(k for k in range(3) if wa[k] not in wc)
        j = next(k for k in range(3) if wc[k] not in wa)
        out.append([wa[i], wa[(i + 1) % 3], wc[j], wa[(i + 2) % 3]])
        corners.append([a[i], a[(i + 1) % 3], c[j], a[(i + 2) % 3]])
    return np.array(out), np.array(corners)


def coarser(q, n):
    """Walk out from one extraordinary point and label each vertex: 0 coarse, 1 on an edge, 2 inside a face."""
    faces = collections.defaultdict(list)
    for f, x in enumerate(q):
        for i in range(4):
            faces[frozenset((x[i], x[(i + 1) % 4]))].append(f)
    valence = collections.Counter(v for e in faces for v in e)
    border = {v for e, f in faces.items() if len(f) == 1 for v in e}
    around = collections.defaultdict(list)
    for f, x in enumerate(q):
        for v in x:
            around[v].append(f)
    label = np.full(n, -1, np.int8)
    done = np.zeros(len(q), bool)

    def put(f, i):
        for k, l in ((i, 0), (i + 1, 1), (i + 2, 2), (i + 3, 1)):
            v = q[f][k % 4]
            assert label[v] in (-1, l), "the mesh is not a clean subdivision"
            label[v] = l
        done[f] = True

    seed = next(v for v in valence if valence[v] != 4 and v not in border)
    todo = list(around[seed])
    for f in todo:
        put(f, list(q[f]).index(seed))
    while todo:
        x = q[todo.pop()]
        for i in range(4):
            for g in faces[frozenset((x[i], x[(i + 1) % 4]))]:
                if not done[g]:
                    y = [label[v] for v in q[g]]
                    put(g, y.index(0) if 0 in y else (y.index(2) + 2) % 4)
                    todo.append(g)
    assert done.all()
    out, corners = [], []
    for v in np.where(label == 2)[0]:
        ring = {}
        for f in around[v]:
            x = list(q[f])
            i = x.index(v)
            ring[x[(i + 1) % 4]] = (x[i - 1], x[(i + 2) % 4], (f, (i + 2) % 4))
        k = next(iter(ring))
        face = []
        for _ in range(4):
            k, *corner = ring[k]
            face.append(corner)
        out.append([c for c, _ in face])
        corners.append([c for _, c in face])
    return np.array(out), np.array(corners)


os.makedirs("src", exist_ok=True)
P, UV, F = accessor(0).astype(float), accessor(3), accessor(4).reshape(-1, 3)
P = np.c_[P[:, 0], -P[:, 2], P[:, 1]]  # Y up to Z up
U, weld = np.unique(np.round(P, 6), axis=0, return_inverse=True)
levels = [quads(F, weld.ravel())]
for _ in range(2):
    q, c = coarser(levels[-1][0], len(U))
    levels.append((q, levels[-1][1][c[..., 0], c[..., 1]]))
    print("quads", len(q))
np.savez("src/lod.npz", U=U, UV=UV, **{f"q{i}": q for i, (q, _) in enumerate(levels)}, **{f"c{i}": c for i, (_, c) in enumerate(levels)})
for i, image in enumerate(gltf["images"]):
    v = gltf["bufferViews"][image["bufferView"]]
    at = start + v.get("byteOffset", 0)
    cv2.imwrite(f"src/map{i}.png", cv2.imdecode(np.frombuffer(data[at : at + v["byteLength"]], np.uint8), cv2.IMREAD_COLOR))
