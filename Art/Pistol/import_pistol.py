"""Unreal Python commandlet. Build the pistol assets in /Game/Pistol."""
from pathlib import Path

import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())) / "Art/Pistol"
tools = u.AssetToolsHelpers.get_asset_tools()
assets = u.EditorAssetLibrary
folder = "/Game/Pistol"
editor = u.get_default_object(u.StaticMeshEditorSubsystem)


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
    u.log("Pistol import " + obj.get_path_name())
    return obj


lib = u.MaterialEditingLibrary
mat = tools.create_asset("M_Pistol", folder, u.Material, u.MaterialFactoryNew())
for suffix, compression, sampler, outputs in [
    ("BC", "DEFAULT", "COLOR", [("", "BASE_COLOR")]),
    ("N", "NORMALMAP", "NORMAL", [("", "NORMAL")]),
    ("RM", "MASKS", "MASKS", [("R", "ROUGHNESS"), ("G", "METALLIC")]),
]:
    tex = load(root / f"T_Pistol_{suffix}.png")
    put(tex, compression_settings=getattr(u.TextureCompressionSettings, "TC_" + compression),
        srgb=sampler == "COLOR", never_stream=True)
    assert assets.save_loaded_asset(tex, False)
    sample = put(lib.create_material_expression(mat, u.MaterialExpressionTextureSample),
                 texture=tex, sampler_type=getattr(u.MaterialSamplerType, "SAMPLERTYPE_" + sampler))
    for channel, prop in outputs:
        assert lib.connect_material_property(sample, channel, getattr(u.MaterialProperty, "MP_" + prop))

lib.layout_material_expressions(mat)
assert assets.save_loaded_asset(mat, False)
for path in sorted(root.glob("SM_*.fbx")):
    mesh = load(path)
    settings = [put(u.StaticMeshReductionSettings(), percent_triangles=p, screen_size=s)
                for p, s in [(1., 1.), (.5, .085), (.2, .035)]]
    editor.set_lods(mesh, put(u.StaticMeshReductionOptions(), auto_compute_lod_screen_size=False,
                              reduction_settings=settings))
    assert editor.get_lod_count(mesh) == 3
    editor.remove_collisions(mesh)
    mesh.set_material(0, mat)
    u.log(f"Weapon bounds {mesh.get_name()} {mesh.get_bounding_box()}")
    assert assets.save_loaded_asset(mesh, False)
