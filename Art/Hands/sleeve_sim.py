"""A pushed up work sleeve: a cloth tube settles over the scanned forearm and gathers behind the cuff."""

import numpy as np, numba as nb, rig, canon

A, B = 168, 232  # around, along
u = rig.u
ax = u(rig.ELB)
V = canon.V
# arm cross sections about a straight axis
e1 = u(np.array([0, 1.0, 0]) - ax * ax[1])
e2 = np.cross(ax, e1)
S0, S1 = 5.0, 26.0
NS, NT = 44, 72
s = V @ ax
R = np.zeros((NS, NT))
C = np.zeros((NS, 2))
for i, a in enumerate(np.linspace(S0, S1, NS)):
    m = (abs(s - a) < 0.4) & (V[:, 0] < -1)
    p = np.c_[V[m] @ e1, V[m] @ e2]
    C[i] = (p.max(0) + p.min(0)) / 2
    q = p - C[i]
    t = np.arctan2(q[:, 1], q[:, 0])
    r = np.hypot(*q.T)
    g = np.linspace(-np.pi, np.pi, NT, endpoint=False)
    for k, x in enumerate(g):
        d = abs((t - x + np.pi) % (2 * np.pi) - np.pi)
        w = np.exp(-((d / 0.09) ** 2)) + 1e-12
        R[i, k] = (w * r).sum() / w.sum()


@nb.njit(cache=True)
def arm(sv, x, y, R, C, S0, S1, pad):
    NS, NT = R.shape
    f = (sv - S0) / (S1 - S0) * (NS - 1)
    f = min(max(f, 0.0), NS - 1.001)
    i = int(f)
    f -= i
    cx = C[i, 0] * (1 - f) + C[i + 1, 0] * f
    cy = C[i, 1] * (1 - f) + C[i + 1, 1] * f
    dx = x - cx
    dy = y - cy
    t = (np.arctan2(dy, dx) + np.pi) / (2 * np.pi) * NT
    k = int(t) % NT
    g = t - int(t)
    k2 = (k + 1) % NT
    r = (R[i, k] * (1 - g) + R[i, k2] * g) * (1 - f) + (R[i + 1, k] * (1 - g) + R[i + 1, k2] * g) * f + pad
    return cx, cy, r


@nb.njit(cache=True)
def con(P, a, b, L, k):
    d0 = P[a, 0] - P[b, 0]
    d1 = P[a, 1] - P[b, 1]
    d2 = P[a, 2] - P[b, 2]
    l = (d0 * d0 + d1 * d1 + d2 * d2) ** 0.5 + 1e-9
    c = k * 0.5 * (l - L) / l
    P[a, 0] -= c * d0
    P[a, 1] -= c * d1
    P[a, 2] -= c * d2
    P[b, 0] += c * d0
    P[b, 1] += c * d1
    P[b, 2] += c * d2


@nb.njit(cache=True)
def sim(P, Lu, Lv, R, C, S0, S1, steps, end0, end1, cuff, A, B, cuffrow, grav):
    Vv = np.zeros_like(P)
    n = A * B
    top = P[(B - 1) * A :].copy()
    t0 = top[:, 0].mean()
    for st in range(steps):
        f = min(1.0, st / (steps * 0.6))
        x1 = end0 + (end1 - end0) * f
        Q = P.copy()
        for i in range(n):
            Vv[i] *= 0.965
            Vv[i, 1] += grav[0]
            Vv[i, 2] += grav[1]
            P[i] += Vv[i]
        for it in range(14):
            for j in range(B):
                for i in range(A):
                    a = j * A + i
                    b = j * A + (i + 1) % A
                    con(P, a, b, Lu[j], 1.0)
                    if j + 1 < B:
                        con(P, a, a + A, Lv, 1.0)
                        L = (Lu[j] ** 2 + Lv**2) ** 0.5
                        con(P, a, (j + 1) * A + (i + 1) % A, L, 0.25)
                        con(P, b, a + A, L, 0.25)
                    stiff = 0.75 if j < cuffrow else 0.10
                    c = j * A + (i + 3) % A
                    con(P, a, c, Lu[j] * 2.97, stiff * 0.35)
                    if j + 3 < B:
                        con(P, a, a + 3 * A, Lv * 3, stiff)
            for i in range(n):
                cx, cy, r = arm(P[i, 0], P[i, 1], P[i, 2], R, C, S0, S1, 0.12)
                dx = P[i, 1] - cx
                dy = P[i, 2] - cy
                d = (dx * dx + dy * dy) ** 0.5
                if d < r:
                    P[i, 1] = cx + dx / d * r
                    P[i, 2] = cy + dy / d * r
                    P[i, 0] += (Q[i, 0] - P[i, 0]) * 0.12  # friction
            for i in range(A):  # hem stays put, far end is pushed toward it
                P[i, 0] += (cuff - P[i, 0]) * 0.5
                k = (B - 1) * A + i
                P[k, 0] = top[i, 0] - t0 + x1
                P[k, 1] = top[i, 1]
                P[k, 2] = top[i, 2]
        Vv = P - Q
    return P


def run(seed, cuff, length, end1, steps=260, cc=1.10):
    rng = np.random.default_rng(seed)
    th = np.linspace(0, 2 * np.pi, A, endpoint=False) + np.pi / 2
    Lv = length / (B - 1)
    circ = np.interp(np.arange(B) * Lv, [0, 5, 12, length], [20.6 * cc, 21.5 * cc, 27.0 * cc, 31.0 * cc])
    Lu = circ / A
    P = np.zeros((B, A, 3))
    # crumple evenly behind the cuff, a little more near it
    x = np.arange(B) * Lv
    full = x[-1]
    w = np.where(x < 5.2, 0, 1.0 + 0.6 * np.exp(-(((x - 9) / 5) ** 2)))
    w = w / w.sum() * (full - (end1 - cuff))
    sv = cuff + x - np.cumsum(w)
    for j in range(B):
        cx = np.interp(sv[j], np.linspace(S0, S1, NS), C[:, 0])
        cy = np.interp(sv[j], np.linspace(S0, S1, NS), C[:, 1])
        rad = circ[j] / 2 / np.pi
        P[j] = np.c_[np.full(A, sv[j]), cx + rad * 1.08 * np.cos(th), cy + rad * 0.92 * np.sin(th)]
    # low noise decides where the folds start
    from scipy.ndimage import gaussian_filter as gf

    noise = gf(rng.normal(size=(B, A)), (3.2, 13), mode=("nearest", "wrap"))
    noise /= noise.std()
    w = np.clip((sv - cuff - 4) / 3, 0, 1)[:, None]
    c = P.mean(1, keepdims=True)
    d = P - c
    d[..., 0] = 0
    P += d / np.linalg.norm(d, axis=2, keepdims=True) * (noise * 0.32 * w)[..., None]
    cr = int(5.2 / Lv)
    P = sim(P.reshape(-1, 3), Lu, Lv, R, C, S0, S1, steps, end1, end1, cuff, A, B, cr, np.array([0.0012, -0.0012]))
    P = P.reshape(B, A, 3)
    return P[..., :1] * ax + P[..., 1:2] * e1 + P[..., 2:] * e2, Lv, circ


if __name__ == "__main__":
    P, Lv, circ = run(4, 8.6, 40.0, 33.0)
    np.savez("src/sleeveR.npz", P=P, Lv=Lv, circ=circ)
    P, Lv, circ = run(11, 10.4, 42.0, 33.5)
    np.savez("src/sleeveL.npz", P=P, Lv=Lv, circ=circ)
