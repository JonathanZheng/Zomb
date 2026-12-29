"""Joints, hinge axes, skin weights and posing for the scanned hand."""

import numpy as np, os
import canon, rast
from scipy.sparse import coo_matrix, diags
from scipy.sparse.linalg import splu

V0 = canon.V
NAMES = ["thumb", "index", "middle", "ring", "little"]


def cen(k, a, w=0.25):
    return canon.centre(k, a, w)


def tipc(k):
    return cen(k, 0.7, 0.3)


def deep(x, y, d):  # a point d cm under the back of the hand
    m = (abs(V0[:, 0] - x) < 0.35) & (abs(V0[:, 1] - y) < 0.35)
    return np.array([x, y, V0[m][:, 2].max() - d])


J = {
    "thumb": [np.array([1.6, -2.3, -1.5]), np.array([4.75, -4.75, -2.75]), cen("thumb", 3.0), tipc("thumb")],
    "index": [deep(8.9, -2.55, 0.95), cen("index", 5.05), cen("index", 2.55), tipc("index")],
    "middle": [deep(9.15, -0.2, 1.0), cen("middle", 5.4), cen("middle", 2.65), tipc("middle")],
    "ring": [deep(8.45, 1.85, 0.95), cen("ring", 5.0), cen("ring", 2.55), tipc("ring")],
    "little": [deep(7.2, 3.35, 0.85), cen("little", 4.1), cen("little", 2.2), tipc("little")],
}
u = lambda v: v / np.linalg.norm(v)
# flexion axes: positive angle curls toward the palm
AX = {}
AB = {}
for k in NAMES:
    j = J[k]
    d = [u(j[i + 1] - j[i]) for i in range(3)]
    if k == "thumb":
        n = u(np.cross(d[0], d[2]))
        pal = np.array([0.15, 0.55, -0.8])
    else:
        n = u(np.cross(d[0], d[2]))
        pal = np.array([-0.3, 0, -1])
    ax = []
    for i in range(3):
        a = u(n - d[i] * (n @ d[i]))
        if np.cross(a, d[i]) @ pal < 0:
            a = -a
        ax.append(a)
    if k != "thumb":  # knuckles hinge about the line across the palm
        a = np.array([0, 1.0, 0])
        a = u(a - d[0] * (a @ d[0]))
        a = a if np.cross(a, d[0]) @ pal > 0 else -a
        ax[0] = u(a * 0.5 + ax[0] * 0.5)
    AX[k] = ax
    AB[k] = u(np.cross(d[0], ax[0]))
# bones: hand, forearm (twists), finger segments, half joints
B = ["forearm", "twist1", "twist2", "hand"]
ELB = (np.array([canon.b((0.437, 3.362, -0.547))]) - canon.wr) @ canon.R
ELB = ELB[0]
JP = {"forearm": ELB, "twist1": ELB * 0.62, "twist2": ELB * 0.28, "hand": np.zeros(3)}
PAR = {"forearm": None, "twist1": "forearm", "twist2": "forearm", "hand": "forearm"}
for k in NAMES:
    for i in range(3):
        n = f"{k}{i+1}"
        B.append(n)
        JP[n] = J[k][i]
        PAR[n] = "hand" if i == 0 else f"{k}{i}"
for k in NAMES:
    for i in range(3):
        n = f"{k}{i+1}h"
        B.append(n)
        JP[n] = J[k][i]
        PAR[n] = PAR[f"{k}{i+1}"]
B.append("handh")
JP["handh"] = np.zeros(3)
PAR["handh"] = "forearm"
BI = {b: i for i, b in enumerate(B)}


def heat(V, Q):
    """bone heat weights (Baran and Popovic) for the main bones"""
    F = rast.tri(Q)
    n = len(V)
    I = []
    Jj = []
    W = []
    M = np.zeros(n)
    for a, b_, c in ((0, 1, 2), (1, 2, 0), (2, 0, 1)):
        e1 = V[F[:, b_]] - V[F[:, a]]
        e2 = V[F[:, c]] - V[F[:, a]]
        cr = np.linalg.norm(np.cross(e1, e2), axis=1)
        w = np.clip((e1 * e2).sum(1) / np.maximum(cr, 1e-9), 0.02, 20) / 2
        I += [F[:, b_], F[:, c]]
        Jj += [F[:, c], F[:, b_]]
        W += [w, w]
        np.add.at(M, F[:, a], cr / 6)
    I, Jj, W = map(np.concatenate, (I, Jj, W))
    A = coo_matrix((W, (I, Jj)), (n, n)).tocsr()
    L = diags(np.asarray(A.sum(1)).ravel()) - A
    seg = {}
    for k in NAMES:
        for i in range(3):
            seg[f"{k}{i+1}"] = [(J[k][i], J[k][i + 1])]
    seg["hand"] = [(np.zeros(3), J[k][0]) for k in NAMES[1:]] + [(np.zeros(3), J["thumb"][0])]
    seg["forearm"] = [(ELB * 1.4, np.zeros(3))]
    names = list(seg)
    D = np.full((n, len(names)), 1e9)
    for b, nm in enumerate(names):
        for p, q in seg[nm]:
            t = np.clip(((V - p) @ (q - p)) / ((q - p) @ (q - p)), 0, 1)
            D[:, b] = np.minimum(D[:, b], np.linalg.norm(V - p - t[:, None] * (q - p), axis=1))
    # a finger may not grab its neighbour: owner = nearest tip along the skin
    g = np.stack([canon.geo[k][vid] for k in NAMES], 1)
    own = g.argmin(1)
    near = g.min(1)
    lim = np.array([6.4, 8.2, 8.6, 8.2, 6.6])
    for b, nm in enumerate(names):
        for i, k in enumerate(NAMES):
            if nm.startswith(k):
                D[(own != i) & (near < lim[own]), b] = 1e9
    d = D.min(1)
    near_b = D == d[:, None]
    p = near_b / near_b.sum(1, keepdims=True)
    H = 1.0 / np.maximum(d, 0.3) ** 2
    S = splu((L + diags(H * M)).tocsc())
    w = S.solve(p * (H * M)[:, None])
    w = np.clip(w, 0, None)
    w /= w.sum(1, keepdims=True)
    return names, w


rig_ax = u(ELB)


def sm(x):
    x = np.clip(x, 0, 1)
    return x * x * (3 - 2 * x)


def weights(V, Q):
    names, w = heat(V, Q)
    W = np.zeros((len(V), len(B)))
    for i, nm in enumerate(names):
        W[:, BI[nm]] = w[:, i]
    # half joints take the shared part, which keeps bent joints from collapsing
    for b in B:
        if b.endswith("h") and b[:-1] in BI:
            c = BI[b[:-1]]
            p = BI["forearm" if b == "handh" else PAR[b[:-1]]]
            m = np.minimum(W[:, c], W[:, p])
            W[:, BI[b]] = 2 * m
            W[:, c] -= m
            W[:, p] -= m
    # the wrist bend ends well before the cuff
    q = 1 - sm((V @ rig_ax - 3.0) / 3.8)
    for b in ("hand", "handh"):
        d = W[:, BI[b]] * (1 - q)
        W[:, BI[b]] -= d
        W[:, BI["forearm"]] += d
    # forearm twist: share along its length
    f = W[:, BI["forearm"]].copy()
    s = np.clip((V @ ELB) / (ELB @ ELB), -0.2, 1.6)
    a = sm((s - 0.28) / (0.62 - 0.28))
    b_ = sm((s - 0.62) / (1 - 0.62))
    W[:, BI["forearm"]] = f * b_
    W[:, BI["twist1"]] = f * (a * (1 - b_))
    W[:, BI["twist2"]] = f * (1 - a)
    W[W < 0.004] = 0
    o = np.argsort(-W, 1)[:, 8:]
    np.put_along_axis(W, o, 0, 1)
    W /= W.sum(1, keepdims=True)  # at most eight
    return W


vid = np.unique(canon.Q[1])
remap = np.full(len(V0), -1)
remap[vid] = np.arange(len(vid))
V1 = V0[vid]
Q1 = remap[canon.Q[1]]
N1 = rast.vnorm(V0, canon.F0)[vid]
_c = "src/rig.npz"


def load():
    if os.path.exists(_c):
        return np.load(_c)["W"]
    W = weights(V1, Q1)
    np.savez(_c, W=W)
    return W


def rod(a, t):
    t = np.radians(t)
    K = np.array([[0, -a[2], a[1]], [a[2], 0, -a[0]], [-a[1], a[0], 0]])
    return np.eye(3) + np.sin(t) * K + (1 - np.cos(t)) * K @ K


def half(R):
    from scipy.spatial.transform import Rotation as r

    return r.from_rotvec(r.from_matrix(R).as_rotvec() * 0.5).as_matrix()


# pose: per finger [flex1, spread, flex2, flex3], thumb [flex cmc, spread, flex mcp, flex ip, twist]
def fk(pose, wrist=np.eye(3)):
    """deltas (R,t) from the scan pose in hand space; forearm = inverse of the wrist bend"""
    D = {}
    mk = lambda p, R: (R, p - R @ p)
    mul = lambda a, b: (a[0] @ b[0], a[0] @ b[1] + a[1])
    D["hand"] = (np.eye(3), np.zeros(3))
    Rf = wrist.T
    D["forearm"] = mk(np.zeros(3), Rf)
    D["handh"] = mk(np.zeros(3), half(Rf))
    D["twist1"] = D["twist2"] = D["forearm"]
    for k in NAMES:
        p = pose[k]
        R = [rod(AB[k], p[1]) @ rod(AX[k][0], p[0]), rod(AX[k][1], p[2]), rod(AX[k][2], p[3])]
        if k == "thumb":
            R[0] = R[0] @ rod(u(J[k][1] - J[k][0]), p[4])
        q = D["hand"]
        for i in range(3):
            D[f"{k}{i+1}h"] = mul(q, mk(J[k][i], half(R[i])))
            q = mul(q, mk(J[k][i], R[i]))
            D[f"{k}{i+1}"] = q
    return D


def skin(V, W, D, N=None):
    o = np.zeros_like(V)
    n = np.zeros_like(V)
    for i, b in enumerate(B):
        w = W[:, i]
        m = w > 0
        if m.any():
            R, t = D[b]
            o[m] += w[m, None] * (V[m] @ R.T + t)
            if N is not None:
                n[m] += w[m, None] * (N[m] @ R.T)
    return (o, n) if N is not None else o
