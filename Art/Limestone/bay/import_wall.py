"""Unreal Python commandlet. Build the limestone assets in /Game/Caen."""
from pathlib import Path

import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())) / "Art/Limestone/bay"
tools = u.AssetToolsHelpers.get_asset_tools()
assets = u.EditorAssetLibrary
folder = "/Game/Caen"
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
    u.log("Caen import " + obj.get_path_name())
    return obj


def mesh_lods(mesh):
    settings = [put(u.StaticMeshReductionSettings(), percent_triangles=p, screen_size=s)
                for p, s in [(1., 1.), (.47, .51), (.21, .24)]]
    editor.set_lods(mesh, put(u.StaticMeshReductionOptions(), auto_compute_lod_screen_size=False,
                              reduction_settings=settings))
    editor.remove_collisions(mesh)
    editor.add_simple_collisions(mesh, u.ScriptCollisionShapeType.BOX)
    u.log(f"Caen bounds {mesh.get_name()} {mesh.get_bounding_box()} LODs {editor.get_lod_count(mesh)} "
          f"boxes {editor.get_simple_collision_count(mesh)}")
    assert editor.get_lod_count(mesh) == 3 and editor.get_simple_collision_count(mesh) == 1


def material():
    lib = u.MaterialEditingLibrary
    path = folder + "/M_Caen"
    if assets.does_asset_exist(path):
        raise RuntimeError("Move Content/Caen out of the project before starting the commandlet.")
    mat = tools.create_asset("M_Caen", folder, u.Material, u.MaterialFactoryNew())

    def node(kind, **kwargs):
        return put(lib.create_material_expression(mat, getattr(u, "MaterialExpression"+kind)), **kwargs)

    def wire(value, target, pin):
        if isinstance(value, (int, float)):
            value = node("Constant", r=float(value))
        obj, output = value if isinstance(value, tuple) else (value, "")
        assert lib.connect_material_expressions(obj, output, target, pin), (obj, output, target, pin)

    def math(op, a, b):
        expr = node(op)
        wire(a, expr, "A")
        wire(b, expr, "B")
        return expr

    def mul(a, b):
        return math("Multiply", a, b)

    def sub(a, b):
        return math("Subtract", a, b)

    def output(expr, prop, channel=""):
        assert lib.connect_material_property(expr, channel, getattr(u.MaterialProperty, "MP_"+prop))

    def texture(name, compression, sampler):
        tex = load(root / "maps" / (name+".png"))
        put(tex, compression_settings=getattr(u.TextureCompressionSettings, "TC_"+compression),
            srgb=sampler == "COLOR", never_stream=False)
        if name.endswith("Patina"):
            put(tex, address_x=u.TextureAddress.TA_CLAMP, address_y=u.TextureAddress.TA_CLAMP)
        assert assets.save_loaded_asset(tex, False)
        return node("TextureSample", texture=tex,
                    sampler_type=getattr(u.MaterialSamplerType, "SAMPLERTYPE_"+sampler))

    base = texture("T_Caen_BC", "DEFAULT", "COLOR")
    normal = texture("T_Caen_N", "NORMALMAP", "NORMAL")
    orm = texture("T_Caen_ORM", "MASKS", "MASKS")
    glaze = texture("T_Caen_Patina", "MASKS", "MASKS")
    wire(node("TextureCoordinate", coordinate_index=1), glaze, "UVs")
    fines = node("ComponentMask", r=True, g=False, b=False, a=False)
    wire(node("TextureCoordinate", coordinate_index=2), fines, "")
    output(mul(base, mul((glaze, "R"), mul(2, fines))), "BASE_COLOR")
    output(math("Add", (orm, "G"), sub((glaze, "G"), .5)), "ROUGHNESS")
    output(orm, "AMBIENT_OCCLUSION", "R")
    soften = node("LinearInterpolate")
    wire(node("Constant3Vector", constant=u.LinearColor(0, 0, 1, 1)), soften, "A")
    wire(normal, soften, "B")
    wire(.68, soften, "Alpha")
    direction = node("Normalize")
    wire(soften, direction, "")
    output(direction, "NORMAL")
    lib.layout_material_expressions(mat)
    assert assets.save_loaded_asset(mat, False)
    return mat


stone = material()
files = sorted((root.parents[2] / "Saved/Stone").glob("SM_Caen_*.fbx"))
assert len(files) == 24
for path in files:
    mesh = load(path)
    mesh_lods(mesh)
    mesh.set_material(0, stone)
    assert assets.save_loaded_asset(mesh, False)
