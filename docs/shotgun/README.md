# Pump shotgun comparison

[Sources, changes and rebuild](../../Art/Shotgun/README.md) · [Motion at 30 fps](cycle.mp4)

| Source model in Blender | Unreal |
| --- | --- |
| ![Source](source.png) | ![Imported meshes](unreal.png) |

Neutral views at 1280 x 720 with the same camera position and field of view. Blender uses area lights and a grey world. Unreal uses point lights inside grey walls. Exposure and reflections are not matched across engines. The makers' marks are gone, so the receiver, barrel and shell are plain where the source has lettering.

| Hip | Aimed | Pump back |
| --- | --- | --- |
| ![Hip](hip.png) | ![Aimed](aim.png) | ![Pump](pump.png) |

| Loading a shell | Outage | Vestry |
| --- | --- | --- |
| ![Reload](reload.png) | ![Outage](outage.png) | ![Vestry](vestry.png) |

## Motion

Each shot kicks the gun, then the pump slides back 7 cm, the hull leaves to the right and the pump returns. The pump is home at 0.66 seconds, before the next shot is allowed at 0.9 seconds. While loading, the gun rolls to show the loading port and one shell goes in for each 0.6 seconds that adds a round. Damage, spread and timing are unchanged.

When aimed, the top of the front bead sits on the centre of the screen, where the shots go. `Zomb.Greybox.Aim` checks this, and that the gun returns to it after a shot.

The clip advances the game by one thirtieth of a second per captured frame.

## Frame time

Mean wall clock ms per frame, 239 uncapped frames per cell. Unreal 5.9 Development editor offscreen on Apple M3, 1280 x 720, 100% screen percentage, VSync off. "Before" is the placeholder on the same merged code.

| View | Before | After |
| --- | ---: | ---: |
| Vestry wall | 11.061 | 10.824 |
| Hip, work lights | 12.180 | 11.991 |
| Aimed, work lights | 12.701 | 12.512 |
| Hip, outage | 12.361 | 12.192 |
| Aimed, outage | 11.721 | 12.078 |
| Hip, work lights again | 11.617 | 12.384 |

The changes run from 0.24 ms faster to 0.77 ms slower. Repeating the same hip view moved the placeholder by 0.56 ms and the new gun by 0.39 ms, so these runs show no clear cost. An earlier run with the new gun was 1 to 4 ms slower while Unreal compiled its shaders for the first time. It is left out of the table. These samples do not isolate GPU cost or predict full siege performance.

## Limits

- There are no hands yet.
- The gun is drawn at 0.36 scale to stay inside the player's capsule. Closed doors and a flat wall were checked, not every corner.
- The receiver keeps the source's bright steel. Under the work lights it reflects a lamp and looks nearly white while loading.
- In the editor, the first hull can show Unreal's checkered stand-in for a moment while its shader compiles. Later ones do not.
- The spent hull disappears after 0.6 seconds instead of landing on the floor.
