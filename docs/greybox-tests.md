# Cathedral drill checks

## Local results

Apple M3, 16 GB unified memory, macOS 26.5.1, Xcode 26.6 (17F113), macOS SDK 26.5, Apple Clang 21.0.0. The panel reports 2880 × 1864 physical pixels. This machine is a development host. A reference desktop configuration has yet to be selected.

| Check | Evidence |
| --- | --- |
| Standalone C++20 | [All three suites](../Tests/run.sh) passed with warnings as errors, optimized with `NDEBUG`, and under AddressSanitizer and UndefinedBehaviorSanitizer. |
| [Encounter](../Tests/EncounterTests.cpp) | Opening pair, both later pairs, board order, attack cooldowns, reload interruption, stamina, cache double claims, drops, damage, death and clean restart passed. A repair at 100 s and one completed exactly at 115 s pass. Starting at 112.000001 s with both boards down fails. With no repair, a run that keeps any board standing ends as a held entrance, covering untouched, damaged and lost outer boards. A last-tick obstruction preserves stock. |
| [Layout](../Tests/LayoutTests.cpp) | Probes covered both directions on the two 240 cm switchbacks, capsule support and headroom, protected gallery, alternate aisles, cache access, aiming over the parapet and emergency light coverage. Static eye-height projections of the nave, stairs, gallery and aisle were inspected locally. |
| [Pursuit and timing](../Tests/DrillTests.cpp) | All 1,406 ordered waypoint pairs and 152 stepped walks passed using a conservative clearance model. The integrated rules exercise attack tells, breach, attack, retrieval, repair and reset. Exact and one-microsecond late starts passed at seven simulated rates from 24 to 240 Hz. Every door and repair limit is checked one centimetre inside and outside. Synthetic intervals check percentile arithmetic only. |
| [Cutoff contacts](../Tests/DrillTests.cpp) | With 10 HP, work starting at 112 s and a continuous 500 ms tell starting at 114.5 s, both 10 ms and 16.667 ms frames now end in death at 115 s with the plank retained. An impact one microsecond earlier is lethal. One microsecond later it falls outside the drill, so the repair passes. A simultaneous nonlethal hit also cancels work. A repair completed one microsecond before that hit stands. The last board or last health lost at 115 s also resolves before a held entrance is scored. |
| Initial Mac build | `Scripts/ue-mac.sh build` stopped before compilation. Unreal Editor and UnrealBuildTool were unavailable, and `xcrun metal --version` reported a missing Metal Toolchain. Xcode 26.6 compatibility with this engine revision remains unverified. |
| Mac preflight recheck | `xcrun metal --version` reported Apple Metal 32023.883. A standalone macOS shader compiled and linked with `metal` and `metallib`. The build script still stopped before compilation because the engine was unavailable at that point. |
| UE 5.9 build | UE 5.9.0 is now installed and supported. The `ZombEditor` and `Zomb` Development targets compile without warnings, using build settings `V8` and the `Unreal5_9` include order. |
| [Engine automation](../Source/Zomb/Private/ZombAutomation.cpp) | `Scripts/ue-mac.sh test` passed `Zomb.Greybox.World` and `Zomb.Greybox.Play` at a 60 FPS cap. The play test sends key and mouse events and waits for real frames. The clock advanced and froze during pause, mouse up raised the view, a walker damaged the board from its slot, the pair breached, entered and hit the defender, two axe swings landed at least 175 ms after the click, and the defender walked to a plank and fitted a board at 18.6 s. |
| Test command | The play test failed on the earlier inverted mouse mapping, but the script still returned 0 because the Mac editor drops the requested exit code. The script now requires the engine's passing verdict line. With one assertion broken on purpose it returned 1. |
| Native session | A separate Metal session is recorded in [PR 10](https://github.com/JonathanZheng/Zomb/pull/10). It covered the route up A and down B, combat, death, restart, captures and one short timing sample. |
| Full drills | Two full 115 s runs in one offscreen 2880 × 1864 editor-hosted session used simulated key presses and mouse movement only. In the first, the pair broke the outer board, the defender shot them, took a plank and held **E** for 3 s. The board was fitted at 11.53 s and the run ended as passed at 115.000 s with 100 health. The second ended as a held entrance at 115.000 s with both boards and 100 health. Both result screens were inspected. |
| Still pending | The reverse route, repeatable opposing traffic, physical mouse play, muted playtests and a profile on mains power. No runtime baseline has been accepted. |

## Play and collision

Run the [launch commands](../README.md#launch-on-mac) on a configured Mac. `Zomb.Greybox.World` requires the fresh game client and checks the player start, floor, static route sweeps, ten west opening and closing cycles, the exterior pair, a pistol shot and reset. `Zomb.Greybox.Play` then plays the breach through to the first repair. It does not cover the stairs, the pistol against moving limbs, restarting mid-swing or focus loss. NullRHI cannot validate pixels.

The runtime uses a fixed interior graph for this generated level. Two exterior queues feed separate attack positions. A missing last board opens the infected collision channel and releases pursuers while the player barrier stays closed. The first replacement reverses that transition at a clear threshold. Interior walkers use character movement and recheck static clearance to the moving endpoints. A baked navigation mesh and larger enemy classes remain work for a later traversal gate.

1. Verify mouse look, 90° horizontal field of view, collision and player containment at both openings. Check that weapons hit the visible target and cannot shoot through an intervening board, wall or rail. Test an axe swing just inside and outside reach.
2. Follow the [drill route](../README.md#controls), then reverse it. Include opposing traffic, a retreat while the entrance is still defended, a pursuit to the other floor and a return to the dropped plank. Check each stair landing and traverse both ground lanes. Restart during a reload, while carrying and after death.
3. Check that the 90-second transition keeps attackers, damage and supplies. Time repaired and missed attempts across the full lull. Repeat in the emergency-light override. Keep the exact microsecond checks in the portable suite.
4. With five unfamiliar testers per lighting state, record breach discovery, escapes, wrong turns, blocked capsules, missed cues, death and repair time. Require four successes out of five in each state before replacing placeholders. A held entrance does not exercise the breach, so repeat that run instead of counting it. Close the [accessibility gaps](../README.md#accessibility-gaps) first. Keep a failed run, adjust one cause and rerun. Use anonymous run numbers.

## Native fidelity

Use a packaged Development build on the display's highest supported native mode. The defaults request high DPI, desktop fullscreen, FXAA and 100% primary and secondary percentages with dynamic resolution and temporal upsampling disabled. There is no fixed pixel ceiling. Verify the actual display mode, effective settings and pre-reconstruction scene rectangle in a GPU frame capture. The HUD canvas and viewport alone cannot establish internal resolution.

| Measurement | Current status |
| --- | --- |
| Panel and game output | 2880 × 1864 panel reported. The game viewport matched it offscreen. In the default borderless window, with the desktop scaled to 1710 × 1107 points, it was 3420 × 2146. That is 37% more pixels than the panel has, and macOS then shrinks the picture. Unreal ignored a 2880 × 1864 request in that window and chose 1920 × 1200 in exclusive fullscreen. Set the macOS display scaling to its default before a native test and check the logged HUD canvas. |
| Scene render pixels | 2880 × 1864 before post processing in the editor-hosted game. The packaged build reported the same viewport. Its scene rectangle still needs a frame capture. |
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

`-ZombProfile` records wall-clock game tick intervals, excluding pauses, with nearest-rank p50, p95 and p99, the largest process memory sample taken roughly once a second, and peak active walker count. The summary appears in the game log at death or at the cutoff. `Scripts/ue-mac.sh profile` is an editor-hosted diagnostic. Confirm presented frame times and memory peaks independently in the packaged build using [Unreal Insights](https://dev.epicgames.com/documentation/unreal-engine/unreal-insights-reference-in-unreal-engine-5) and a GPU profile.

`Scripts/ue-mac.sh profile` warns when macOS Low Power Mode is on. Every timing below was taken in that mode, so none of them shows what the Mac can do on mains power.

### Why the first sample ran at 6.5 FPS

The game is limited by the GPU, and Low Power Mode held the GPU at a median of 351 MHz over 622 busy seconds. Its top state is 1338 MHz. This Mac turns the mode on for battery power only. A comparison on mains power is still needed to confirm the size of the effect. Other apps drawing at the same time took the rate from about 10 FPS down to between 5 and 7. There was no swapping or thermal warning. An Insights trace showed the render thread waiting a median of 97 ms per frame for the GPU, against about 4 ms of game thread work.

Each row is a mean over the same camera path through the nave, aisle and gallery at 100% screen percentage unless noted. Repeated baselines in one session differed by about 8% either way, so smaller differences are not evidence.

| Case, in Low Power Mode | GPU time |
| --- | --- |
| Editor-hosted, 2880 × 1864, three runs | 99, 98 and 99 ms, about 10 FPS |
| Packaged Development, 2880 × 1864, quietest of three runs | 94 ms |
| Default window, 3420 × 2146, three runs | 156, 191 and 170 ms, 5 to 6.5 FPS |
| 75% screen percentage | 57 ms |
| 50% screen percentage | 27 ms |
| All 21 lamps off, 2880 × 1620 | 31 ms, against 86 and 102 ms with them on |
| Lamp radius halved, 2880 × 1620 | 56 ms |
| HUD, FXAA, post processing, Nanite or translucency volume off | Within the noise |

The lamps are the largest cost in the scene. Each one redraws most of the screen. Turning them down changes the look, so they are unchanged. Ambient occlusion supplies the contact shading that unshadowed lamps lack. Turning it off changed 62% to 73% of the pixels in four matched views, so it also stays.

**Estimates, not measurements.** Scaling by clock speed alone suggests 40 to 55 FPS at 2880 × 1864 on mains power, before any slowdown from heat. Holding 60 FPS would then need roughly 75% to 90% screen percentage, and about 35% in Low Power Mode. That leaves no room at full resolution for realistic zombies, wet surfaces or richer lighting on this Mac. Repeat the runs on mains power before relying on these figures.

The provisional goal is p95 at or below 16.67 ms on every pass. Investigate game-thread work above 8 ms and GPU work above 15 ms separately. Full-siege acceptance still requires the [later waves and worst-case repeats](technical.md#performance-contract).
