"""PB-05. Import or reimport only the Dock 04 calibration crate."""
from pathlib import Path
import unreal as u

name = "SM_PB_Crate_01"
dest = "/Game/PointBlank/Environment/Dock04"
task = u.AssetImportTask()
task.filename = str(Path(u.Paths.project_dir()).resolve() / "ArtSource/Environment/Dock04" / (name + ".fbx"))
task.destination_path = dest
task.destination_name = name
task.automated = True
task.replace_existing = True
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
task.options = options
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
mesh = u.load_asset(dest + "/" + name)
assert mesh and len(task.imported_object_paths) == 1
box = mesh.get_bounding_box()
slots = [str(m.material_slot_name) for m in mesh.get_editor_property("static_materials")]
u.log(f"PB05 bounds {box} slots {slots}")
assert (box.min - u.Vector(-50,-50,0)).length() < 0.1
assert (box.max - u.Vector(50,50,100)).length() < 0.1
assert slots == ["M_PB_Ochre", "M_PB_Petrol", "M_PB_Iron", "M_PB_Zinc"]
body = mesh.get_editor_property("body_setup")
shape = u.KBoxElem()
shape.set_editor_property("center", u.Vector(0,0,50))
for axis in ("x","y","z"):
    shape.set_editor_property(axis, 100.0)
geometry = u.KAggregateGeom()
geometry.set_editor_property("box_elems", [shape])
body.set_editor_property("agg_geom", geometry)
assert len(body.get_editor_property("agg_geom").get_editor_property("box_elems")) == 1
assert u.EditorAssetLibrary.save_loaded_asset(mesh, False)
u.log("PB05 verified one box and four slots")
