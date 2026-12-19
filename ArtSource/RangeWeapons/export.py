import bpy,os,math
from mathutils import Vector
for n in ['Pistol','P90','Rifle']:
 bpy.ops.wm.open_mainfile(filepath=os.path.abspath(n+'.blend'),use_scripts=False)
 obj=next(o for o in bpy.context.scene.objects if o.type=='MESH')
 rig=next(o for o in bpy.context.scene.objects if o.type=='ARMATURE')
 mesh=obj.data
 def group(v):return obj.vertex_groups[max(v.groups,key=lambda g:g.weight).group].name if v.groups else 'Control'
 def bbox(vs):return ' '.join('%.2f..%.2f'%(min(a),max(a)) for a in zip(*vs))
 def part(v):
  return next((obj.vertex_groups[w.group].name for w in v.groups if w.weight>.5 and obj.vertex_groups[w.group].name!='Control'),'Body')
 def xyz(co):
  x,y,z=obj.matrix_world@co
  if n=='Rifle':return Vector((y,-x,z))*8.9
  if n=='P90':return Vector((x,y+.06,z))*9.2
  return Vector((x,y,z))*2.35
 import itertools
 for kind in ['Body','Mag','Slide']:
  if kind=='Slide' and n!='Pistol':continue
  verts=[];faces=[];slots=[]
  def face(coords,slot):
   faces.append(list(range(len(verts),len(verts)+len(coords))))
   verts.extend(coords)
   slots.append(slot)
  def box(center,size,slot):
   pts=[Vector(center)+Vector((x*size[0]/2,y*size[1]/2,z*size[2]/2)) for x,y,z in itertools.product([-1,1],repeat=3)]
   for ids in [(0,1,3,2),(4,6,7,5),(0,4,5,1),(2,3,7,6),(0,2,6,4),(1,5,7,3)]:face([pts[i] for i in ids],slot)
  for f in mesh.polygons:
   vs=[mesh.vertices[i] for i in f.vertices]
   k=part(vs[0])
   if k=='Bullet':continue
   which='Mag' if k=='Magazine' and n!='Rifle' else 'Slide' if k=='Slide' else 'Body'
   if which!=kind:continue
   coords=[xyz(v.co) for v in vs]
   slot={'Rifle':['Walnut','Rubber','Steel','WalnutDark','Gunmetal','Gold','Brass'],'P90':['Smoke','Gunmetal','Olive'],'Pistol':['Steel','Gunmetal','Gunmetal','Graphite','Steel','Slide']}[n][f.material_index]
   face(coords,slot)
  if n=='Rifle' and kind=='Mag':
   box((-9,0,-4.6),(6,2.6,13),'Gunmetal')
   box((-9,0,-11.2),(6.4,2.9,.6),'Rubber')
   for x in [-10.6,-9,-7.4]:box((x,0,-5),(0.25,2.8,10),'Steel')
  if kind=='Body' and n!='Pistol':
   x,z=(16,12.45) if n=='P90' else (37.5,7.5)
   box((x,0,z-.64),(.55,.36,1.23),'Rubber')
   box((x,0,z-.13),(.58,.38,.26),'Amber')
   rear=12 if n=='P90' else -16
   for side in [-1,1]:
    box((rear,side*.85,z-.96),(1.25,.54,1.85),'Gunmetal')
    box((rear-.65,side*.85,z-.32),(.09,.27,.27),'Ivory')
   box((rear,0,z-1.82),(1.45,2.25,.48),'Steel')
  if kind=='Mag' and n=='Pistol':box((-8.7,0,-7.57),(5,2.62,.55),'Graphite')
  if kind=='Slide':box((10.12,0,7.1),(.52,.24,.24),'Amber')
  data=bpy.data.meshes.new('WeaponPart')
  data.from_pydata([tuple(v*.01) for v in verts],[],faces)
  ob=bpy.data.objects.new('SM_'+n+kind+('Sight' if kind=='Slide' else ''),data)
  bpy.context.collection.objects.link(ob)
  keys=sorted(set(slots))
  for key in keys:
   mat=bpy.data.materials.new('PB'+key)
   data.materials.append(mat)
  for f,s in zip(data.polygons,slots):f.material_index=keys.index(s)
  bpy.ops.object.select_all(action='DESELECT')
  ob.select_set(True);bpy.context.view_layer.objects.active=ob
  bpy.ops.object.mode_set(mode='EDIT')
  bpy.ops.mesh.select_all(action='SELECT')
  bpy.ops.mesh.remove_doubles(threshold=.000001)
  bpy.ops.object.mode_set(mode='OBJECT')
  bpy.ops.export_scene.fbx(filepath=os.path.abspath(ob.name+'.fbx'),use_selection=True,axis_forward='-Y',axis_up='Z',bake_anim=False,mesh_smooth_type='FACE')
  print('INFO',ob.name,keys)
