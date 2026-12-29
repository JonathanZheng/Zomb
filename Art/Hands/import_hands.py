"""Unreal Python commandlet. Build the hand assets in /Game/Hands. ZOMB_STAGE holds the FBX and PNG files."""

import os
from pathlib import Path

import unreal as u

stage = Path(os.environ["ZOMB_STAGE"])
tools = u.AssetToolsHelpers.get_asset_tools()
assets = u.EditorAssetLibrary
lib = u.MaterialEditingLibrary
folder = "/Game/Hands"


def put(obj, **props):
    for key, value in props.items():
        obj.set_editor_property(key, value)
    return obj


def load(path):
    task = put(u.AssetImportTask(), filename=str(path), destination_path=folder, automated=True, replace_existing=True, save=False)
    if path.suffix == ".fbx":
        options = put(
            u.FbxImportUI(),
            import_materials=False,
            import_textures=False,
            import_as_skeletal=True,
            import_mesh=True,
            import_animations=False,
            create_physics_asset=False,
            mesh_type_to_import=u.FBXImportType.FBXIT_SKELETAL_MESH,
        )
        put(
            options.skeletal_mesh_import_data,
            normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS,
            vertex_color_import_option=u.VertexColorImportOption.REPLACE,
            import_morph_targets=False,
        )
        task.options = options
    tools.import_asset_tasks([task])
    return next(o for o in task.get_objects() if not isinstance(o, u.Skeleton))


KINDS = {"BC": ("DEFAULT", "COLOR"), "N": ("NORMALMAP", "NORMAL"), "M": ("MASKS", "MASKS")}
textures = {}
for path in sorted(stage.glob("T_Hand*.png")):
    compression, sampler = KINDS[path.stem.rsplit("_", 1)[1]]
    textures[path.stem] = put(
        load(path),
        compression_settings=getattr(u.TextureCompressionSettings, "TC_" + compression),
        srgb=sampler == "COLOR",
        never_stream=True,
    )
    assert assets.save_loaded_asset(textures[path.stem], False)


def new(name, kind, factory):
    if assets.does_asset_exist(f"{folder}/{name}"):
        return assets.load_asset(f"{folder}/{name}")
    return tools.create_asset(name, folder, kind, factory)


profile = new("SSP_HandSkin", u.SubsurfaceProfile, u.SubsurfaceProfileFactory())
settings = profile.get_editor_property("settings")
put(
    settings,
    enable_burley=True,
    enable_mean_free_path=True,
    mean_free_path_distance=0.085,
    world_unit_scale=0.10,
    surface_albedo=u.LinearColor(0.62, 0.38, 0.28, 1),
    mean_free_path_color=u.LinearColor(1.0, 0.42, 0.26, 1),
    tint=u.LinearColor(1, 1, 1, 1),
    roughness0=0.85,
    roughness1=1.25,
    lobe_mix=0.80,
)
put(profile, settings=settings)
assert assets.save_loaded_asset(profile, False)


def graph(name):
    material = new(name, u.Material, u.MaterialFactoryNew())
    lib.delete_all_material_expressions(material)
    put(material, used_with_skeletal_mesh=True)

    def node(kind, **props):
        return put(lib.create_material_expression(material, getattr(u, "MaterialExpression" + kind)), **props)

    def sample(kind, texture):
        return node(
            "TextureSampleParameter2D",
            parameter_name=kind,
            texture=textures[texture],
            sampler_type=getattr(u.MaterialSamplerType, "SAMPLERTYPE_" + KINDS[kind][1]),
        )

    def link(a, out, b, pin):
        assert lib.connect_material_expressions(a, out, b, pin), (a, pin)

    def give(a, out, prop):
        assert lib.connect_material_property(a, out, getattr(u.MaterialProperty, "MP_" + prop)), prop

    return material, node, sample, link, give


skin, node, sample, link, give = graph("M_HandSkin")
put(skin, shading_model=u.MaterialShadingModel.MSM_SUBSURFACE_PROFILE, subsurface_profile=profile)
give(sample("BC", "T_HandSkinRight_BC"), "", "BASE_COLOR")
give(sample("N", "T_HandSkin_N"), "", "NORMAL")
masks = sample("M", "T_HandSkin_M")
give(masks, "R", "AMBIENT_OCCLUSION")
give(masks, "G", "ROUGHNESS")
scatter = node("LinearInterpolate", const_a=0.55, const_b=1.0)
link(masks, "B", scatter, "Alpha")
give(scatter, "", "OPACITY")
give(node("Constant", r=0.38), "", "SPECULAR")
lib.recompile_material(skin)
assert assets.save_loaded_asset(skin, False)

cloth, node, sample, link, give = graph("M_HandSleeve")
folds = node("VertexColor")
shade = node("LinearInterpolate", const_a=0.35, const_b=1.0)
link(folds, "R", shade, "Alpha")
worn = node("LinearInterpolate", const_a=1.0, const_b=1.35)
link(folds, "G", worn, "Alpha")
both = node("Multiply")
link(shade, "", both, "A")
link(worn, "", both, "B")
color = node("Multiply")
link(sample("BC", "T_HandSleeve_BC"), "", color, "A")
link(both, "", color, "B")
give(color, "", "BASE_COLOR")
give(sample("N", "T_HandSleeve_N"), "", "NORMAL")
give(node("Constant", r=0.92), "", "ROUGHNESS")
give(node("Constant", r=0.25), "", "SPECULAR")
give(folds, "R", "AMBIENT_OCCLUSION")
lib.recompile_material(cloth)
assert assets.save_loaded_asset(cloth, False)

for side in ("Right", "Left"):
    tone = new("MI_HandSkin" + side, u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
    lib.set_material_instance_parent(tone, skin)
    assert lib.set_material_instance_texture_parameter_value(tone, "BC", textures[f"T_HandSkin{side}_BC"])
    lib.update_material_instance(tone)
    assert assets.save_loaded_asset(tone, False)
    mesh = load(stage / f"SK_Hand{side}.fbx")
    # Items of a struct array are copies, so the whole list has to be set again.
    slots = list(mesh.get_editor_property("materials"))
    for slot in slots:
        name = str(slot.get_editor_property("imported_material_slot_name"))
        put(slot, material_interface=tone if "Skin" in name else cloth)
    put(mesh, materials=slots)
    assert {s.material_interface.get_name() for s in mesh.get_editor_property("materials")} == {tone.get_name(), cloth.get_name()}
    skeleton = mesh.get_editor_property("skeleton")
    u.log(f"HANDS {mesh.get_name()} {mesh.get_bounds()} slots {[str(s.get_editor_property('imported_material_slot_name')) for s in slots]}")
    assert assets.save_loaded_asset(mesh, False) and assets.save_loaded_asset(skeleton, False)
