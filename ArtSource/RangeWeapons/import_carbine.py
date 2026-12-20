"""Import just the two exported game meshes into PointBlank."""
from pathlib import Path
import unreal

tools = unreal.AssetToolsHelpers.get_asset_tools()
for part in ('Body', 'Mag'):
    name = 'SM_Carbine' + part
    task = unreal.AssetImportTask()
    task.filename = str(Path(unreal.Paths.project_saved_dir()).resolve() / 'Carbine' / (name+'.fbx'))
    task.destination_path = '/Game/RangeWeapons'
    task.destination_name = name
    task.automated = True
    task.replace_existing = True
    task.save = True
    options = unreal.FbxImportUI()
    options.import_materials = False
    options.import_textures = False
    options.import_as_skeletal = False
    options.automated_import_should_detect_type = False
    options.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
    static = options.static_mesh_import_data
    static.set_editor_property('combine_meshes', True)
    static.set_editor_property('auto_generate_collision', False)
    static.set_editor_property('convert_scene', False)
    static.set_editor_property('generate_lightmap_u_vs', False)
    task.options = options
    tools.import_asset_tasks([task])
    mesh = unreal.load_asset(task.destination_path + '/' + name)
    assert mesh and len(task.imported_object_paths) == 1
    unreal.log('Carbine imported %s %s %s' % (name, mesh.get_bounding_box(), [str(m.material_slot_name) for m in mesh.get_editor_property('static_materials')]))
