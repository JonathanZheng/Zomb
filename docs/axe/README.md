# Wooden axe comparison

[Source and rebuild](../../Art/Axe/README.md) · [Swing and contact at 30 fps](swing.mp4)

| Source in Blender | Unreal |
| --- | --- |
| ![Source](source.png) | ![Imported mesh](unreal.png) |

The 640 x 800 dry views use a 40.34 degree horizontal field of view. Blender uses a 49 mm lens, horizontal 36 mm sensor and camera at (-20, -80, 25) cm looking at (6, 0, 10) cm. The Unreal camera looks down 10.11 degrees with the axe turned 72 degrees. The curved edge, head seam, grain changes and end cap align. The upper grip and poll show different highlights. The engines use different neutral light rigs and backgrounds.

| Work lights | Emergency lighting |
| --- | --- |
| ![Ready](ready.png) | ![At the boards](outage.png) |

The clip advances by 33,333 microseconds per frame. A miss at the west spawn carries through to the left. At 90 cm from the boards, a second swing under emergency lighting registered blocking contact, recoiled and returned to guard. The [close view](close.png) places the eye 40 cm from the board plane. No hands are present.

The swing reaches the existing melee sweep at 175 ms. The first-person projection scales both the grip position and the tool by 0.30 about the eye. At 1 ms intervals through both animations, transformed head and handle bounding boxes stayed at least 10.9 cm forward of the eye and within 32.2 cm of it. This checks near-plane clearance and upright wall clearance for a 34 cm capsule. It does not exhaust overhead obstructions, extreme fields of view or tight corners.

## Frame time

Mean wall clock ms per frame on Apple M3 in the UE 5.9 Development editor, offscreen at 1280 x 720, 100% screen percentage and VSync off. Each cell covers 120 uncapped frames at the west spawn during wave one with the axe equipped. The first sample starts at frame 90 and the second at frame 270. Screenshots fall outside the timed intervals.

| Mesh | Work lights | Outage |
| --- | ---: | ---: |
| Placeholder | 25.865 | 30.921 |
| Wooden axe | 28.842 | 31.843 |

The two samples rose by 2.977 and 0.922 ms. Enemy movement and shared system load vary. This single pair cannot isolate the cost of the weapon or establish packaged performance.
