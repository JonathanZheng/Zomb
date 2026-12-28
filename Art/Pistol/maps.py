"""Pack Poly Haven's linear masks and convert the tangent basis for Unreal."""
import os
from pathlib import Path
import sys

os.environ["OPENCV_IO_ENABLE_OPENEXR"] = "1"
import cv2
import numpy as np

root = Path(sys.argv[1]) / "textures"
out = Path(__file__).parent


def read(channel, extension="exr"):
    data = cv2.imread(str(root / f"service_pistol_{channel}_4k.{extension}"), cv2.IMREAD_UNCHANGED)
    return cv2.resize(data, (2048, 2048), interpolation=cv2.INTER_AREA)


def mask(name):
    data = read(name)
    return data if data.ndim == 2 else data[..., 0]


def save(name, data):
    assert cv2.imwrite(str(out / f"T_Pistol_{name}.png"), data)


save("BC", read("diff", "jpg"))
normal = read("nor_gl")[..., :3]
normal[..., 1] = 1 - normal[..., 1]
save("N", np.clip(normal * 255 + .5, 0, 255).astype(np.uint8))
roughness = mask("rough")
packed = np.stack([np.zeros_like(roughness), mask("metal"), roughness], axis=-1)
save("RM", np.clip(packed * 255 + .5, 0, 255).astype(np.uint8))
