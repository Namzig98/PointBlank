"""Build just the Night Shift floor. No mesh or layout changes."""
from pathlib import Path
import unreal as u

lib = u.EditorAssetLibrary
mel = u.MaterialEditingLibrary
folder = '/Game/PointBlank/Environment/NightShift'
name = 'M_PB_FruitFloor'
path = folder + '/' + name
m = u.load_asset(path) if lib.does_asset_exist(path) else u.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, u.Material, u.MaterialFactoryNew())
mel.delete_all_material_expressions(m)
m.set_editor_property('used_with_instanced_static_meshes', True)
m.set_editor_property('tangent_space_normal', False)

def node(kind, x, y):
    return mel.create_material_expression(m, getattr(u, 'MaterialExpression'+kind), x, y)

def custom(label, code, output, inputs, x, y):
    n = node('Custom', x, y)
    n.set_editor_property('description', label)
    n.set_editor_property('output_type', output)
    sockets = []
    for key, source in inputs.items():
        arg = u.CustomInput()
        arg.set_editor_property('input_name', key)
        sockets.append(arg)
    n.set_editor_property('inputs', sockets)
    n.set_editor_property('code', code)
    for key, source in inputs.items():
        assert mel.connect_material_expressions(source, '', n, key)
    return n

pos = node('WorldPosition', -1250, 0)
grate = node('ScalarParameter', -1250, 210)
grate.set_editor_property('parameter_name', 'Grate')
grate.set_editor_property('default_value', 0.)
assert mel.connect_material_property(grate, '', u.MaterialProperty.MP_METALLIC)
slab = custom('Fruit Co - concrete, paint and sealant', Path(__file__).with_name('Floor.ush').read_text(), u.CustomMaterialOutputType.CMOT_FLOAT4, {'PosWS':pos,'Grate':grate}, -950, -80)
for channels, prop, y in [('rgb', 'BASE_COLOR', -200), ('a', 'ROUGHNESS', 0)]:
    mask = node('ComponentMask', -520, y)
    for channel in 'rgba':
        mask.set_editor_property(channel, channel in channels)
    assert mel.connect_material_expressions(slab, '', mask, '')
    assert mel.connect_material_property(mask, '', getattr(u.MaterialProperty, 'MP_'+prop))

# Screen derivatives of the slab give shallow relief with no extra texture reads.
normal = custom('World space surface gradient', """
float3 dx=ddx(P),dy=ddy(P);
float3 n=normalize(cross(dx,dy));
if(dot(n,Eye)<0) n=-n;
float3 tx=cross(dy,n),ty=cross(n,dx);
float h=dot(Surface.rgb,float3(.22,.55,.23));
float3 slope=(ddx(h)*tx+ddy(h)*ty)/max(.00001,abs(dot(dx,tx)));
return normalize(n-clamp(slope,-.13,.13)*sign(dot(dx,tx))*.72);
""", u.CustomMaterialOutputType.CMOT_FLOAT3, {'P':pos,'Eye':node('CameraVectorWS',-940,470),'Surface':slab}, -510,300)
assert mel.connect_material_property(normal,'',u.MaterialProperty.MP_NORMAL)
mel.recompile_material(m)
assert lib.save_loaded_asset(m,False)
u.log('NS06 FLOOR saved '+path)
