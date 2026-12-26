"""Generate dry stone at 1 mm per texel plus a continuous wall-space glaze."""
from pathlib import Path
from math import pi

import cv2
import numpy as np
from PIL import Image

from courses import blocks

out = Path(__file__).parent / "maps"
out.mkdir(exist_ok=True)
random = np.random.default_rng(731)
N = 2048


def noise(x, y=None):
    a = random.standard_normal((y or x, x), dtype=np.float32)
    return cv2.resize(a, (N, N), interpolation=cv2.INTER_CUBIC)


def save(name, *channels):
    data = np.clip(np.stack(channels, -1) * 255 + .5, 0, 255).astype("uint8")
    Image.fromarray(data).save(out / ("T_Caen_" + name + ".png"))


def stone():
    # A soft calcite cloud behind a granular matrix and interrupted chisel cuts.
    y, x = np.mgrid[:N, :N].astype("f")
    shell = noise(95) * .6 + noise(230) * .4
    grit = noise(N)
    pores = np.maximum(0, noise(860) + .32 * grit - 1.18) ** 1.5
    pits = np.maximum(0, noise(265) + .23 * grit - 1.9)
    phase = (y + .12 * x + noise(16) * 4 + noise(128) * .36) * (2 * pi / 9)
    tools = np.maximum(0, np.cos(phase)) ** 3 * np.clip(noise(22, 56) + .46, 0, 1)
    height = .13 * grit + .19 * noise(620) + .38 * shell - .76 * pores - 2 * pits - .42 * tools
    dy, dx = np.gradient(cv2.GaussianBlur(height, (3, 3), .58))
    length = np.sqrt(1 + dx * dx + dy * dy)
    save("N", .5 - .5 * dx / length, .5 - .5 * dy / length, .5 + .5 / length)
    grain = .04 * grit + .048 * shell - .19 * pores - .26 * pits - .052 * tools
    tone = np.maximum(.08, 1 + grain + .038 * noise(19) + .028 * noise(62))
    save("BC", *[(tone * c) ** (1/2.2) for c in (.45, .402, .337)])
    save("ORM", 1 - .25 * pores - .28 * pits, .81 - .31 * grain + .05 * noise(80), x * 0)


def deposits():
    z, x = np.mgrid[:N, :N].astype("f")
    z = 1380 * (1 - (z + .5) / N)
    x = (x + .5) * 2400 / N
    tone = np.ones_like(z)
    for lift in range(6):
        for bay in range(4):
            for key, a, b, low, high in blocks(lift, bay):
                level = random.uniform(.86, 1.09)
                if key == (0, 0, 2, 4):
                    level = 1.14
                tone[round((1-high/1380)*N):round((1-low/1380)*N),
                     round(a*N/2400):round(b*N/2400)] = level

    drift = .04 * noise(31, 14) + .032 * noise(95, 44) + .025 * noise(420, 180)
    streak = np.clip(.66 + .27 * noise(300, 20) + .13 * noise(880, 39), .15, 1.25)
    cloud = np.zeros_like(z)
    for a, b, w, h in [(355, 218, 42, 39), (147, 168, 39, 78), (481, 162, 30, 50)] + [
            (random.uniform(0, 2400), random.uniform(320, 1480),
             random.uniform(25, 95), random.uniform(52, 185)) for _ in range(38)]:
        cloud += np.exp(-((x-a)/w)**2 - ((z-b)/h)**2)
    run = np.zeros_like(z)
    warp = x + noise(91, 49) * .58
    for a, b, h in [(156, 133, 123), (161, 120, 72), (218, 51, 56)] + [
            (random.uniform(0, 2400), random.uniform(220, 1380), random.uniform(50, 200))
            for _ in range(47)]:
        run += np.exp(-((warp-a)/1.6)**2 - ((z-b)/h)**2)
    foot = np.clip((21 + noise(90, 24) * 4 - z) / 17, 0, 1)
    scuff = np.maximum(noise(140, 1900) - 1.15, 0)
    gain = tone + drift - .45 * np.minimum(1, cloud) * streak + .28 * run
    gain -= foot * (.43 + .08 * noise(500) - .09 * scuff)
    save("Patina", gain / 2, .5 - foot * .18, .5 + .04 * run - .075 * cloud * streak)


if __name__ == "__main__":
    stone()
    deposits()
