# Cathedral drill checks

## Local results

Apple M3, 16 GB unified memory, macOS 26.5.1, Xcode 26.6 (17F113), macOS SDK 26.5, Apple Clang 21.0.0. The panel reports 2880 × 1864 physical pixels. This machine is a development host. A reference desktop configuration has yet to be selected.

| Check | Evidence |
| --- | --- |
| Standalone C++20 | [All three suites](../Tests/run.sh) passed with warnings as errors, optimized with `NDEBUG`, and under AddressSanitizer and UndefinedBehaviorSanitizer. |
| [Encounter](../Tests/EncounterTests.cpp) | Opening pair, both later pairs, board order, attack cooldowns, reload interruption, stamina, cache double claims, drops, damage, death and clean restart passed. A repair at 100 s and one completed exactly at 115 s pass. Starting at 112.000001 s fails. A last-tick obstruction preserves stock. |
| [Layout](../Tests/LayoutTests.cpp) | Probes covered both directions on the two 240 cm switchbacks, capsule support and headroom, protected gallery, alternate aisles, cache access, aiming over the parapet and emergency light coverage. Static eye-height projections of the nave, stairs, gallery and aisle were inspected locally. |
| [Pursuit and timing](../Tests/DrillTests.cpp) | All 1,406 ordered waypoint pairs and 152 stepped walks passed using a conservative clearance model. The integrated rules exercise attack tells, breach, attack, retrieval, repair and reset. Exact and one-microsecond late starts passed at seven simulated rates from 24 to 240 Hz. Synthetic intervals check percentile arithmetic only. |
| [Cutoff contacts](../Tests/DrillTests.cpp) | With 10 HP, work starting at 112 s and a continuous 500 ms tell starting at 114.5 s, both 10 ms and 16.667 ms frames now end in death at 115 s with the plank retained. An impact one microsecond earlier is lethal. One microsecond later it falls outside the drill, so the repair passes. A simultaneous nonlethal hit also cancels work. A repair completed one microsecond before that hit stands. |
| Initial Mac build | `Scripts/ue-mac.sh build` stopped before compilation. Unreal Editor and UnrealBuildTool were unavailable, and `xcrun metal --version` reported a missing Metal Toolchain. Xcode 26.6 compatibility with this engine revision remains unverified. |
| Mac preflight recheck | `xcrun metal --version` now reports Apple Metal 32023.883. A standalone macOS shader compiled and linked with `metal` and `metallib`. The build script still stops before compilation because the UE 5.8 Mac build tools and Unreal Editor are unavailable. |
| Engine checks | Pending UHT, game and editor compilation, client automation, packaging, actual movement and pursuit, contact, in-game captures, muted playtests, native rendering and profiling. No runtime baseline has been accepted. |

## Play and collision

Run the [launch commands](../README.md#launch-on-mac) on a configured Mac. Check the test report for `Zomb.Greybox.World`. It requires the fresh game client and checks the player start, floor, static route sweeps, ten west opening and closing cycles, the exterior pair, a pistol shot and reset. NullRHI cannot validate pixels.

The runtime uses a fixed interior graph for this generated level. Two exterior queues feed separate attack positions. A missing last board opens the infected collision channel and releases pursuers while the player barrier stays closed. The first replacement reverses that transition at a clear threshold. Interior walkers use character movement and recheck static clearance to the moving endpoints. A baked navigation mesh and larger enemy classes remain work for a later traversal gate.

1. Verify mouse look, 90° horizontal field of view, collision and player containment at both openings. Check that weapons hit the visible target and cannot shoot through an intervening board, wall or rail. Test an axe swing just inside and outside reach.
2. Follow the [drill route](../README.md#controls), then reverse it. Include opposing traffic, a retreat while the entrance is still defended, a pursuit to the other floor and a return to the dropped plank. Check each stair landing and traverse both ground lanes. Restart during a reload, while carrying and after death.
3. Check that the 90-second transition keeps attackers, damage and supplies. Time repaired and missed attempts across the full lull. Repeat in the emergency-light override. Keep the exact microsecond checks in the portable suite.
4. With five unfamiliar testers per lighting state, record breach discovery, escapes, wrong turns, blocked capsules, missed cues, death and repair time. Require four successes out of five in each state before replacing placeholders. Keep a failed run, adjust one cause and rerun. Use anonymous run numbers.

## Native fidelity

Use a packaged Development build on the display's highest supported native mode. The defaults request high DPI, desktop fullscreen, FXAA and 100% primary and secondary percentages with dynamic resolution and temporal upsampling disabled. There is no fixed pixel ceiling. Verify the actual display mode, effective settings and pre-reconstruction scene rectangle in a GPU frame capture. The HUD canvas and viewport alone cannot establish internal resolution.

| Measurement | Current status |
| --- | --- |
| Panel and game output | 2880 × 1864 panel reported. Game output unmeasured. |
| Scene render pixels | Unmeasured. Check the active view rectangle, excluding padding. |
| Scaling | Full scale configured. Verify effective primary and secondary percentages, reconstruction and dynamic resolution. |
| Saved image pixels | No Unreal frame available. Inspect the original file dimensions independently. |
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

No frame times, GPU times, memory peaks or 60 FPS result are available. The provisional goal is p95 at or below 16.67 ms on every pass. Investigate game-thread work above 8 ms and GPU work above 15 ms separately. Full-siege acceptance still requires the [later waves and worst-case repeats](technical.md#performance-contract).
