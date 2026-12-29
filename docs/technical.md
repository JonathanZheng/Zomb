# Zomb | Technical Design Document

[Game design](game.md) · [Art direction](art.md)

**Status.** Proposed architecture for the solo, two-floor siege. UE 5.9 is the supported engine version. The [greybox](greybox-tests.md) compiles and runs its automated checks on it. No hardware baseline or performance result has been validated. Preserve persistent breaches and readable combat across rendering tiers. Keep simulation independent of visual effects.

## One authoritative run

Use Unreal Engine 5 C++ for state transitions, damage, inventory and automated tests. Expose tuning through data assets and use Blueprints for encounters, interaction prompts, lighting, animation and effects. Keep both floors resident in one map. Avoid streaming boundaries across stair fights.

* A run director owns the seeded spawn queue, five assault clocks, four lulls and terminal state. The [wave table and rules](../Source/Zomb/Private/Encounter.h) use one clock, so a bell never restarts anything. `AZombGameMode::BeginWave` runs once at each bell and trips the power for waves three and five. Queue blocked arrivals outside the grilles. Never spawn inside a defended room. Process damage before the dawn check and emit the result once. Pause freezes simulation. Restart rebuilds the run from defaults.
* A character component validates stamina, weapon state and inventory. Trace pistol and pellet hits from the aim point with a muzzle obstruction check. Sweep the axe only during its active window and deduplicate actors per swing. Commit each shell individually so interruption preserves loaded rounds.
* Give each entrance, cache, spare plank and trap a stable identifier. A repair reserves one plank and rechecks health, distance and occupancy on completion. Cancel on damage or departure and release the reservation. Commit stock and board state together. On the first cache claim, stage both planks beside the cache as separate persistent pickups regardless of carried stock. Reject repeat claims. Picking up one leaves the other in place. Preserve all changes across bells.
* One power state broadcasts to lamps, captions and plates. Reevaluate occupied plates on restoration and consume a triggered kit exactly once. Snares ignore power. Log wave, entrance, route, interactions and outcome locally with an anonymous run seed for replay diagnostics.

## Making an opening traversable

Bake the [Unreal navigation mesh](https://dev.epicgames.com/documentation/en-us/unreal-engine/navigation-system-in-unreal-engine) over both stair routes and open thresholds. Represent closed thresholds with disabled navigation links across deliberate mesh gaps and simple blocking collision. Keep spawn-side attack slots reachable. Score paths by travel cost plus estimated board break effort. A controller targets a slot when blocked, attacks in reach and switches to pursuit on breach. Reserve slots to prevent crowd overlap. Replan on target loss, link changes or stalled progress.

At the last board hit, disable the blocker, enable the link and notify waiting agents in one state transition. Cosmetic splinters never affect navigation. Reverse only at a clear threshold when the first board returns. Test the largest capsule on both stairs, including opposing traffic. If queues stall, widen the landing or stagger slot release before increasing path query frequency.

## Native fidelity tests

Prioritize the highest supported native display resolution at full internal resolution without a fixed ceiling. Test 4K (3840 × 2160) and, where supported, 5K (5120 × 2880), 6K (6016 × 3384) and 8K (7680 × 4320). Use the panel’s exact native dimensions if different. Mark unavailable modes untested. Include higher native modes when available.

For each [comparison shot](art.md#comparison-protocol), record physical output pixels, actual scene render pixels before reconstruction and saved capture dimensions separately. Verify the render extent in a frame capture at 100% screen percentage with dynamic resolution and upscaling disabled. A resized screenshot or oversized offline render cannot certify native play. Check resolution-scaled HUD, reticle alignment, subtitle wrapping and interaction prompts at default and largest UI scale on every display.

## Performance contract

Aspirational desktop performance is 60 FPS, or 16.67 ms per frame. Profile separately from fidelity acceptance. No mode is proven to meet this target. Nominate a reference CPU, GPU, memory and driver before accepting results. Record engine revision, build, preset and resolution. Record the slowest wave across a complete siege with accumulated survivors and repeat that case as well as wave five. Label optional scaled runs with internal and output dimensions, scaling method, dynamic range of screen percentages and quality changes. Keep native results alongside them. Run three warmed packaged Development passes with the same seed through wave five, gallery pan, simultaneous breaches and power restoration. Capture Unreal Insights traces and GPU profiles. Report median, p95 and p99 frame times, peak memory and live enemy counts. Aim for p95 at or below 16.67 ms in every pass. Investigate game thread spikes above 8 ms and GPU work above 15 ms separately because work overlaps.

Check [Epic's Mac requirements](https://dev.epicgames.com/documentation/en-us/unreal-engine/macos-development-requirements-for-unreal-engine) against the selected release, macOS, Xcode and chip. Avoid reliance on hardware ray tracing. Treat Nanite and virtual shadow maps as conditional on device and release support. Maintain conventional mesh LODs, [Lumen bounced light](#lighting-approach), switchable direct lamps and limited dynamic shadows. Test Metal shader compilation and memory pressure on Mac separately. If shadows dominate, reduce shadowed lamp overlap and repeat the [visual gates](art.md#comparison-protocol). Mac editor timings cannot certify desktop play.

### Scene culling crash in UE 5.9.0

`Config/DefaultEngine.ini` sets `r.Nanite.MaterialBuffers.AsyncUpdates=0`. Keep it until the engine is fixed. Without it a packaged game can stop with `Assertion failed: UploadDataProxy == nullptr` in `FSceneCullingBuilder::ProcessPostSceneUpdate`, as reported in [issue 29](https://github.com/JonathanZheng/Zomb/issues/29).

**Cause.** The engine frees each frame's render graph on a worker. That worker calls `Nanite::FMaterialsSceneExtension::FUpdater::End()`, which reads task handles stored on the scene while the render thread is replacing them for the next frame. A worker paused between reading a handle and locking the task can write into memory that now belongs to the next scene culling builder. The setting runs those updates on the render thread, so no handles exist to read. An [Unreal forum report](https://forums.unrealengine.com/t/data-race-in-async-rdg-graph-deletion-nanite-materials-fupdater-end-writes-into-the-next-frames-fscenecullingbuilder-check-uploaddataproxy-nullptr-rendererprivateutils-h-317-ue-5-8-4-macos/2857163) describes the same race and setting.

**Who can hit it.** Normal play can. The race is open on every rendered frame, whether or not the project has Nanite meshes. It needs no scale change, so a graphics settings menu is not required and avoiding one would not help.

**Evidence.** All tests used one packaged Development build on an Apple M3, offscreen at 960 × 620 with the siege running. A temporary driver paused a worker inside the unsafe window until a new builder owned the freed memory, which the system scheduler could also do. Runs alternated between the engine default and the shipped setting and lasted up to 30 s.

| Runs | Engine default | Shipped setting |
| --- | --- | --- |
| Paused worker, fixed 100% scale | 4 of 6 crashed | 0 of 6 crashed |
| Paused worker, scale changed every 0.5 s | 2 of 3 crashed | 0 of 3 crashed |
| No pauses, fixed 100% scale, 8 minutes | No crash in 50,822 frames | No crash in 51,085 frames |

All six new crash reports stop at the same instruction as the six kept from the original sessions, and all twelve show a worker waiting in the same `End()` call. With the shipped setting the driver found a worker in that function 374 times and never in the unsafe window.

**Limits.** The engine default also survived its long run, so that pair shows stability and no visible frame cost but does not show the setting preventing a crash. The unprovoked crashes seen earlier were at 2880 × 1864 and have not been repeated on the current game. `r.SceneCulling.Async.Update=0` is not a substitute, because the forum reports still crashed with it.

To compare against the engine default in a Development build, launch with `-dpcvars="r.Nanite.MaterialBuffers.AsyncUpdates=1"`. When upgrading the engine, check whether `FMaterialsSceneExtension::FUpdater::End()` still waits on handles owned by the scene before removing the setting.

## Original asset pipeline

Use native Blender tools and reviewed Blender Python for repeatable dimensions, camera setup and export. Start with the west board from the [greybox drill](game.md#first-greybox-encounter). The optional [Blender Skills collection](https://github.com/arjun988/blender-skills) offers agent guidance for blockout, topology, UVs and export under the [agent split](art.md#golden-pass). Review individual instructions at a pinned revision and trial one repeated arch against a manual control. Compare cleanup effort, scale and reimport consistency before adoption.

[BlenderMCP](https://github.com/ahujasid/blender-mcp) is a separate execution bridge. Treat Python execution as local code execution with the artist's permissions. Keep it disabled by default. For an approved trial, inspect and pin server and add-on sources, isolate a disposable scene with restricted filesystem access, verify loopback-only binding, block external services and telemetry, review commands before execution and stop the bridge afterward. Loopback alone cannot protect against other local clients. Reject a trial if isolation cannot be verified. Manual export remains available.

1. Model the board, then a modular bay after the board passes. Apply transforms, set snapping pivots, author UVs, collision hulls and LODs. Check normals and texture density.
2. Follow [Epic's FBX pipeline](https://dev.epicgames.com/documentation/en-us/unreal-engine/fbx-content-pipeline). Validate a one metre cube imports as 100 Unreal units, then check axis orientation, material slots, collision, seams and reimport. For characters verify skeleton scale, root motion and weapon sockets.
3. Record authorship, provenance, license evidence and redistribution rights for every source and dependency. Reject unknown game use rights. Use only free assets under the [source checks](art.md#golden-pass). Verify game use rights before adapting anything, and public redistribution rights before committing any raw or derived file. Review tooling licenses separately. Strip identifying metadata before publication.
4. Plan [Git LFS](https://git-lfs.com/) tracking for binary Unreal maps and assets, Blender sources, FBX and large textures before first asset commit. Keep code and configuration in ordinary Git. Exclude generated caches. Verify fresh checkout, LFS object retrieval and package loading.

## Surface and light validation

Unwrap UV0 with consistent scale and padded islands. Check distortion with a grid. Lightmap UVs are not needed because [nothing is baked](#lighting-approach). Import base color as sRGB, packed occlusion, roughness and metallic as linear data in R, G and B respectively, and tangent normals with normal-map compression. Verify the green channel with a directional light sweep. Inspect Unreal buffer views against Blender for inverted relief, seams, unintended metal and clipped albedo.

Retain high-detail source masters. Measure the largest projected span at closest playable distance on the highest native display. A board spanning 3000 pixels and occupying 75% of its UV width needs about 4000 source texels across for one texel per pixel. Trial a 4096 map there. Use larger maps or tiled detail when coverage warrants it. Measure resident mip levels, streaming pool pressure, memory peaks and visible pop during rapid turns and retreat. Reduce unseen detail first and rerun the same path. At the center of a 90 degree horizontal view, a surface facing the camera covers about output width divided by twice its distance in pixels per metre. At 0.5 m on a 3840 pixel wide display, that is 3840 pixels per metre. At the 0.35 m distance for held items it is about 5490. Use this to check the [close-range requirements](art.md#realism-at-arms-length).

Drive water with one linear wetness mask from 0 to 1, plus a separate standing water mask. Keep both out of the source textures. At zero, the material must reproduce the accepted dry capture. Rising wetness lowers roughness and darkens base color by a porosity value set per material. Leave metallic unchanged. Under standing water only, flatten normals and blend roughness and Specular toward water. Epic lists [0.255 as the Specular value for water](https://dev.epicgames.com/documentation/en-us/unreal-engine/physically-based-materials-in-unreal-engine), against a default of 0.5. Inspect base color, roughness, Specular and normal buffers at 0, 0.5 and 1. Filter fine normals into roughness at distance and check slow strafes for sparkle.

Wet surfaces must hold up with hardware ray tracing disabled. [Lumen lights the cathedral](#lighting-approach) and Unreal does not use reflection captures or planar reflections alongside it. Reflections are off while every surface is dry and rough. The first wet floor turns on screen space reflections with `r.ReflectionMethod=2`, then compares them with Lumen reflections, `r.ReflectionMethod=1` at `sg.ReflectionQuality 2`. [Software tracing](https://dev.epicgames.com/documentation/en-us/unreal-engine/lumen-technical-details-in-unreal-engine#limitations-of-software-ray-tracing) does not include skinned zombies, so in both methods they reflect only while the reflected part is visible on screen. Expect those reflections to drop out at screen edges and behind other objects, and inspect how noticeable that is.

Keep rain, drips and ripples cosmetic, with no effect on simulation.

Measure water at native resolution on the reference hardware. Use one test state on the wet nave path: the moment in a full fixed-seed siege with the most living enemies, with wetness set to the highest level recorded in that siege. For each reflection method, replay that state and add one layer at a time:

1. Dry, with reflections off.
2. Dry, with reflections on.
3. Wet materials and standing water.
4. Rain, drips and ripples.

Take the median p95 of three warmed runs at each step. Report the change in p95 GPU time, p95 frame time and peak memory. Step 2 minus step 1 is the reflection cost, reported separately because dry surfaces use it too. A proposed starting budget for water is 2 ms, measured as p95 GPU time at step 4 minus p95 GPU time at step 2. The total must stay inside the [performance contract](#performance-contract). If it runs over, cut rain density and reflection quality before surface detail, then repeat the [wet and dry comparison](art.md#comparison-protocol). No cost has been measured.

Apply [Afterlight’s lighting lessons](https://developers.openai.com/blog/building-afterlight-with-astra) to a changing siege. Use dynamic direct light and shadows for lamps, moving threats and dawn. Lock exposure and compare intact, breached, power-off, restored and dawn states from three saved viewpoints. Inspect bounced color under arches, light leaks behind boards, moving contact shadows and wet-floor reflections during strafing. Check overlapping geometry before tuning a flickering reflection. Repeat the [golden pass](art.md#golden-pass) after structural edits.

## Lighting approach

**Choice.** The cathedral uses dynamic lamps with shadows on the few that matter, and Lumen software tracing at its medium tier for bounced light. Nothing is baked. The [comparison sheets and camera list](lighting/README.md) show both power states.

**Why.** Power changes during play, and baked light cannot follow it. Lumen lit the vault and lifted the outage without extra lamps, for about 5 ms at native resolution. Shadows seat the piers, boards and walkers on the floor. The overlapping lamps cost more than Lumen does, so the design has fewer lights on at once rather than less bounce. MegaLights was not run because it needs hardware ray tracing, which the [performance contract](#performance-contract) avoids.

**What is in the game.**

* Four nave pendants are shaded downward spots with shadows. Six other work lamps have no shadows.
* Two stair lanterns and two gallery end lanterns light places no work lamp reaches. They run brightly on mains power and drop to about a third on battery, so those rooms darken too when the power fails. They cast shadows.
* Five more lanterns show lit glass all the time and only cast light in an outage. The two beside the stair doors need shadows, or they shine through the tower walls. The three in the middle have none, which saves 1.3 to 1.9 ms at 60% scale. The one on the nave pier can still reach the south aisle through the low screen.
* A small hooded lamp marks the breaker in an outage, and a weaker one the vestry sign, shotgun board and cache. Two exterior lights never change.
* Two cool shafts from the north and east lancets light the nave floor and the west boards in an outage. The work lamps drown them, so they are off while power is on.
* Lamp glass, window panes and stair nosings glow through `M_Glow`. The nosings stay faintly visible in the dark.
* Thin volumetric haze runs on a coarse grid. Exposure is fixed, so a power cut shows at full strength and nothing brightens the dark again.
* The held weapons and plank cast no shadow, because there is no body to match them.

**What each new asset needs.**

| Area | Rule |
| --- | --- |
| Lightmap UVs | Not needed. Author UV0 only. |
| Geometry | Build closed, modular static pieces. Keep walls at least 10 cm thick. Join a wall and floor as separate meshes, since Lumen traces each mesh by its distance field. `r.GenerateMeshDistanceFields` stays on. |
| Reflections | Place no reflection captures, because Lumen ignores them. Reflections are off until the wet floor needs them. See [wet surfaces](#surface-and-light-validation). |
| Base colour | Bounce depends on it. Keep limestone near linear 0.35 to 0.45 and never paint shading or shadow into the map. |
| Emissive | Use `M_Glow` for a visible source and pair it with a light when it must light the room. Lumen can skip small emissive meshes. Turn shadow casting off on glass around a light. |
| Lamps | Every full-screen light costs about 2 ms at native resolution and a shadowed one more. Replace or shorten a light before adding one. Emergency lamps keep the 760 cm reach that the layout test requires. Give a lamp beside a thin wall shadows, and look at the room behind that wall with only that lamp lit. |

### Loss of light in an outage

Each figure is the mean linear brightness of a view in an outage as a share of the same view with power on. The first six are the fixed cameras. The others are extra views of the side rooms.

| View | Previous lighting | First version | Now |
| --- | ---: | ---: | ---: |
| Board at 0.5 m | 8% | Not taken | 30% |
| West doors | 9% | 43% | 29% |
| West stair | 12% | 40% | 17% |
| Nave | 3% | 28% | 24% |
| Gallery | 3% | 35% | 21% |
| Breaker | 4% | 21% | 12% |
| Vestry | Not taken | 22% | 9% |
| East stair | Not taken | 37% | 17% |
| Upper west stair | Not taken | 235% | 24% |
| Organ loft | Not taken | 200% | 28% |
| South aisle | Not taken | 47% | 33% |

The west stair is the clearest change. It used to keep 40% because a lantern beside the west doors shone through the tower wall. The boards and west doors stay highest because the night outside does not change. The aisle view stands next to a lantern. Before the last change the organ loft and the upper stair were brighter in an outage than with power on. The figures predate the vestry lamp, so views of the vestry now keep more of their light.

### Options compared

Apple M3 with 16 GB, UE 5.9.0 Development editor in game mode, 2880 × 1864 offscreen, neutral stone, three idle walkers, on battery with Low Power Mode off. Each option was added alone to the previous lighting and ran the same 12 s camera move once. Other apps used up to about a quarter of the GPU during the 60% rows. Read these as a ranking, since single passes at different times are not precise.

| Option | Power on, native: p50 / p95 / p99 ms | Outage, native: p50 / p95 / p99 ms | Power on, 60%: p50 / p95 / p99 ms | Outage, 60%: p50 / p95 / p99 ms | Peak MiB | Result |
| --- | --- | --- | --- | --- | ---: | --- |
| Previous lighting | 30.5 / 34.4 / 36.0 | 21.5 / 25.6 / 28.7 | 12.9 / 16.1 / 17.2 | 9.0 / 12.0 / 13.2 | 4290 | Flat, nothing sits on the floor |
| Shadows on eight lamps | 38.5 / 43.1 / 44.0 | 22.2 / 26.1 / 28.1 | 16.4 / 19.4 / 20.7 | 9.6 / 12.0 / 14.0 | 4309 | Good contact, outage unchanged |
| Shadows on 14 lamps | 46.2 / 54.0 / 64.9 | Not timed | 18.8 / 23.9 / 37.7 | Not timed | 4324 | Little gain over eight |
| Contact shadows | 30.4 / 34.9 / 40.9 | 23.1 / 27.2 / 34.3 | 12.2 / 15.2 / 16.0 | 10.0 / 12.7 / 14.2 | 4345 | Barely visible |
| GTAO | 28.9 / 32.9 / 34.8 | Not timed | 15.4 / 22.1 / 29.8 | 14.4 / 17.7 / 24.9 | 4348 | Barely visible |
| Lumen medium, screen reflections | 35.5 / 40.7 / 50.0 | 26.5 / 30.8 / 34.5 | 18.3 / 20.8 / 22.5 | 12.9 / 15.7 / 19.8 | 4949 | Lights the vault and the outage |
| Lumen high, Lumen reflections | 43.1 / 48.1 / 60.8 | 37.3 / 44.1 / 46.8 | 19.8 / 21.8 / 23.6 | 16.2 / 18.0 / 19.4 | 5447 | Close to medium in still pictures |
| Six runtime reflection captures | 35.8 / 39.8 / 43.1 | 26.7 / 29.7 / 33.3 | 24.3 / 29.4 / 30.7 | 17.6 / 20.7 / 22.1 | 4374 | Nothing visible on dry stone |
| Baked ambient with captures | Not measured | Not measured | Not measured | Not measured | | See below |

The bake was tried twice and gave no result. Lightmass never started, because one of its export shaders was still compiling when each attempt was stopped, the longer one after seven minutes. This does not show that baking is impossible here.

### Final timing on mains power

Same Mac, harness, stone and walkers as the option table, charging from 91% to 96% with Low Power Mode off. The order was previous, first, now, now, first, previous, with 45 s of rest between launches. Other apps used 4% of the GPU or less.

| Lighting | Scale | Power on: FPS, p50 / p95 / p99 ms | Outage: FPS, p50 / p95 / p99 ms | Peak MiB |
| --- | ---: | --- | --- | ---: |
| Previous, run 1 | 60% | 86.9, 11.6 / 14.0 / 14.7 | 117.6, 8.4 / 10.3 / 11.4 | 4301 |
| Previous, run 2 | 60% | 86.7, 11.6 / 14.1 / 14.8 | 117.5, 8.4 / 10.5 / 11.1 | 4284 |
| Previous, run 1 | 50% | 116.4, 8.6 / 10.5 / 11.1 | 119.9, 8.2 / 9.9 / 10.5 | 4301 |
| Previous, run 2 | 50% | 116.3, 8.6 / 10.5 / 11.2 | 119.5, 8.2 / 10.0 / 10.6 | 4292 |
| First version, run 1 | 60% | 71.5, 13.9 / 16.1 / 16.8 | 73.2, 13.8 / 15.6 / 16.5 | 4857 |
| First version, run 2 | 60% | 70.2, 13.8 / 17.2 / 19.0 | 73.2, 13.8 / 15.6 / 16.7 | 4840 |
| First version, run 1 | 50% | 93.2, 10.6 / 12.4 / 12.7 | 95.3, 10.6 / 11.8 / 12.4 | 4860 |
| First version, run 2 | 50% | 93.5, 10.6 / 12.3 / 12.7 | 95.5, 10.6 / 11.9 / 12.4 | 4858 |
| Now, run 1 | 60% | 66.7, 15.0 / 17.1 / 18.0 | 66.8, 15.0 / 16.9 / 17.7 | 4842 |
| Now, run 2 | 60% | 66.8, 14.9 / 17.1 / 18.2 | 66.8, 14.9 / 17.0 / 17.7 | 4856 |
| Now, run 1 | 50% | 87.4, 11.5 / 13.0 / 13.5 | 86.3, 11.6 / 12.9 / 13.4 | 4845 |
| Now, run 2 | 50% | 87.5, 11.4 / 12.9 / 13.2 | 86.9, 11.6 / 12.8 / 13.2 | 4857 |

**Reading.** At 60% scale the chosen lighting averages about 67 FPS in both power states. It costs 3.4 ms with power on and 6.5 ms in an outage over the previous lighting, and about 560 MiB. Lantern shadows and the brighter gallery ends added about 1 ms to the first version. At 50% it averages 86 to 88 FPS with p99 under 14 ms.

Use 50% on this Mac for now. It is not a guarantee of 60 FPS. In a separate mains session the first version fell to between 40 and 51 FPS in three of four 50% passes run back to back, most likely from heat. At 60% p95 is already just over 16.67 ms, so finished stone and the proposed 2 ms for water do not fit there. Native scale was not timed on mains. Packaged timing and a full siege are untested.

### Earlier timing on battery

These runs used the first version of the chosen design, before the outage was darkened.

| Run | Lighting | Scale | Power on: FPS, p50 / p95 / p99 ms, GPU p50 | Outage: FPS, p50 / p95 / p99 ms, GPU p50 | Peak MiB |
| --- | --- | ---: | --- | --- | ---: |
| Pair 1 | Previous | 100% | 30.3, 33.1 / 37.2 / 39.2, 32.7 | 44.1, 23.0 / 26.7 / 30.0, 22.7 | 4315 |
| Pair 1 | Chosen | 100% | 28.0, 35.6 / 40.7 / 42.4, 35.0 | 28.3, 35.9 / 39.6 / 42.2, 35.8 | 4858 |
| Pair 2, warm | Previous | 100% | 20.8, 47.2 / 57.8 / 60.2, 46.4 | 32.6, 31.0 / 34.8 / 38.4, 30.3 | 4289 |
| Pair 2, warm | Chosen | 100% | 23.6, 42.3 / 48.1 / 49.8, 41.8 | 23.2, 43.6 / 49.8 / 51.8, 43.2 | 4852 |
| Pair 2, warm | Previous | 60% | 62.3, 15.6 / 18.9 / 35.6, 15.3 | 94.7, 10.5 / 13.3 / 14.4, 10.3 | 4289 |
| Pair 2, warm | Chosen | 60% | 49.8, 20.0 / 23.6 / 25.5, 19.5 | 48.9, 20.2 / 24.9 / 27.0, 20.3 | 4852 |
| Pair 2, warm | Chosen | 50% | 63.2, 15.9 / 18.6 / 20.7, 15.1 | 61.0, 16.2 / 21.1 / 27.6, 15.3 | 4852 |
| Pair 3, after a rest | Previous | 60% | 79.2, 12.6 / 15.4 / 16.4, 12.4 | 110.4, 9.0 / 11.6 / 13.2, 8.8 | 4290 |
| Pair 3, after a rest | Chosen | 60% | 61.2, 16.3 / 19.2 / 20.4, 15.8 | 62.9, 16.0 / 18.4 / 19.4, 15.9 | 4853 |
| Pair 3, after a rest | Previous | 50% | 103.0, 9.7 / 12.0 / 13.5, 9.4 | 117.0, 8.5 / 10.3 / 11.5, 8.2 | 4290 |
| Pair 3, after a rest | Chosen | 50% | 80.1, 12.4 / 14.5 / 15.4, 11.9 | 79.7, 12.7 / 14.5 / 15.8, 12.2 | 4853 |

Pair 1 at 60% gave 56.7 FPS with power on for the chosen lighting against 77.8 before. Its next three passes are left out of the table because the Mac slowed sharply during them, with 50% running slower than 60%. They read 31.3 FPS for the outage at 60%, then 24.3 and 29.7 FPS at 50%.

**Reading.** The chosen lighting costs about 4 ms with power on and 7 ms in an outage at 60%, and about 560 MiB. It averages just over 60 FPS at 60% after a rest and drops to about 50 FPS when warm. At 50% these passes averaged 61 to 63 FPS when warm and about 80 after a rest. The battery fell from 80% to 47% over the session.

The Mac slowed as it warmed on battery. The same previous lighting fell from 30.3 to 20.8 FPS at native between the two pairs, so compare within a pair and do not compare with the mains results in the [greybox notes](greybox-tests.md#cathedral-lamp-cost). Fine grain shimmers in corners near the camera because ambient occlusion has no temporal smoothing here. Two captures three frames apart differed by under one level out of 255 on average, with 1% to 6% of pixels changing by more than four levels.

None of these runs hit the [scene culling assertion](https://github.com/JonathanZheng/Zomb/issues/29).

## Milestones and exit tests

| Gate | Evidence required | Main risk and response |
| --- | --- | --- |
| Traversal blockout | Functional tests route all three enemy sizes through both stairs, breach and rebuild each entrance ten times, and reject occupied repairs | Stale paths. Trace link changes and slot ownership. |
| Complete siege | Unit tests cover interrupted reloads, cache double claims, plate restoration, simultaneous death and dawn, and clean restart. Replay all five waves with fixed seeds. | Resource dead ends. Compare remaining rounds and recovery routes with [playtest goals](game.md#playtest-gates). |
| Visual and performance validation | Pass asset round trip, Mac smoke test, desktop captures, muted playtest and reel comparison | Poor visibility or frame spikes. Retest lighting changes using identical shots. Keep reference approval pending until footage can be evaluated. |
