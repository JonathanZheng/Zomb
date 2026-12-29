"""Erase the maker's marks and pack the maps. python3 -I maps.py GUN.glb SHELL.glb OUT"""
import json
import struct
import sys
from pathlib import Path

import cv2
import numpy as np

out = Path(sys.argv[3])


def images(path):
    """Decode the PNG files stored inside a GLB. The rest of the file is ignored."""
    data = Path(path).read_bytes()
    size = struct.unpack("<I", data[12:16])[0]
    head = json.loads(data[20:20 + size])
    for image in head["images"]:
        view = head["bufferViews"][image["bufferView"]]
        start = 28 + size + view.get("byteOffset", 0)
        yield cv2.imdecode(np.frombuffer(data[start:start + view["byteLength"]], np.uint8), cv2.IMREAD_COLOR)


def cover(maps, x, y, w, h, dx, dy):
    """Copy clean metal from (dx, dy) away over a mark, with a soft edge."""
    soft = np.zeros((h, w), np.float32)
    soft[8:-8, 8:-8] = 1
    soft = cv2.GaussianBlur(soft, (0, 0), 3)[..., None]
    for image in maps:
        clean = image[y + dy:y + dy + h, x + dx:x + dx + w].astype(np.float32)
        spot = image[y:y + h, x:x + w]
        spot[:] = np.rint(spot * (1 - soft) + clean * soft)


def fill(maps, x, y, w, h):
    """Fill a mark on an even surface from its surroundings. The normal map there is flat."""
    mask = np.zeros(maps[0].shape[:2], np.uint8)
    mask[y:y + h, x:x + w] = 255
    for image in maps:
        image[:] = cv2.inpaint(image, mask, 5, cv2.INPAINT_TELEA)


def blue(colour):
    """Darken the bare grey steel to a blued finish. Leave the polished parts, brass and paint alone."""
    value = colour.astype(np.float32)
    low, high = value.min(2), value.max(2)
    steel = np.clip((165 - high) / 15, 0, 1) * np.clip((32 - (high - low)) / 8, 0, 1)
    colour[:] = np.rint(value * (1 - steel[..., None] * (1 - np.float32((.54, .50, .47)))))


def save(name, colour, orm, normal, sizes):
    # glTF packs roughness in green and metallic in blue. The shader reads red and green.
    rough = np.zeros_like(orm)
    rough[..., 2], rough[..., 1] = orm[..., 1], orm[..., 0]  # OpenCV orders channels blue, green, red
    # Sketchfab stores images upside down, so green already points the way Unreal reads it.
    for kind, image, size in zip(("BC", "RM", "N"), (colour, rough, normal), sizes):
        image = cv2.resize(image, (size, size), interpolation=cv2.INTER_AREA)
        assert cv2.imwrite(str(out / f"T_Shotgun{name}_{kind}.png"), image)


gun = list(images(sys.argv[1]))
body, bolt, pump, stock, barrel = (gun[i:i + 3] for i in range(0, 15, 3))
shell = list(images(sys.argv[2]))[3:]

cover(body[1:], 410, 2815, 1430, 260, 1410, 0)    # Maker, emblem, model name and serial number
cover(body[1:], 1810, 805, 220, 70, 225, 0)       # Serial number on the trigger plate
cover(barrel[1:], 610, 280, 710, 130, 760, 0)     # Maker's address
cover(barrel[1:], 190, 755, 190, 66, 230, 0)      # Serial number
cover(bolt[1:], 622, 1300, 186, 62, 230, 0)       # Serial number
fill(bolt[1:], 950, 1070, 16, 16)                 # Clipped copies of it
fill(bolt[1:], 1950, 1040, 34, 18)
fill(stock[1:], 146, 1422, 126, 524)              # Model name on the butt plate

# The source steel is bright grey and looks white under a lamp. The real finish is blued.
blue(body[0])
blue(barrel[0])

# Shell. Keep the gauge, drop the maker and the product name.
hull = shell[0]
hull[270:1050, 330:1050] = np.median(hull[270:1050, 60:300], axis=(0, 1))
cx, cy, turn = 239, 1335, 2 * np.pi
y, x = np.mgrid[cy - 235:cy + 235, max(cx - 239, 0):cx + 235]
radius, angle = np.hypot(x - cx, y - cy), np.degrees(np.arctan2(y - cy, x - cx)) % 360
name = (radius > 110) & (radius < 230) & (angle > 95) & (angle < 262)
near = (radius[name] + .5).astype(int)
for image, flat in ((shell[0], False), (shell[2], True)):
    spot = image[cy - 235:cy + 235, max(cx - 239, 0):cx + 235]
    if flat:
        spot[name] = (255, 128, 128)
        continue
    # Swing the clean brass between the two legends round the ring.
    clean = np.radians(270 + (angle[name] * 7 % 30))
    spot[name] = image[(cy + near * np.sin(clean)).astype(int), (cx + near * np.cos(clean)).astype(int)]

save("Body", *body, (1024, 2048, 2048))
save("Bolt", *bolt, (256, 1024, 1024))
save("Pump", *pump, (2048, 1024, 2048))
save("Stock", *stock, (2048, 1024, 2048))
save("Barrel", *barrel, (1024, 2048, 2048))
save("Shell", *shell, (1024, 512, 1024))
