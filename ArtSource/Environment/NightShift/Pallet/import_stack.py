"""Build the instanced produce carton finish."""
import unreal as u
from pathlib import Path
root=Path(__file__).resolve().parent
dest='/Game/PointBlank/Environment/NightShift'
lib=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
mel=u.MaterialEditingLibrary
def master(name):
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
    uv=node('TextureCoordinate',-1270,0)
    pos=node('WorldPosition',-1270,230)
    normal=node('PixelNormalWS',-1270,490)
    kind=parameter('Rows',6.,670)
    code=node('Custom',-560,0)
    code.set_editor_property('description','Fruit Co / produce cartons')
    inputs=[]
    for n in ['CartonUV','PosWS','Nrm','Rows']:
        arg=u.CustomInput();arg.set_editor_property('input_name',n);inputs.append(arg)
    code.set_editor_property('inputs',inputs)
    code.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT3)
    code.set_editor_property('code',(root/'Stack.ush').read_text())
    for a,out,k in [(uv,'','CartonUV'),(pos,'','PosWS'),(normal,'','Nrm'),(kind,'','Rows')]:
        assert mel.connect_material_expressions(a,out,code,k),k
    assert mel.connect_material_property(code,'',u.MaterialProperty.MP_BASE_COLOR)
    assert mel.connect_material_property(parameter('Roughness',.82,840),'',u.MaterialProperty.MP_ROUGHNESS)
    mel.recompile_material(m)
    assert lib.save_loaded_asset(m,False)

master('M_PB_FruitStack')
