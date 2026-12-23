"""Create only the shared material derivatives for the slice in UE 5.9.

The artist's graphs, vertex colors, color bakes, signs and collision remain
in their original packages. Run build_fields.py before this editor commandlet.
"""
from pathlib import Path
import unreal as u

dest = '/Game/PointBlank/Rendering'
root = Path(__file__).resolve().parents[2]
lib = u.EditorAssetLibrary
mel = u.MaterialEditingLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
mp = u.MaterialProperty
lib.make_directory(dest)
kinds = ['Mineral', 'Enamel', 'Timber', 'Alloy', 'Weave', 'Skin']


def fields():
    for kind in kinds:
        for tag in ['N', 'Masks']:
            name = 'T_PB_'+kind+'_'+tag
            path = dest+'/'+name
            if not lib.does_asset_exist(path):
                task = u.AssetImportTask()
                task.filename = str(root/'Saved'/'Art'/'Surfaces'/(name+'.png'))
                task.destination_path = dest
                task.destination_name = name
                task.automated = True
                task.save = False
                task.replace_existing = False
                tools.import_asset_tasks([task])
            t = u.load_asset(path)
            assert t and isinstance(t, u.Texture2D), path
            t.set_editor_property('srgb', False)
            t.set_editor_property('compression_settings', u.TextureCompressionSettings.TC_NORMALMAP if tag=='N' else u.TextureCompressionSettings.TC_MASKS)
            assert lib.save_loaded_asset(t,False), path
            u.log('PB Surface saved '+path)


def material(label, kind, tile, amount, source=None, mode='world'):
    name = 'M_PB_'+label
    path = dest+'/'+name
    if lib.does_asset_exist(path):
        old = u.load_asset(path)
        if lib.get_metadata_tag(old,'PB.Surface')=='1':
            u.log('PB Surface already built '+name)
            return
        raise RuntimeError('Unrecognized or incomplete asset. Inspect before continuing: '+path)
    m = lib.duplicate_asset(source,path) if source else tools.create_asset(name,dest,u.Material,u.MaterialFactoryNew())
    assert m, path
    if mode=='world':
        m.set_editor_property('used_with_instanced_static_meshes', True)
    if mode=='uv':
        m.set_editor_property('used_with_skeletal_mesh', True)
    def node(kind,x,y,**kwargs):
        item = mel.create_material_expression(m,getattr(u,'MaterialExpression'+kind),x,y)
        for k,v in kwargs.items():
            item.set_editor_property(k,v)
        return item
    def link(a,b,to):
        prev,out = a if isinstance(a,tuple) else (a,'')
        assert mel.connect_material_expressions(prev,out,b,to), (name,prev,out,b,to)
    def pin(a,prop):
        prev,out = a if isinstance(a,tuple) else (a,'')
        assert mel.connect_material_property(prev,out,prop), (name,prop,prev,out)
    def old(prop):
        a = mel.get_material_property_input_node(m,prop)
        if not a:
            return None
        return (a,mel.get_material_property_input_node_output_name(m,prop))
    def param(key,v,y):
        return node('ScalarParameter',-2750,y,parameter_name=key,default_value=v)
    def custom(desc,x,y,n,code,**inputs):
        sockets = []
        for key in inputs:
            socket = u.CustomInput()
            socket.set_editor_property('input_name',key)
            sockets.append(socket)
        item = node('Custom',x,y,description=desc,inputs=sockets,output_type=getattr(u.CustomMaterialOutputType,'CMOT_FLOAT'+str(n)),code=code)
        for key,input_ in inputs.items():
            link(input_,item,key)
        return item
    def texture(suffix,key,sampler,y):
        t = u.load_asset(dest+'/T_PB_'+kind+'_'+suffix)
        item = node('TextureSampleParameter2D',-1570,y,parameter_name=key,texture=t,
                    sampler_type=getattr(u.MaterialSamplerType,'SAMPLERTYPE_'+sampler))
        link(proj,item,'UVs')
        return item
    base = old(mp.MP_BASE_COLOR)
    rough = old(mp.MP_ROUGHNESS)
    previous = old(mp.MP_NORMAL)
    if not source:
        base = node('VectorParameter',-2730,-380,parameter_name='Color',default_value=u.LinearColor(.21,.24,.29,1))
        rough = param('Roughness',.56,-120)
        pin(param('Metallic',0.,-640),mp.MP_METALLIC)
        glow = node('Multiply',-360,-640)
        link(base,glow,'A')
        link(param('Glow',0.,-800),glow,'B')
        pin(glow,mp.MP_EMISSIVE_COLOR)
    assert base and rough, (name,base,rough)
    gain = param('MicroGain',amount,1520)
    world = node('WorldPosition',-2740,990)
    scale = param('TileCm',tile,1280)
    if mode=='uv':
        proj = node('TextureCoordinate',-1950,790,u_tiling=tile,v_tiling=tile)
    else:
        pos = world
        if mode=='local':
            # Static weapon parts have no authored UVs. Follow their local axes.
            types = u.MaterialPositionTransformSource
            pos = node('TransformPosition',-2360,950,transform_source_type=types.TRANSFORMPOSSOURCE_WORLD,transform_type=types.TRANSFORMPOSSOURCE_LOCAL)
            link(world,pos,'')
        proj = custom('Centimetre projection',-1960,790,2,"""
float3 g = abs(cross(ddx(P.xyz),ddy(P.xyz)));
float2 plane = g.z>=max(g.x,g.y) ? P.xy : float2(g.x>g.y?P.y:P.x,P.z);
return plane/max(.01,Cm);
""",P=pos,Cm=scale)
    masks = texture('Masks','DetailMasks','MASKS',1060)
    nrm = texture('N','DetailNormal','NORMAL',670)
    surface = custom('Grain and wear',-440,-160,3,"""
float wear = saturate(M.b*Gain);
float shade = max(.55,1.+(M.r-.5)*Gain*.85);
return max(0.,Albedo.rgb*(shade-.075*wear));
""",Albedo=base,M=(masks,'RGB'),Gain=gain)
    pin(surface,mp.MP_BASE_COLOR)
    response = custom('Roughness variation',-430,160,1,"""
return clamp(Rough+(M.g-.5)*Gain*.83,.12,.96);
""",Rough=rough,M=(masks,'RGB'),Gain=gain)
    pin(response,mp.MP_ROUGHNESS)
    if mode=='uv':
        assert not previous
        perturb = custom('Fine woven or pore relief',-410,480,3,
                         'return normalize(float3(N.xy*Gain,max(.02,N.z)));',N=(nrm,'RGB'),Gain=gain)
    else:
        # Surface gradient frame from the *actual* projection, including the
        # mirrored faces of an instance. No dependency on the final PixelNormalWS.
        m.set_editor_property('tangent_space_normal',False)
        args = {'Nmap':(nrm,'RGB'),'Uv':proj,'WorldCm':world,'Gain':gain}
        if previous:
            assert label=='FruitFloorDetail'
            args['Original'] = previous
        normal_code = """
float3 geom = normalize(Parameters.TangentToWorld[2].xyz);
float3 dpdx = ddx(WorldCm.xyz), dpdy = ddy(WorldCm.xyz);
float3 a = cross(dpdy,geom), b = cross(geom,dpdx);
float2 dx = ddx(Uv), dy = ddy(Uv);
float3 tx = a*dx.x+b*dy.x, ty = a*dx.y+b*dy.y;
float s = sign(dot(a,dpdx))*rsqrt(max(1.e-16,max(dot(tx,tx),dot(ty,ty))));
float3 slope = s*(Nmap.x*tx+Nmap.y*ty);
return normalize("""+('Original' if previous else 'geom')+"""+Gain*slope);
"""
        perturb = custom('World normal from surface gradient',-410,480,3,normal_code,**args)
    pin(perturb,mp.MP_NORMAL)
    mel.layout_material_expressions(m)
    errors = mel.recompile_material(m)
    assert not errors, (name,errors)
    lib.set_metadata_tag(m,'PB.Surface','1')
    assert lib.save_loaded_asset(m,False)
    u.log('PB Surface compiled '+path)


fields()
u.log('PB Surface enum '+str(dir(u.MaterialPositionTransformSource)))
material('Surface','Enamel',98.,.91)
material('Hardware','Alloy',29.,1.2,mode='local')
material('GloveDetail','Weave',7.,.82,'/Game/RangeWeapons/M_RangeGlove','uv')
material('OperatorDetail','Skin',6.,.61,'/Game/PointBlank/Characters/OperatorA/M_PB_OperatorA','uv')
for stem,kind,cm,intensity in [
    ('Warehouse','Enamel',115.,.88), ('Freight','Enamel',118.,.73),
    ('FruitFloor','Mineral',225.,.89), ('FruitStack','Timber',121.,.40),
    ('DockForklift','Enamel',83.,.92), ('Service','Alloy',81.,.77),
    ('Workshop','Enamel',84.,.75), ('Shutter','Alloy',90.,1.0),
    ('TimberPallet','Timber',123.,.91)]:
    material(stem+'Detail',kind,cm,intensity,'/Game/PointBlank/Environment/NightShift/M_PB_'+stem)
u.log('PB Surface complete')
