# Cathedral drill checks

## Local results

Apple M3, 16 GB unified memory, macOS 26.5.1, Xcode 26.6 (17F113), macOS SDK 26.5, Apple Clang 21.0.0. The panel reports 2880 × 1864 physical pixels. This machine is a development host. A reference desktop configuration has yet to be selected.

| Check | Evidence |
| --- | --- |
| Standalone C++20 | [All four suites](../Tests/run.sh) passed with warnings as errors, optimized with `NDEBUG`, and under AddressSanitizer and UndefinedBehaviorSanitizer. |
| [Encounter](../Tests/EncounterTests.cpp) | Opening pair, both later pairs, board order, attack cooldowns, reload interruption, stamina, cache double claims, drops, damage, death and clean restart passed. Repairs at 100 s and exactly at dawn count, and one due a microsecond after dawn does not. A last-tick obstruction preserves stock. |
| [Siege](../Tests/SiegeTests.cpp) | Six fixed seeds match the documented counts, thirds and entrance order. Every bell passes without changing health, boards, stock or survivors. Planks staged in wave one repair the side gate in wave two and are still there in wave five. Damage due at dawn lands first. Death, restart and starts at each wave pass. A scripted defender reaches dawn on every seed and a slow one falls. |
| [Layout](../Tests/LayoutTests.cpp) | Probes covered both directions on the two 240 cm switchbacks, capsule support and headroom, protected gallery, alternate aisles, cache access, aiming over the parapet and emergency light coverage. Static eye-height projections of the nave, stairs, gallery and aisle were inspected locally. |
| [Pursuit and timing](../Tests/DrillTests.cpp) | All 1,406 ordered waypoint pairs and 152 stepped walks passed using a conservative clearance model. The integrated rules exercise attack tells, breach, attack, retrieval, repair and reset. Repairs ending exactly on the second bell and one microsecond after it, then dawn itself, land without drift at seven simulated rates from 24 to 240 Hz. Every door and repair limit is checked one centimetre inside and outside. Synthetic intervals check percentile arithmetic only. |
| [Dawn contacts](../Tests/DrillTests.cpp) | With 10 HP, work starting 3 s before dawn and a continuous 500 ms tell due exactly at dawn, both 10 ms and 16.667 ms frames end in death with the plank retained. An impact one microsecond earlier is lethal. One microsecond later it falls after dawn, so the run is won and the repair stands. A simultaneous nonlethal hit also cancels work. A repair completed one microsecond before that hit stands. |
| Initial Mac build | `Scripts/ue-mac.sh build` stopped before compilation. Unreal Editor and UnrealBuildTool were unavailable, and `xcrun metal --version` reported a missing Metal Toolchain. Xcode 26.6 compatibility with this engine revision remains unverified. |
| Mac preflight recheck | `xcrun metal --version` reported Apple Metal 32023.883. A standalone macOS shader compiled and linked with `metal` and `metallib`. The build script still stopped before compilation because the engine was unavailable at that point. |
| UE 5.9 build | UE 5.9.0 is now installed and supported. The `ZombEditor` and `Zomb` Development targets compile without warnings, using build settings `V8` and the `Unreal5_9` include order. |
| [Engine automation](../Source/Zomb/Private/ZombAutomation.cpp) | `Scripts/ue-mac.sh test` passed `Zomb.Greybox.World` and `Zomb.Greybox.Play` at a 60 FPS cap. The play test sends key and mouse events and waits for real frames. The clock advanced and froze during pause, mouse up raised the view, a walker damaged the board from its slot, the pair breached, entered and hit the defender, two axe swings landed at least 175 ms after the click, and the defender walked to a plank and fitted a board at 18.6 s. |
| Test command | The play test failed on the earlier inverted mouse mapping, but the script still returned 0 because the Mac editor drops the requested exit code. The script now requires the engine's passing verdict line. With one assertion broken on purpose it returned 1. |
| Native session | A separate Metal session is recorded in [PR 10](https://github.com/JonathanZheng/Zomb/pull/10). It covered the route up A and down B, combat, death, restart, captures and one short timing sample. |
| Full drills | From before the later waves, when wave one was scored on its own at 115 s. Two full runs in one offscreen 2880 × 1864 editor-hosted session used simulated key presses and mouse movement only. In the first, the pair broke the outer board, the defender shot them, took a plank and held **E** for 3 s. The board was fitted at 11.53 s and the run ended as passed at 115.000 s with 100 health. The second ended as a held entrance at 115.000 s with both boards and 100 health. Both result screens were inspected. |
| Still pending | The reverse route, repeatable opposing traffic, physical mouse play, muted playtests and a profile on mains power. No runtime baseline has been accepted. |

## Play and collision

Run the [launch commands](../README.md#launch-on-mac) on a configured Mac. `Zomb.Greybox.World` requires the fresh game client and checks the player start, floor, static route sweeps, ten breach and rebuild cycles per entrance with walker capsule sweeps, the exterior pair, a pistol shot and reset. `Zomb.Greybox.Entrances` puts a walker at each entrance, checks an occupied side repair, waits for both walkers to reach the nave and refits the side gate. It moves the defender between test positions. `Zomb.Greybox.Play` plays the west breach through to the first repair with simulated input. It does not cover the stairs, the pistol against moving limbs, restarting mid-swing or focus loss. NullRHI cannot validate pixels.

`Zomb.Greybox.Gallery` sweeps 126 walking jumps at fixed 60 Hz. It covers both end walls, the pier shoulders, aisle parapet, organ and choir screen. The player stops on the first landing. A pair of walkers must breach the nearer entrance, reach the player and deal damage. The two 15 degree jumps toward the end walls from (40, 620) and (2360, 620) must land on the nave floor. Some steeper angles lead onto the rail or stairs, where the player must still be within reach.

The runtime uses a fixed interior graph for this generated level. Each entrance has two exterior queues that feed separate attack positions. A missing last board opens the infected collision channel and releases pursuers while the player barrier stays closed. The first replacement reverses that transition at a clear threshold. All three sizes use character movement. The route sweep uses the attacker’s radius. If a defender stands against a wall where the brute cannot fit, links to the defender use player clearance.

The siege sends wave one west and later waves to both entrances. Each spawn plan entry selects an entrance and enemy kind. Distance to the entrance determines queue order within each lane. Start at a later wave with `Scripts/ue-mac.sh play -ZombWave=2`.

![Both entrances breached in wave five, with the side gate behind the defender](siege/breach.png)

`Zomb.Greybox.Siege` plays from the first bell to dawn on seeds 1, 7 and 51 at fixed 60 Hz steps, with a scripted defender who aims perfectly and is moved between supplies and doors. A fourth run never fires and keeps away, so all 47 attackers live through each lull and are inside at dawn. The runs check arrivals, captions, cache planks across the second bell, dawn and restart. They do not measure difficulty.

`Zomb.Greybox.Shotgun` fires one blast at a walker 0.9, 2.5, 6, 12 and 18 m down the nave and bounds the damage at each range.

![Shotgun spread circle around a walker down the nave](siege/shotgun.png)

`Zomb.Greybox.Reset` presses T in a running siege, while paused, and after death. Nothing happens during play. While paused the first press asks and the second starts over. The siege runs above press T once at dawn. `Zomb.Greybox.World` checks the advice at the bottom of the HUD as the six planks run out.

![Bottom line of the HUD after the last plank is used](siege/noplanks.png)

![Pause panel after the first press of T](siege/giveup.png)

**Runners and brutes**

![Runner crouching, walker reaching and brute raising both arms in a staged pose check](enemies/tells.png)

Runners first come in wave two and brutes in wave four. Leave sound enabled to hear the gasp.

* The runner crouches and gasps for 0.6 s before charging straight ahead for up to 0.55 s. Step sideways during the crouch or interrupt it with a shot.
* The brute raises both arms for 0.9 s. Leave the 90 degree arc or move beyond 1.3 m before the slam. A nonlethal hit leaves the swing intact.

`Zomb.Greybox.Mixed` checks a mixed breach and player attacks. `Zomb.Greybox.Traffic` sends a runner and a walker past each other in both directions, then two brutes, on both stairs. The test checks separation throughout and gives each pair 25 s to reach the opposite floor.

1. Verify mouse look, 90° horizontal field of view, collision and player containment at both openings. Check that weapons hit the visible target and cannot shoot through an intervening board, wall or rail. Test an axe swing just inside and outside reach.
2. Follow the [drill route](../README.md#controls), then reverse it. Include opposing traffic, a retreat while the entrance is still defended, a pursuit to the other floor and a return to the dropped plank. Check each stair landing and traverse both ground lanes. Restart during a reload, while carrying and after death.
3. Check that the 90-second transition keeps attackers, damage and supplies. Time repaired and missed attempts across the full lull. Repeat in the emergency-light override. Keep the exact microsecond checks in the portable suite.
4. With five unfamiliar testers per lighting state, record breach discovery, escapes, wrong turns, blocked capsules, missed cues, death and repair time. Require four successes out of five in each state before replacing placeholders. A held entrance does not exercise the breach, so repeat that run instead of counting it. Close the [accessibility gaps](../README.md#accessibility-gaps) first. Keep a failed run, adjust one cause and rerun. Use anonymous run numbers.

## Native fidelity

Use a packaged Development build on the display's highest supported native mode. The defaults request high DPI, desktop fullscreen, FXAA and 100% primary and secondary percentages with dynamic resolution and temporal upsampling disabled. The app from `Scripts/ue-mac.sh package` starts at 50% primary, so launch it with `open ~/Applications/Zomb.app --args -dpcvars=r.ScreenPercentage=100` for native tests. There is no fixed pixel ceiling. Verify the actual display mode, effective settings and pre-reconstruction scene rectangle in a GPU frame capture. The HUD canvas and viewport alone cannot establish internal resolution.

| Measurement | Current status |
| --- | --- |
| Panel and game output | 2880 × 1864 panel reported. The game viewport matched it offscreen. In the default borderless window, with the desktop scaled to 1710 × 1107 points, it was 3420 × 2146. That is 37% more pixels than the panel has, and macOS then shrinks the picture. Unreal ignored a 2880 × 1864 request in that window and chose 1920 × 1200 in exclusive fullscreen. Set the macOS display scaling to its default before a native test and check the logged HUD canvas. |
| Scene render pixels | 2880 × 1864 before post processing in the editor-hosted game. The new packaged runs confirmed a 2880 × 1864 offscreen viewport and HUD canvas. The packaged scene rectangle still needs a frame capture. |
| Scaling | Primary 100%, secondary 1.0, dynamic resolution and temporal upsampling off in the same session. |
| Saved image pixels | 2880 × 1864 in the inspected game captures. |
| Other modes | 4K, 5K, 6K, 8K and higher modes untested. Include the exact panel mode where different. |

Use **K** for a normal viewport screenshot. The game logs the requested view, location, rotation, lights and HUD size locally. Inspect the resulting file and record its dimensions alongside the other three measurements. Avoid resized captures and oversampling. Compare both HUD sizes for readability, prompt clipping and reticle alignment. Keep screenshots, footage, logs and traces outside Git.

Record a continuous traversal from each floor and repeat at normal speed in both lighting states. Use these approximate eye positions in centimetres to find the views. Save the actual logged transforms for subsequent runs.

| View | X, Y, Z | Yaw, pitch | Inspect |
| --- | --- | --- | --- |
| West opening | 225, 0, 160 | 180°, 0° | Both boards, approach and raised hands |
| Nave toward the east | 275, 0, 160 | 0°, 8° | Metre marks, distant entrance and stair B |
| A stair ascent | 138, 380, 160 | 180°, 15° | Nosing contrast and the turn |
| Loft toward choir | 196, 670, 660 | −10°, 0° | Continuous retreat and moving silhouettes |
| Gallery firing line | 900, 538, 660 | −90°, −43° | Reticle, muzzle clearance and the nave below |
| Return aisle | 2160, 740, 160 | 180°, 0° | Sight of supplies and re-entry at west |

## Performance runs

Use separate runs without screenshot capture. Select and record CPU, GPU, memory, OS and driver, engine revision, build, preset, display and internal dimensions. Warm the packaged Development build and repeat the same wave-one route three times, including the breach, pursuit, gallery pan and repair. Record exposure to active walkers. Keep scaled experiments in separate rows with all quality changes.

`-ZombProfile` records wall-clock game tick intervals, excluding pauses, with nearest-rank p50, p95 and p99, the largest process memory sample taken roughly once a second, and peak active walker count. The summary appears in the game log at death or at dawn. `Scripts/ue-mac.sh profile` is an editor-hosted diagnostic. Confirm presented frame times and memory peaks independently in the packaged build using [Unreal Insights](https://dev.epicgames.com/documentation/unreal-engine/unreal-insights-reference-in-unreal-engine-5) and a GPU profile.

`Scripts/ue-mac.sh profile` warns when macOS Low Power Mode is on. The early sessions used battery power. The [cathedral lamp comparison](#cathedral-lamp-cost) used mains power.

### Default window

`Scripts/ue-mac.sh play` on an Apple M3 with 16 GB, on battery with Low Power Mode off, in the default 3420 × 2146 borderless window. No frame cap was set. A temporary test, not kept in the branch, timed game frames with sound on. Each scale had one run: 6 s on the start screen after 8 s of warm-up, then the first 40 s of wave five with the view turning and up to 8 attackers alive.

| Scale | Part | Average FPS | p50 | p95 | p99 |
| --- | --- | ---: | ---: | ---: | ---: |
| 50%, the `play` default | Start screen | 57.6 | 17.3 ms | 19.2 ms | 19.7 ms |
| 50%, the `play` default | Wave five | 59.8 | 16.7 ms | 17.8 ms | 18.5 ms |
| 100%, `ZOMB_SCALE=100` | Start screen | 19.2 | 52.2 ms | 53.5 ms | 53.8 ms |
| 100%, `ZOMB_SCALE=100` | Wave five | 22.3 | 43.8 ms | 52.8 ms | 62.1 ms |

These are editor-hosted runs. Mains power, a long warm session and a full crowd of 47 at 50% were not measured. `play` and the [packaged app](#packaged-app) use 50%. `profile` stays at 100%.

### Packaged app

`Zomb.app` from `Scripts/ue-mac.sh package`, a Development build at the default 50% scale, on an Apple M3 with 16 GB. It ran on screen in the default 3420 × 2146 borderless window with sound on, on battery with Low Power Mode off. No frame cap was set.

A script played this run. It pressed Enter, then aimed, fired and moved for the defender in real time, and turned the view between shots. It held wave one and its lull, 115 s in total, from seed 51. All six attackers arrived and the defender finished with 100 health.

| Frames | Average FPS | p50 | p95 | p99 | Largest memory | Most attackers alive |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 6808 | 59.2 | 16.7 ms | 18.3 ms | 19.2 ms | 3250 MiB | 2 |

These are intervals between game ticks from one run. The memory figure is the process footprint that macOS reports. Later waves, mains power, a long session and presented frame times were not measured in the app.

The container holds every file from the pistol, axe, sound, oak, stone and light folders. The same run found all 19 sounds loaded, with sounds playing. The images show the start screen, the pistol and the axe from that run. The pause screen and the question before quitting come from a later `Zomb.Packaged.Quit` run.

![Four views from the packaged app](packaged/app.png)

![The question before quitting a siege](packaged/quit.png)

To repeat the run, quit Zomb and enter this in Terminal. The result is the `Zomb packaged wave` line in the [app log](../README.md#play-the-app-on-mac). `Zomb.Packaged.Quit` starts a siege, pauses and resumes with Escape, then quits with Q and Enter.

```sh
open ~/Applications/Zomb.app --args -ZombSeed=51 "-ExecCmds=Automation RunTests Zomb.Packaged.Wave; Quit"
```

### The first 6.5 FPS sample

The first sessions were GPU limited. An Insights trace showed a median render thread wait of 97 ms per frame for the GPU against about 4 ms of game thread work. On battery with Low Power Mode enabled the median clock was 351 MHz across 622 samples above 55% GPU activity. The top state is 1338 MHz. No swap-outs or thermal warnings were recorded. Low Power Mode and competing GPU work are likely contributors. These sessions alone cannot separate their effects.

Each row is a mean over the same camera path through the nave, aisle and gallery at 100% screen percentage unless noted. Repeated baselines in one session differed by about 8% either way, so smaller differences are not evidence.

| Case, in Low Power Mode | GPU time |
| --- | --- |
| Editor-hosted, 2880 × 1864, three runs | 99, 98 and 99 ms, about 10 FPS |
| Editor-hosted (`-game`), 2880 × 1864, additional passes with competing GPU work | 179, 132 and 94 ms |
| Default window, 3420 × 2146, three runs | 156, 191 and 170 ms, 5 to 6.5 FPS |
| 75% screen percentage | 57 ms |
| 50% screen percentage | 27 ms |
| All 21 lamps off, 2880 × 1620 | 31 ms, against 86 and 102 ms with them on |
| Lamp radius halved, 2880 × 1620 | 56 ms |
| HUD, FXAA, post processing, Nanite or translucency volume off | Within the noise |

Removing all 21 lamps saved the most GPU time among the tested scene changes. That pass left them unchanged because turning them down changed the look. Ambient occlusion supplies the contact shading that unshadowed lamps lack. Turning it off changed 62% to 73% of the pixels in four matched views, so it also stays.

All these logs identify `UnrealEditor` with `-game`, including the additional passes previously labelled packaged. They cannot establish editor overhead or predict performance on mains.

### Battery comparison

Low Power Mode was likely a major contributor. With it off, the same full-resolution editor path ran about 2.6 times as fast. Median active GPU clocks in those passes were 345 to 349 MHz with the mode on and 1283 to 1338 MHz with it off. The 6.5 FPS sample also involved a larger window and competing GPU work. Thermal pressure and other GPU use varied, and the original offscreen sessions lack per-process GPU samples. An owner-controlled on/off/on repeat with comparable load and cooling would help isolate the effect.

Both sets used UE 5.9.0 Development (CL 61469031), Metal driver 351.2 and the same game code. The retest relinked the editor with the saved temporary benchmark driver. The main plan warmed for 15 s then measured three 12 s camera passes per launch. The scale and lighting plans used 6 s passes and the window used three 7 s passes. The lighting plan reproduced the original 2880 × 1620 viewport. All other offscreen tests used 2880 × 1864. FPS uses recorded frame counts divided by elapsed frame time. GPU means above weight half-second path bins equally.

For the new packaged passes, the live process ended in `Zomb.app/Contents/MacOS/Zomb`. The log showed `ExecutableName: Zomb`, `Build Configuration: Development`, `-installed` and a mounted `Zomb-Mac.pak`. There is no packaged Low Power Mode baseline.

| Battery test | Editor, mode on (FPS) | Editor, mode off (FPS) | Packaged, mode off (FPS) |
| --- | --- | --- | --- |
| 2880 × 1864, median (range) | 9.95 (9.90 to 10.02) | 26.08 (24.63 to 28.74) | 24.71 (18.97 to 28.76) |
| 75% screen percentage | 16.77 | 43.04 | 47.17 |
| 50% screen percentage | 35.54 | 77.21 | 96.22 |
| 2880 × 1620, lamps on before / after changes | 11.75 / 10.19 | 32.29 / 29.48 | 31.48 / 30.28 |
| Same viewport, all 21 lamps off | 30.92 | 81.02 | 70.39 |
| Default window, 3420 × 2146 | 5.05 to 6.48 | 19.99 to 20.45 | Untested |

The main test had one launch with the mode on and three per build with it off. Across nine passes per build with the mode off, editor GPU means ranged from 35.2 to 41.0 ms and packaged means from 35.1 to 53.3 ms. Frame p95 ranged from 41.49 to 56.73 ms and 41.39 to 90.13 ms respectively. The largest pass-end process memory samples in the main test were 3658 MiB and 2332 MiB. The last packaged launch fell from 26.56 to 18.97 FPS as the sampled clock fell from 873 to 579 MHz.

The single editor window retest had GPU means of 50.4, 50.7 and 49.6 ms. Other processes used a median 23%, 66% and 54% of GPU time in the three original window passes and 24%, 10% and 5% in the retest. This difference makes the window a weaker test of the power setting alone.

### Screen percentage for 60 FPS

At 2880 × 1864 output, **55%** was the highest tested packaged scale that averaged at least 60 FPS in both short sweeps. **50%** was the highest that also met the 16.67 ms p95 target in both. The separate 50% packaged pass above measured 12.73 ms p95. The editor at 50% measured 19.31 ms p95. These are offscreen camera passes, so sustained combat and presentation remain unverified.

| Packaged scale | FPS, first / second | Frame p95 in ms, first / second |
| --- | --- | --- |
| 65% | 59.04 / 46.30 | 20.66 / 25.72 |
| 60% | 68.07 / 51.75 | 18.26 / 28.45 |
| 55% | 78.83 / 64.33 | 15.19 / 18.96 |
| 50% | 89.57 / 83.03 | 14.57 / 14.49 |

Two additional packaged sweeps from 65% toward 35% reset to 100% between steps. Both crashed in `FSceneCullingBuilder::ProcessPostSceneUpdate` before saving frames. The second log reported the `UploadDataProxy == nullptr` assertion. Their partial timings are excluded. Both shorter sweeps above stepped down directly. The cause was later traced to an [engine race](technical.md#scene-culling-crash-in-ue-590) that needs no scale change.

### Battery run conditions

`pmset` reported battery power and `lowpowermode 0` for every retest. Charge and system thermal pressure are observed ranges. The clock and GPU time percentages are independent medians over the five one-second sample slots before each pass ended, pooled per launch. The shares come from process GPU counters and need not total 100%. The editor scale launch recorded swap-outs during the HUD test. The old sessions recorded the power source without charge percentages.

| Launch | Charge (%) | Pressure level | GPU MHz | Game or editor (%) | Other (%) |
| --- | --- | --- | --- | --- | --- |
| Editor main 1 | 77 to 78 | 0 | 1338 | 63.0 | 36.7 |
| Editor main 2 | 76 to 77 | 0 to 2 | 1337 | 51.8 | 48.5 |
| Editor scale | 76 | 2 | 917 | 94.8 | 3.3 |
| Editor lamps | 75 to 76 | 1 to 2 | 1282 | 92.6 | 7.4 |
| Packaged main 1 | 74 to 75 | 2 | 1082 | 83.2 | 11.1 |
| Packaged scale | 73 to 74 | 1 to 2 | 1110 | 93.7 | 6.8 |
| Packaged lamps | 73 | 2 | 951 | 92.9 | 6.6 |
| Packaged incomplete sweep 1 | 72 to 73 | 2 | 937 | 94.2 | 0.3 |
| Packaged main 2 | 71 to 72 | 1 to 2 | 1316 | 93.4 | 7.6 |
| Packaged incomplete sweep 2 | 71 | 2 | 919 | 94.1 | 5.6 |
| Packaged short sweep 1 | 70 to 71 | 1 to 2 | 1109 | 91.3 | 8.6 |
| Editor main 3 | 70 | 1 to 2 | 1338 | 93.9 | 6.3 |
| Packaged main 3 | 69 to 70 | 2 | 630 | 98.5 | 0.0 |
| Packaged short sweep 2 | 69 | 1 to 2 | 636 | 91.4 | 8.2 |
| Editor window | 68 to 69 | 0 | 1338 | 92.7 | 9.2 |

The provisional goal is p95 at or below 16.67 ms on every pass. Investigate game-thread work above 8 ms and GPU work above 15 ms separately. Full-siege acceptance still requires the [later waves and worst-case repeats](technical.md#performance-contract).

### Cathedral lamp cost

These lamp settings came before the [current lighting](technical.md#lighting-approach). The numbers stay as a record of what lamps cost.

The Mac switched to AC before the lamp tests. All timed lamp launches used AC with Low Power Mode off, an Apple M3 with 16 GB, UE 5.9.0 Development (CL 61469031) and the mounted Mac pak. Output was 2880 × 1864 offscreen with the project at 100% screen percentage unless stated. Compare within this session. The earlier battery result used different power and cooling conditions.

The scene contains ten warm work lamps and eleven cool emergency lamps, including the two outside the doors. All are movable point lights with shadows off. In one diagnostic launch, an 8 s warm-up preceded five 6 s passes of the same route with 1.5 s to settle before each. GPU times weight half-second path bins equally.

| Lamps | Mean GPU ms | FPS | Frame p95 ms |
| --- | ---: | ---: | ---: |
| Both groups | 40.4 | 24.91 | 49.05 |
| Work only | 32.2 | 30.94 | 39.44 |
| All off | 15.3 | 64.33 | 17.77 |
| Emergency only | 24.0 | 41.63 | 29.63 |
| Both again | 40.4 | 25.06 | 50.87 |

The work group added 16.9 ms over the unlit floor and the emergency group added 8.7 ms in isolation. Even with both disabled the slowest 5% of frames missed the 60 FPS budget.

A uniform 700 cm radius for work lights left the upper vault black. A 420 cm powered range for interior emergency lanterns left a dark band across the gallery. The selected settings keep all 21 sources, their colours, positions and shadow flags. Four pendants reach 870 cm, the other six warm lamps reach 760 cm and seven interior lanterns reach 510 cm while powered. Both stair lanterns and both exterior lights retain their full 760 cm. On power failure all eleven cool lamps have the original 760 cm radius, exponent 2 and intensity 1.35.

The temporary driver set the original and proposed component values in the same packaged executable. Each fresh launch warmed for 5 s then followed the west door, nave, aisle and gallery path twice, with 1.5 s settling and 9 s measured per pass. A uses the original 980 cm work lights and 760 cm emergency lights, both with exponent 2. B uses the revised settings. The order was AB, BA, AB with at least 25 s cooling between launches. The drill stayed in preparation with work lights on. FPS is frame count divided by elapsed frame time. Percentiles use nearest rank.

| Launch | FPS A / B | Mean frame ms A / B | Frame p50 ms A / B | Frame p95 ms A / B |
| --- | --- | --- | --- | --- |
| 1 | 28.11 / 33.00 | 35.57 / 30.30 | 37.32 / 30.74 | 42.30 / 33.83 |
| 2 | 28.78 / 33.02 | 34.74 / 30.29 | 36.71 / 30.56 | 40.62 / 34.22 |
| 3 | 28.75 / 33.27 | 34.79 / 30.06 | 36.37 / 30.27 | 41.00 / 33.88 |
| Median | 28.75 / 33.02 | 34.79 / 30.29 | 36.71 / 30.56 | 41.00 / 33.88 |

The three paired gains were 17.4%, 14.7% and 15.7%. Median FPS rose 14.9% (28.11 to 28.78 before, 33.00 to 33.27 after). Across all frames p95 fell from 41.30 to 33.93 ms. Charge was 95% to 96%, thermal pressure was 0 to 1 and the median GPU clock was 1338 MHz for every pass. These short runs exclude combat, display presentation and future wet materials.

With the same output size, **60%** screen percentage reached 83.06 FPS and 14.23 ms frame p95 with B. A separate **55%** baseline check reached 76.31 FPS and 16.41 ms p95. Each used one fresh launch, a single scale change, 4 s warm-up and an 8 s measured pass after settling. Both cleared 60 FPS. Higher scales may also pass. The project still defaults to 100%.

Three exploratory launches with other lamp settings hit the [scene culling assertion](https://github.com/JonathanZheng/Zomb/issues/29) at fixed 100% scale. One further launch exited abnormally after changing to 60%. Their incomplete timings are excluded. The cause was later traced to an [engine race](technical.md#scene-culling-crash-in-ue-590) that needs no scale change.

At full power, 101 pairs of attenuation spheres intersected, down from 136. Work/work, work/emergency and emergency/emergency counts changed from 37/72/27 to 32/54/15. On a 25 cm grid at Z = 160 cm across X = 0 to 2400 and Y = -450 to 950, mean coverage fell from 6.09 lamps to 3.81 and the peak from ten to seven. These are geometric counts without occlusion.

All 16 pairs of full-resolution captures were inspected, with three stationary walkers and the preparation HUD. The west gallery rail and the backs of the hanging fixtures are darker. The nave floor shows more distinct pools. Warm light still picks out the breaker and boards, both stair landings remain visible, and the nave silhouette stands out in the outage. The unpowered breaker face and aisle walker remain dim. Mean absolute luma change was under one level out of 255 in each outage pair.

| Camera | Eye in cm | Yaw, pitch in degrees |
| --- | --- | --- |
| West doors | 225, 0, 160 | 180, 0 |
| Nave | 273.75, 0, 163 | 0, 0 |
| Aisle toward breaker | 345, 730, 160 | 0, 0 |
| Breaker | 2040, 740, 160 | 0, 0 |
| Gallery across nave | 1797.6, 660, 663 | 215, -15 |
| Stair A / B | 138 / 2262, 380, 160 | 180 / 0, 15 |
| Repair | 128, -30, 160 | 180, -10 |

## Mini map

[Mini map tests](../Tests/MiniMapTests.cpp) check the plan cut from the cathedral blocks: both entrances are open on the ground and walled above, no route node sits inside a mapped wall, each tower has a flight from each floor, the map marks fit the panel and the panel stays clear of the centred captions at the large HUD size. Attackers are not part of the plan.

Frame time on an Apple M3 with 16 GB, on mains with Low Power Mode off, in an editor-hosted game rendered offscreen at 2880 x 1864 with 50% scale and no frame cap. A temporary command in one build turned the map off (the layout before this change) or on. Each run restarted wave five with seed 51, turned the view at the same rate and timed 7 s of live play after 2 s. The order was on, off, off, on, off, on, on, off.

| Map | Mean frame ms, four runs | Frame p50 ms | Frame p95 ms |
| --- | --- | --- | --- |
| Off | 33.77, 33.17, 31.59, 29.29 | 32.65, 33.14, 31.47, 29.33 | 39.84, 37.48, 35.74, 32.85 |
| On | 33.89, 33.12, 31.13, 31.22 | 33.76, 32.92, 30.98, 30.72 | 39.27, 37.74, 34.91, 41.30 |

The means of the four runs were 31.96 ms off and 32.34 ms on. That 0.39 ms gap is smaller than the spread between runs of the same kind (4.5 ms). Drawing the map took 0.13 ms of game thread time per frame. Offscreen rates are not comparable with the windowed `play` numbers above.

Screenshots at 1440 x 900, default HUD then large:

![Both entrances under attack](minimap/attacked.jpg)
![Both entrances breached](minimap/breached.jpg)
![The gallery plan](minimap/gallery.jpg)
![Large HUD, paused beside the breaker](minimap/large-paused.jpg)

The trap caption sits under the entrance panels. This capture forces the caption on to show where it lands:

![Trap caption under the panels at the large HUD](minimap/trap-caption.jpg)
