# Zomb

A first-person Unreal Engine 5.9 C++ greybox. Survive five waves in a two-storey cathedral until **dawn**, 550 seconds after the first bell. Hold the west doors and the side gate, and replace their boards when they break. The [playtest record](docs/greybox-tests.md) separates tested C++ rules and automated engine checks from the pending playtests.

## Play the app on Mac

Build the app once with the tools listed under [Launch on Mac](#launch-on-mac):

```sh
Scripts/ue-mac.sh package
```

This puts `Zomb.app` in the `Applications` folder inside your home folder, replacing any older copy. Keep at least 10 GB of disk space free. It deletes its cooked and staged files when it finishes. Quit the game and the Unreal editor first.

To play, open that folder in Finder and double-click **Zomb**. It needs neither Terminal nor Unreal. The game opens in the cathedral with the controls on screen. Press Enter to ring the first bell. To quit, press Escape on that screen. During a siege, Escape pauses and resumes. To quit from the pause screen, press Q, then Enter to confirm.

The app is a Development build signed only for the Mac that made it, so macOS may block it on another Mac. Its logs are in `~/Library/Containers/com.YourCompany.Zomb/Data/Library/Logs/Zomb`.

## Launch on Mac

Use a UE 5.9 installation with engine content, a matching full Xcode installation, the macOS SDK and a working Metal compiler. Check [Epic's Mac requirements](https://dev.epicgames.com/documentation/en-us/unreal-engine/macos-development-requirements-for-unreal-engine) for the release. Set `UE_ROOT` in your shell to the installation directory containing `Engine`. The script only checks existing tools and runs the selected command.

```sh
Scripts/ue-mac.sh check
Scripts/ue-mac.sh build
Scripts/ue-mac.sh test
Scripts/ue-mac.sh play
```

`play` opens the whole siege. Press Enter to ring the first bell. For testing, add `-ZombWave=4` to begin at any wave from 1 to 5 with fresh supplies and unbroken boards. Each siege logs its seed. Add `-ZombSeed=51` to repeat one. To quit, use Escape as above.

The game renders the scene at 50% scale so it runs smoothly on an Apple M3, about 58 to 60 FPS in the default window against 19 to 22 at full scale. The HUD stays at full resolution. Set `ZOMB_SCALE` to change it, for example `ZOMB_SCALE=100 Scripts/ue-mac.sh play` for full detail. The app also uses 50%, and `profile` uses 100%. The [measurements](docs/greybox-tests.md#default-window) list the conditions.

`build` requests the Development targets `ZombEditor` and `Zomb`. `test` starts the game with NullRHI, checks both entrances, plays the opening breach and a vestry supply run with simulated input, runs all five waves to dawn, checks when T may restart, and exits with an error if any check fails or the run does not finish. For interactive Play in Editor, use `Scripts/ue-mac.sh editor`, then press Play at the default player start. The engine's empty Entry map is expected before play. The game mode builds both floors together at startup using engine primitives, then places the player facing west. No project map, starter pack, audio or external assets are required.

## Controls

| Input | Action |
| --- | --- |
| Enter | Begin the siege |
| WASD, mouse, left Shift | Walk, look, sprint |
| Space | Jump. Clear the gallery rail to drop into the nave without fall damage. |
| Hold right click | Aim down pistol or shotgun sights. Look and move more slowly, with tighter shots. |
| Left click, 1, 2, 3, R | Attack, select pistol, axe or shotgun, reload |
| E | Take the shotgun, open the nearest cache or take one plank |
| Hold E at a clear opening | Fit a board in three uninterrupted seconds |
| Hold F below stair B | Reset the breaker in three uninterrupted seconds |
| Z, X on a marked stair landing | Spend one kit on a wire snare or arc plate |
| Q | Leave the carried plank at your feet |
| P | Pause or resume |
| Escape | Pause or resume. On the start and end screens, quit |
| Q while paused, then Enter | Quit and lose the siege |
| T | Start over at once after death or dawn. During a siege, pause with P and press T twice |
| L, H, K | Toggle diagnostic work lights, change HUD size, request a viewport capture |

Each wave is a 90-second assault and a 25-second lull. Attackers arrive in three groups, 30 seconds apart. Survivors stay through the lull, and so do your boards, supplies and wounds. From wave two they also use the side gate. A bell tolls over each entrance about to be attacked and a caption names it. The panels under the mini map track both entrances and which way they lie from your view.

The mini map in the top left corner shows the floor you are on, with you as the arrow. East, toward the side gate, is always to the right. Each entrance has a bar for its outer and inner board that shortens with damage, an amber frame while attacked and a red cross once breached. A and B are the stairs. The green squares are the vestry and breaker caches, hollow once opened, and the bolt is the breaker. They fade on the gallery, since they are downstairs. Enemies are left off on purpose, so you still have to find attacks by sound. The end screen hides the map.

The bells for waves three and five cut the work lights and disable arc plates. Follow the lanterns and glowing stair edges to the breaker above the east cache. Releasing F, stepping away or taking damage cancels the reset. The diagnostic L key cannot restore a tripped breaker.

Two kits last the entire siege. Stand inside the amber corners halfway up either stair to set one trap there. A snare stops the infected on the landing for four seconds, even in the dark. A live plate hits each infected on it for 100 damage. A dark plate keeps its charge and checks for occupants when power returns. Both traps fire once and spare the player.

To practise the repair route, let the first pair break in. Shoot one, retreat up the **A** stair beside the doors, cross the organ loft and gallery, then descend **B** toward the breaker. Open the cache, pick up one of the two staged planks and return through the south aisle.

Aiming takes priority over sprinting. Hold right click through a jump, reload or weapon change to raise the sights again when grounded with a ready firearm. The axe and a carried plank keep the sights down. Pausing clears aim. Press right click again to resume aiming.

The shotgun hangs over the vestry cache. Press E once to take it and again to open the cache. Each cache opens once and holds 12 rounds, four shells, two planks and a dressing that restores 30 health. A click stops a shell reload and fires.

Drop the plank to use the axe, the shotgun or sprint. Recover it and hold E at either entrance once its threshold is clear. Release, damage, obstruction or leaving range cancels work and preserves the plank. At dawn you win with any health left, even with both entrances open.

## Run without the engine

The geometry, routes, combat, inventory and repair rules use standard C++20. Run these from the project root with a Clang-compatible compiler. Override `CXX` as needed. The tests build in a temporary directory and also run with assertions disabled.

```sh
Tests/run.sh
Tests/run.sh -O2 -DNDEBUG
Tests/run.sh -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer
```

The [game](docs/game.md), [technical](docs/technical.md) and [art](docs/art.md) plans describe the larger siege. The axe rack is a landmark. The traps use placeholder shapes and drill sounds.

## Credits

All three are licensed under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). The start and pause screens credit them too.

- Shotgun adapted from [Remington 870 Wingmaster (1978) DeLuxe](https://sketchfab.com/3d-models/remington-870-wingmaster-1978-deluxe-2ed20e236b9742dab476216f6d98b6a3) by [deadcomrade](https://sketchfab.com/deadcomrade)
- Shells adapted from [Ithaca Model 37 Riot Shotgun](https://sketchfab.com/3d-models/ithaca-model-37-riot-shotgun-8caca0af16a74184bb63758f7b58c22a) by [8sianDude](https://sketchfab.com/haoliu95)
- Hands adapted from [Arm](https://sketchfab.com/3d-models/arm-76c7f128c3fd427ca939c3050ae95e26) by [Just8](https://sketchfab.com/Just8)

The gun and shells were split into moving parts, reduced and cleared of makers' marks, and the gun's steel was darkened. The arm was reduced, rigged, relit, mirrored for a second hand and dressed in a sleeve. The [shotgun notes](Art/Shotgun/README.md) and [hand notes](Art/Hands/README.md) list every change.

## Accessibility gaps

These options from the [game plan](docs/game.md#playtest-gates) are missing. Add them before testing with unfamiliar players.

- Repair and sprint must be held. There is no toggle.
- Keys and mouse buttons cannot be remapped. Mouse sensitivity and vertical inversion have no setting.
- Horizontal field of view is 90 degrees at the hip and 65 degrees while aiming. Aim is hold only.
- Taking damage only lowers the health number and shows a thin bar at the top right. Nothing indicates its direction.
- Bell and breach cues have captions. Enemy, weapon and pickup sounds have no captions.
