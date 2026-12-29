"""Meshes (npz) and textures (png) for both arms, ready for Blender."""

import numpy as np, cv2, rig, rast, canon, atlas
from scipy.ndimage import gaussian_filter as gf, map_coordinates

T = 2048
O = "stage/"
import os

os.makedirs(O, exist_ok=True)
u = rig.u
lin = lambda x: np.power(np.clip(x, 0, 255) / 255.0, 2.2)
srgb = lambda x: np.clip(np.power(np.clip(x, 0, 1), 1 / 2.2) * 255 + 0.5, 0, 255).astype(np.uint8)


def noise(seed, s, shape=(T, T), wrap=False):
    n = gf(np.random.default_rng(seed).normal(size=shape).astype(np.float32), s, mode="wrap" if wrap else "reflect")
    return (n - n.mean()) / n.std()


step = lambda a, b, x: rig.sm((x - a) / (b - a))


def solid(seed, s, pos):
    """noise in hand space, s cm wide, so it runs on across the texture seam"""
    n = noise(seed, 1.6, (96, 96, 96), True)
    return map_coordinates(n, np.moveaxis(pos / (s / 1.6), -1, 0), order=1, mode="grid-wrap").astype(np.float32)


# nail plates seen from above: middle (along the finger from its tip, across), half length and half width in cm
NAILS = dict(
    thumb=(-0.26, -0.04, 0.54, 0.59),
    index=(-0.30, 0.02, 0.58, 0.57),
    middle=(-0.27, -0.02, 0.55, 0.58),
    ring=(-0.24, -0.03, 0.52, 0.51),
    little=(-0.20, -0.13, 0.48, 0.47),
)


def nails(pos, nrm):
    """how far out each texel is from the middle of its nail, 1 at the rim, and how far toward the free edge"""
    out, ahead = np.full((T, T), 9.0), np.zeros((T, T))
    for k, (s0, t0, a, b) in NAILS.items():
        d, ax = u(rig.J[k][3] - rig.J[k][2]), rig.AX[k][2]
        up = np.cross(d, ax)
        q = pos - rig.J[k][3]
        s, t = (q @ d - s0) / a, (q @ ax - t0) / b
        r = (np.abs(s) ** 2.6 + np.abs(t) ** 2.6) ** (1 / 2.6)
        near = (r < out) & (nrm @ up > 0.1) & (np.abs(q @ up) < 1.5)
        out[near], ahead[near] = r[near], s[near]
    return out, ahead


def skin():
    bc = np.load("src/bc_lin.npy")
    uv = np.load("src/atlas.npz")["uv"]
    tri = rast.tri(canon.C[0][atlas.islands()[0]])
    # where every texel sits on the hand
    pos, m = atlas.raster(uv * T, tri, atlas.vert_to_corner(canon.V), T)
    nrm, _ = atlas.raster(uv * T, tri, atlas.vert_to_corner(rast.vnorm(canon.V, canon.F0)), T)
    near = np.stack([atlas.raster(uv * T, tri, atlas.vert_to_corner(canon.geo[k][:, None]), T)[0][..., 0] for k in rig.NAMES], -1)
    fill = lambda x: atlas.fill(x, m)
    pos, nrm, near = fill(pos), fill(nrm), fill(near)
    bc = atlas.fill(bc, m)
    rough = atlas.fill(cv2.imread("src/A_R.png", 0).astype(np.float32) / 255, m)
    ao = atlas.fill(cv2.imread("src/A_AO.png", 0).astype(np.float32) / 255, m)
    N = atlas.fill(cv2.imread("src/A_N.png").astype(np.float32), m)
    tip = near.min(-1)
    # tame saturated finger ends, warm the grey backs of the fingers a little
    L = (bc @ np.array([0.07, 0.72, 0.21]))[..., None]
    ch = bc / np.maximum(L, 1e-3)
    sat = np.clip(ch[..., 2:3] - 1.55, 0, 1)
    ch = 1 + (ch - 1) * (1 - 0.55 * step(0.0, 0.35, sat))
    bc = L * ch
    dorsal = step(0.0, 0.5, nrm[..., 2])[..., None]
    fingers = (step(9.0, 6.0, tip))[..., None]
    bc = bc * (1 + (np.array([0.90, 0.985, 1.05]) - 1) * fingers * dorsal)
    # an outdoor tan, darker than the studio light of the scan
    bc = bc * np.array([0.83, 0.86, 0.88])
    lum = bc @ np.array([0.07, 0.72, 0.21])
    hp = lum - gf(lum, 9)
    rim, ahead = nails(pos, nrm)
    plate = step(1.05, 0.95, rim)
    bc = bc * (1 + (np.array([0.88, 0.97, 1.05]) - 1) * plate[..., None])  # blood under the nail
    crease = step(0.004, 0.028, -hp) * step(-0.2, 0.1, pos[..., 0] + 3) * (1 - 0.5 * step(1.4, 1.1, rim)) * (1 - plate)
    # dirt keeps to the line under the free edge and to the fold around the nail
    dirt = 0.62 * np.exp(-(((rim - 0.87) / 0.045) ** 2)) * step(0.15, 0.6, ahead) + 0.34 * np.exp(-(((rim - 1.03) / 0.06) ** 2))
    detail = solid(9, 0.03, pos)
    out = {}
    for side, seed in (("Right", 20), ("Left", 60)):
        a = solid(seed, 0.62, pos) * 0.7 + solid(seed + 1, 0.19, pos) * 0.45 + solid(seed + 2, 0.05, pos) * 0.18
        c = bc.copy()
        grime = np.array([0.030, 0.042, 0.060])
        rub = np.zeros((T, T))
        k = np.clip(crease * (0.45 + 0.25 * a), 0, 0.75)
        rub = np.maximum(rub, k)
        edge = step(0.1, 2.1, a) * 0.26 * (0.6 + 0.4 * step(-1, 1, detail))
        rub = np.maximum(rub, edge)  # smears
        contact = step(0.3, -0.4, nrm[..., 2]) * step(-0.5, 2.0, a + 0.35) * 0.26
        rub = np.maximum(rub, contact) * (1 - 0.8 * plate)  # palm and pads, while the nail itself wipes clean
        rub = np.maximum(rub, dirt * np.clip(0.75 + 0.35 * a, 0.2, 1.15))
        c = c * (1 - rub[..., None]) + grime * rub[..., None]
        # knuckles run redder on the working hand; veins cooler on the other
        kn = np.zeros((T, T))
        for f in rig.NAMES[1:]:
            for i in (0, 1):
                kn = np.maximum(
                    kn,
                    np.exp(-((pos - (rig.J[f][i] + np.array([0, 0, 0.9]))) ** 2).sum(-1) / (0.85 if i else 1.1) ** 2)
                    * step(0, 0.5, nrm[..., 2]),
                )
        c = c * (1 + kn[..., None] * np.array([-0.13, -0.10, 0.03]) * (1.15 if side == "Right" else 0.75))

        def mark(p, sx, sy, ang, col, amt, jag=0.0):
            """a small mark on the skin at hand space p"""
            d = pos - np.array(p)
            facing = (nrm @ u(np.array(p) - np.array([p[0], p[1] * 0.4, -1.6]))) > 0.1
            q = np.array([np.cos(ang), np.sin(ang), 0])
            s = d @ q
            t = d @ np.array([-np.sin(ang), np.cos(ang), 0])
            w = np.exp(-(((s / sx) ** 2) ** 1.5) - (((t + jag * solid(seed + 30, 0.22, pos) * 0.1) / sy) ** 2))
            w = w * facing * (np.abs(d[..., 2]) < 1.6) * amt
            c[:] = c * (1 - w[..., None]) + c * np.array(col) * w[..., None]
            return w

        if side == "Left":
            mark((4.6, 0.9, 1.0), 1.05, 0.085, 0.55, (0.80, 0.72, 0.98), 0.75, 0.5)
            mark((4.6, 0.9, 1.0), 1.0, 0.035, 0.55, (0.35, 0.32, 0.62), 0.6, 0.5)  # healing graze
            mark((8.9, -2.6, 1.0), 0.32, 0.22, 0.2, (0.45, 0.42, 0.85), 0.7, 0.8)
            for p, s in (((2.4, -1.2, 1.0), 0.07), ((5.9, 2.3, 1.0), 0.05), ((-3.2, 0.6, 1.2), 0.09), ((-5.4, -1.1, 1.0), 0.06)):
                mark(p, s, s, 0, (0.30, 0.36, 0.45), 0.85)
            c *= np.array([1.03, 1.0, 0.965])
        else:
            mark((6.9, 1.5, 1.0), 0.75, 0.05, -0.9, (0.62, 0.55, 0.95), 0.7, 0.6)
            mark((3.1, -2.2, 0.6), 0.5, 0.045, 1.2, (0.72, 0.66, 1.0), 0.6, 0.5)
            mark((12.2, -3.1, 0.4), 0.28, 0.18, 0.3, (0.55, 0.5, 0.95), 0.6, 0.8)
            for p, s in (((3.6, 1.7, 1.0), 0.06), ((-4.2, -0.7, 1.2), 0.07)):
                mark(p, s, s, 0, (0.32, 0.38, 0.46), 0.8)
        out[side] = (c, rub)
        cv2.imwrite(f"{O}T_HandSkin{side}_BC.png", srgb(c))
    # shared maps: occlusion, roughness, how much light passes through
    pores = solid(9, 0.03, pos) + 0.7 * solid(11, 0.06, pos)
    R = 0.60 + (rough - gf(rough, 30)) * 1.4 + solid(5, 0.28, pos) * 0.035 + pores * 0.02
    R = R - 0.20 * plate - 0.05 * step(0.2, -0.4, nrm[..., 2])
    R = np.clip(R, 0.34, 0.85)
    A = np.clip(1 - (1 - ao) * 0.45 - crease * 0.35, 0, 1)
    thin = np.clip(0.35 + 0.65 * step(4.0, 0.5, tip), 0, 1)
    cv2.imwrite(O + "T_HandSkin_M.png", (np.stack([thin, R, A], -1) * 255 + 0.5).astype(np.uint8))
    n = N / 127.5 - 1
    n[..., 1:] *= 1.5
    # pores and fine creases, too small for the scan's own normals, break up the shine
    size = np.linalg.norm(np.gradient(pos, axis=1), axis=-1).clip(0.004, 0.03)  # cm in one texel
    bump = (np.clip(hp, -0.05, 0.05) * 0.09 + pores * 0.0011) * (1 - 0.85 * plate)
    slope = np.clip(-np.stack([np.gradient(bump, axis=0), np.gradient(bump, axis=1)], -1) / size[..., None], -0.45, 0.45)
    n[..., 1:] += slope
    n /= np.linalg.norm(n, axis=-1, keepdims=True)
    cv2.imwrite(O + "T_HandSkin_N.png", np.clip(n * 127.5 + 127.5 + 0.5, 0, 255).astype(np.uint8))


def sleeve_maps():
    """u runs round the arm, v from the hem up. 27 x 42 cm of cloth."""
    WU, WV = 27.0, 42.0
    y, x = np.mgrid[0:T, 0:T].astype(np.float32)
    cu = (x + 0.5) / T * WU
    cv = (y + 0.5) / T * WV
    # plain duck canvas: whole threads round the sleeve so the seam closes
    nu, nv = 11 * 27, 11 * 42
    pu, pv = (x + 0.5) / T * nu, (y + 0.5) / T * nv
    jit = noise(1, 9) * 0.10
    a = np.cos(np.pi * (pu + jit)) ** 2
    b = np.cos(np.pi * (pv + jit)) ** 2
    over = (np.floor(pu + 0.5 + jit) + np.floor(pv + 0.5 + jit)) % 2
    slub = noise(2, (1.2, 60)) * 0.10 + noise(3, (60, 1.2)) * 0.10
    h = np.where(over > 0, a * 0.6 + b * 0.4 + 0.12, b * 0.6 + a * 0.4) + slub
    h = gf(h, 0.7) * 0.010

    def bump(d, w):
        return np.exp(-((d / w) ** 2))

    hem = np.zeros((T, T), np.float32)
    st = np.zeros((T, T), np.float32)

    def line(d, along, w=0.045):
        k = bump(d, w) * (0.5 + 0.5 * np.tanh(6 * (np.cos(2 * np.pi * along / 0.34) + 0.45)))
        st[:] = np.maximum(st, k)
        hem[:] -= bump(d, 0.09) * 0.022

    for v in (0.45, 0.75, 4.55, 4.85):
        line(cv - v, cu)
    hem += 0.045 * step(5.15, 5.05, cv)
    edge = cu - 9.4
    plack = cv < 5.1
    hem += np.where(plack, 0.05 * step(-0.05, 0.05, edge) * step(3.2, 3.1, edge), 0)
    line_ = bump(edge - 0.35, 0.045) * (0.5 + 0.5 * np.tanh(6 * (np.cos(2 * np.pi * cv / 0.34) + 0.45))) * plack
    st = np.maximum(st, line_)
    hem += 0.03 * step(-0.3, -0.2, cu - 22) * step(1.1, 1.0, cu - 22) * (cv > 5.1)
    for d in (0.0, 0.75):
        st = np.maximum(st, bump(cu - 22.1 - d, 0.04) * (0.5 + 0.5 * np.tanh(6 * (np.cos(2 * np.pi * cv / 0.34) + 0.45))) * (cv > 5.1))
    h = h + gf(hem, 1.5) + gf(st, 0.8) * 0.02 + noise(8, 5) * 0.002
    px = T / WU
    py = T / WV
    gx = np.gradient(h, axis=1) * px
    gy = np.gradient(h, axis=0) * py
    n = np.stack([np.ones_like(gx), -gy, -gx], -1)
    n /= np.linalg.norm(n, axis=-1, keepdims=True)  # BGR = Z,Y,X with green down the image
    # a horn button lives in the hidden strip past the elbow
    bx, by = 60.0, T - 34.0
    rr = np.hypot(x - bx, y - by) / 26.0
    strip = (y > T - 70) & (x < 130)
    n[strip] = [1, 0, 0]
    holes = np.max([bump(np.hypot(x - bx - dx, y - by - dy), 3.2) for dx in (-6, 6) for dy in (-6, 6)], 0)
    cv2.imwrite(O + "T_HandSleeve_N.png", np.clip(n * 127.5 + 128, 0, 255).astype(np.uint8))
    base = np.array([0.105, 0.088, 0.066])
    warp = np.array([0.150, 0.130, 0.100])
    mix = np.clip(over * 0.55 + noise(11, (1.0, 40)) * 0.12 + noise(12, (40, 1.0)) * 0.12, 0, 1)[..., None]
    c = base * (1 - mix) + warp * mix
    fade = noise(13, 60) * 0.5 + noise(14, 16) * 0.35
    c = c * (1 + 0.14 * fade[..., None])
    ed = np.maximum(step(0.22, 0.0, cv), 0.6 * bump(cv - 5.08, 0.10) + 0.6 * bump(edge, 0.10) * plack)
    c = c * (1 - 0.5 * ed[..., None]) + np.array([0.26, 0.24, 0.21]) * 0.5 * ed[..., None]
    dirt = np.clip(
        step(5.0, 0.0, cv) * 0.35 * (1 + 0.5 * noise(15, 22)) + step(0.9, 1.9, noise(16, 34) + 0.4 * noise(17, 6)) * 0.45, 0, 0.7
    )[..., None]
    c = c * (1 - dirt) + np.array([0.028, 0.036, 0.048]) * dirt
    c = c * (1 - 0.55 * st[..., None]) + np.array([0.21, 0.24, 0.27]) * 0.55 * st[..., None]
    c *= (1 - 0.18 * bump(cv - 0.6, 0.05) - 0.10 * bump(cv - 4.7, 0.05))[..., None]
    c[strip] = (
        np.array([0.030, 0.038, 0.050]) * (1 + 0.25 * noise(21, 5))[..., None] * (1 - 0.8 * holes[..., None])
        + np.array([0.09, 0.09, 0.09]) * (bump(rr - 0.8, 0.12))[..., None]
    )[strip]
    cv2.imwrite(O + "T_HandSleeve_BC.png", srgb(c))


def grid(P, su, sv):
    """resample the simulated cloth"""
    b, a, _ = P.shape
    from scipy.interpolate import RectBivariateSpline as S

    pad = 8
    Q = np.concatenate([P[:, -pad:], P, P[:, : pad + 1]], 1)
    jj = np.arange(b)
    ii = np.arange(-pad, a + pad + 1)
    v = np.linspace(0, b - 1, sv)
    w = np.linspace(0, a, su + 1)
    return np.stack([S(jj, ii, gf(Q[..., k], (0.8, 0.8)), s=0)(v, w) for k in range(3)], -1), v / (b - 1)


def sleeve_mesh(side, su=92, sv=122):
    z = np.load(f"src/sleeve{side}.npz")
    P, vv = grid(z["P"], su, sv)
    L = float(z["Lv"]) * (z["P"].shape[0] - 1)
    # crowd rows near the cuff is not needed: folds are even
    C = P[:, :-1].mean(1, keepdims=True)
    du = np.roll(P[:, :-1], -1, 1) - np.roll(P[:, :-1], 1, 1)
    dv = np.gradient(P[:, :-1], axis=0)
    N = np.cross(du, dv)
    N /= np.linalg.norm(N, axis=2, keepdims=True)
    if ((P[:, :-1] - C) * N).sum(2).mean() < 0:
        N = -N
    # occlusion from the folds: height against the local mean surface
    r = np.linalg.norm(P[:, :-1] - C, axis=2)
    loc = gf(r, (5, 4), mode=("nearest", "wrap"))
    ao = np.clip(0.80 + 1.1 * (r - loc), 0.30, 1.0)
    wear = np.clip((r - loc) * 2.2, 0, 1)
    rows = []
    nr = []
    uvv = []
    cl = []

    def add(p, n, v, a, w):
        rows.append(np.concatenate([p, p[:1]]))
        nr.append(np.concatenate([n, n[:1]]))
        uvv.append(np.full(su + 1, min(v, 0.96)))
        cl.append(np.concatenate([np.c_[a, w], np.c_[a, w][:1]]))

    th = 0.13
    axd = u(rig.ELB)
    lipn = -axd
    for j, d in ((9, th), (5, th), (2, th), (0, th * 0.95)):
        add(P[j, :-1] - N[j] * d, -N[j], vv[j] * L / 42.0, np.full(su, 0.25 + 0.05 * (9 - j) / 9), np.zeros(su))
    add(P[0, :-1] - N[0] * th * 0.5 + lipn * 0.05, np.tile(lipn, (su, 1)), 0.0, np.full(su, 0.85), np.full(su, 0.6))
    for j in range(sv):
        add(P[j, :-1], N[j], vv[j] * L / 42.0, ao[j], wear[j])
    # the upper arm: the last fold eases into a loose tube that runs on to the shoulder
    last = P[-1, :-1]
    cen = last.mean(0)
    e1 = u(np.cross(axd, [0, 0, 1.0]))
    e2 = np.cross(axd, e1)
    q0 = last - cen
    al = q0 @ axd
    ang = np.unwrap(np.arctan2(q0 @ e2, q0 @ e1))
    r0 = np.hypot(q0 @ e1, q0 @ e2)
    M = 32
    rip = gf(np.random.default_rng(5 if side == "R" else 8).normal(size=(M + 1, su)), (1.6, 7), mode=("nearest", "wrap"))
    rip /= rip.std()
    s_ = np.arange(M + 1) / M
    k_ = step(0, 0.35, s_)[:, None]
    rr = r0 * (1 - k_) + k_ * (5.5 + 0.8 * s_[:, None] + 0.30 * rip)
    X = cen + (al * (1 - k_) + 30 * s_[:, None])[..., None] * axd + rr[..., None] * (np.cos(ang)[:, None] * e1 + np.sin(ang)[:, None] * e2)
    d1 = np.roll(X, -1, 1) - np.roll(X, 1, 1)
    d2 = np.gradient(X, axis=0)
    XN = np.cross(d1, d2)
    XN /= np.linalg.norm(XN, axis=2, keepdims=True)
    XN *= np.sign((XN * (X - X.mean(1, keepdims=True))).sum(2).mean())
    vl = vv[-1] * L / 42.0
    for j in range(1, M + 1):
        add(
            X[j],
            XN[j] * k_[j] + N[-1] * (1 - k_[j]) if k_[j] < 1 else XN[j],
            vl - abs((30 * j / M) / 42.0) if vl - 30 * j / M / 42.0 > 0.13 else 0.13 + (0.13 - (vl - 30 * j / M / 42.0)),
            np.clip(0.8 + 0.16 * rip[j], 0.35, 1.0),
            np.clip(0.1 * rip[j], 0, 0.3),
        )
    V = np.concatenate(rows)
    NN = np.concatenate(nr)
    U = np.tile(np.linspace(0, 1, su + 1), len(rows))
    UV = np.c_[U, np.concatenate(uvv)]
    K = np.concatenate(cl)
    m = len(rows)
    w = su + 1
    i = np.arange(su)
    q = np.vstack([np.c_[j * w + i, j * w + i + 1, (j + 1) * w + i + 1, (j + 1) * w + i] for j in range(m - 1)])
    fn = np.cross(V[q[:, 1]] - V[q[:, 0]], V[q[:, 3]] - V[q[:, 0]])
    if (fn * NN[q[:, 0]]).sum(1).mean() < 0:
        q = q[:, ::-1]
    # weld the seam positions exactly; UVs stay split
    return dict(V=V, Q=q, N=NN, UV=UV, K=K, U=step(22.0, 36.0, V @ axd))


def button(P, su=20):
    """one plain four hole button on the cuff placket"""
    b, a, _ = P.shape
    j = int(2.6 / 42.0 * b)
    i = int((9.4 + 1.2) / 27.0 * a) % a
    du = u(P[j, (i + 2) % a] - P[j, i - 2])
    dv = u(P[j + 2, i] - P[j - 2, i])
    n = u(np.cross(du, dv))
    n = n if n @ (P[j, i] - P[j].mean(0)) > 0 else -n
    o = P[j, i] + n * 0.03
    dv = np.cross(n, du)
    prof = [(0.0, 0.10), (0.30, 0.10), (0.40, 0.145), (0.50, 0.15), (0.56, 0.10), (0.55, 0.0)]
    t = np.linspace(0, 2 * np.pi, su, endpoint=False)
    V = [o + n * prof[0][1]]
    for r, h in prof[1:]:
        V += list(o + n * h + r * (np.cos(t)[:, None] * du + np.sin(t)[:, None] * dv))
    R = [0.0] + [r for r, _ in prof[1:] for _ in t]
    A = [0.0] + [a for _ in prof[1:] for a in t]
    BU = np.c_[(60 + 26 * np.array(R) / 0.58 * np.cos(A)) / T, (T - 34 + 26 * np.array(R) / 0.58 * np.sin(A)) / T]
    F = [[0, 1 + k, 1 + (k + 1) % su] for k in range(su)]
    for l in range(len(prof) - 2):
        F += [
            x
            for k in range(su)
            for x in (
                [1 + l * su + k, 1 + (l + 1) * su + k, 1 + (l + 1) * su + (k + 1) % su],
                [1 + l * su + k, 1 + (l + 1) * su + (k + 1) % su, 1 + l * su + (k + 1) % su],
            )
        ]
    V = np.array(V)
    F = np.array(F)
    fn = np.cross(V[F[0, 1]] - V[F[0, 0]], V[F[0, 2]] - V[F[0, 0]])
    F = F if fn @ n > 0 else F[:, ::-1]
    return V, F, BU


def main():
    skin()
    sleeve_maps()
    W = rig.load()
    uv = np.load("src/atlas.npz")["uv"]
    keep = rig.V1[rig.Q1][:, :, 0].min(1) > -11.6
    for side, s in (("Right", "R"), ("Left", "L")):
        d = sleeve_mesh(s)
        bv, bf, bu = button(np.load(f"src/sleeve{s}.npz")["P"])
        np.savez(
            f"src/arm{side}.npz",
            V=rig.V1,
            N=rig.N1,
            Q=rig.Q1[keep],
            C=canon.C[1][keep],
            UV=uv,
            W=W,
            SV=d["V"],
            SN=d["N"],
            SQ=d["Q"],
            SUV=d["UV"],
            SK=d["K"],
            SU=d["U"],
            BV=bv,
            BF=bf,
            BU=bu,
            bones=np.array(rig.B + ["upperarm"]),
            bp=np.array([rig.JP[b] for b in rig.B] + [rig.ELB]),
            par=np.array([rig.PAR[b] or "" for b in rig.B] + ["forearm"]),
        )
        print(side, "skin tris", keep.sum() * 2, "sleeve tris", len(d["Q"]) * 2 + len(bf))


if __name__ == "__main__":
    main()
