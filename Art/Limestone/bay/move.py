"""Write matched close approach and retreat commands for Unreal and Blender."""
from math import atan2, degrees, sin, pi
from pathlib import Path


def path():
    # Swing around the missing corner, then back out past the LOD thresholds.
    for frame in range(60):
        t = frame / 59
        distance = 50 + 3100 * t ** 3
        x = 180 + 120*t + 75 * sin(2*pi*t)
        yield x, distance, 142 - 27*t, degrees(atan2(180 + 120*t - x, distance))


if __name__ == "__main__":
    print(Path(__file__).with_name("motion.txt").read_text())
    print("exec r.ScreenPercentage 100\nexec r.DynamicGlobalIlluminationMethod 0\nexec r.Fog 0\nisolate")
    for label, light in [("neutral", "-20 -65 2.1"), ("rake", "-8 -11 8.4")]:
        print("sun", light)
        for frame, (x, distance, z, angle) in enumerate(path()):
            print(f"look {x:.4f} {distance-480:.4f} {z:.4f} 0 {angle-90:.4f} {40 if not frame else 2} {label}_{frame:04}")
