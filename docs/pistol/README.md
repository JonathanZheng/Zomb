# Service pistol comparison

[Source and rebuild](../../Art/Pistol/README.md) · [Motion at 30 fps](cycle.mp4)

| Source in Blender | Unreal |
| --- | --- |
| ![Source](source.png) | ![Imported meshes](unreal.png) |

Dry neutral views at 960 x 540. Blender uses a 49 mm lens on a 36 mm sensor at (-15, -36, 11.5) cm looking at (5, 0, 1.5) cm. Unreal uses a 40.34 degree horizontal field of view, a 13.65 degree downward pitch and a 60.945 degree model yaw. Sights, grip screws, guard and barrel line up. The white point lights in Unreal give stronger highlights on the black frame and grip than Blender's two area lights and grey world. Exposure and reflections are not calibrated across engines.

| Work lights | Empty reload | Outage |
| --- | --- | --- |
| ![Ready](ready.png) | ![Magazine](reload.png) | ![Emergency](outage.png) |

The clip uses a temporary 33,333 microsecond simulation step per captured frame. The slide returns on each loaded shot, holds open on round twelve and closes after magazine insertion. The reload pose leaves the reticle clear. The first-person scale of 0.54 draws the weapon inside the capsule at rest without changing traces. The close approach in the clip is at a breached gate. Solid corners, extreme fields of view, a packaged build and independent visual acceptance remain unverified.

## Frame time

Mean wall clock ms per frame, 120 uncapped frames per cell, stationary at the west spawn before starting the drill. Unreal 5.9 Development editor offscreen on Apple M3, 1280 x 720, 100% screen percentage, VSync off. Capture requests fall outside the timed intervals.

| Mesh | Work lights | Outage |
| --- | ---: | ---: |
| Placeholder | 10.956 | 11.208 |
| Service pistol | 10.793 | 11.264 |

Another pistol run measured 10.972 and 13.335 ms. Shared load varies. These samples do not isolate GPU cost or predict full siege performance.
