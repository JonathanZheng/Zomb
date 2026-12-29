# Hands and forearms comparison

[Source, changes and rebuild](../../Art/Hands/README.md) · [Motion at 30 fps](motion.mp4)

| Light | Source model in Blender | Unreal |
| --- | --- | --- |
| Neutral | ![Source, neutral](source.png) | ![Imported right arm, neutral](unreal.png) |
| Work lights | ![Source, warm light](source_work.png) | ![Imported right arm under the work lights](unreal_work.png) |
| Outage | ![Source, dim light](source_outage.png) | ![Imported right arm in an outage](unreal_outage.png) |

Views at 1280 x 720 with the same pose, camera position and field of view. The neutral Unreal view uses point lights inside grey walls. The other two place the arm in the level under its own lights, and Blender copies their direction and colour with area lights. Exposure and reflections are not matched across engines. The outline, tendons and knuckles line up. The tan, grime and scratches are added on purpose, and the sleeve hides the cut at the elbow.

The views below are what the player sees at 1280 x 720, with the HUD on.

| Pistol | Aimed | In an outage |
| --- | --- | --- |
| ![Pistol](pistol.png) | ![Aimed](aim.png) | ![Outage](outage.png) |

| Shotgun | Aimed | Loading a shell |
| --- | --- | --- |
| ![Shotgun](shotgun.png) | ![Shotgun, aimed](shotgun_aim.png) | ![Shell](shell.png) |

| Changing the magazine | Axe |
| --- | --- |
| ![Magazine](reload.png) | ![Axe](axe.png) |

| Plank with the pistol | Plank with the axe or shotgun put away |
| --- | --- |
| ![Plank](plank.png) | ![Both hands](carry.png) |

## Motion

Each hand follows the part it holds, so the hands add no timing of their own. The trigger finger pulls with the trigger. To reload the pistol, the right hand turns the grip up and the left draws the magazine out beside it, takes it below the view and brings a full one back. The shotgun rolls to show its loading port. The right hand keeps hold of it while the left brings each shell up and pushes it into the tube. During a swing the wrists straighten and the upper arms reach from the shoulders. With a plank and the pistol, the left hand holds the board and drops it out of view to reload. A plank in both hands is tilted to show its face, with one hand over the top edge and the other under the bottom. Damage, reload and swing timing are unchanged.

The placeholder plank is now the real oak board, held on edge.

The clip shows a shot and reload with each gun, a swing, then a plank in both hands and a reload while carrying one. It advances the game by one thirtieth of a second per captured frame.

`Zomb.Greybox.Aim` measures from the finger joints to the nearest triangle of the part each hand should hold: 1 cm at most for the triggers, pump, magazine and axe, and 1.7 cm for the wider planks. It also checks that those joints are inside a 16:9 view.

## Frame time

Mean wall clock ms per frame over three seconds, uncapped. Unreal 5.9 Development editor offscreen on Apple M3, 1280 x 720, 100% screen percentage, VSync off. "Before" is the same code with the player from `main`, without hands. The runs alternated between the two, each straight after a compile.

| View | Before, run 1 | Before, run 2 | After, run 1 | After, run 2 | Added |
| --- | ---: | ---: | ---: | ---: | ---: |
| Pistol | 10.625 | 10.661 | 11.197 | 11.345 | 0.63 |
| Pistol, aimed | 11.280 | 11.371 | 12.021 | 12.164 | 0.77 |
| Shotgun | 10.703 | 10.724 | 11.339 | 11.434 | 0.67 |
| Shotgun, aimed | 11.391 | 11.438 | 11.930 | 12.037 | 0.57 |
| Axe | 10.632 | 10.674 | 11.450 | 11.411 | 0.78 |
| Pistol and plank | 10.722 | 10.707 | 11.471 | 11.525 | 0.78 |
| Pistol, outage | 10.533 | 10.633 | 10.839 | 10.985 | 0.33 |
| Pistol aimed, outage | 11.150 | 11.120 | 11.602 | 11.737 | 0.53 |
| Pistol, work lights again | 10.709 | 10.692 | 11.258 | 11.428 | 0.64 |

The hands cost 0.6 to 0.8 ms per frame under work lights and 0.3 to 0.5 ms in an outage. More of each arm is in view than in the first version, which added about 0.5 ms. These samples do not isolate GPU cost or predict full siege performance.

## Limits

- Bare hands stay clear of closed doors, boards and a flat wall. Not every corner was checked.
- The views were also checked at 4:3 and 21:9.
- The left hand leaves the view for a moment to fetch a magazine or a shell. The right hand stays on the gun.
- Hands and weapons cast no shadow, because there is no body to match.
- The grips are fixed poses that follow the weapon. Fingers do not react to walls, and the hands do not reach out to repair boards or pull the breaker.
