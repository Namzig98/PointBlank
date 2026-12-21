"""Import the fitted proxy and only the user-approved sRGB color bake."""
import unreal as u
from pathlib import Path

source=Path(u.Paths.project_saved_dir()).resolve()/'OpHead'
dest='/Game/PointBlank/Characters/OperatorA'
tools=u.AssetToolsHelpers.get_asset_tools()
lib=u.EditorAssetLibrary

def load_file(filename,options=None):
    task=u.AssetImportTask()
    task.filename=str(source/filename)
    task.destination_path=dest
    task.automated=True
    task.replace_existing=True
    task.save=True
    if options:
        task.options=options
    tools.import_asset_tasks([task])
    u.log('OperatorFit '+str(task.imported_object_paths))
    obj=u.load_asset(dest+'/'+Path(filename).stem)
    assert obj
    return obj

tex=load_file('T_PB_OperatorA_Color.png')
mat_name='M_PB_OperatorA'
mat_path=dest+'/'+mat_name
if lib.does_asset_exist(mat_path):
    mat=u.load_asset(mat_path)
else:
    mat=tools.create_asset(mat_name,dest,u.Material,u.MaterialFactoryNew())
    mel=u.MaterialEditingLibrary
    mat.set_editor_property('used_with_skeletal_mesh',True)
    node=mel.create_material_expression(mat,u.MaterialExpressionTextureSample,-380,0)
    node.set_editor_property('texture',tex)
    mel.connect_material_property(node,'RGB',u.MaterialProperty.MP_BASE_COLOR)
    rough=mel.create_material_expression(mat,u.MaterialExpressionConstant,-240,280)
    rough.set_editor_property('r',.74)
    mel.connect_material_property(rough,'',u.MaterialProperty.MP_ROUGHNESS)
    mel.recompile_material(mat)
    lib.save_loaded_asset(mat)

opt=u.FbxImportUI()
opt.automated_import_should_detect_type=False
opt.import_as_skeletal=True
opt.mesh_type_to_import=u.FBXImportType.FBXIT_SKELETAL_MESH
opt.import_materials=False
opt.import_textures=False
opt.import_animations=False
opt.create_physics_asset=False
opt.skeletal_mesh_import_data.set_editor_property('convert_scene',False)
opt.skeletal_mesh_import_data.set_editor_property('normal_import_method',u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
skel=dest+'/SK_PB_OperatorA_Skeleton'
if lib.does_asset_exist(skel):
    opt.skeleton=u.load_asset(skel)
mesh=load_file('SK_PB_OperatorA.fbx',opt)
slots=mesh.get_editor_property('materials')
assert len(slots)==1
slot=slots[0]
slot.set_editor_property('material_interface',mat)
slots[0]=slot
mesh.set_editor_property('materials',slots)
lib.save_loaded_asset(mesh.get_editor_property('skeleton'),False)
lib.save_loaded_asset(mesh,False)
u.log('OperatorFit bounds '+str(mesh.get_bounds()))
