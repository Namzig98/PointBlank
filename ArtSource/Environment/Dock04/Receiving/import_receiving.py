"""PB-03. Import or reimport only the Dock 04 receiving bay."""
from pathlib import Path
import unreal as u

name = "SM_PB_Receiving"
dest = "/Game/PointBlank/Environment/Dock04/Receiving"
task = u.AssetImportTask()
task.filename = str(Path(u.Paths.project_dir()).resolve() / "ArtSource/Environment/Dock04/Receiving" / (name + ".fbx"))
task.destination_path = dest
task.destination_name = name
task.automated = True
task.replace_existing = True
task.replace_existing_settings = True
task.save = False
options = u.FbxImportUI()
options.import_materials = False
options.import_textures = False
options.import_as_skeletal = False
options.automated_import_should_detect_type = False
options.mesh_type_to_import = u.FBXImportType.FBXIT_STATIC_MESH
data = options.static_mesh_import_data
data.set_editor_property("convert_scene_unit", True)
data.set_editor_property("combine_meshes", True)
data.set_editor_property("auto_generate_collision", False)
data.set_editor_property("generate_lightmap_u_vs", False)
data.set_editor_property("import_uniform_scale", 1.0)
data.set_editor_property('normal_import_method',u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS_AND_TANGENTS)
task.options = options
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
mesh = u.load_asset(dest + "/" + name)
assert mesh and len(task.imported_object_paths) == 1
box = mesh.get_bounding_box()
slots = [str(m.material_slot_name) for m in mesh.get_editor_property("static_materials")]
u.log(f"PB03 bounds {box} slots {slots}")
assert (box.min-u.Vector(15, -1410, 0)).length()<.1
assert (box.max-u.Vector(80.5, 1422.5, 710)).length()<.1
assert set(slots)=={'M_PB_'+s for s in ('Teal','Shade','Ochre','Wheat','Steel','Oxide')}
assert u.EditorAssetLibrary.save_loaded_asset(mesh, False)
u.log("PB03 bay saved")
