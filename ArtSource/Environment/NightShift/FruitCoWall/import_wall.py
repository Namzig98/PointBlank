from pathlib import Path
import unreal as u
root=Path(__file__).resolve().parent
dest='/Game/PointBlank/Environment/ScaleReview/FruitCoWall'
lib=u.EditorAssetLibrary
def rebuild():
    task=u.AssetImportTask()
    task.filename=str(root/'SM_PB_FruitCoWall_01.glb')
    task.destination_path=dest
    task.automated=True
    task.replace_existing=True
    task.save=True
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
verify_only=u.SystemLibrary.parse_param(u.SystemLibrary.get_command_line(), 'VerifyWall')
if not verify_only:
    rebuild()
meshes=[]
for path in lib.list_assets(dest):
    obj=u.load_asset(path)
    u.log('NS06 WALL '+path)
    if isinstance(obj,u.StaticMesh):
        meshes.append(obj)
        box=obj.get_bounding_box()
        u.log(f'NS06 WALL {box.min} {box.max} {obj.get_material(0)}')
        assert box.min.equals(u.Vector(-275,-10,0)) and box.max.equals(u.Vector(275,10,375))
        assert obj.get_material(0) and obj.get_num_triangles(0)>0
        u.log(f"NS06 WALL Nanite {obj.get_num_nanite_triangles()} fallback {obj.get_num_triangles(0)}")
assert len(meshes)==1

mesh=meshes[0]
if not verify_only:
    body=mesh.get_editor_property('body_setup')
    geo=body.get_editor_property('agg_geom')
    geo.set_editor_property('convex_elems',[])
    elem=u.KBoxElem()
    for key,val in [('center',u.Vector(0,0,187.5)),('x',550.),('y',20.),('z',375.)]:
        elem.set_editor_property(key,val)
    geo.set_editor_property('box_elems',[elem])
    body.set_editor_property('agg_geom',geo)
    lib.save_loaded_asset(mesh,False)
geo=mesh.get_editor_property('body_setup').get_editor_property('agg_geom')
assert len(geo.get_editor_property('convex_elems'))==0
box,=geo.get_editor_property('box_elems')
assert [box.get_editor_property(k) for k in ('x','y','z')]==[550.,20.,375.]
u.log('NS06 WALL collision box verified')

# The Interchange material parent is engine-owned and lacks instanced mesh usage.
folder=dest+'/SM_PB_FruitCoWall_01'
if not verify_only or u.SystemLibrary.parse_param(u.SystemLibrary.get_command_line(),'BuildWallFinish'):
    mel=u.MaterialEditingLibrary
    name='M_PB_FruitMasonry'
    path=folder+'/Materials/'+name
    mat=u.load_asset(path) if lib.does_asset_exist(path) else u.AssetToolsHelpers.get_asset_tools().create_asset(name,folder+'/Materials',u.Material,u.MaterialFactoryNew())
    mel.delete_all_material_expressions(mat)
    mat.set_editor_property('used_with_instanced_static_meshes',True)
    mat.set_editor_property('used_with_nanite',True)
    for i,(tag,sampler,pins) in enumerate([('Color','COLOR',[('RGB','BASE_COLOR')]),('Normal','NORMAL',[('RGB','NORMAL')]),('RM','MASKS',[('G','ROUGHNESS'),('B','METALLIC')])]):
        tex=u.load_asset(folder+'/Textures/T_PB_FruitCoWall_01_'+tag)
        node=mel.create_material_expression(mat,u.MaterialExpressionTextureSample,-500,i*320)
        node.set_editor_property('texture',tex)
        if tag=='RM' and tex.get_editor_property('compression_settings')==u.TextureCompressionSettings.TC_DEFAULT:
            sampler='LINEAR_COLOR'
        node.set_editor_property('sampler_type',getattr(u.MaterialSamplerType,'SAMPLERTYPE_'+sampler))
        for channel,prop in pins:
            assert mel.connect_material_property(node,channel,getattr(u.MaterialProperty,'MP_'+prop))
    mel.recompile_material(mat)
    assert lib.save_loaded_asset(mat,False)
    mesh.set_material(0,mat)
    assert lib.save_loaded_asset(mesh,False)
finish=mesh.get_material(0)
assert finish.get_editor_property('used_with_instanced_static_meshes') and finish.get_editor_property('used_with_nanite')
u.log('NS06 WALL instancing and Nanite verified')
