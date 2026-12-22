"""UE 5.9 legacy FBX importer. Visual meshes are instanced over existing collision."""
import unreal as u
from pathlib import Path
root=Path(__file__).resolve().parent
dest='/Game/PointBlank/Environment/NightShift'
lib=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
mel=u.MaterialEditingLibrary
def master(name,paint):
    m=u.load_asset(dest+'/'+name) if lib.does_asset_exist(dest+'/'+name) else tools.create_asset(name,dest,u.Material,u.MaterialFactoryNew())
    mel.delete_all_material_expressions(m)
    m.set_editor_property('used_with_instanced_static_meshes',True)
    def node(kind,x,y):
        return mel.create_material_expression(m,getattr(u,'MaterialExpression'+kind),x,y)
    def parameter(key,value,y):
        k=node('ScalarParameter',-980,y)
        k.set_editor_property('parameter_name',key)
        k.set_editor_property('default_value',value)
        return k
    tint=node('VertexColor' if paint else 'VectorParameter',-1270,0)
    if not paint:
        tint.set_editor_property('parameter_name','Color')
        tint.set_editor_property('default_value',u.LinearColor(.31,.34,.35,1))
    pos=node('WorldPosition',-1270,230)
    normal=node('PixelNormalWS',-1270,490)
    kind=parameter('Finish',0.,670)
    code=node('Custom',-560,0)
    code.set_editor_property('description','Fruit Co / world scale wear and joints')
    inputs=[]
    for n in ['Pigment','PosWS','Nrm','Mode']:
        arg=u.CustomInput();arg.set_editor_property('input_name',n);inputs.append(arg)
    code.set_editor_property('inputs',inputs)
    code.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT3)
    code.set_editor_property('code',(root/'Service.ush').read_text())
    for a,out,k in [(tint,'RGB' if paint else '','Pigment'),(pos,'','PosWS'),(normal,'','Nrm'),(kind,'','Mode')]:
        assert mel.connect_material_expressions(a,out,code,k),k
    assert mel.connect_material_property(code,'',u.MaterialProperty.MP_BASE_COLOR)
    for key,value,prop,y in [('Roughness',.64,'MP_ROUGHNESS',840),('Metallic',.09,'MP_METALLIC',1010)]:
        assert mel.connect_material_property(parameter(key,value,y),'',getattr(u.MaterialProperty,prop))
    glow=node('Multiply',-300,440)
    light=node('Custom',-780,1200)
    arg=u.CustomInput();arg.set_editor_property('input_name','Blue')
    light.set_editor_property('inputs',[arg])
    light.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT1)
    light.set_editor_property('code','return 5.5*smoothstep(.90,.98,Blue);')
    assert mel.connect_material_expressions(tint,'B',light,'Blue')
    assert mel.connect_material_expressions(light,'',glow,'B')
    assert mel.connect_material_expressions(code,'',glow,'A')
    assert mel.connect_material_property(glow,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(m)
    assert lib.save_loaded_asset(m,False)
    return m
finish=master('M_PB_Service',True)
spans={'WebTruss':400,'RoofPan':600,'Soffit':200,'Vent':400,'Feeder':400,'FireMain':400,'Batten':184,'Riser':400}
for path in sorted(root.glob('SM_PB_*.fbx')):
    task=u.AssetImportTask()
    task.filename=str(path);task.destination_path=dest;task.destination_name=path.stem
    task.automated=True;task.replace_existing=True;task.replace_existing_settings=True;task.save=False
    opt=u.FbxImportUI()
    opt.import_materials=False;opt.import_textures=False;opt.import_as_skeletal=False
    opt.automated_import_should_detect_type=False
    opt.mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH
    data=opt.static_mesh_import_data
    for k,v in dict(convert_scene_unit=True,combine_meshes=True,auto_generate_collision=False,
        generate_lightmap_u_vs=False,vertex_color_import_option=u.VertexColorImportOption.REPLACE,
        normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS_AND_TANGENTS).items():
        data.set_editor_property(k,v)
    task.options=opt
    tools.import_asset_tasks([task])
    obj=u.load_asset(dest+'/'+path.stem)
    assert obj and len(task.imported_object_paths)==1
    obj.set_material(0,finish)
    bounds=obj.get_bounding_box()
    kind=path.stem[6:]
    size=bounds.max-bounds.min
    assert abs((size.z if kind=='Riser' else size.x)-spans[kind])<.15, str(size)
    u.log('NS06 '+path.stem+' '+str(bounds.max-bounds.min))
    assert lib.save_loaded_asset(obj,False)
