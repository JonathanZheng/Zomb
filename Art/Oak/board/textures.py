"""Bake the oak board maps from the project's own ImageGen views in ../v3.

Run: python3 textures.py
Sources are ../v3 for figure and colour and ends/ for pores and the board ends. Needs numpy, scipy, OpenCV and Pillow.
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
SOFT = 1.4  # Matches the pore edge width of the ends to the middle.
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
back = flatten(face("back", (27, 354, 13, 2159), (LONG, 564)))
front = flatten(face("front", (29, 352, 12, 2159), (LONG, 564)))


def end_view(view):
    """A sharp end view, filtered for the lower atlas density."""
    a = cv2.imread(str(HERE / "ends" / (view + ".png"))).astype(np.float32) / 255
    return cv2.GaussianBlur(a, (0, 0), SOFT)


def broad(a):
    return cv2.GaussianBlur(a, (0, 0), 19, sigmaY=9)


def fine(a):
    return a - cv2.GaussianBlur(a, (0, 0), 2.5)


SPAN = 960  # Atlas columns covered by one end view.
views = {name: end_view(name) for name in ("front-left", "front-right", "back-left", "back-right")}
# Straight, sound grain between each nail and the inner edge of its view.
pores = []
for name, a in views.items():
    a = cv2.resize(a, (SPAN, 564), interpolation=cv2.INTER_AREA)
    a = a[24:-60, 20:600] if name.endswith("right") else a[24:-60, 360:940]
    a = a - cv2.GaussianBlur(a, (0, 0), 12, sigmaY=3)
    pores.append(np.minimum(a, 1.3 * a.std()))  # Leave pale scratches behind.


def sample(a, x, y, border=cv2.BORDER_REFLECT):
    return cv2.remap(a, x.astype(np.float32), y.astype(np.float32), cv2.INTER_LINEAR, borderMode=border)


def regrain(face, knot, keep, seed):
    """Swap generated curls for real pores while keeping the drawn figure.

    Oak pores run lengthwise even where the figure arches, and part around a
    knot. The arches are bands where pores gather. So patches of the end views
    are laid along that fibre direction and the figure sets their strength.
    """
    pick = np.random.default_rng(seed)
    h, w = face.shape[:2]
    # The curls are 3 to 5 texels wide. The bands of the figure are far broader.
    figure = cv2.GaussianBlur(face, (0, 0), 5, sigmaY=3)
    # Restore the band contrast that the averaging takes away.
    figure += .3 * (figure - cv2.GaussianBlur(figure, (0, 0), 24, sigmaY=12))

    y = lum(figure)
    gx, gy = cv2.Sobel(y, cv2.CV_32F, 1, 0), cv2.Sobel(y, cv2.CV_32F, 0, 1)
    size = (50, 140)
    turn = .5 * np.arctan2(blur(-2 * gx * gy, size), blur(gy * gy - gx * gx, size))
    xs, ys = np.meshgrid(np.arange(w, dtype=np.float32), np.arange(h, dtype=np.float32))
    # Flow past a cylinder, stretched along the board.
    x, y, r = (xs - knot[0]) / 1.8, ys - knot[1], 40
    d = np.maximum(x * x + y * y, r * r)
    angle = np.clip(turn, -.05, .05) + np.arctan2(-2 * r * r * x * y / d ** 2 / 1.8,
                                                1.05 - r * r * (x * x - y * y) / d ** 2)
    bend = blur(np.cos(angle) * np.gradient(angle, axis=1) + np.sin(angle) * np.gradient(angle, axis=0), 4)
    laid = np.zeros_like(face)
    long, tall = 130, 26
    count = 5 * h * w // (long * tall)
    for cx, cy in zip(pick.uniform(0, w, count), pick.uniform(0, h, count)):
        iy, ix = int(cy), int(cx)
        a, c = angle[iy, ix], bend[iy, ix]
        reach = min(long, .5 / max(abs(c), 1e-4))  # Shorter pieces around the knots.
        ry = int(tall + abs(np.sin(a)) * reach + abs(c) * reach ** 2 / 2) + 2
        rx = int(reach + tall) + 2
        y0, y1, x0, x1 = max(0, iy - ry), min(h, iy + ry), max(0, ix - rx), min(w, ix + rx)
        qy, qx = np.mgrid[y0:y1, x0:x1].astype(np.float32)
        qx, qy = qx - cx, qy - cy
        u = qx * np.cos(a) + qy * np.sin(a)
        v = -qx * np.sin(a) + qy * np.cos(a) - c * u * u / 2
        cover = np.clip((1 - (u / reach) ** 2 - (v / tall) ** 2) / .45, 0, 1)[..., None]
        s = pores[pick.integers(len(pores))]
        sx = pick.uniform(reach, s.shape[1] - reach)
        sy = pick.uniform(tall, s.shape[0] - tall)
        piece = sample(s, sx + u * pick.choice((-1, 1)), sy + v)
        old = laid[y0:y1, x0:x1]
        laid[y0:y1, x0:x1] = (old * (1 - cover) + piece * cover) / np.sqrt(cover ** 2 + (1 - cover) ** 2)
    # Same fine contrast as the source figure. Pores gather in its dark bands.
    body = np.s_[60:-60, SPAN:-SPAN]
    laid *= fine(face[body]).std() / fine((figure + laid)[body]).std()
    tone = lum(figure)
    tone -= blur(tone, (12, 30))
    tone /= tone.std()
    result = figure + laid * np.clip(1.05 - .3 * tone, .8, 1.6)[..., None]
    mask = np.zeros((h, w), np.float32)
    for x, y0, rx, ry in keep:  # Knot heart and chip stay as drawn.
        mask = np.maximum(mask, np.clip((1.35 - np.hypot((xs - x) / rx, (ys - y0) / ry)) / .35, 0, 1))
    mask = mask[..., None]
    return (result * (1 - mask) + face * mask).astype(np.float32)


def register_end(face, view, hole, target, split, seed):
    """Register one independent close photograph to the actual through hole."""
    source = views[view]
    right = view.endswith("right")
    start = LONG - SPAN if right else 0
    dest = face[:, start:start + SPAN]
    h, w = source.shape[:2]
    x, y = hole
    tx, ty = target
    tx = tx * D - start
    ty = (21 - ty) * D
    # Fit each side of the puncture independently. The atlas is viewed
    # upright here, before turning the reverse face into its UV orientation.
    u, v = np.meshgrid(np.interp(np.arange(SPAN), [0, tx, SPAN], [3, x, w-4]),
                       np.interp(np.arange(564), [0, ty, 564], [4, y, h-5]))
    if split:
        # Skip the photographic crack at the mesh cut. Sample each bank
        # once, stretching back to normal spacing away from the opening.
        bank = v - y
        toward_end = (u - x) * (1 if right else -1)
        v += np.sign(bank) * 10 * np.clip((toward_end-4)/5, 0, 1) * np.maximum(0, 1-abs(bank)/80)
    patch = cv2.remap(source, u.astype("f"), v.astype("f"), cv2.INTER_CUBIC)

    # Match fine contrast to the figure just past the overlap.
    past = face[60:-60, LONG - SPAN - 700:LONG - SPAN] if right else face[60:-60, SPAN:SPAN + 700]
    inner = patch[60:-60, 400:560]
    patch += (fine(past).std() / fine(inner).std() - 1) * fine(patch)
    # Keep the master figure and local patina. Hand over fibre by fibre at
    # staggered distances from the end, so no straight seam or soft band forms.
    edge = np.arange(SPAN)[::-1] if right else np.arange(SPAN)
    streak = blur(np.random.default_rng(seed).standard_normal((564, SPAN)), (3, 80))
    streak = np.argsort(np.argsort(streak, None)).reshape(streak.shape) / streak.size
    t = np.clip(((930 - edge) / 350 * 1.3 - .15 - streak) / .3 + .5, 0, 1)
    t *= np.clip((950 - edge) / 60, 0, 1)
    t = (t * t * (3 - 2 * t))[..., None].astype(np.float32)
    s = np.clip((940 - edge) / 600, 0, 1)
    s = (s * s * (3 - 2 * s))[None, :, None]
    # The old view has a round smudge at the nail. Take the new stain there.
    nail = np.exp(-((np.arange(SPAN) - tx) / 110) ** 2) * np.exp(-((np.arange(564)[:, None] - ty) / 60) ** 2)
    keep = (.40 + .60 * nail)[..., None].astype(np.float32)
    master, local = broad(dest), broad(patch)
    grain = (1 - t) * (dest - master) + t * (patch - local)
    tone = master + s * keep * (local - master + (master - local).mean((0, 1)))
    dest[:] = tone + grain / np.sqrt(t * t + (1 - t) ** 2)


front = regrain(front, (1145, 293), [(1145, 293, 34, 30), (2008, 4, 62, 14)], 11)
back = regrain(back, (2897, 290), [(2897, 290, 38, 30)], 12)
register_end(front, "front-left", (425, 502), (19.6, 0), False, 7)
register_end(front, "front-right", (1106, 477), (279.9, .35), True, 2)
register_end(back, "back-left", (462, 501), (21.4, -.10), True, 3)
register_end(back, "back-right", (1119, 498), (280.7, -.45), False, 4)
back = back[::-1, ::-1]
edges = []
for name, box, row in (("top", (23, 45, 11, 2161), 150), ("bottom", (23, 46, 11, 2161), 400)):
    # The narrow views carry colour and wear but their generated grain is too coarse.
    # Keep their broad colour and take fine grain from a separate row of the face.
    e = flatten(face(name, box, (LONG, 67), 2))
    g = front[row:row + 67, ::-1]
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
