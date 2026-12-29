"""Unreal Python commandlet. Build the shotgun assets in /Game/Shotgun. ZOMB_STAGE holds the FBX and PNG files."""
import os
from pathlib import Path

import unreal as u

stage = Path(os.environ["ZOMB_STAGE"])
tools = u.AssetToolsHelpers.get_asset_tools()
assets = u.EditorAssetLibrary
lib = u.MaterialEditingLibrary
editor = u.get_default_object(u.StaticMeshEditorSubsystem)
folder = "/Game/Shotgun"


def put(obj, **props):
    for key, value in props.items():
        obj.set_editor_property(key, value)
    return obj


def load(path):
    task = put(u.AssetImportTask(), filename=str(path), destination_path=folder,
               automated=True, replace_existing=True, save=False)
    if path.suffix == ".fbx":
        options = put(u.FbxImportUI(), import_materials=False, import_textures=False,
                      import_as_skeletal=False, import_mesh=True)
        put(options.static_mesh_import_data, combine_meshes=True, auto_generate_collision=False,
            generate_lightmap_u_vs=False, normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
        task.options = options
    tools.import_asset_tasks([task])
    obj = task.get_objects()[0]
    # The import path would publish a local folder name.
    obj.get_editor_property("asset_import_data").scripted_add_filename("", 0, "")
    return obj


KINDS = [
    ("BC", "DEFAULT", "COLOR", [("", "BASE_COLOR")]),
    ("N", "NORMALMAP", "NORMAL", [("", "NORMAL")]),
    ("RM", "MASKS", "MASKS", [("R", "ROUGHNESS"), ("G", "METALLIC")]),
]
textures = {}
for path in sorted(stage.glob("T_Shotgun*.png")):
    kind = path.stem.rsplit("_", 1)[1]
    compression, sampler = next((k[1], k[2]) for k in KINDS if k[0] == kind)
    tex = put(load(path), compression_settings=getattr(u.TextureCompressionSettings, "TC_" + compression),
              srgb=sampler == "COLOR", never_stream=True)
    assert assets.save_loaded_asset(tex, False)
    textures[path.stem] = tex

base = tools.create_asset("M_Shotgun", folder, u.Material, u.MaterialFactoryNew())
for kind, _, sampler, outputs in KINDS:
    sample = put(lib.create_material_expression(base, u.MaterialExpressionTextureSampleParameter2D),
                 parameter_name=kind, texture=textures["T_ShotgunBody_" + kind],
                 sampler_type=getattr(u.MaterialSamplerType, "SAMPLERTYPE_" + sampler))
    for channel, prop in outputs:
        assert lib.connect_material_property(sample, channel, getattr(u.MaterialProperty, "MP_" + prop))
lib.layout_material_expressions(base)
lib.recompile_material(base)
assert assets.save_loaded_asset(base, False)

materials = {}
for name in ("Body", "Bolt", "Pump", "Stock", "Barrel", "Shell"):
    skin = tools.create_asset("MI_Shotgun" + name, folder, u.MaterialInstanceConstant,
                              u.MaterialInstanceConstantFactoryNew())
    lib.set_material_instance_parent(skin, base)
    for kind, *_ in KINDS:
        assert lib.set_material_instance_texture_parameter_value(skin, kind, textures[f"T_Shotgun{name}_{kind}"])
    if name == "Shell":  # The fired hull is open at the mouth.
        put(skin, base_property_overrides=put(u.MaterialInstanceBasePropertyOverrides(),
                                              override_two_sided=True, two_sided=True))
    lib.update_material_instance(skin)
    assert assets.save_loaded_asset(skin, False)
    materials["Shotgun" + name] = skin

for path in sorted(stage.glob("SM_Shotgun*.fbx")):
    mesh = load(path)
    settings = [put(u.StaticMeshReductionSettings(), percent_triangles=p, screen_size=s)
                for p, s in [(1., 1.), (.5, .15), (.2, .05)]]
    editor.set_lods(mesh, put(u.StaticMeshReductionOptions(), auto_compute_lod_screen_size=False,
                              reduction_settings=settings))
    assert editor.get_lod_count(mesh) == 3
    editor.remove_collisions(mesh)
    for index, slot in enumerate(mesh.get_editor_property("static_materials")):
        mesh.set_material(index, materials[str(slot.get_editor_property("imported_material_slot_name"))])
    u.log(f"Weapon bounds {mesh.get_name()} {mesh.get_bounding_box()}")
    assert assets.save_loaded_asset(mesh, False)
