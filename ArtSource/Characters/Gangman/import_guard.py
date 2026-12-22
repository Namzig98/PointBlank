"""Import Night Shift guard assets into an isolated package."""
import unreal as u
from pathlib import Path

source=Path(u.Paths.project_dir()).resolve()/'ArtSource/Characters/Gangman'
dest='/Game/PointBlank/Characters/Gangman'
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
    u.log('Gangman '+str(task.imported_object_paths))
    obj=u.load_asset(dest+'/'+Path(filename).stem)
    assert obj
    return obj


mel=u.MaterialEditingLibrary
def material(name):
    if lib.does_asset_exist(dest+'/'+name):
        m=u.load_asset(dest+'/'+name)
        mel.delete_all_material_expressions(m)
    else:
        m=tools.create_asset(name,dest,u.Material,u.MaterialFactoryNew())
    m.set_editor_property('used_with_skeletal_mesh',True)
    return m
mat=material('M_PB_Gangman')
def scalar(m,prop,value,y):
    c=mel.create_material_expression(m,u.MaterialExpressionConstant,-210,y)
    c.set_editor_property('r',value)
    assert mel.connect_material_property(c,'',prop)

scalar(mat,u.MaterialProperty.MP_SPECULAR,.27,900)
for i,kind in enumerate(['Color','Normal','RM']):
    tex=load_file('T_PB_Gangman_'+kind+'.png')
    tex.set_editor_property('srgb',kind=='Color')
    if kind=='Color':
        tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_BC7)
    if kind=='Normal':
        tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_NORMALMAP)
        tex.set_editor_property('flip_green_channel',True)
    if kind=='RM':
        tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_MASKS)
    lib.save_loaded_asset(tex,False)
    node=mel.create_material_expression(mat,u.MaterialExpressionTextureSample,-990,i*340)
    node.set_editor_property('texture',tex)
    node.set_editor_property('sampler_type',[u.MaterialSamplerType.SAMPLERTYPE_COLOR,u.MaterialSamplerType.SAMPLERTYPE_NORMAL,u.MaterialSamplerType.SAMPLERTYPE_MASKS][i])
    if kind=='RM':
        # Preserve reflective metal while lifting the very low skin roughness.
        scale=mel.create_material_expression(mat,u.MaterialExpressionMultiply,-680,570)
        scale.set_editor_property('const_b',.41)
        assert mel.connect_material_expressions(node,'G',scale,'A')
        bias=mel.create_material_expression(mat,u.MaterialExpressionAdd,-500,570)
        bias.set_editor_property('const_b',.49)
        assert mel.connect_material_expressions(scale,'',bias,'A')
        rough=mel.create_material_expression(mat,u.MaterialExpressionLinearInterpolate,-280,570)
        assert mel.connect_material_expressions(bias,'',rough,'A')
        assert mel.connect_material_expressions(node,'G',rough,'B')
        assert mel.connect_material_expressions(node,'B',rough,'Alpha')
        assert mel.connect_material_property(rough,'',u.MaterialProperty.MP_ROUGHNESS)
        assert mel.connect_material_property(node,'B',u.MaterialProperty.MP_METALLIC)
    elif kind=='Color':
        shade=mel.create_material_expression(mat,u.MaterialExpressionVertexColor,-820,-200)
        tint=mel.create_material_expression(mat,u.MaterialExpressionMultiply,-480,0)
        assert mel.connect_material_expressions(node,'RGB',tint,'A')
        assert mel.connect_material_expressions(shade,'RGB',tint,'B')
        assert mel.connect_material_property(tint,'',u.MaterialProperty.MP_BASE_COLOR)
    else:
        # Reduce fine surface noise while retaining the sculpted planes.
        strength=mel.create_material_expression(mat,u.MaterialExpressionConstant3Vector,-740,400)
        strength.set_editor_property('constant',u.LinearColor(.46,.46,1,1))
        detail=mel.create_material_expression(mat,u.MaterialExpressionMultiply,-510,340)
        assert mel.connect_material_expressions(node,'RGB',detail,'A')
        assert mel.connect_material_expressions(strength,'',detail,'B')
        unit=mel.create_material_expression(mat,u.MaterialExpressionNormalize,-290,340)
        assert mel.connect_material_expressions(detail,'',unit,'')
        assert mel.connect_material_property(unit,'',u.MaterialProperty.MP_NORMAL)
skin=material('M_PB_Gangman_Skin')
scalar(skin,u.MaterialProperty.MP_SPECULAR,.27,240)
scalar(skin,u.MaterialProperty.MP_ROUGHNESS,.60,370)
node=mel.create_material_expression(skin,u.MaterialExpressionConstant3Vector,-300,0)
node.set_editor_property('constant',u.LinearColor(.48,.18,.085,1))
mel.connect_material_property(node,'',u.MaterialProperty.MP_BASE_COLOR)
for m in [mat,skin]:
    mel.recompile_material(m)
    lib.save_loaded_asset(m,False)
opt=u.FbxImportUI()
opt.automated_import_should_detect_type=False
opt.import_as_skeletal=True
opt.mesh_type_to_import=u.FBXImportType.FBXIT_SKELETAL_MESH
opt.import_materials=False
opt.import_textures=False
opt.import_animations=False
opt.create_physics_asset=False
opt.skeletal_mesh_import_data.set_editor_property('convert_scene',False)
opt.skeletal_mesh_import_data.set_editor_property('vertex_color_import_option',u.VertexColorImportOption.REPLACE)
opt.skeletal_mesh_import_data.set_editor_property('normal_import_method',u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
skel=dest+'/SK_PB_Gangman_Skeleton'
if lib.does_asset_exist(skel):
    opt.skeleton=u.load_asset(skel)
mesh=load_file('SK_PB_Gangman.fbx',opt)
slots=mesh.get_editor_property('materials')

assert len(slots)==2
for i,slot in enumerate(slots):
    u.log('Gangman slot '+str(slot.get_editor_property('material_slot_name')))
    slot.set_editor_property('material_interface',skin if 'Skin' in str(slot.get_editor_property('material_slot_name')) else mat)
    slots[i]=slot
mesh.set_editor_property('materials',slots)
editor=u.get_editor_subsystem(u.SkeletalMeshEditorSubsystem)
assert editor.regenerate_lod(mesh,3,False,False)
for i in range(3):
    u.log('Gangman detail '+str(editor.get_lod_properties(mesh,i)))
lib.save_loaded_asset(mesh.get_editor_property('skeleton'),False)
lib.save_loaded_asset(mesh,False)
u.log('Gangman bounds '+str(mesh.get_bounds()))
