# Hands and forearms comparison

[Source, changes and rebuild](../../Art/Hands/README.md) · [Motion at 30 fps](motion.mp4)

| Source model in Blender | Unreal |
| --- | --- |
| ![Source](source.png) | ![Imported right arm](unreal.png) |

Neutral views at 1280 x 720 with the same pose, camera position and field of view. Blender uses area lights and a grey world. Unreal uses point lights inside grey walls. Exposure and reflections are not matched across engines. The outline, tendons and knuckles line up. The tan, grime and scratches are added on purpose, and the sleeve hides the cut at the elbow.

| Pistol | Aimed | Aimed in an outage |
| --- | --- | --- |
| ![Pistol](pistol.png) | ![Aimed](aim.png) | ![Outage](outage.png) |

| Changing the magazine | Shotgun, aimed | Loading a shell |
| --- | --- | --- |
| ![Magazine](reload.png) | ![Shotgun](shotgun.png) | ![Shell](shell.png) |

| Axe, end of a swing | Plank with the pistol | Plank with the axe or shotgun put away |
| --- | --- | --- |
| ![Axe](axe.png) | ![Plank](plank.png) | ![Both hands](carry.png) |

## Motion

Each hand follows the part it holds, so the hands add no timing of their own. The trigger finger pulls with the trigger. The left hand rides the pump, leaves it to bring each shell to the port and pushes it into the tube. It also takes the pistol's magazine out and back. During a swing the wrists straighten and the upper arms reach from the shoulders. With a plank and the pistol, the left hand holds the board and drops it out of view to reload. Damage, reload and swing timing are unchanged.

The placeholder plank is now the real oak board, held on edge.

The clip shows a shot and reload with each gun, a swing, then a plank in both hands and a reload while carrying one. It advances the game by one thirtieth of a second per captured frame.

`Zomb.Greybox.Aim` checks that the trigger fingers are at the triggers, and that the hands are on the pump, plank, axe and magazine.

## Frame time

Mean wall clock ms per frame over three seconds, uncapped. Unreal 5.9 Development editor offscreen on Apple M3, 1280 x 720, 100% screen percentage, VSync off. "Before" is the same code with the player from `main`, without hands.

| View | Before, run 1 | Before, run 2 | After, run 1 | After, run 2 |
| --- | ---: | ---: | ---: | ---: |
| Pistol | 9.826 | 9.870 | 10.370 | 10.287 |
| Pistol, aimed | 10.493 | 10.452 | 11.229 | 11.167 |
| Shotgun | 9.904 | 9.944 | 10.438 | 10.377 |
| Shotgun, aimed | 10.614 | 10.598 | 11.090 | 11.043 |
| Axe | 9.855 | 9.960 | 10.308 | 10.304 |
| Pistol and plank | 9.936 | 10.012 | 10.464 | 10.448 |
| Pistol, outage | 9.838 | 10.281 | 10.021 | 10.096 |
| Pistol aimed, outage | 10.543 | 10.957 | 10.844 | 10.921 |
| Pistol, work lights again | 10.054 | 10.903 | 10.376 | 10.511 |

Under work lights the hands cost about half a millisecond per frame, and 0.7 ms when they fill more of the view in an aimed pistol. In an outage and in the last view the difference is within 0.13 ms. That last view moved by up to 1.03 ms from the first one without hands, so small differences here mean little.

Eight runs were made. Every run in the table followed a compile. Of the other four, two without hands and one with them ran straight after another rendering run and were slower, at 12.5 to 14.3 ms and 10.6 to 12.3 ms. They are left out because the Mac was busy or warm. The fourth, with hands, matched the table within 0.25 ms. These samples do not isolate GPU cost or predict full siege performance.

## Limits

- Bare hands stay clear of closed doors, boards and a flat wall. Not every corner was checked.
- The views were also checked at 4:3 and 21:9. At 21:9 a plank held in both hands is mostly below the view.
- Hands and weapons cast no shadow, because there is no body to match.
- The grips are fixed poses that follow the weapon. Fingers do not react to walls, and the hands do not reach out to repair boards or pull the breaker.
