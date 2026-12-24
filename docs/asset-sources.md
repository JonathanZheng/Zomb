# Zomb | Hands and Zombie Model Sources

[Art direction](art.md) · [Technical design](technical.md)

**Scope.** Free assets only, by owner decision. Every recommendation costs nothing. Paid, non-commercial, editorial-only and trial assets are excluded, as is anything that shows signs of being ripped or reuploaded. Nothing was bought, downloaded or uploaded, and no account was used. File facts come from the source page or its public API. This is a research record, not legal advice.

## Recommendation

| Role | Recommended | Fallback | Price | Meets the close-up bar as published? |
| --- | --- | --- | --- | --- |
| First-person hands | [Arm, by Just8](https://sketchfab.com/3d-models/arm-76c7f128c3fd427ca939c3050ae95e26) | [Blender Studio Human Base Meshes](https://www.blender.org/download/demo-files/), realistic hand | Free | Surface yes. It is one unrigged arm in one pose. |
| Walker | [Zombie (Rigged & Animated), by aidenstudios](https://sketchfab.com/3d-models/zombie-rigged-animated-131688807ad444609ed9b2ed572dc4aa) | Blender Studio realistic male body with the [Realistic Human Head, by kuuttisiitonen](https://sketchfab.com/3d-models/realistic-human-head-329a051ef9ae4e24a941f879009fe7bd) | Free | No |
| Runner | The same aidenstudios zombie, kept lean, with a different head and clothing | Same as the walker fallback | Free | No |
| Brute | The same aidenstudios zombie, enlarged with its body shape keys and resculpted | Heavy body made with [MPFB](https://extensions.blender.org/add-ons/mpfb/) | Free | No. No suitable free brute was found. |

**Plain answer on realism.** The hand scan is good enough to build on. No free zombie reviewed is highly realistic at arm's length without more work. The recommended zombie is the best mix of a clear license tag, a working rig and useful shape keys. It needs the [Blender work below](#making-the-free-bases-good-enough) before it can pass the [golden pass](art.md#golden-pass).

One shared zombie base means one skeleton, one skin workflow and one set of attributions. The cost is visible repetition, so each role needs its own head, silhouette and clothing.

[MetaHuman](https://www.metahuman.com/license) is the strongest free route for skin, eyes and teeth, but it is not the default here. It needs stronger hardware and private storage. See [MetaHuman](#metahuman-the-higher-realism-option).

## Shortlist details

Triangle counts and texture sizes are for the converted glTF that Sketchfab lists. The original upload may differ. Sketchfab downloads need a free account, since an anonymous request is refused.

| Asset | Files | Triangles | Textures | Rig and animation |
| --- | --- | ---: | --- | --- |
| Arm, by Just8 | Original upload, glTF, GLB, USDZ | 87,808 | 3 maps, up to 4096 | None |
| Zombie, by aidenstudios | Original upload, glTF, GLB, USDZ | 19,508 | 13 maps, up to 2048 | Rigged, with idle, walk and attack. The author also lists shape keys for the mouth, eyes, dimensions and body and face fat. |
| Realistic Human Head, by kuuttisiitonen | Original upload, glTF, GLB, USDZ | 194,376 | 6 maps, up to 4096 | None. Teeth and gums are included but untextured. |
| [Zombie Head, by jonathanbaker](https://sketchfab.com/3d-models/zombie-head-f9598fedee9f43ad9c8e90345aef1590) | Original upload, glTF, GLB, USDZ | 241,274 | 18 maps, up to 2048 | None. Wound and decay reference, or a donor head. |
| Blender Studio Human Base Meshes v1.4.1 | Blender file, 49 MB | Not checked | None seen | Not checked |
| MPFB core assets | Blender add-on | Not checked | CC0 skin packs, sizes not checked | Not checked |

Unknown until a file is opened: original file format, bone names, scale, UV layout, map types, and whether the shape keys and all three animations survive in the download.

## License terms

### Terms of the recommended sources

Every recommended Sketchfab item is tagged [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/legalcode.en). The Blender Studio bundle is listed as [CC0](https://creativecommons.org/publicdomain/zero/1.0/legalcode.en). MakeHuman states that [all core assets for MPFB are CC0](https://static.makehumancommunity.org/about/license.html).

| Right | CC BY 4.0 | CC0 1.0 |
| --- | --- | --- |
| Ship in a game, free or sold | Yes. Section 2(a)(1): "reproduce and Share the Licensed Material, in whole or in part". | Yes. Section 2: "for any purpose whatsoever, including without limitation commercial". |
| Modify | Yes. Section 2(a)(1): "produce, reproduce, and Share Adapted Material". | Yes |
| Put raw files in public Git | Yes, with attribution | Yes |
| Put derived files in public Git | Yes, with attribution and a note of changes | Yes |
| Attribution | Required in the repository and the game credits. Section 3(a)(1) lists creator, copyright and warranty notices, source link, license link and changes made. | Not required. Record it anyway. |
| Rights of a scanned person | Not licensed. Section 2(b)(1) excludes "publicity, privacy, and/or other similar personality rights", apart from a limited waiver of the licensor's own. | Not cleared. Section 4(c) disclaims responsibility for "clearing rights of other persons". |

Two limits matter in practice:

- CC BY section 2(a)(5) forbids "Effective Technological Measures" that restrict a recipient's licensed rights. Whether encrypted game packages or store DRM breach this is **unresolved**. Ship these assets in unencrypted packages unless that is cleared.
- Neither license guarantees that the uploader owned the work. Provenance has to be judged separately.

### Rights status by asset

| Asset | Game use | Modify | Raw in public Git | Derived in public Git | Provenance |
| --- | --- | --- | --- | --- | --- |
| Arm, by Just8 | Yes | Yes | Yes | Yes | The author says it is a photoscan of their own arm. Good evidence, not proof. |
| Zombie, by aidenstudios | Yes | Yes | Yes | Yes | The profile shows other character work, and nothing seen points to a rip. No statement names the base mesh. **Unresolved** until the author confirms it. |
| Realistic Human Head, by kuuttisiitonen | Yes | Yes | Yes | Yes | The author says it began as a CC0 Blender base mesh and was textured in Substance Painter. Sources of the skin detail are **unresolved**. |
| Zombie Head, by jonathanbaker | Yes | Yes | Yes | Yes | The author says it was sculpted in ZBrush and painted in Substance Painter. |
| Blender Studio base meshes | Yes | Yes | Yes | Yes | Published by Blender |
| MPFB core assets | Yes | Yes | Yes | Yes | Published by the project. Community uploads carry their own licenses. |

"Yes" means the published license grants the right, provided the uploader was entitled to grant it.

## What the previews show

These judgements come only from previews opened during this review. The arm, the aidenstudios zombie and the human head were viewed close up in the live 3D viewer. The zombie head was viewed there at its default distance. No file was tested in Unreal, and no preview shows a wet surface or controlled hard light. The notes on wet and hard light are therefore predictions from visible highlights.

| Asset | Skin | Eyes and teeth | Wounds | Cloth | Wet surfaces and hard light |
| --- | --- | --- | --- | --- | --- |
| Arm, by Just8 | Excellent. Pores, creases, knuckle folds, fine hair and nails stay sharp with the hand filling the view. | Not applicable | None | None | Knuckle highlights look natural, though some blow out to white. Check for lighting baked into the color map. |
| Zombie, by aidenstudios | Good shape and mottled decay. Texture softens at head-and-shoulders distance. | Eyes are flat grey with no visible wet layer. Teeth are dark and hard to read. | Sunken temple, torn mouth and dried blood read well at mid distance. Little real depth up close. | None. The body is bare. | Bright spots are already visible on the scalp. Soft normal detail is likely to look like plastic when wet. A viewer glow hides some edges. |
| Realistic Human Head | Very good wrinkles, pores and oily highlights | Eyes have iris detail, but the whites are too clean and the lid contact is hard. Teeth were not visible. | None | None | Strong. The nose, lip and lower lid highlights break up believably. |
| Zombie Head, by jonathanbaker | Heavy decay, with an even, pebbled surface that looks sculpted | Blank white eyes. Exposed teeth read clearly. | Exposed nasal cavity and torn lips are convincing | None | Already looks wet, but the shine is too uniform |
| Blender Studio base meshes | Untextured. Only a topology image was opened, on [CG Channel](https://www.cgchannel.com/2023/06/download-blender-studios-free-human-base-meshes/). | Untextured | None | None | Cannot be judged |
| MPFB | The one image opened looks like a simulation game character, well below the bar | Too small to judge | None | Simple | Cannot be judged. Use it for body shape only. |

## Making the free bases good enough

Do this in Blender, one asset at a time, following the [golden pass](art.md#golden-pass). Measure texture density against the [technical rule](technical.md#surface-and-light-validation) before choosing final map sizes.

**Hands**

1. Retopologize the arm for clean finger bending, then bake the scan detail onto it.
2. Mirror it for the second hand. Change nails, veins, dirt and scars so the pair does not look copied.
3. Remove baked highlights and shading from the color map.
4. Build a rig that matches the project's chosen skeleton. Test the pistol, pump, axe and plank grips for collapsing knuckles.
5. Add a separate sleeve to hide the cut at the elbow.

**All zombies**

1. Keep the rig and proportions. Rebuild the head and hands at higher detail, since those come closest to the camera.
2. Replace the eyes with separate eyeballs, a clear cornea and a thin tear line. Cloud and redden them.
3. Model real teeth, gums and a tongue. Give saliva and blood their own roughness.
4. Sculpt wounds with real depth. Separate dry skin, exposed flesh, fresh blood and dried blood by roughness, not only color.
5. Rebake skin at 4096 or higher where the measured screen size needs it, with a tiling pore layer on top.
6. Check the result dry under neutral light first. Then add wetness as a separate layer that darkens porous areas, lowers roughness and gathers in creases.

**Per role**

- **Walker.** Slack, uneven posture and full clothing. Model the cloth in Blender with thickness at torn edges.
- **Runner.** Keep the lean build. Give it a different head, tighter torn clothing and exposed forearms so it reads in silhouette. A run and dash must be animated, since only idle, walk and attack are listed.
- **Brute.** Use the body fat and dimension keys as a start, then resculpt the neck, shoulders, back and forearms. Scaling alone will stretch the texture and look like a large walker. If the download lacks the keys, use the MPFB fallback body. Bake new skin for the final shape. Expect this to be the largest job.

If a zombie still fails at one metre after this work, the role stays open. Do not accept it because it was free.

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
| Public Git with Unreal 5.8 | Treat as **no**. The [previous EULA text](https://www.unrealengine.com/eula/unreal) limits products to object code and source sharing to other licensees. Confirm against the agreement supplied with the installed version. |
| Public Git with Unreal 5.9 | **Unresolved**. [Update 23](https://www.unrealengine.com/eula-change-log/unreal), dated December 10, 2026, allows source-format sharing with anyone if the agreement is included. It does not say whether a customized MetaHuman and its textures count as that technology. |
| Use with generative AI tools | Version dependent. The [change log](https://www.unrealengine.com/eula-change-log/unreal) shows update 21 restricting it and update 22 lifting that restriction. The FAQ still bars using MetaHumans to train AI or build databases. |

Under section 8(a) of the current agreement, each engine version keeps the agreement supplied with it. [Unreal 5.8](https://forums.unrealengine.com/t/unreal-engine-5-8-released/2729274) was released on June 17, 2026, before updates 22 and 23. [Unreal 5.9](https://forums.unrealengine.com/t/unreal-engine-5-9-released/2880274) was released on the same date as update 23.

## Free sources not recommended

| Source | Reason |
| --- | --- |
| [Hands model rigged](https://sketchfab.com/3d-models/hands-model-rigged-cbefd9fe847541dd8192e3281adf1bce) | The best-looking ready-rigged hands reviewed: 6,618 triangles, 2048 maps, CC BY. A public comment on the page says they resemble the hands in a commercial game. The author gives no origin. Do not use them unless the author proves authorship. |
| [Zombie (Male 1)](https://sketchfab.com/3d-models/zombie-male-1-f40dda49b8b94f2faedf58679f676763) and its two female variants | Convincing wet blood and cloth, tagged CC BY. The page calls it a Mixamo-only mesh, and its part names resemble Adobe Fuse output. If so, the uploader may not be able to license the raw files. Unresolved. |
| [Realistic Zombie Hitman](https://sketchfab.com/3d-models/realistic-zombie-hitman-8293bad9869e4a4d8a5f864c58b25a40) | Strong face at preview size, tagged CC BY. No origin is given for the face, base or 29 textures. Unresolved. |
| [Fat Zombie](https://sketchfab.com/3d-models/fat-zombie-shaun-of-the-dead-2ab8953a05c94385873c3805d12baf72) | The only rigged heavy zombie examined closely. It copies a film character, so character and likeness rights are unresolved. Face and blood are also too simple. |
| [Fists (2025)](https://sketchfab.com/3d-models/fists-2025-first-person-animations-c7e8f959c4094be991b02213d4e66c20) | The page credits another seller's arm model as its source. The right to relicense it is unproven. |
| [Eric Rigged 001](https://sketchfab.com/3d-models/eric-rigged-001-rigged-3d-business-man-a46bc9f67aaa415bb4f3241eef900e7f) | A clothed scan with 8192 maps, tagged CC BY by the publisher. The publisher's [own terms](https://renderpeople.com/general-terms-and-conditions/) forbid making files available for extraction and forbid offensive use. Which terms govern is unresolved, and it depicts a real person. |
| [Zombie Female: Nurse](https://www.fab.com/listings/35246f73-70ca-41ac-816b-55ead87dbcbc) | Free on Fab with three animations. It looks like an older game character in the previews opened. Fab terms keep it out of public Git, and the listing disallows AI use. |
| Mature-rated free zombies on [Fab](https://www.fab.com/search?q=zombie&is_free=1), including Zombie Male AAB and Zombie Mutant | Previews and details need an Epic login, so they were **not assessed**. They are the best remaining lead for a better free zombie. |
| [Mixamo](https://helpx.adobe.com/creative-cloud/faq/mixamo-faq.html) | Adobe allows royalty-free use in games. No official page reviewed grants public sharing of raw files, and an Adobe [community summary](https://community.adobe.com/questions-696/mixamo-faq-licensing-royalties-ownership-eula-and-tos-589400) says it is not allowed. Use it only as a private source of motion. Its characters were not assessed. |

The [Fab Standard License](https://www.fab.com/eula) explains why free does not mean open. Games may include the content, but section 5(a) says "you may not Distribute Content on a standalone basis". The exception covers project collaborators, for example in a private repository. A public repository would hand out the raw files, and a lightly edited copy would do the same. Some free Fab listings use CC BY instead, so check each one. Others are free only at the Personal tier, which requires $100,000 or less in revenue over the previous 12 months.

## Keeping restricted files out of public Git

The recommended CC BY and CC0 files can live in this repository through Git LFS once provenance is confirmed. If the project later uses Fab, Mixamo or MetaHuman content:

1. Store raw and derived files in a private repository or private storage limited to project collaborators. Never use a public fork, issue attachment, build artifact or public LFS store.
2. Mount them at one ignored folder, such as `Content/Restricted/`. Add the ignore rule before the first file arrives.
3. Keep only a manifest in public Git: asset name, source link, license version, acquisition date, file hash and allowed uses. Do not include download links that carry access tokens.
4. Make the public project build without that folder by falling back to greybox meshes.
5. Treat retopologized, repainted, rebaked and re-rigged versions as restricted too. Editing does not remove the original license.
6. Release only packaged builds that contain the content as part of the game, with terms that forbid extraction.
7. Add a check that fails if a restricted path or known file hash is staged. Removing a file later does not remove it from Git history.

Keep CC BY files separate from restricted ones, so that rules against extraction are never applied to work that must stay reusable.

## Before the first import

- [ ] Ask aidenstudios to confirm the base mesh and texture sources and that CC BY covers all of them.
- [ ] Ask kuuttisiitonen which skin sources were used, if that head is needed.
- [ ] Save the source page, license tag and date next to each file's hash. CC BY 4.0 grants are irrevocable, but a page can change or disappear.
- [ ] Add an attribution file with the section 3(a)(1) details, and the same credits in the game.
- [ ] Open the files in a clean Blender scene. Record the real format, scale, triangle counts, maps, bones, shape keys and animations.
- [ ] Render both recommended models dry under neutral light, then wet under grazing light, at one metre. Decide from those images.
- [ ] Decide whether to sign in to Fab to assess the mature-rated free zombies.
- [ ] Decide whether MetaHuman is worth stronger hardware and private storage.
