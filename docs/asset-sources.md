# Zomb | Hands and Zombie Model Sources

[Art direction](art.md) · [Technical design](technical.md)

**Scope.** Free assets only, by owner decision. Every recommendation costs nothing. Paid, non-commercial, editorial-only and trial assets are excluded, as is anything that shows signs of being ripped or reuploaded. Nothing was bought, downloaded, uploaded or added to a library. The two mature-rated Fab listings were viewed in a browser that already had an Epic session. File facts come from the source page or its public API. This is a research record, not legal advice.

## Recommendation

| Role | Recommended | Public fallback | Price | Recommended files in public Git? | Meets the close-up bar as published? |
| --- | --- | --- | --- | --- | --- |
| First-person hands | [Arm, by Just8](https://sketchfab.com/3d-models/arm-76c7f128c3fd427ca939c3050ae95e26) | [Blender Studio Human Base Meshes](https://www.blender.org/download/demo-files/), realistic hand | Free | Yes, with attribution | Surface yes. It is one unrigged arm in one pose. |
| Walker | [Zombie Male AAB, by Studio New Punch](https://www.fab.com/listings/0512f98f-93d6-49ca-96fa-c460869e4d9c), **approved by the owner** | [MPFB](https://extensions.blender.org/add-ons/mpfb/) body and rig on CC0 core assets, with sculpted decay and original heads | Free | **No** | Not proven. Closest of the human zombies reviewed. |
| Runner | Zombie Male AAB with a different head and outfit, **approved by the owner** | The same MPFB base, kept lean | Free | **No** | Not proven, as above |
| Brute | [Flesh Mutant Monster, by Andrey Ryzhko](https://www.fab.com/listings/ba4ed654-be68-4171-acd0-531eacc82abc), **approved by the owner** | The same MPFB base, made heavy and then resculpted | Free | **No** | Not proven. It is an eyeless creature, not a human infected. |

**Plain answer on realism.** The hand scan is good enough to build on. The two Fab models look clearly better than the free CC BY zombies reviewed, but only previews were seen. They still need the [work below](#making-the-free-bases-good-enough) and must pass the [golden pass](art.md#golden-pass). The MPFB fallback wins on rights and a shared rig, not on finished looks.

**Owner decisions**

1. **Restricted files. Accepted.** Both Fab models are approved under the Fab Standard License: Zombie Male AAB for walkers and runners, and Flesh Mutant Monster for brutes. Their raw and derived files are never committed to public Git and will be kept in private storage and mounted at the ignored `Content/Restricted/` folder.
2. **Agent handling. Partly decided.** Agents may place and adjust both models in the game. Whether agents may also import them and review renders of them is not yet decided, so agents do neither for now. Both are marked NoAI, so never put their meshes, textures, previews or renders in an image generator or a training set. See [NoAI limits](#noai-limits).
3. **Brute design. Accepted.** The brute is an eyeless creature with a giant maw.

**Heads and variants.** [art.md](art.md#realism-at-arms-length) proposes eight walker, four runner and two brute variants. Each needs a different head and a different outfit or wound set, and a recolor does not count. That is 14 heads if none is shared.

- Zombie Male AAB has one head, so walkers and runners need 11 more. The seller's wider modular pack has more heads but is paid, so it is out of scope.
- Flesh Mutant Monster has one head shape and two skins, clean and bloody. The second brute needs another head and its own wound set.
- The MPFB fallback needs all 14 heads made here.

Both Fab models list Epic skeleton support, so all three roles can probably share animations. Test this on import. The MPFB rig would need retargeting to match.

[MetaHuman](https://www.metahuman.com/license) is another free route for skin, eyes and teeth, but it is not the default here. Epic recommends stronger hardware, and its files need private storage. See [MetaHuman](#metahuman-the-higher-realism-option).

## Shortlist details

For Sketchfab items, triangle counts and texture sizes are for the converted glTF, and the original upload may differ. Sketchfab downloads need a free account, since an anonymous request is refused. For Fab items, the figures are the seller's own.

| Asset | Files | Triangles | Textures | Rig and animation |
| --- | --- | ---: | --- | --- |
| Arm, by Just8 | Original upload, glTF, GLB, USDZ | 87,808 | 3 maps, up to 4096 | None |
| Zombie Male AAB | Unreal Engine only, listed for 4.19 to 4.27 and 5.1 to 5.8 | 21,000 | 18 maps at 2048 | UE4 and UE5 Epic skeletons, control rigs and an IK retargeter. Morph targets for an angry face and open mouth. Body split into parts, removable shirt. Only Epic's default third-person animations. |
| Flesh Mutant Monster | Unreal Engine 5.8, Blender, FBX | 58,629 | 4K color in two skins, normal, roughness, metallic and occlusion | Epic skeleton structure with an IK retargeter. Extra jaw, tongue, belly and glute bones. Retargeted demo animations. |
| Blender Studio Human Base Meshes v1.4.1 | Blender file, 49 MB | Not checked | None seen. UV maps are included, with UDIM support. | No rig listed. [17 meshes](https://www.cgchannel.com/2023/06/download-blender-studios-free-human-base-meshes/) with clean quad topology, including separate hands, heads, jaws and eyeballs. The realistic ones have multi-resolution detail. |
| MPFB core assets | Blender add-on | Not checked | Skin and eye materials, sizes not checked | The [listing](https://extensions.blender.org/add-ons/mpfb/) says it builds body, face, skin, eyes, hair, clothes, rig and weight painting, with a choice of rigs including Rigify. |
| Zombie, by aidenstudios (reference only) | Original upload, glTF, GLB, USDZ | 19,508 | 13 maps, up to 2048 | Rigged, with idle, walk and attack. The author also lists shape keys for the mouth, eyes, dimensions and body and face fat. |
| [Realistic Human Head, by kuuttisiitonen](https://sketchfab.com/3d-models/realistic-human-head-329a051ef9ae4e24a941f879009fe7bd) (reference only) | Original upload, glTF, GLB, USDZ | 194,376 | 6 maps, up to 4096 | None. Teeth and gums are included but untextured. |
| [Zombie Head, by jonathanbaker](https://sketchfab.com/3d-models/zombie-head-f9598fedee9f43ad9c8e90345aef1590) | Original upload, glTF, GLB, USDZ | 241,274 | 18 maps, up to 2048 | None. Wound and decay reference, or a donor head. A public comment says the inner ZIP held only the eyes and two texture sets, so check the download first. |

**Engine and platform gaps.** This project uses Unreal 5.9, and neither Fab listing names it. Both stop at 5.8, so each model needs an import test in a copy of the project before it is relied on. Flesh Mutant Monster lists only Windows as a development and target platform, so its Unreal project is untested on Mac. Its Blender and FBX files give another route. Zombie Male AAB has no Blender or FBX file, so it has no other route if that import fails, and it must be exported from Unreal before any Blender work.

Unknown until a file is opened: real scale and bone names, map packing, UV layout except for the Blender Studio set, and whether the listed morph targets, rigs and animations work as described.

## License terms

### Terms of the recommended sources

The arm and the reference models from Sketchfab are tagged [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/legalcode.en). The Blender Studio bundle is listed as [CC0](https://creativecommons.org/publicdomain/zero/1.0/legalcode.en). MakeHuman states that [all core assets for MPFB are CC0](https://static.makehumancommunity.org/about/license.html). Both Fab models use the [Fab Standard License](https://www.fab.com/eula).

| Right | CC BY 4.0 | CC0 1.0 | Fab Standard License |
| --- | --- | --- | --- |
| Ship in a game, free or sold | Yes. Section 2(a)(1): "reproduce and Share the Licensed Material, in whole or in part". | Yes. Section 2: "for any purpose whatsoever, including without limitation commercial". | Yes, as part of the game |
| Modify | Yes. Section 2(a)(1): "produce, reproduce, and Share Adapted Material". | Yes | Yes |
| Put raw files in public Git | Yes, with attribution | Yes | **No**. Section 5(a): "you may not Distribute Content on a standalone basis". Sharing with project collaborators is the exception. |
| Put derived files in public Git | Yes, with attribution and a note of changes | Yes | **No**. An edited copy still hands out the content. |
| Attribution | Required in the repository and the game credits. Section 3(a)(1) lists creator, copyright and warranty notices, source link, license link and changes made. | Not required. Record it anyway. | Record the seller, listing and license version |
| Rights of a scanned person | Not licensed. Section 2(b)(1) excludes "publicity, privacy, and/or other similar personality rights", apart from a limited waiver of the licensor's own. | Not cleared. Section 4(c) disclaims responsibility for "clearing rights of other persons". | Not checked. Neither listing says a real person was scanned. |
| Use with AI | No AI-specific clause | No AI-specific clause | Limited for both models. See below. |

Two limits matter in practice:

- CC BY section 2(a)(5) forbids "Effective Technological Measures" that restrict a recipient's licensed rights. Whether encrypted game packages or store DRM breach this is **unresolved**. Ship these assets in unencrypted packages unless that is cleared.
- None of these licenses proves that the uploader owned the work. Provenance has to be judged separately.

### NoAI limits

Both Fab listings say "Allows usage with AI: No" and "Generated with AI: No". This is a reading of [section 16(l)](https://www.fab.com/eula), not legal advice. Under the Standard License, NoAI content may not be used in three ways: in datasets used by generative AI programs, in developing those programs, or "as training inputs" to them. Programs that only operate on the original content, tag it, or give instructions for arranging it are excluded from the definition.

**Rule for this project.** Never put these meshes, textures, previews or renders into an image generator or any training set. This is stricter than the text, which does not name prompts or reference images. ImageGen reference sheets must come from original design notes only. Such a sheet will not match an existing Fab model, so reshape the model to the sheet or record the art signoff that [art.md](art.md#golden-pass) allows for deviations.

| Agent task | Reading of section 16(l) |
| --- | --- |
| Place the model in a level | Fits the arranging exclusion |
| Change scale, material values or weights, or clean up the original | Probably allowed while it only edits the original |
| Compare or review renders | Probably allowed, since nothing new is generated. Use only a service that does not train on its inputs. |
| Generate new geometry or textures from the model | **Unresolved** |

**Owner decision.** Agents may place and adjust both approved models in the game. The table covers the license only. The project rule in [art.md](art.md#golden-pass) still keeps them out of image generators, training sets, public Git and other external tools. Whether agents may also import them and review renders of them is not yet decided, so agents do neither for now. Ask the sellers or Epic before relying on a use the table marks unresolved.

### Rights status by asset

| Asset | Game use | Modify | Raw in public Git | Derived in public Git | Provenance |
| --- | --- | --- | --- | --- | --- |
| Arm, by Just8 | Yes | Yes | Yes | Yes | The author says it is a photoscan of their own arm. Good evidence, not proof. |
| Zombie Male AAB | Yes | Yes | **No** | **No** | Published by Studio New Punch, which sells related zombie packs on Fab. No statement on how the model was made was seen. |
| Flesh Mutant Monster | Yes | Yes | **No** | **No** | Published by Andrey Ryzhko with a Blender source file. No statement on how the model was made was seen. |
| Zombie, by aidenstudios | Unresolved, CC BY if the author confirms | Unresolved, CC BY if the author confirms | Unresolved, CC BY if the author confirms | Unresolved, CC BY if the author confirms | The profile shows other character work, and nothing seen points to a rip. No statement names the base mesh. **Unresolved**. |
| Realistic Human Head, by kuuttisiitonen | Unresolved, CC BY if the author confirms | Unresolved, CC BY if the author confirms | Unresolved, CC BY if the author confirms | Unresolved, CC BY if the author confirms | The author says it began as a CC0 Blender base mesh and was textured in Substance Painter. Sources of the skin detail are **unresolved**. So is likeness: the page never says the face is invented, and several commenters call it by a name. |
| Zombie Head, by jonathanbaker | Yes | Yes | Yes | Yes | The author says it was sculpted in ZBrush and painted in Substance Painter. |
| Blender Studio base meshes | Yes | Yes | Yes | Yes | Published by Blender |
| MPFB core assets | Yes | Yes | Yes | Yes | Published by the project. The listing says asset packs are "CC0 or CC-BY", so check and record the license of each skin, hair or clothing pack before use. Community uploads carry their own licenses. The add-on code is GPL, which is separate from exported assets. |

"Yes" means the published license grants the right, provided the uploader was entitled to grant it.

## What the previews show

These judgements come only from previews opened during this review. The arm, the aidenstudios zombie and the human head were viewed close up in the live 3D viewer. The zombie head was viewed there at its default distance. The two Fab models were judged from still gallery images, not a 3D view. Some faults of the aidenstudios zombie and the human head come from a second viewing during review. No file was tested in Unreal, and no preview shows an environmental wet state or controlled hard light. The notes on wet and hard light are therefore predictions from visible highlights.

| Asset | Skin | Eyes and teeth | Wounds | Cloth | Wet surfaces and hard light |
| --- | --- | --- | --- | --- | --- |
| Arm, by Just8 | Excellent. Pores, creases, knuckle folds, fine hair and nails stay sharp with the hand filling the view. | Not applicable | None | None | Knuckle highlights look natural, though some blow out to white. Check for lighting baked into the color map. |
| Zombie Male AAB | Readable creases and bruising on the face and neck. The scalp and ear are smoother, and the skull outline looks slightly faceted. | Individual stained teeth and a dark mouth. The bright orange eyes look lit from within, which [art.md](art.md#realism-at-arms-length) fails. Replace them. | Clotted cheek and mouth wounds look layered. Some torso wounds look shallow. | An open shirt with folds. Weave was not judged. | Blood is glossier than skin. Broad forehead highlights may turn waxy when wet. |
| Flesh Mutant Monster | Convincing folds and heavy forms. The blood is an even speckle rather than flow from wounds. | No eyes at all. Many thin teeth, ridged gums and a detailed tongue. | Few distinct wounds. The bloody skin is mostly color. | None | The mouth looks convincingly wet. Strong rim light hides some surface detail. |
| Zombie, by aidenstudios | Good shape and mottled decay. Texture softens at head-and-shoulders distance. The default pose shows smearing along the raised arm, a collapsed elbow, overlapping wrist meshes and a faceted outline. | Eyes are flat grey with no visible wet layer. Teeth are dark and hard to read. | Sunken temple, torn mouth and dried blood read well at mid distance. Little real depth up close. | None. The body is bare. | Bright spots are already visible on the scalp. Soft normal detail is likely to look like plastic when wet. A viewer glow hides some edges. |
| Realistic Human Head | Very good facial wrinkles, pores and oily highlights. The scalp and shoulders are clearly smoother than the forehead. | Eyes have iris detail, but the whites are too clean and the lid contact is hard. Teeth were not visible. | None | None | Strong. The nose, lip and lower lid highlights break up believably. |
| Zombie Head, by jonathanbaker | Heavy decay, with an even, pebbled surface that looks sculpted | Blank white eyes. Exposed teeth read clearly. | Exposed nasal cavity and torn lips are convincing | None | Already looks wet, but the shine is too uniform |
| Blender Studio base meshes | Untextured. Only a topology image was opened, on [CG Channel](https://www.cgchannel.com/2023/06/download-blender-studios-free-human-base-meshes/). | Untextured | None | None | Cannot be judged |
| MPFB | A close-up face in the [gallery](https://extensions.blender.org/add-ons/mpfb/) shows skin variation, freckles and fine relief. It is a Cycles render, not Unreal, and does not prove the bar. The full-body image looks much simpler. | Clear iris detail and believable lid contact in the same close-up. Teeth were not visible. | None | Simple | Soft, believable highlights in the close-up. Wet response cannot be judged. |

## Making the free bases good enough

Do this one asset at a time, following the [golden pass](art.md#golden-pass). Measure texture density against the [technical rule](technical.md#surface-and-light-validation) before choosing final map sizes. For the Fab models, follow the [NoAI limits](#noai-limits) and keep every working file in private storage.

**Hands**

1. Retopologize the arm for clean finger bending, then bake the scan detail onto it.
2. Mirror it for the second hand. Change nails, veins, dirt and scars so the pair does not look copied.
3. Remove baked highlights and shading from the color map.
4. Build a rig that matches the project's chosen skeleton. Test the pistol, pump, axe and plank grips for collapsing knuckles.
5. Add a separate sleeve to hide the cut at the elbow.

**All zombies**

1. Keep the rig and proportions where they deform cleanly. Test shoulders, elbows, wrists, neck and jaw through every attack before adding detail.
2. For walkers and runners, replace the eyes with separate eyeballs, a clear cornea and a thin tear line. Cloud and redden them.
3. Model real teeth, gums and a tongue. Give saliva and blood their own roughness.
4. Sculpt wounds with real depth. Separate dry skin, exposed flesh, fresh blood and dried blood by roughness, not only color.
5. Rebake skin at 4096 or higher where the measured screen size needs it, with a tiling pore layer on top.
6. Check the result dry under neutral light first. Then add wetness as a separate layer that darkens porous areas, lowers roughness and gathers in creases.

**Per role**

- **Walker.** Replace the orange eyes on Zombie Male AAB. Slack, uneven posture and full clothing. Model the cloth with thickness at torn edges.
- **Runner.** Keep the build lean. Give it different heads, tighter torn clothing and exposed forearms so it reads in silhouette. Run and dash motion must be sourced or animated.
- **Brute.** Replace the speckled blood with wounds that have depth, and make a second head and wound set.
- **Extra heads.** Start each one from a CC0 head, such as the Blender Studio set. A head with no Fab geometry or texture in it can stay in public Git. One that reuses either cannot.
- **MPFB fallback.** Sculpt the decay and wounds, and bake new skin. Expect this to be the largest job.

If a zombie still fails at 0.5 m after this work, the role stays open. Do not accept it because it was free.

## MetaHuman, the higher realism option

**What it offers.** MetaHuman Creator is part of Unreal Engine and is [free below $1 million in revenue](https://www.metahuman.com/license). It provides rigged bodies with [muscularity, fat and height controls](https://dev.epicgames.com/documentation/metahuman/metahuman-creator-body-params-tool-in-unreal-engine), dedicated [teeth and eye tools](https://dev.epicgames.com/documentation/metahuman/metahuman-creator-materials-tools), and textures up to 8K. The [product page](https://www.metahuman.com/) shows a finished game character with convincing skin, grazes and blood. That is a studio result, not the tool's default. No zombie preset was seen, so plan decay and wounds as original work. Hand close-ups and heavy bodies were not visible in the previews opened.

**Why it is not the default**

- **Hardware.** Epic [recommends](https://dev.epicgames.com/documentation/metahuman/metahuman-hardware-requirements-in-unreal-engine) 32 GB of memory and at least an Apple M2 Ultra on Mac. Assembly can exceed that memory figure.
- **Cloud processing.** Automatic rigging and texture creation [use Epic's servers](https://dev.epicgames.com/documentation/metahuman/getting-started-with-metahuman-creator-in-unreal-engine). Epic says face mesh data is [uploaded and not kept](https://dev.epicgames.com/documentation/metahuman/metahuman-data-use), and that body data stays on the device.
- **Blender round trip.** Epic's [export guide](https://dev.epicgames.com/documentation/metahuman/metahuman-creator-export-tool-in-unreal-engine) names Maya and Houdini, not Blender. Test the round trip before depending on it.

**Rights**

| Question | Status |
| --- | --- |
| Use in a shipped Unreal game | Yes, under the [Unreal Engine EULA](https://www.unrealengine.com/eula/unrealengine). Royalty rules apply above its thresholds. |
| Modify in other software | Yes. Epic's [FAQ](https://www.metahuman.com/license) allows any engine or creative software. |
| Public Git with Unreal 5.8 | **Unresolved**, treat as no. The [previous EULA text](https://www.unrealengine.com/eula/unreal) limits products to object code and source sharing to other licensees. That limit covers products containing Licensed Technology, so it may not reach an exported character. The [FAQ](https://www.metahuman.com/license) says MetaHuman characters and animation are "classed as Non-Engine Products" and that assets can be sold on Fab "as well as on third-party marketplaces". Neither statement clearly allows free public source files. Confirm against the agreement supplied with the installed version. |
| Public Git with Unreal 5.9, used by this project | **Unresolved**, treat as no. [Update 23](https://www.unrealengine.com/eula-change-log/unreal), dated December 10, 2026, allows source-format sharing with anyone if the agreement is included. It does not say whether a customized MetaHuman and its textures count as that technology. |
| Use with generative AI tools | Version dependent. The [change log](https://www.unrealengine.com/eula-change-log/unreal) shows update 21 restricting it and update 22 lifting that restriction. The FAQ still bars using MetaHumans to train AI or build databases. |

Under section 8(a) of the current agreement, each engine version keeps the agreement supplied with it. [Unreal 5.8](https://forums.unrealengine.com/t/unreal-engine-5-8-released/2729274) was released on June 17, 2026, before updates 22 and 23. [Unreal 5.9](https://forums.unrealengine.com/t/unreal-engine-5-9-released/2880274) was released on the same date as update 23.

## Free sources not recommended

| Source | Reason |
| --- | --- |
| [Zombie (Rigged & Animated), by aidenstudios](https://sketchfab.com/3d-models/zombie-rigged-animated-131688807ad444609ed9b2ed572dc4aa) | Tagged CC BY, but elbow and wrist faults in its default pose fail the [deformation bar](art.md#realism-at-arms-length), and its base mesh is unconfirmed. Visual reference only. |
| [Hands model rigged](https://sketchfab.com/3d-models/hands-model-rigged-cbefd9fe847541dd8192e3281adf1bce) | The best-looking ready-rigged hands reviewed: 6,618 triangles, 2048 maps, CC BY. A public comment on the page says they resemble the hands in a commercial game. The author gives no origin. Do not use them unless the author proves authorship. |
| [Zombie (Male 1)](https://sketchfab.com/3d-models/zombie-male-1-f40dda49b8b94f2faedf58679f676763) and its two female variants | Convincing wet blood and cloth, tagged CC BY. The page calls it a Mixamo-only mesh, and its part names resemble Adobe Fuse output. If so, the uploader may not be able to license the raw files. Unresolved. |
| [Realistic Zombie Hitman](https://sketchfab.com/3d-models/realistic-zombie-hitman-8293bad9869e4a4d8a5f864c58b25a40) | Strong face at preview size, tagged CC BY. No origin is given for the face, base or 29 textures. Texture names such as `Std_Skin_Head`, `Std_Nails` and `Std_Tongue` match the default naming in Reallusion Character Creator. If the base came from there, the uploader may not be able to license the raw files. Unresolved. |
| [Fat Zombie](https://sketchfab.com/3d-models/fat-zombie-shaun-of-the-dead-2ab8953a05c94385873c3805d12baf72) | The only rigged heavy zombie examined closely. It copies a film character, so character and likeness rights are unresolved. Face and blood are also too simple. |
| [Fists (2025)](https://sketchfab.com/3d-models/fists-2025-first-person-animations-c7e8f959c4094be991b02213d4e66c20) | The page credits another seller's arm model as its source. The right to relicense it is unproven. |
| [Eric Rigged 001](https://sketchfab.com/3d-models/eric-rigged-001-rigged-3d-business-man-a46bc9f67aaa415bb4f3241eef900e7f) | A clothed scan with 8192 maps, tagged CC BY by the publisher. The publisher's [own terms](https://renderpeople.com/general-terms-and-conditions/) forbid making files available for extraction and forbid offensive use. Which terms govern is unresolved, and it depicts a real person. The publisher also tagged it `noai`. |
| [Zombie Female: Nurse](https://www.fab.com/listings/35246f73-70ca-41ac-816b-55ead87dbcbc) | Free on Fab with three animations. It looks like an older game character in the previews opened. Fab terms keep it out of public Git, and the listing disallows AI use. |
| Other mature-rated free zombies on [Fab](https://www.fab.com/search?q=zombie&is_free=1), including Zombie Mutant | **Not assessed**. Only the two recommended listings were opened. |
| [Mixamo](https://helpx.adobe.com/creative-cloud/faq/mixamo-faq.html) | Adobe allows royalty-free use in games. No official page reviewed grants public sharing of raw files, and an Adobe [community summary](https://community.adobe.com/questions-696/mixamo-faq-licensing-royalties-ownership-eula-and-tos-589400) says it is not allowed. Use it only as a private source of motion. Its characters were not assessed. |

The [Fab Standard License](https://www.fab.com/eula) explains why free does not mean open. Games may include the content, but section 5(a) says "you may not Distribute Content on a standalone basis". The exception covers project collaborators, for example in a private repository. That is why the two recommended Fab models stay private. A public repository would hand out the raw files, and a lightly edited copy would do the same. Some free Fab listings use CC BY instead, so check each one. Others are free only at the Personal tier, which requires $100,000 or less in revenue over the previous 12 months. Confirm the tier shown before adding either model.

## Keeping restricted files out of public Git

The recommended CC BY and CC0 files can live in this repository through Git LFS once provenance is confirmed. The two Fab models cannot. For them, and for any Mixamo or MetaHuman content:

1. Store raw and derived files in a private repository or private storage limited to project collaborators. Never use a public fork, issue attachment, build artifact or public LFS store.
2. Mount them at one ignored folder, such as `Content/Restricted/`. Add the ignore rule before the first file arrives.
3. Keep only a manifest in public Git: asset name, source link, license version, acquisition date, file hash and allowed uses. Do not include download links that carry access tokens.
4. Make the public project build without that folder by falling back to greybox meshes.
5. Treat retopologized, repainted, rebaked and re-rigged versions as restricted too. Editing does not remove the original license.
6. Release only packaged builds that contain the content as part of the game, with terms that forbid extraction.
7. Add a check that fails if a restricted path or known file hash is staged. Removing a file later does not remove it from Git history.

Keep CC BY files separate from restricted ones, so that rules against extraction are never applied to work that must stay reusable.

## Before the first import

- [x] Owner: accept or reject private-only Fab models for the zombie roles. Accepted.
- [ ] Owner: decide whether AI agents may handle the NoAI files or their renders. Agents may place and adjust both models in the game. Import and render review are not yet decided.
- [x] Owner: decide whether an eyeless creature suits the brute. Accepted.
- [ ] Set up the private storage, ignore rule and staging check before any Fab file is acquired.
- [ ] Save each Fab listing's license, NoAI tag, price tier and date at acquisition. Section 16(l) applies the tag as it stood at the time of the transaction.
- [ ] If the aidenstudios zombie is ever used beyond reference, ask the author to confirm the base mesh and texture sources and that CC BY covers all of them.
- [ ] If the kuuttisiitonen head is needed, ask the author which skin sources were used and whether it depicts a real person. Get a likeness release if it does.
- [ ] Save the source page, license tag and date next to each file's hash. CC BY 4.0 grants are irrevocable, but a page can change or disappear.
- [ ] Add an attribution file with the section 3(a)(1) details, and the same credits in the game.
- [ ] Test each Fab model's import into Unreal 5.9 in a copy of the project, including materials, rig, retargeting and morph targets.
- [ ] Open each file in a clean scene. Record the real format, scale, triangle counts, maps, bones, shape keys and animations.
- [ ] Render the chosen models dry under neutral light, then dry under grazing light, then wet, at 0.35 m for the hands and 0.5 m for the zombie. Decide from those images.
- [ ] Decide whether MetaHuman is worth stronger hardware and private storage.
