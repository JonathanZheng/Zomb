# Pump shotgun comparison

[Sources, changes and rebuild](../../Art/Shotgun/README.md) · [Motion at 30 fps](cycle.mp4)

| Source model in Blender | Unreal |
| --- | --- |
| ![Source](source.png) | ![Imported meshes](unreal.png) |

Neutral views at 1280 x 720 with the same camera position and field of view. Blender uses area lights and a grey world. Unreal uses point lights inside grey walls. Exposure and reflections are not matched across engines. The makers' marks are gone, so the receiver, barrel and shell are plain where the source has lettering. The receiver, trigger guard and barrel are darker on purpose: the source shows bare grey steel, and the real gun is blued.

| Hip | Aimed | Aimed, pump back |
| --- | --- | --- |
| ![Hip](hip.png) | ![Aimed](aim.png) | ![Pump back](pump.png) |

| Loading a shell | Aimed in an outage | Vestry |
| --- | --- | --- |
| ![Reload](reload.png) | ![Outage](outage.png) | ![Vestry](vestry.png) |

## Motion

Each shot kicks the gun, then the pump slides back 7 cm, the hull leaves to the right and the pump returns. The pump is home at 0.66 seconds, before the next shot is allowed at 0.9 seconds. While loading, the gun rolls over until the port underneath faces the player. Each 0.6 seconds one shell comes up from below, pushes the carrier in and slides into the tube. A load that starts right after a shot waits for the pump to come home. If that leaves no time to show the first shell, the round still counts and the gun rolls for the next one. Firing stops a load, and the gun is most of the way upright on the frame it fires. Damage, spread and timing are unchanged.

When aimed, the eye is just behind the receiver and 8 cm above the bead line. That keeps the stock below the view and shows the receiver, barrel and pump. The top of the front bead sits on the centre of the screen, where the shots go. `Zomb.Greybox.Aim` finds the highest point of the mesh and checks this, and that the gun returns to it after a shot.

The clip advances the game by one thirtieth of a second per captured frame.

## Frame time

Mean wall clock ms per frame, 239 uncapped frames per cell. Unreal 5.9 Development editor offscreen on Apple M3, 1280 x 720, 100% screen percentage, VSync off. "Before" is the placeholder on the same merged code.

| View | Before | After, run 1 | After, run 2 |
| --- | ---: | ---: | ---: |
| Vestry wall | 11.061 | 10.828 | 10.904 |
| Hip, work lights | 12.180 | 11.979 | 12.018 |
| Aimed, work lights | 12.701 | 12.482 | 12.551 |
| Hip, outage | 12.361 | 12.158 | 12.178 |
| Aimed, outage | 11.721 | 11.736 | 11.827 |
| Hip, work lights again | 11.617 | 11.445 | 11.532 |

The changes run from 0.23 ms faster to 0.11 ms slower. Repeating the same hip view moved the placeholder by 0.56 ms, so these runs show no clear cost. Both runs came after the shaders had compiled. These samples do not isolate GPU cost or predict full siege performance.

## Limits

- These captures were made before the [hands](../hands/README.md) were added.
- The gun is drawn at 0.36 scale to stay inside the player's capsule. Closed doors and a flat wall were checked, not every corner. The views were also checked at 4:3 and 21:9.
- The flat side of the receiver catches a lamp for a frame or two as the gun rolls back from loading.
- The shell narrows by a tenth as it enters the tube, because the model's rim is 2 mm wider than the bore.
- In the editor, the first hull can show Unreal's checkered stand-in for a moment while its shader compiles. Later ones do not.
- The spent hull disappears after 0.6 seconds instead of landing on the floor.
