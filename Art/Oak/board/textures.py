"""Bake the oak board maps from the project's own ImageGen views in ../v3.

Run: python3 textures.py
Every pixel comes from ../v3. Needs numpy, scipy, OpenCV and Pillow.
"""
from pathlib import Path

import cv2
import numpy as np
from scipy.ndimage import gaussian_filter as blur, distance_transform_edt

HERE = Path(__file__).parent
SHEET = HERE.parent / "v3"
W, H = 4096, 2048
D = 13.44  # Atlas pixels per cm on every long grain surface.
PAD = 32
LONG = round(300 * D)
# Atlas rows. The four long faces unroll as one strip so grain crosses each edge.
ROWS = {"back": (8, 564), "top": (572, 67), "front": (639, 564), "bottom": (1203, 67)}
END_Y, END_LONG, END_SHORT = 1310, 1400, 167
FRESH_Y = 1500
rng = np.random.default_rng(34)


def load(name):
    return cv2.imread(str(SHEET / f"{name}.png")).astype(np.float32) / 255


def lum(a):
    return a @ np.array([0.114, 0.587, 0.299], np.float32)


def fill(a, inside):
    """Extend wood over the backdrop at rounded corners and soft photo edges."""
    idx = distance_transform_edt(~inside, return_distances=False, return_indices=True)
    return a[idx[0], idx[1]]


def face(name, box, size, margin=4):
    y0, y1, x0, x1 = box
    a = load(name)
    backdrop = np.median(a[:3].reshape(-1, 3), 0)
    grey = blur(np.abs(a - backdrop).max(2), 1.2) < 0.055
    n, label = cv2.connectedComponents(grey.astype(np.uint8))
    outside = np.isin(label, np.unique(np.r_[label[0], label[-1], label[:, 0], label[:, -1]])) & grey
    inside = distance_transform_edt(~outside) > margin
    a = fill(a, inside)[y0:y1, x0:x1]
    return np.clip(cv2.resize(a, size, interpolation=cv2.INTER_LANCZOS4), 0, 1)


def flatten(a, amount=0.55, sigma=(110, 260)):
    """Remove broad baked light, keeping most local dust, stain and polish."""
    y = lum(a)
    low = blur(y, sigma, mode="nearest")
    return a * ((y.mean() / low) ** amount)[..., None]


def patches():
    """Clean long grain areas from the close views at about 32 pixels per cm."""
    left, right, wear = load("hole-L"), load("hole-R"), load("wear")
    return [left[455:612, 5:614], right[330:470, 235:614], right[440:612, 5:614],
            wear[270:440, 5:614], wear[420:612, 5:614], right[5:140, 260:614], left[5:75, 5:614]]


def quilt(sources, h, w, ph, pw, count):
    """Blend random patches into a seamless tile without repeating a whole photo."""
    out = np.zeros((h, w) + sources[0].shape[2:], np.float32)
    total = np.zeros((h, w), np.float32)
    window = np.outer(np.hanning(ph + 2)[1:-1], np.hanning(pw + 2)[1:-1]).astype(np.float32) ** 1.5
    for _ in range(count):
        s = sources[rng.integers(len(sources))]
        y, x = rng.integers(s.shape[0] - ph + 1), rng.integers(s.shape[1] - pw + 1)
        rows = (rng.integers(h) + np.arange(ph)) % h
        cols = (rng.integers(w) + np.arange(pw)) % w
        at = np.ix_(rows, cols)
        out[at] += s[y:y + ph, x:x + pw] * window[..., None]
        total[at] += window ** 2
    return out / np.sqrt(np.maximum(total, 1e-4))[..., None]


def normal(height, per_cm):
    """DirectX normal from height in cm. Atlas U is board length, V runs down."""
    dx = (np.roll(height, -1, 1) - np.roll(height, 1, 1)) * per_cm / 2
    dy = (np.roll(height, -1, 0) - np.roll(height, 1, 0)) * per_cm / 2
    n = np.dstack([-dx, -dy, np.ones_like(height)])
    return n / np.linalg.norm(n, axis=2, keepdims=True)


def save(name, rgb):
    cv2.imwrite(str(HERE / "maps" / name), np.round(np.clip(rgb, 0, 1)[..., ::-1] * 255).astype(np.uint8),
                [cv2.IMWRITE_PNG_COMPRESSION, 7])


# Close range detail tile, 32 cm square. RG normal, B brightness.
high = []
for p in patches():
    y = np.log(lum(p) + 0.02)
    high.append((y - blur(y, (14, 40)))[..., None])
tile = quilt(high, 1024, 1024, 66, 300, 1600)[..., 0]
tile /= tile.std()
relief = np.clip(blur(tile, 0.7, mode="wrap"), -3.2, 1.6) * 0.0085
n = normal(relief, 32)
save("T_OakDetail.png", np.dstack([n[..., 0] * .5 + .5, n[..., 1] * .5 + .5, np.clip(.5 + tile * .085, 0, 1)]))

# Long faces.
color = np.zeros((H, W, 3), np.float32)
back = flatten(face("back", (27, 354, 13, 2159), (LONG, 564)))[::-1, ::-1]
front = flatten(face("front", (29, 352, 12, 2159), (LONG, 564)))
# The split is cut through the mesh. Remove its photographic shadow so
# an oblique view cannot reveal two splits. Preserve both iron stains.
for side, row, start in ((front, 275, 3777), (back, 276, 3757)):
    side[row-7:row+8, start:] = side[row+10:row+25, start:]
    # Suppress generated loops at the ends along the fibre direction.
    u = np.arange(LONG)
    weight = np.clip((840 - np.minimum(u, LONG-1-u)) / 500, 0, 1) * .86
    low = blur(side, (1.35, 6, 0))
    side += (low - side) * weight[None, :, None]
edges = []
for name, box, row in (("top", (23, 45, 11, 2161), 150), ("bottom", (23, 46, 11, 2161), 400)):
    # The narrow views carry colour and wear but their generated grain is too coarse.
    # Keep their broad colour and take fine grain from a separate row of the face.
    e = flatten(face(name, box, (LONG, 67), 2))
    g = np.roll(front[row:row + 67], 900, 1)
    low = blur(e, (5, 9, 0), mode="nearest")
    edges.append(low * (g / np.maximum(blur(g, (9, 40, 0), mode="nearest"), 0.02)) ** 0.9)
top, bottom = edges
strip = np.vstack([back, top, front, bottom])
at = 0
for part in (back, top, front):  # Soften the photo joins where the edges are rounded.
    at += len(part)
    band = strip[at - 9:at + 9].copy()
    t = np.linspace(0, 1, 18)[:, None, None]
    mix = strip[at - 27:at - 9][::-1] * (1 - t) + strip[at + 9:at + 27][::-1] * t
    k = np.hanning(20)[1:-1][:, None, None] * 0.65
    strip[at - 9:at + 9] = band * (1 - k) + mix * k
y0 = ROWS["back"][0]
color[y0:y0 + len(strip), PAD:PAD + LONG] = strip
color[:END_Y - 8] = fill(color, color.sum(2) > 0)[:END_Y - 8]

# Ends lie on their side: board height runs along U.
for i, (name, box) in enumerate((("end-L", (46, 1482, 21, 239)), ("end-R", (46, 1482, 25, 246)))):
    e = face(name, box, (END_SHORT, END_LONG), 2)
    e = flatten(e, 0.5, (200, 60)).transpose(1, 0, 2)  # Board top is at the left.
    x = PAD + i * (END_LONG + 40)
    color[END_Y:END_Y + END_SHORT, x:x + END_LONG] = e
stain = load("hole-L")[185:255, 305:360]
x = PAD + 2 * (END_LONG + 40)
color[END_Y:END_Y + END_SHORT, x:x + 500] = cv2.resize(stain, (500, END_SHORT)) * 0.35
known = color[END_Y - 8:FRESH_Y - 8]
color[END_Y - 8:FRESH_Y - 8] = fill(known, known.sum(2) > 0)

# Fresh torn oak: fibres cropped from the break view, long grain along U.
b = load("break")
fibre = [cv2.resize(b[y:y + h, x:x + w], None, fx=1.0, fy=0.8) for y, h, x, w in
         ((150, 50, 1090, 170), (182, 36, 1260, 170), (470, 50, 990, 190), (418, 46, 900, 130),
          (630, 40, 860, 170), (345, 42, 900, 130), (285, 26, 1130, 150), (665, 32, 800, 70))]
mean = np.mean([f.mean((0, 1)) for f in fibre], 0)
fibre = [f - blur(f, (12, 40, 0)) for f in fibre if f.shape[1] >= 120 and f.shape[0] >= 28]
fresh = quilt(fibre, H - FRESH_Y, W, 28, 118, 6000)
broad = blur(rng.standard_normal((H - FRESH_Y, W)), (5, 160), mode="wrap")
fresh = mean * (1 + 0.05 * broad / broad.std())[..., None] + fresh * 0.5
color[FRESH_Y:] = np.clip(fresh, 0.04, 1)
color = np.clip(color, 0.012, 1)

# Relief comes from fine brightness changes only, so stains stay flat.
y = np.log(lum(color) + 0.03)
band = y - blur(y, (5, 16))
micro = np.tile(cv2.resize(tile, (430, 430), interpolation=cv2.INTER_AREA), (5, 10))[:H, :W]
height = np.clip(band / band[:1270].std(), -3.5, 1.5) * 0.010 + micro * 0.005
height[END_Y - 8:FRESH_Y - 8] = (np.clip(band / 0.12, -3, 1.5) * 0.008)[END_Y - 8:FRESH_Y - 8]
height[FRESH_Y - 8:] = (np.clip(band / band[FRESH_Y:].std(), -3, 2) * 0.03)[FRESH_Y - 8:]
height = blur(height, 0.6)
per = np.full((H, W), D, np.float32)
per[END_Y - 8:FRESH_Y - 8] = END_LONG / 42
save("T_Oak_N.png", normal(height, per) * .5 + .5)

# Roughness: stone dust is cool and matte, handled edges are dark and rubbed.
rgb = color[..., ::-1]
sat = blur((rgb.max(2) - rgb.min(2)) / (rgb.max(2) + 0.02), 5)
dust = np.clip((0.50 - sat) / 0.22, 0, 1) * np.clip((blur(lum(color), 5) - 0.16) / 0.12, 0, 1)
dark = np.clip((0.30 - blur(lum(color), (9, 22))) / 0.14, 0, 1)
polish = np.zeros((H, W), np.float32)
fy, fh = ROWS["front"]
v = np.arange(H)[:, None]
polish += np.exp(-((v - (fy + fh)) / 62.0) ** 2) + np.exp(-((v - ROWS["back"][0]) / 45.0) ** 2)
polish *= dark
pore = np.clip(-band / 0.25, 0, 1)
rough = 0.73 + 0.17 * dust - 0.27 * np.clip(polish, 0, 1) + 0.12 * pore - 0.035 * np.clip(band / 0.2, -1, 1)
rough[END_Y - 8:FRESH_Y - 8] = 0.86
rough[FRESH_Y - 8:] = 0.84 + 0.08 * pore[FRESH_Y - 8:]
ao = 1 - 0.55 * np.clip(-blur(band, 1.0) / 0.35, 0, 1)
grain = np.ones((H, W), np.float32)
grain[END_Y - 8:FRESH_Y - 8] = 0
save("T_Oak_ORM.png", np.dstack([ao, rough, grain]))
# Keep pore shadow in albedo even under direct lamps with no indirect AO.
rgb *= (.68 + .32 * ao)[..., None]
save("T_Oak_BC.png", rgb)
for f in sorted((HERE / "maps").glob("*.png")):
    print(f.name, round(f.stat().st_size / 1e6, 1), "MB")
