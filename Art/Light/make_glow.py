"""Unreal Python commandlet. Build the light source material in /Game/Light."""
import unreal as u

lib = u.MaterialEditingLibrary
path = "/Game/Light/M_Glow"
if u.EditorAssetLibrary.does_asset_exist(path):
    mat = u.EditorAssetLibrary.load_asset(path)
    lib.delete_all_material_expressions(mat)
else:
    mat = u.AssetToolsHelpers.get_asset_tools().create_asset("M_Glow", "/Game/Light", u.Material, u.MaterialFactoryNew())
mat.set_editor_property("used_with_instanced_static_meshes", True)

color = lib.create_material_expression(mat, u.MaterialExpressionVectorParameter, -500, 0)
color.set_editor_property("parameter_name", "Color")
color.set_editor_property("default_value", u.LinearColor(.5, .5, .5, 1))
glow = lib.create_material_expression(mat, u.MaterialExpressionScalarParameter, -500, 250)
glow.set_editor_property("parameter_name", "Glow")
rough = lib.create_material_expression(mat, u.MaterialExpressionConstant, -250, 350)
rough.set_editor_property("r", .35)
light = lib.create_material_expression(mat, u.MaterialExpressionMultiply, -250, 200)
assert lib.connect_material_expressions(color, "", light, "A")
assert lib.connect_material_expressions(glow, "", light, "B")
assert lib.connect_material_property(color, "", u.MaterialProperty.MP_BASE_COLOR)
assert lib.connect_material_property(light, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
assert lib.connect_material_property(rough, "", u.MaterialProperty.MP_ROUGHNESS)
assert u.EditorAssetLibrary.save_loaded_asset(mat, False)
