"""Repack the visible skin into one 2048 atlas and even out the baked light."""

import numpy as np, cv2, canon, rast

CUT = -12.0
T = 2048


def islands():
    c = canon.C[0]
    V = canon.V
    q = canon.Q[0]
    keep = V[q][:, :, 0].max(1) > CUT
    from scipy.sparse import coo_matrix
    from scipy.sparse.csgraph import connected_components

    n = len(canon.UV)
    r = np.concatenate([c[:, i] for i in range(3)])
    s = np.concatenate([c[:, i + 1] for i in range(3)])
    k, l = connected_components(coo_matrix((np.ones(len(r)), (r, s)), (n, n)), False)
    return keep, l


def build():
    keep, l = islands()
    c = canon.C[0]
    UV = canon.UV.copy()
    ids, cnt = np.unique(l[c[keep][:, 0]], return_counts=True)
    print("islands", len(ids), sorted(cnt)[::-1][:12])
    big = ids[np.argsort(-cnt)[:2]]
    info = []
    for n, i in enumerate(big):
        used = np.unique(c[keep][l[c[keep][:, 0]] == i])
        p = UV[used] * 4096
        # rigid turn so the fingers point up the image, fingers of one sheet down
        vx = np.zeros(len(UV))
        vx[canon.C[0].ravel()] = canon.V[canon.Q[0].ravel()][:, 0]
        A = np.c_[p - p.mean(0)]
        g = np.linalg.lstsq(np.c_[A, np.ones(len(A))], vx[used], rcond=None)[0][:2]
        a = np.arctan2(g[1], g[0])
        want = -np.pi / 2 if n == 0 else np.pi / 2
        t = want - a
        R = np.array([[np.cos(t), -np.sin(t)], [np.sin(t), np.cos(t)]])
        info.append((used, p @ R.T, t, i))
    print("sizes", [np.ptp(x[1], axis=0).round() for x in info])
    return keep, l, info


def smooth_field(x, sig):
    """diffuse a vertex field over the skin, across the seams"""
    from scipy.sparse import coo_matrix, diags
    from scipy.sparse.linalg import splu

    Q = canon.Q[0]
    V = canon.V
    F = rast.tri(Q)
    n = len(V)
    a = np.linalg.norm(np.cross(V[F[:, 1]] - V[F[:, 0]], V[F[:, 2]] - V[F[:, 0]]), axis=1) / 6
    M = np.zeros(n)
    [np.add.at(M, F[:, i], a) for i in range(3)]
    I = []
    J = []
    W = []
    for i, j, k in ((0, 1, 2), (1, 2, 0), (2, 0, 1)):
        e1 = V[F[:, i]] - V[F[:, k]]
        e2 = V[F[:, j]] - V[F[:, k]]
        w = np.clip((e1 * e2).sum(1) / np.maximum(np.linalg.norm(np.cross(e1, e2), axis=1), 1e-9), 0.02, 20) / 2
        I += [F[:, i], F[:, j]]
        J += [F[:, j], F[:, i]]
        W += [w, w]
    A = coo_matrix((np.concatenate(W), (np.concatenate(I), np.concatenate(J))), (n, n)).tocsr()
    L = diags(np.asarray(A.sum(1)).ravel()) - A
    S = splu((diags(M) + sig * sig / 4 * L).tocsc())
    y = x
    for _ in range(2):
        y = S.solve(M[:, None] * y)
    return y


def raster(uvpx, F, val, size):
    """vertex values -> image, corner indexed"""
    Z = np.zeros((size, size))
    I = np.full((size, size), -1, np.int64)
    B = np.zeros((size, size, 3))
    rast._fill(uvpx, np.ones(len(uvpx)), F.astype(np.int64), Z, I, B)
    m = I >= 0
    o = np.zeros((size, size, val.shape[1]), np.float32)
    o[m] = (val[F[I[m]]] * B[m][..., None]).sum(1)
    return o, m


def main():
    keep, l, info = build()
    src = [cv2.imread(f"src/map{i}.png").astype(np.float32) for i in range(3)]
    ck = canon.C[0][keep]
    pos = np.zeros((len(canon.UV), 2))
    isl = np.zeros(len(canon.UV), int)
    for n, (u, p, t, i) in enumerate(info):
        p = p - p.min(0)
        pos[u] = p
        isl[u] = n
    H = int(max(np.ptp(x[1], axis=0)[1] for x in info))
    tri = rast.tri(ck)
    m = []
    for n in (0, 1):
        f = tri[isl[tri[:, 0]] == n]
        im = np.zeros((H // 4 + 20, 1400), np.uint8)
        for x in pos[f]:
            cv2.fillConvexPoly(im, np.int32(x / 4 + 10), 1)
        m.append(cv2.dilate(im, np.ones((13, 13))))
    best = None
    for dy in (0, H // 4 - int(np.ptp(info[1][1], axis=0)[1] / 4)):
        for dx in range(100, 600, 2):
            b = np.roll(np.roll(m[1], dx, 1), dy, 0)
            if not (m[0] & b).any():
                best = min(best or (1e9, 0, 0), (dx, dy, 0))
                break
    dx, dy, _ = best
    pos[isl == 1] += [dx * 4, dy * 4]
    used = np.unique(ck)
    e = pos[used].max(0) - pos[used].min(0)
    sc = (T - 16) / e.max()
    off = 8 - pos[used].min(0) * sc + (T - 16 - e * sc) / 2
    print("interlock", dx * 4, dy * 4, "extent", e, "scale", sc, "px/cm", 83 * sc)
    uv = pos * sc + off
    tri = rast.tri(ck)
    # which island owns each texel
    mk = [raster(uv, tri[isl[tri[:, 0]] == n], np.ones((len(uv), 1)), T)[1] for n in (0, 1)]
    d = [cv2.distanceTransform((~x).astype(np.uint8), cv2.DIST_L2, 5) for x in mk]
    own = d[1] < d[0]
    out = []
    for n, (u, p, t, i) in enumerate(info):
        s = canon.UV[u] * 4096
        A = np.linalg.lstsq(np.c_[s, np.ones(len(s))], uv[u], rcond=None)[0].T
        print("affine err", abs(s @ A[:, :2].T + A[:, 2] - uv[u]).max())
        w = [
            cv2.warpAffine(
                cv2.GaussianBlur(x, (0, 0), 0.45),
                A.astype(np.float64),
                (T, T),
                flags=cv2.INTER_CUBIC,
                borderMode=cv2.BORDER_REFLECT,
            )
            for x in src
        ]
        R = A[:, :2] / sc
        nx = w[2][..., 2] / 127.5 - 1
        ny = -(w[2][..., 1] / 127.5 - 1)
        nx, ny = R[0, 0] * nx + R[0, 1] * ny, R[1, 0] * nx + R[1, 1] * ny
        out.append((w[0], w[1], nx, ny))
    pick = lambda k: np.where(own[..., None] if out[0][k].ndim == 3 else own, out[1][k], out[0][k])
    bc, orm, nx, ny = [pick(k) for k in range(4)]
    # keep the pads clean: beyond 6 px repeat the nearest skin
    inside = mk[0] | mk[1]
    # vertex colours, linear, for light removal
    first = np.zeros(len(canon.V), int)
    first[canon.Q[0].ravel()] = canon.C[0].ravel()
    lin = lambda x: np.power(np.clip(x, 1, 255) / 255, 2.2)
    blur = cv2.GaussianBlur(src[0], (0, 0), 6)
    vc = lin(rast.samp(blur, canon.UV[canon.C[0].ravel()]))
    acc = np.zeros((len(canon.V), 3))
    cn = np.zeros(len(canon.V))
    np.add.at(acc, canon.Q[0].ravel(), vc)
    np.add.at(cn, canon.Q[0].ravel(), 1)
    vc = np.log(acc / cn[:, None])
    lo = smooth_field(vc, 1.3)
    hi = smooth_field(vc, 7.0)
    mean = hi[canon.V[:, 0] > -10].mean(0)
    lum = lambda x: x @ np.array([0.07, 0.72, 0.21])
    L = lum(lo)[:, None]
    C = lo - L
    LH = lum(hi)[:, None]
    CH = hi - LH
    Lm = lum(mean)
    Cm = mean - Lm
    tl = 0.35 * L + 0.45 * LH + 0.2 * Lm
    tc = 0.55 * C + 0.25 * CH + 0.2 * Cm
    g = (tl + tc) - lo
    fld, _ = raster(uv, tri, vert_to_corner(g), T)
    fld = fill(fld, inside)
    new = lin(bc) * np.exp(fld)
    np.save("src/bc_lin.npy", new.astype(np.float32))
    print("mean albedo linear BGR", new[inside].mean(0))
    nz = np.sqrt(np.clip(1 - nx * nx - ny * ny, 0.01, 1))
    N = np.stack([nz, ny, nx], -1)
    cv2.imwrite("src/A_N.png", np.clip(N * 127.5 + 127.5, 0, 255).round().astype(np.uint8))
    cv2.imwrite("src/A_R.png", np.clip(orm[..., 1], 0, 255).astype(np.uint8))
    cv2.imwrite("src/A_AO.png", np.clip(orm[..., 2], 0, 255).astype(np.uint8))
    np.savez("src/atlas.npz", uv=uv / T)


def vert_to_corner(g):
    o = np.zeros((len(canon.UV), g.shape[1]))
    o[canon.C[0].ravel()] = g[canon.Q[0].ravel()]
    return o


def fill(x, m):
    from scipy.ndimage import distance_transform_edt as edt

    i = edt(~m, return_distances=False, return_indices=True)
    return x[i[0], i[1]]


if __name__ == "__main__":
    main()
