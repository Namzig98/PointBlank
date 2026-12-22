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
    kind=node('TextureCoordinate',-1100,670)
    code=node('Custom',-560,0)
    code.set_editor_property('description','Fruit Co / world scale wear and joints')
    inputs=[]
    for n in ['Pigment','PosWS','Nrm','SheetUV']:
        arg=u.CustomInput();arg.set_editor_property('input_name',n);inputs.append(arg)
    code.set_editor_property('inputs',inputs)
    code.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT3)
    code.set_editor_property('code',(root/'Workshop.ush').read_text())
    for a,out,k in [(tint,'RGB' if paint else '','Pigment'),(pos,'','PosWS'),(normal,'','Nrm'),(kind,'','SheetUV')]:
        assert mel.connect_material_expressions(a,out,code,k),k
    assert mel.connect_material_property(code,'',u.MaterialProperty.MP_BASE_COLOR)
    for key,value,prop,y in [('Roughness',.58,'MP_ROUGHNESS',840),('Metallic',.17,'MP_METALLIC',1010)]:
        assert mel.connect_material_property(parameter(key,value,y),'',getattr(u.MaterialProperty,prop))
    glow=node('Multiply',-300,440)
    assert mel.connect_material_expressions(parameter('Glow',0.,1190),'',glow,'B')
    assert mel.connect_material_expressions(code,'',glow,'A')
    assert mel.connect_material_property(glow,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(m)
    assert lib.save_loaded_asset(m,False)
    return m

finish=master('M_PB_Workshop',True)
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
    u.log(f"NS06 SM bounds {bounds.min} {bounds.max}")
    size=bounds.max-bounds.min
    assert abs(bounds.min.z)<0.1
    expected={'SM_PB_Workbench':(300,100,95),'SM_PB_ChargerBank':(320,60,160)}[path.stem]
    assert max(abs(a-b) for a,b in zip((size.x,size.y,size.z),expected))<.15
    assert abs(bounds.min.x+bounds.max.x)<.1 and abs(bounds.min.y+bounds.max.y)<.1
    assert lib.save_loaded_asset(obj,False)
