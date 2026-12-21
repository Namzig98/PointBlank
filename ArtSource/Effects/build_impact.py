"""Create the instanced, soft-edge impact material with Unreal's Python commandlet."""
import unreal as u

dest = "/Game/PointBlank/Effects"
name = "M_PB_Impact"
assert not u.EditorAssetLibrary.does_asset_exist(dest + "/" + name)
material = u.AssetToolsHelpers.get_asset_tools().create_asset(name, dest, u.Material, u.MaterialFactoryNew())
material.set_editor_property("blend_mode", u.BlendMode.BLEND_TRANSLUCENT)
material.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
material.set_editor_property("used_with_instanced_static_meshes", True)
mel = u.MaterialEditingLibrary
color = mel.create_material_expression(material, u.MaterialExpressionVectorParameter, -370, -160)
color.set_editor_property("parameter_name", "Color")
color.set_editor_property("default_value", u.LinearColor(1, .5, .1, 1))
assert mel.connect_material_property(color, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
alpha = mel.create_material_expression(material, u.MaterialExpressionScalarParameter, -440, 120)
alpha.set_editor_property("parameter_name", "Density")
alpha.set_editor_property("default_value", .8)
edge = mel.create_material_expression(material, u.MaterialExpressionFresnel, -680, 300)
edge.set_editor_property("exponent", 1.1)
inside = mel.create_material_expression(material, u.MaterialExpressionOneMinus, -425, 300)
mix = mel.create_material_expression(material, u.MaterialExpressionMultiply, -190, 180)
assert mel.connect_material_expressions(edge, "", inside, "")
assert mel.connect_material_expressions(alpha, "", mix, "A")
assert mel.connect_material_expressions(inside, "", mix, "B")
assert mel.connect_material_property(mix, "", u.MaterialProperty.MP_OPACITY)
mel.recompile_material(material)
assert u.EditorAssetLibrary.save_loaded_asset(material, False)
u.log("FEEL impact material saved")
