"""Fit every grip and write HandGrips.h. grips.py HandGrips.h

Grips are in object space. Left hands are solved as right hands on a mirrored object.
Contacts are {pad: (depth in cm, weight)} and pulls are (joint, point, weight)."""

import sys
import numpy as np, rast, rig
from grip import SDF, V, W, axes, cloud, load, own, pack, solve
from scipy.spatial.transform import Rotation as Rot

FLIP = np.array([1, -1, 1.0])
F = rast.tri(rig.Q1)
F = F[V[F][:, :, 0].min(1) > -12.4]
GRIPS = {}


def keep(name, g):
    GRIPS[name] = g
    return g


def flipped(P, N):
    return SDF(P * FLIP, N * FLIP)


def pistol():
    gun = load("PistolFrame", "PistolSlide", "PistolMagazine", "PistolHammer", "PistolTrigger")
    H = axes((0.93, 0.03, -0.29), (0.10, 1, 0.10)), np.array([-9.0, 1.2, -0.4])
    pose = dict(thumb=[8, 10, 5, -10, 10], index=[0, -4, 30, 20], middle=[40, 0, 60, 30], ring=[30, 0, 50, 30], little=[20, 0, 45, 30])
    touch = {
        "palm": (-0.08, 2.0),
        "middle1": (0, 0.8),
        "middle2": (-0.06, 1.5),
        "middle3": (-0.06, 1.5),
        "ring1": (0, 0.8),
        "ring2": (-0.06, 1.5),
        "ring3": (-0.06, 1.5),
        "little2": (-0.05, 1.2),
        "little3": (-0.05, 1.0),
        "thumb2": (-0.02, 1.2),
        "thumb3": (-0.03, 1.0),
        "index3": (-0.03, 1.0),
    }
    pull = [
        ("index3", np.array([6.2, -0.05, 2.6]), 1.6),
        ("index2", np.array([5.9, 1.95, 2.7]), 0.8),
        ("thumb3", np.array([4.6, -2.1, 4.1]), 0.7),
        ("middle2", np.array([4.9, 1.4, -0.7]), 0.5),
    ]
    g = keep("PistolR", solve(SDF(*cloud(gun)), H, pose, touch, trigger=True, pull=pull, iters=22))
    # The heel of the other hand fills the left panel and its fingers wrap over the first hand.
    hand = dict(V=rig.skin(V, W, rig.fk(g["pose"])) @ g["R"].T + g["t"], F=F)
    H = axes((0.86, -0.04, -0.42), (0.10, 0.95, 0.20)), np.array([-4.6, 4.6, -0.6])
    pose = dict(thumb=[0, 10, 0, -10, 0], index=[25, 0, 35, 20], middle=[25, 0, 35, 20], ring=[20, 0, 30, 20], little=[10, 0, 25, 20])
    touch = {
        "palm": (0, 0.7),
        "index2": (-0.03, 1.5),
        "index3": (-0.03, 1.5),
        "middle2": (-0.03, 1.5),
        "middle3": (-0.03, 1.5),
        "ring2": (-0.03, 1.5),
        "ring3": (-0.03, 1.5),
        "little2": (-0.03, 1.0),
        "little3": (-0.03, 1.0),
        "thumb2": (0, 0.8),
        "thumb3": (0, 1.0),
    }
    pull = [("thumb3", np.array([7.2, 1.9, 4.0]), 0.6), ("index2", np.array([6.2, -1.0, -0.2]), 0.35)]
    keep("PistolL", solve(flipped(*cloud(gun + [hand], step=0.08)), H, pose, touch, pull=pull, iters=22))


def magazine():
    P, N = cloud(load("PistolMagazine"), step=0.05)
    H = axes((0.30, -0.10, 0.95), (-0.45, 1, 0.12)), np.array([-3.6, 2.6, -12.6])
    pose = dict(thumb=[10, 0, 5, 0, 0], index=[20, 0, 20, 10], middle=[35, 0, 40, 20], ring=[45, 0, 55, 30], little=[40, 0, 60, 35])
    touch = {"index2": (-0.03, 1.0), "index3": (-0.04, 1.6), "middle3": (-0.04, 1.4), "thumb3": (-0.04, 1.6), "palm": (0.3, 0.4)}
    pull = [("index3", np.array([1.4, -1.5, -3.4]), 0.5), ("thumb3", np.array([-1.4, 1.9, -3.6]), 0.5)]
    keep("MagL", solve(flipped(P, N), H, pose, touch, pull=pull, iters=20))


def shotgun():
    P, N = cloud(load("ShotgunBody", "ShotgunCarrier", "ShotgunTrigger"), step=0.08)
    stock = P[:, 0] < 0
    H = axes((0.90, -0.10, -0.42), (0.14, 0.97, 0.10)), np.array([-30.6, 2.6, 3.2])
    pose = dict(thumb=[15, 0, 25, 20, 10], index=[0, 0, 25, 15], middle=[40, 0, 55, 30], ring=[35, 0, 50, 30], little=[25, 0, 45, 30])
    touch = {
        "palm": (-0.05, 2.0),
        "middle2": (-0.05, 1.5),
        "middle3": (-0.05, 1.5),
        "ring2": (-0.05, 1.5),
        "ring3": (-0.05, 1.5),
        "little2": (-0.05, 1.2),
        "little3": (-0.05, 1.2),
        "thumb2": (-0.03, 1.2),
        "thumb3": (-0.05, 1.4),
        "index3": (-0.03, 1.0),
    }
    pull = [
        ("index3", np.array([-15.1, 0.0, -0.95]), 1.4),
        ("index2", np.array([-15.8, 1.9, -0.6]), 0.8),
        ("thumb3", np.array([-20.6, -2.0, 2.6]), 0.7),
        ("middle1", np.array([-21.2, 2.3, -1.6]), 0.6),
        ("middle2", np.array([-19.9, 0.9, -3.2]), 0.4),
    ]
    keep("ShotgunR", solve(SDF(P[stock], N[stock]), H, pose, touch, trigger=True, pull=pull, wH=(14.0, 12.0), iters=24))


def fore_end(p):
    """The pump is a hollow shell, so fingers fitted to its mesh end up inside. This is the same shape filled in, with the
    barrel and tube."""
    r = 0.9
    q = np.c_[abs(p[:, 0] - 15.1) - 9.8, abs(p[:, 1]) - 2.1, np.maximum(p[:, 2] - 3.45, -0.83 - p[:, 2])] + r
    box = np.linalg.norm(np.maximum(q, 0), axis=1) + np.minimum(q.max(1), 0) - r
    return np.minimum(np.minimum(box, np.hypot(p[:, 1], p[:, 2] - 4.0) - 1.15), np.hypot(p[:, 1], p[:, 2] - 1.3) - 1.25)


def pump():
    """Palm under the fore end, fingers up the far side and the thumb along the near one."""
    pose = dict(thumb=[0, 15, 0, -5, 0], index=[45, 0, 35, 20], middle=[48, 0, 38, 20], ring=[42, 0, 38, 20], little=[32, 0, 36, 20])
    touch = {
        "palm": (-0.03, 3.0),
        "index2": (-0.03, 2.0),
        "index3": (-0.05, 1.2),
        "middle2": (-0.03, 2.0),
        "middle3": (-0.05, 1.2),
        "ring2": (-0.03, 1.5),
        "ring3": (-0.05, 1.2),
        "little3": (-0.05, 1.0),
        "thumb2": (-0.02, 1.0),
        "thumb3": (-0.05, 1.5),
    }
    starts = [
        ((0.50, -0.86, 0.0), (-0.05, -0.10, -1.0), (8.2, 6.9, -3.1)),
        ((0.66, -0.75, 0.05), (-0.05, -0.35, -1.0), (6.4, 6.6, -2.9)),
        ((0.60, -0.70, 0.35), (-0.05, -0.55, -0.8), (6.6, 6.2, -4.2)),
    ]
    fits = [solve(fore_end, (axes(x, z), np.array(t)), pose, touch, wH=(4.0, 3.0), iters=20) for x, z, t in starts]
    keep("PumpL", min(fits, key=lambda g: g["cost"]))


def turn(pitch, yaw, roll):
    """An Unreal FRotator as a matrix with the axes in its columns."""
    sp, sy, sr = np.sin(np.radians([pitch, yaw, roll]))
    cp, cy, cr = np.cos(np.radians([pitch, yaw, roll]))
    return np.array(
        [
            [cp * cy, cp * sy, sp],
            [sr * sp * cy - cr * sy, sr * sp * sy + cr * cy, -sr * cp],
            [-(cr * sp * cy + sr * sy), cy * sr - cr * sp * sy, cr * cp],
        ]
    ).T


def shell():
    """Three fingertips hold the shell. The hand comes from the lower left of the rolled gun, its back toward the eye."""
    T = turn(25, -22, 150) @ turn(16, 0, 0)
    R = axes(FLIP * (T.T @ np.array([0.78, 0.45, 0.42])), FLIP * (T.T @ np.array([0.10, -0.72, -0.62])))
    pose = dict(thumb=[15, 0, 20, 10, 0], index=[35, 0, 35, 18], middle=[42, 0, 40, 20], ring=[45, 0, 48, 25], little=[35, 0, 45, 25])
    D = rig.fk(pose)
    tips = [D[k + "3"][0] @ ((rig.J[k][2] + rig.J[k][3]) / 2) + D[k + "3"][1] for k in ("thumb", "index", "middle")]
    H = R, np.array([1.2, 0, 0]) - R @ (sum(tips) / 3)
    touch = {"index3": (-0.05, 2.0), "middle3": (-0.05, 1.6), "thumb3": (-0.05, 2.0)}
    keep("ShellL", solve(flipped(*cloud(load("ShotgunShell"), step=0.04)), H, pose, touch, wH=(4.0, 4.0), iters=25))


def axe():
    P, N = cloud(load("WoodenAxe"), step=0.08)
    handle = SDF(P[P[:, 2] < 25], N[P[:, 2] < 25])
    pose = dict(thumb=[10, 0, 20, 30, 10], index=[40, 0, 50, 28], middle=[42, 0, 55, 30], ring=[40, 0, 55, 30], little=[32, 0, 50, 30])
    touch = {
        "middle2": (-0.05, 1.5),
        "middle3": (-0.05, 1.5),
        "ring2": (-0.05, 1.5),
        "ring3": (-0.05, 1.5),
        "little2": (-0.05, 1.2),
        "little3": (-0.05, 1.2),
        "index2": (-0.05, 1.5),
        "index3": (-0.05, 1.5),
        "thumb3": (-0.05, 1.5),
        "thumb2": (-0.03, 0.8),
        "palm": (-0.05, 2.0),
    }
    for side, z, x in (("R", 6.0, (0.93, -0.22, 0.28)), ("L", -12.5, (0.93, -0.18, 0.24))):
        H = axes(x, (0.22, 0.97, 0.0)), np.array([-7.6, 2.6, z - 2.2])
        pull = [("thumb3", np.array([1.8, -1.6, z + 2.2]), 0.5)]
        g = keep("Axe" + side, solve(handle, H, pose, touch, pull=pull, wH=(8.0, 12.0), iters=22))
        # At the end of the swing the wrist straightens and the handle lies across the palm.
        c = np.radians(-38)
        T = np.array([[np.cos(c), 0, np.sin(c)], [0, 1, 0], [-np.sin(c), 0, np.cos(c)]])
        H = T @ g["R"], T @ (g["t"] - [0, 0, z]) + [0, 0, z]
        keep(f"Axe{side}Strike", solve(handle, H, g["pose"], touch, wH=(12.0, 10.0), iters=22))


def board_edge(p, i):
    """A board 2.8 cm thick and 10.8 tall, its top edge at 0. Fingers may only be beyond it and the thumb only in front."""
    t, h = 1.4, 10.8
    a, b = np.full(len(p), -t), np.full(len(p), t)
    a[own[i, 1:].sum(1) > 0.5] = -12
    b[own[i, 0] > 0.5] = 12
    q = np.c_[np.maximum(a - p[:, 0], p[:, 0] - b), np.maximum(p[:, 2], -h - p[:, 2])]
    return np.linalg.norm(np.maximum(q, 0), axis=1) + np.minimum(q.max(1), 0)


board_edge.tag = True  # solve() passes the vertex numbers too


def board():
    """One hand over the top edge."""
    H = axes((0.95, -0.24, 0.10), (-0.10, 0, 0.95)), np.array([-6.0, 1.9, 1.8])
    pose = dict(thumb=[20, 0, 15, 20, 10], index=[62, 0, 45, 25], middle=[62, 0, 45, 25], ring=[55, 0, 45, 25], little=[45, 0, 40, 25])
    touch = {
        "palm": (-0.03, 2.0),
        "index2": (-0.03, 1.0),
        "index3": (-0.05, 2.0),
        "middle3": (-0.05, 1.6),
        "ring3": (-0.05, 1.6),
        "little3": (-0.05, 1.4),
        "thumb2": (-0.02, 1.0),
        "thumb3": (-0.05, 1.7),
    }
    pull = [
        ("thumb3", np.array([-2.3, -3.2, -3.0]), 0.6),
        ("thumb2", np.array([-2.7, -2.2, -1.2]), 0.3),
        ("index3", np.array([2.2, -2.2, -4.0]), 0.6),
        ("index2", np.array([2.6, -2.2, -1.6]), 0.8),
        ("middle2", np.array([2.6, -0.3, -1.8]), 0.8),
        ("ring2", np.array([2.5, 1.5, -1.6]), 0.8),
        ("little2", np.array([2.3, 3.2, -1.2]), 0.6),
    ]
    g = keep("Board", solve(board_edge, H, pose, touch, pull=pull, wH=(6.0, 3.0), iters=30))
    g["pose"]["thumb"][2:4] = -8, -5  # The solver bends the tip back, which looks strained.


def board_under():
    """The other hand carries the bottom edge in its palm with the thumb up the near face. Solved upside down, then turned over."""
    H = axes((0.93, 0.25, -0.25), (0.25, 0, 1)), np.array([-7.0, -1.0, 4.0])
    pose = dict(thumb=[0, 20, 0, -10, 0], index=[40, 0, 35, 18], middle=[42, 0, 38, 20], ring=[40, 0, 38, 20], little=[34, 0, 36, 20])
    touch = {
        "palm": (-0.03, 3.0),
        "index3": (-0.05, 1.6),
        "middle3": (-0.05, 1.6),
        "ring3": (-0.05, 1.6),
        "little3": (-0.05, 1.4),
        "thumb2": (-0.02, 1.0),
        "thumb3": (-0.05, 1.7),
    }
    pull = [("thumb3", np.array([-2.4, -3.5, -2.6]), 1.2)]
    g = solve(board_edge, H, pose, touch, pull=pull, wH=(3.0, 3.0), iters=25)
    g["pose"]["thumb"][2:4] = -7, 0
    over = np.diag([1.0, -1, -1])
    keep("BoardUnder", dict(g, R=over @ g["R"], t=over @ g["t"] + [0, 0, -10.8]))


def number(x):
    s = f"{x:.4g}"
    return s if "." in s or "e" in s else s + "."


def vector(v):
    return "{" + ", ".join(number(x) for x in v) + "}"


def quaternion(R):
    q = Rot.from_matrix(R).as_quat()
    return "{" + ", ".join(f"{x:.5f}" for x in (q if q[3] >= 0 else -q)) + "}"


def header():
    out = [
        "// Written by Art/Hands/grips.py. Do not edit by hand.",
        "#pragma once",
        "",
        '#include "CoreMinimal.h"',
        "",
        "namespace Zomb",
        "{",
        "// Where the wrist sits on an object, and how far each joint turns from the scanned relaxed pose in degrees.",
        "// Order: thumb flex, spread, flex, flex, twist, then flex, spread, flex, flex for each finger. Left hand grips are mirrored.",
        "struct FHandGrip",
        "{",
        "    FVector At;",
        "    FQuat Turn;",
        "    double Bend[21];",
        "};",
        "constexpr int TriggerJoint = 7; // The middle joint of the index finger.",
        "",
        "// Hinges of the scanned hand, in its own space with the wrist at the origin.",
        f"const FVector HandElbow{vector(rig.ELB)};",
        "const FVector HandFlex[5][3] = {",
    ]
    out += ["    {" + ", ".join(vector(a) for a in rig.AX[k]) + "}," for k in rig.NAMES]
    thumb = rig.u(rig.J["thumb"][1] - rig.J["thumb"][0])
    out += ["};", "const FVector HandSpread[5] = {" + ", ".join(vector(rig.AB[k]) for k in rig.NAMES) + "};"]
    out += [f"const FVector ThumbAxis{vector(thumb)};", ""]
    for name, g in sorted(GRIPS.items()):
        out.append(f"const FHandGrip {name}Grip{{{vector(g['t'])}, {quaternion(g['R'])},")
        out.append("    {" + ", ".join(f"{round(x, 1):g}" for x in pack(g["pose"])) + "}};")
    return "\n".join(out + ["}", ""])


for fit in (pistol, magazine, shotgun, pump, shell, axe, board, board_under):
    fit()
open(sys.argv[1], "w").write(header())
