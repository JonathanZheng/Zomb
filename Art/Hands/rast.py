"""Rasterise triangles and sample images. Axes as in Unreal: X forward, Y right, Z up, cm."""

import numpy as np, numba as nb


@nb.njit(cache=True)
def _fill(S, W, F, Zb, Ib, Bb):
    h, w = Zb.shape
    for f in range(len(F)):
        a, b, c = F[f]
        if W[a] <= 0 or W[b] <= 0 or W[c] <= 0:
            continue
        ax, ay = S[a]
        bx, by = S[b]
        cx, cy = S[c]
        d = (bx - ax) * (cy - ay) - (by - ay) * (cx - ax)
        if d == 0:
            continue
        x0 = max(int(min(ax, bx, cx)), 0)
        x1 = min(int(max(ax, bx, cx)) + 1, w - 1)
        y0 = max(int(min(ay, by, cy)), 0)
        y1 = min(int(max(ay, by, cy)) + 1, h - 1)
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                px = x + 0.5
                py = y + 0.5
                u = ((bx - px) * (cy - py) - (by - py) * (cx - px)) / d
                v = ((cx - px) * (ay - py) - (cy - py) * (ax - px)) / d
                t = 1 - u - v
                if u < 0 or v < 0 or t < 0:
                    continue
                iz = u * W[a] + v * W[b] + t * W[c]
                if iz > Zb[y, x]:
                    Zb[y, x] = iz
                    Ib[y, x] = f
                    Bb[y, x, 0] = u * W[a] / iz
                    Bb[y, x, 1] = v * W[b] / iz
                    Bb[y, x, 2] = t * W[c] / iz


def vnorm(V, F):
    n = np.cross(V[F[:, 1]] - V[F[:, 0]], V[F[:, 2]] - V[F[:, 0]])
    N = np.zeros_like(V)
    for i in range(3):
        np.add.at(N, F[:, i], n)
    return N / np.maximum(np.linalg.norm(N, axis=1, keepdims=True), 1e-12)


def samp(t, uv):
    h, w = t.shape[:2]
    x = uv[:, 0] * w - 0.5
    y = uv[:, 1] * h - 0.5
    x0 = np.floor(x).astype(int)
    y0 = np.floor(y).astype(int)
    fx = (x - x0)[:, None]
    fy = (y - y0)[:, None]
    g = lambda i, j: t[np.clip(j, 0, h - 1), np.clip(i, 0, w - 1)].astype(np.float32)
    return (g(x0, y0) * (1 - fx) + g(x0 + 1, y0) * fx) * (1 - fy) + (g(x0, y0 + 1) * (1 - fx) + g(x0 + 1, y0 + 1) * fx) * fy


def tri(Q):
    return np.vstack([Q[:, [0, 1, 2]], Q[:, [0, 2, 3]]])


def look(eye, at, up=(0, 0, 1)):
    f = np.array(at, float) - eye
    f /= np.linalg.norm(f)
    r = np.cross(up, f)
    r /= np.linalg.norm(r)
    return np.c_[f, r, np.cross(f, r)]  # left handed
