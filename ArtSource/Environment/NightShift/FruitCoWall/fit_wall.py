"""Run in Blender 5.2 --background --python fit_wall.py -- path/to/FruitCoWall_01.glb"""
import bpy as b,sys,struct,json,numpy as np
from pathlib import Path
from mathutils import Matrix,Vector
root=Path(__file__).resolve().parent
src=Path(sys.argv[sys.argv.index('--')+1]).resolve()
dest=root/'SM_PB_FruitCoWall_01'
b.ops.wm.read_factory_settings(use_empty=True)
b.context.preferences.filepaths.save_version=0
s=b.context.scene;s.unit_settings.system='METRIC'
b.ops.import_scene.gltf(filepath=str(src),merge_vertices=False,import_pack_images=True)
o,=[ob for ob in s.objects if ob.type=='MESH'];m=o.data
o.name=m.name=dest.name
m.materials[0].name='M_PB_FruitCoWall_01'
print('Source',tuple(o.dimensions),len(m.polygons),flush=True)
assert len(m.polygons)==4977496
# Local X width, Y thickness, Z height. Preserve UVs and every triangle.
scale=Vector((5.5,.20,3.75))
factor=Matrix.Diagonal(Vector([t/v for t,v in zip(scale,o.dimensions)]+[1.]))
m.transform(factor@o.matrix_world);o.matrix_world=Matrix.Identity(4)
m.update();b.context.view_layer.update()
print('Target',tuple(o.dimensions),o.bound_box[0][:],o.bound_box[6][:],flush=True)
assert (o.dimensions-scale).length<.0001
for im in b.data.images:
 if im.type=='IMAGE' and not im.packed_file:im.pack()
b.ops.wm.save_as_mainfile(filepath=str(dest.with_suffix('.blend')),compress=True)
# Pass Blender coordinates back to the original glTF accessors, leaving all other streams intact.
# The original material embeds three authored maps. No texture re-encoding on the way to UE.
with src.open('rb') as f:
 header=f.read(12);n,kind=struct.unpack('<II',f.read(8));doc=json.loads(f.read(n))
 payload=bytearray(f.read())
prim=doc['meshes'][0]['primitives'][0]
def stream(idx):
 a=doc['accessors'][idx];v=doc['bufferViews'][a['bufferView']]
 assert a['componentType']==5126 and a['type']=='VEC3' and v.get('byteStride',12)==12
 return np.ndarray((a['count'],3),'<f4',payload,offset=8+v.get('byteOffset',0)+a.get('byteOffset',0))
def uv_bytes():
 a=doc['accessors'][prim['attributes']['TEXCOORD_0']]
 v=doc['bufferViews'][a['bufferView']]
 start=8+v.get('byteOffset',0)
 return bytes(payload[start:start+v['byteLength']])
original_uv=uv_bytes()
idx=prim['attributes']['POSITION'];pos=stream(idx)
co=np.empty((len(m.vertices),3),np.float32);m.vertices.foreach_get('co',co.reshape(-1))
new=co[:,[0,2,1]];new[:,2]*=-1
sc=np.array([factor[0][0],factor[2][2],factor[1][1]],np.float32)
if new.shape==pos.shape and np.allclose(new,pos*sc,atol=.00001):pos[:]=new
else:pos*=sc
for k,fun in [('min',np.min),('max',np.max)]:doc['accessors'][idx][k]=fun(pos,axis=0).tolist()
if 'NORMAL' in prim['attributes']:
 normal=stream(prim['attributes']['NORMAL']);normal/=sc;normal/=np.maximum(1e-8,np.linalg.norm(normal,axis=1,keepdims=True))
# The source's empty VEC3 tangent attribute is invalid in glTF. Rebuild in UE.
prim['attributes'].pop('TANGENT',None)
assert uv_bytes()==original_uv
doc['nodes'][0]['name']=doc['meshes'][0]['name']=dest.name
doc['materials'][0]['name']='M_PB_FruitCoWall_01'
for im,tag in zip(doc['images'],['Color','RM','Normal']):im['name']='T_PB_FruitCoWall_01_'+tag
meta=json.dumps(doc,separators=(',',':')).encode();meta+=b' '*(-len(meta)%4)
with dest.with_suffix('.glb').open('wb') as f:
 f.write(header[:8]+struct.pack('<III',20+len(meta)+len(payload),len(meta),kind));f.write(meta);f.write(payload)
print('SCALE VERIFIED',pos.min(0),pos.max(0),len(m.polygons),flush=True)
