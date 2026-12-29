"""The scan in hand space: origin at the wrist, X to the knuckles, Y to the little finger, Z out of the back, cm."""

import numpy as np, rast
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import dijkstra

z = np.load("src/lod.npz")
K = 23.5
U = z["U"] * K * [1, -1, 1]
Q = [z["q%d" % i][:, ::-1] for i in range(3)]
C = [z["c%d" % i][:, ::-1] for i in range(3)]
UV = z["UV"].astype(float)


def b(p):
    return np.array(p) * K * [1, -1, 1]


tips = dict(thumb=35095, index=19754, middle=8914, ring=2527, little=320)
wr = b((0.062, 3.085, 0.455))
km = b((-0.018, 2.905, 0.80))
ki = b((0.088, 2.90, 0.80))
kl = b((-0.145, 2.965, 0.70))
X = km - wr
X /= np.linalg.norm(X)
Y = kl - ki
Y -= X * (Y @ X)
Y /= np.linalg.norm(Y)
Z = np.cross(X, Y)
R = np.c_[X, Y, Z]
V = (U - wr) @ R
F0 = rast.tri(Q[0])
E = np.vstack([Q[0][:, [i, (i + 1) % 4]] for i in range(4)])
L = np.linalg.norm(V[E[:, 0]] - V[E[:, 1]], axis=1)
W = coo_matrix((L, (E[:, 0], E[:, 1])), (len(V), len(V))).tocsr()
geo = {k: dijkstra(W, False, indices=i) for k, i in tips.items()}


def centre(k, a, w=0.25):  # middle of the ring a cm (along the skin) from the tip
    i = np.where(abs(geo[k] - a) < w)[0]
    return V[i].mean(0)
