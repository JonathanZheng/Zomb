# Zomb | Technical Design Document

[Game design](game.md) · [Art direction](art.md)

**Status.** Proposed architecture for the solo, two-floor siege. UE 5.9 is the supported engine version. The [greybox](greybox-tests.md) compiles and runs its automated checks on it. No hardware baseline or performance result has been validated. Preserve persistent breaches and readable combat across rendering tiers. Keep simulation independent of visual effects.

## One authoritative run

Use Unreal Engine 5 C++ for state transitions, damage, inventory and automated tests. Expose tuning through data assets and use Blueprints for encounters, interaction prompts, lighting, animation and effects. Keep both floors resident in one map. Avoid streaming boundaries across stair fights.

* A run director owns the seeded spawn queue, five assault clocks, four lulls and terminal state. Queue blocked arrivals outside the grilles. Never spawn inside a defended room. Process damage before the dawn check and emit the result once. Pause freezes simulation. Restart rebuilds the run from defaults.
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

Check [Epic's Mac requirements](https://dev.epicgames.com/documentation/en-us/unreal-engine/macos-development-requirements-for-unreal-engine) against the selected release, macOS, Xcode and chip. Avoid reliance on hardware ray tracing. Treat Nanite and virtual shadow maps as conditional on device and release support. Maintain conventional mesh LODs, baked ambient light, switchable direct lamps and limited dynamic shadows. Test Metal shader compilation and memory pressure on Mac separately. If shadows dominate, reduce shadowed lamp overlap and repeat the [visual gates](art.md#comparison-protocol). Mac editor timings cannot certify desktop play.

## Original asset pipeline

Use native Blender tools and reviewed Blender Python for repeatable dimensions, camera setup and export. Start with the west board from the [greybox drill](game.md#first-greybox-encounter). The optional [Blender Skills collection](https://github.com/arjun988/blender-skills) offers agent guidance for blockout, topology, UVs and export, which is Claude's part of the [agent split](art.md#golden-pass). Review individual instructions at a pinned revision and trial one repeated arch against a manual control. Compare cleanup effort, scale and reimport consistency before adoption.

[BlenderMCP](https://github.com/ahujasid/blender-mcp) is a separate execution bridge. Treat Python execution as local code execution with the artist's permissions. Keep it disabled by default. For an approved trial, inspect and pin server and add-on sources, isolate a disposable scene with restricted filesystem access, verify loopback-only binding, block external services and telemetry, review commands before execution and stop the bridge afterward. Loopback alone cannot protect against other local clients. Reject a trial if isolation cannot be verified. Manual export remains available.

1. Model the board, then a modular bay after the board passes. Apply transforms, set snapping pivots, author UVs, collision hulls and LODs. Check normals and texture density.
2. Follow [Epic's FBX pipeline](https://dev.epicgames.com/documentation/en-us/unreal-engine/fbx-content-pipeline). Validate a one metre cube imports as 100 Unreal units, then check axis orientation, material slots, collision, seams and reimport. For characters verify skeleton scale, root motion and weapon sockets.
3. Record authorship, provenance, license evidence and redistribution rights for every source and dependency. Reject unknown game use rights. Use only free assets under the [source checks](art.md#golden-pass). Verify game use rights before adapting anything, and public redistribution rights before committing any raw or derived file. Review tooling licenses separately. Strip identifying metadata before publication.
4. Plan [Git LFS](https://git-lfs.com/) tracking for binary Unreal maps and assets, Blender sources, FBX and large textures before first asset commit. Keep code and configuration in ordinary Git. Exclude generated caches. Verify fresh checkout, LFS object retrieval and package loading.

## Surface and light validation

Unwrap UV0 with consistent scale and padded islands. Check distortion with a grid and provide a separate non-overlapping lightmap UV for baked meshes. Import base color as sRGB, packed occlusion, roughness and metallic as linear data in R, G and B respectively, and tangent normals with normal-map compression. Verify the green channel with a directional light sweep. Inspect Unreal buffer views against Blender for inverted relief, seams, unintended metal and clipped albedo.

Retain high-detail source masters. Measure the largest projected span at closest playable distance on the highest native display. A board spanning 3000 pixels and occupying 75% of its UV width needs about 4000 source texels across for one texel per pixel. Trial a 4096 map there. Use larger maps or tiled detail when coverage warrants it. Measure resident mip levels, streaming pool pressure, memory peaks and visible pop during rapid turns and retreat. Reduce unseen detail first and rerun the same path. At the center of a 90 degree horizontal view, a surface facing the camera covers about output width divided by twice its distance in pixels per metre. At 0.5 m on a 3840 pixel wide display, that is 3840 pixels per metre. At the 0.35 m distance for held items it is about 5490. Use this to check the [close-range requirements](art.md#realism-at-arms-length).

Drive water with one linear wetness mask from 0 to 1, plus a separate standing water mask. Keep both out of the source textures. At zero, the material must reproduce the accepted dry capture. Rising wetness lowers roughness and darkens base color by a porosity value set per material. Leave metallic unchanged. Under standing water only, flatten normals and blend roughness and Specular toward water. Epic lists [0.255 as the Specular value for water](https://dev.epicgames.com/documentation/en-us/unreal-engine/physically-based-materials-in-unreal-engine), against a default of 0.5. Inspect base color, roughness, Specular and normal buffers at 0, 0.5 and 1. Filter fine normals into roughness at distance and check slow strafes for sparkle.

Wet surfaces must hold up with hardware ray tracing disabled. Use one of these untested proposals for each lighting tier, and recheck both against the chosen engine version:

* **Baked fallback tier.** Use [reflection captures](https://dev.epicgames.com/documentation/en-us/unreal-engine/reflections-captures-in-unreal-engine) with screen space reflections. Baked captures cannot show moving objects and will be wrong after a power change. Trial runtime captures with `r.ReflectionCapture.Runtime` set to 1, which stops baked captures from rendering, so convert every capture the scene needs. Confirm they update when power changes and measure the cost. If they fail or cost too much, keep baked captures and lower their brightness during an outage.
* **Dynamic light tier.** Use Lumen global illumination and reflections with software ray tracing. Unreal does not use reflection captures while Lumen global illumination is on. [Software tracing](https://dev.epicgames.com/documentation/en-us/unreal-engine/lumen-technical-details-in-unreal-engine#limitations-of-software-ray-tracing) does not include skinned zombies, so they appear only through screen traces.

In both tiers, skinned zombies reflect in wet floors only while the reflected part is visible on screen. Expect those reflections to drop out at screen edges and behind other objects, and inspect how noticeable that is.

If this fails the visual gates on the baked tier, trial one [planar reflection](https://dev.epicgames.com/documentation/en-us/unreal-engine/planar-reflections-in-unreal-engine) over the main nave puddle. It can reflect objects that are off screen, but it renders the scene again and does not work alongside Lumen. Confirm that zombies appear in it, measure it as part of the reflection cost in step 2 below, and keep it only if the total stays inside the performance contract.

Keep rain, drips and ripples cosmetic, with no effect on simulation.

Measure water at native resolution on the reference hardware. Use one test state on the wet nave path: the moment in a full fixed-seed siege with the most living enemies, with wetness set to the highest level recorded in that siege. For each lighting tier, replay that state and add one layer at a time:

1. Dry, with the tier's reflection method off.
2. Dry, with reflections on.
3. Wet materials and standing water.
4. Rain, drips and ripples.

Take the median p95 of three warmed runs at each step. Report the change in p95 GPU time, p95 frame time and peak memory. Step 2 minus step 1 is the reflection cost, reported separately because dry surfaces use it too. A proposed starting budget for water is 2 ms, measured as p95 GPU time at step 4 minus p95 GPU time at step 2. The total must stay inside the [performance contract](#performance-contract). If it runs over, cut rain density and reflection quality before surface detail, then repeat the [wet and dry comparison](art.md#comparison-protocol). No cost has been measured.

Apply [Afterlight’s lighting lessons](https://developers.openai.com/blog/building-afterlight-with-astra) to a changing siege. Bake only invariant bounce on the fallback tier. Use dynamic direct light and shadows for lamps, moving threats and dawn. Test dynamic indirect light on capable hardware. Lock exposure and compare intact, breached, power-off, restored and dawn states from three saved viewpoints. Inspect bounced color under arches, light leaks behind boards, moving contact shadows and wet-floor reflections during strafing. Check overlapping geometry before tuning a flickering reflection. Rebuild affected bakes after structural edits and repeat the [golden pass](art.md#golden-pass).

## Milestones and exit tests

| Gate | Evidence required | Main risk and response |
| --- | --- | --- |
| Traversal blockout | Functional tests route all three enemy sizes through both stairs, breach and rebuild each entrance ten times, and reject occupied repairs | Stale paths. Trace link changes and slot ownership. |
| Complete siege | Unit tests cover interrupted reloads, cache double claims, plate restoration, simultaneous death and dawn, and clean restart. Replay all five waves with fixed seeds. | Resource dead ends. Compare remaining rounds and recovery routes with [playtest goals](game.md#playtest-gates). |
| Visual and performance validation | Pass asset round trip, Mac smoke test, desktop captures, muted playtest and reel comparison | Poor visibility or frame spikes. Retest lighting tiers using identical shots. Keep reference approval pending until footage can be evaluated. |
