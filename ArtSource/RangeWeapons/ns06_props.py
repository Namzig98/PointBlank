"""Blender 5.2. Orthographic item art and matching per-object reconstruction references."""
import bpy as b, math
from mathutils import Vector,Euler
from pathlib import Path
base=Path(__file__).resolve().parents[2]
ui=base/'Plugins/PointBlankRange/Resources/Dock04'
out=base/'Docs/Art/NS06/Tripo'
b.ops.wm.read_factory_settings(use_empty=True)
s=b.context.scene
s.render.engine='CYCLES';s.cycles.samples=5;s.cycles.use_denoising=True
s.cycles.max_bounces=3;s.render.film_transparent=True
s.render.resolution_percentage=100
s.view_settings.view_transform='AgX';s.view_settings.look='AgX - Medium High Contrast'
s.world=b.data.worlds.new('Fill');s.world.color=(.43,.48,.56)
b.ops.object.camera_add();cam=b.context.object;cam.data.type='ORTHO';s.camera=cam;cam.data.clip_end=2000
for xyz,power,size,col in [((-5,-3,9),1350,5,(1,.85,.64)),((4,5,5),1750,3,(.65,.86,1)),((0,6,2),850,4,(1,.63,.29))]:
 b.ops.object.light_add(type='AREA',location=xyz)
 l=b.context.object;l.data.energy=power;l.data.size=size;l.data.color=col
 l.rotation_euler=(-l.location).to_track_quat('-Z','Y').to_euler()
def mat(color,metal=0,rough=.43):
 m=b.data.materials.new(color);m.use_nodes=True
 bs=m.node_tree.nodes.get('Principled BSDF')
 bs.inputs[0].default_value=tuple((int(color[i:i+2],16)/255)**2.2 for i in (0,2,4))+(1,)
 bs.inputs['Metallic'].default_value=metal;bs.inputs['Roughness'].default_value=rough
 return m
K=mat('17202B');H=mat('384957',.55);T=mat('216862');Y=mat('E59025');W=mat('EFE4C4')
A=mat('9DB9BE',.78,.25);G=mat('F9AD30',.72,.23);R=mat('982E2B');P=mat('592C91')
L=mat('6A3825');M=mat('9DA576');B=mat('1149B7',.46,.1);F=mat('35D5CD',.25)
objects=[]
def finish(m,coords,r=0,bev=.023):
 o=b.context.object;o.data.materials.append(m);o.location=coords;o.rotation_euler.z=math.radians(r)
 if bev:
  mod=o.modifiers.new('Chamfer','BEVEL');mod.width=bev;mod.segments=3;mod.harden_normals=True
 objects.append(o);return o
def box(x,y,z,w,h,t,m,r=0,bev=.023):
 b.ops.mesh.primitive_cube_add(size=1);o=b.context.object;o.dimensions=(w,h,t)
 b.ops.object.transform_apply(location=False,rotation=False,scale=True)
 return finish(m,(x,y,z),r,bev)
def disc(x,y,z,r,t,m,n=48):
 b.ops.mesh.primitive_cylinder_add(vertices=n,radius=r,depth=t)
 return finish(m,(x,y,z),0,.012)
def label(txt,x,y,z,size,m):
 b.ops.object.text_add()
 o=b.context.object;o.data.body=txt;o.data.size=size;o.data.align_x='CENTER';o.data.align_y='CENTER';o.data.extrude=.004
 return finish(m,(x,y,z),0,0)
def render(name,folder='Inventory',asset=True,wide=False,standing=False):
 path=out/folder/name;path.mkdir(exist_ok=True,parents=True)
 b.context.view_layer.update()
 points=[o.matrix_world@Vector(p) for o in objects for p in o.bound_box]
 center=Vector([(min(p[k] for p in points)+max(p[k] for p in points))*.5 for k in range(3)])
 dim=max((p-center).length for p in points)
 # Transform camera and softboxes together for props authored at different scales.
 for l in s.objects:
  if l.type=='LIGHT':
   if 'unit' not in l:l['unit']=tuple(l.location);l['watts']=l.data.energy;l['size']=l.data.size
   l.location=center+Vector(l['unit'])*dim;l.data.energy=l['watts']*dim*dim;l.data.size=l['size']*dim
 def shot(v,filename,icon=False):
  cam.location=center+Vector(v).normalized()*dim*5
  cam.rotation_euler=(-Vector(v)).to_track_quat('-Z','Y').to_euler()
  b.context.view_layer.update()
  inv=cam.matrix_world.inverted()
  pts=[inv@p for p in points]
  w,h=[max(p[i] for p in pts)-min(p[i] for p in pts) for i in (0,1)]
  cam.location+=cam.rotation_euler.to_matrix()@Vector([(max(p[i] for p in pts)+min(p[i] for p in pts))*.5 for i in (0,1)]+[0])
  cam.data.ortho_scale=max(w,h)*1.10
  edge=480 if icon else 1024
  s.render.resolution_x=int(edge*max(.25,w/max(w,h))) if icon else edge
  s.render.resolution_y=int(edge*max(.25,h/max(w,h))) if icon else edge
  s.render.filepath=str(filename);b.ops.render.render(write_still=True)
 if asset:shot((.16,-.52,1) if not wide else (.08,-.54,1),ui/(name+'.png'),True)
 angles=[(.62,-1,.49),(0,-1,0),(1,0,0),(-.52,1,.43)] if standing else [(.42,-.75,1),(0,-.001,1),(1,-.1,.35),(-.54,-.68,-1)]
 for n,v in zip(['Upload','Front','Right','Back'],angles):shot(v,path/(n+'.png'))
 for o in objects:b.data.objects.remove(o,do_unlink=True)
 objects.clear()
def money(x,y,z,band,dirty=False):
 box(x,y,z,1.84,.86,.34,M)
 for i in range(5):box(x,y,z-.14+i*.062,1.85,.865,.009,W)
 box(x,y,z+.18,1.76,.79,.02,T)
 box(x,y,z+.194,1.68,.70,.015,M)
 disc(x,y,z+.21,.29,.02,T)
 for a in (-1,1):
  label('100',x+a*.61,y,z+.211,.17,T)
 box(x-.05,y,z,.37,.90,.47,band)
 if dirty:
  for i in range(18):
   disc(x+.44+.16*math.cos(i*3.7),y+.21*math.sin(i*7),z+.24,.07+.10*(i%3)/2,.015,P,9)
for name,count,band in [('Cash',1,Y),('Manager',2,R),('OffBooksCash',3,T),('Stained',1,P)]:
 for i in range(count):money(0,(i-(count-1)*.5)*.76,i*.17,band,name=='Stained')
 render(name)
for name,col in [('Ledger',L),('Passport',T)]:
 box(0,0,0,1.42,1.95,.24 if name=='Ledger' else .1,W)
 for sign in (-1,1):box(0,0,sign*(.13 if name=='Ledger' else .06),1.51,2,.045,col)
 box(-.72,0,0,.14,2,.32 if name=='Ledger' else .18,col)
 if name=='Ledger':
  box(0,.31,.16,1.02,.54,.03,W);label('04',0,.31,.181,.32,K)
  box(.52,0,0,.11,2.02,.35,R)
  for y in (-.78,.78):box(-.72,y,0,.16,.1,.33,G)
 else:
  disc(0,.05,.092,.39,.025,G,8);disc(0,.05,.11,.32,.02,T,8)
  disc(0,.05,.125,.18,.02,G,6)
  label('PASSPORT',0,.68,.1,.19,G);box(0,-.71,.1,.34,.19,.032,G)
 render(name)
box(0,0,0,1.06,2.05,.32,K,bev=.13);box(0,.38,.16,.93,.96,.07,H)
box(0,.38,.20,.79,.79,.02,T);label('04:18',0,.45,.23,.23,F)
for x in [-.31,0,.31]:
 for j in range(4):box(x,-.28-j*.186,.18,.265,.14,.07,A if j else Y)
box(0,.075,-.17,.85,1.52,.04,H)
render('Phone')
for y in [-1.1+i*.2 for i in range(12)]:
 box(0,y,0,.59,.188,.16,G);box(0,y,.08,.30,.17,.072,G)
disc(0,0,.13,.61,.29,G);disc(0,0,.29,.52,.08,K)
for i in range(12):
 a=math.pi*i/6;box(.43*math.sin(a),.43*math.cos(a),.34,.04,.105,.023,W,-i*30)
box(-.11,.085,.365,.047,.31,.03,G,51);box(.123,.127,.365,.037,.40,.026,W,-42);disc(0,0,.39,.053,.02,Y)
render('Watch')
box(-.23,0,0,1.47,.78,.32,H,bev=.08)
box(-.29,0,0,1.12,.81,.35,T);box(-.67,0,0,.12,.84,.39,Y)
box(.74,0,0,.55,.59,.16,A)
for y in (-.14,.14):box(.79,y,.08,.14,.12,.02,K)
label('SSD',-.14,0,.19,.22,W);render('Drive')
box(0,0,0,1.42,1.48,.15,T)
for i in range(8):
 for a in [-1,1]:
  box(-.56+i*.16,.71*a,0,.09,.27,.17,G)
  box(.69*a,-.56+i*.16,0,.27,.09,.17,G)
box(0,0,.14,1.14,1.12,.20,K);box(0,0,.25,.77,.74,.055,G);box(0,0,.29,.61,.57,.05,B)
render('Chip')
for name,count,metal in [('Ingot',1,A),('GoldBars',3,G)]:
 for i in range(count):
  y=[0,-.46,.46][i] if count>1 else 0;z=.39 if count>1 and i==0 else 0
  box(0,y,z,1.92,.88,.4,metal,bev=.095)
  label('999',0,y,z+.2,.27,K if count==1 else L)
 render(name)
for i in range(5):
 y=(i-2)*.29
 for x,length,rad,matl in [(0,2,.148,L),(.56,.31,.16,R),(.39,.045,.161,G),(.73,.045,.161,G)]:
  o=disc(x,y,0,rad,length,matl,16);o.rotation_euler.y=math.pi/2
box(-.36,0,0,.26,1.55,.35,Y)
render('Cigars')
for r1,r2,z,h,col in [(.02,.95,-.33,.67,B),(.95,.94,.05,.10,F),(.94,.51,.28,.37,B)]:
 b.ops.mesh.primitive_cone_add(vertices=8,radius1=r1,radius2=r2,depth=h)
 finish(col,(0,0,z),22.5,.008)
render('Sapphire')
box(0,0,0,3.8,1.04,.49,K,bev=.11);box(0,0,0,3.85,1.07,.10,H)
for x in [-1.58,-1.29,-.96,.96,1.29,1.58]:box(x,0,0,.11,1.1,.56,H)
for x in [-1.1,1.1]:box(x,-.56,0,.28,.11,.34,Y)
for x in [-.36,.36]:box(x,-.64,0,.10,.32,.13,H)
box(0,-.78,0,.82,.10,.13,K);box(0,0,.25,.86,.31,.04,T)
render('LongCase',wide=True)
box(0,-.14,0,1.64,1.65,.42,K,bev=.18)
for x in [-.55,.55]:box(x,.76,0,.4,.9,.31,H,bev=.09)
box(0,-.07,.21,1.39,1.48,.20,H,bev=.11)
for i in range(5):box(0,.43-.21*i,.32,1.22,.09,.07,K)
for x in [-.44,0,.44]:box(x,-.52,.36,.39,.61,.23,T,bev=.07);box(x,-.38,.49,.38,.24,.05,H)
box(0,.40,.38,.53,.18,.05,Y)
render('Armor')
# NS05 priority freight
disc(0,0,0,.81,.21,G,12);disc(0,0,.115,.69,.04,R,12)
disc(0,0,.146,.49,.05,G,12);label('04',0,0,.18,.42,K)
for i in range(12):
 a=i*math.pi/6;disc(.595*math.cos(a),.595*math.sin(a),.155,.04,.03,W,6)
render('CustomsSeal')
money(0,-.15,0,W)
for x,y in [(-.76,.36),(-.32,.51),(.3,.56),(.77,.34)]:
 disc(x,y,.26,.224,.09,G,24);disc(x,y,.311,.161,.02,Y,24)
render('CashTips')
box(0,0,0,1.8,1.44,.85,W,bev=.1)
box(0,0,.31,1.88,1.50,.28,B)
box(0,0,.46,1.64,1.29,.08,F)
for x in (-.65,.65):box(x,0,0,.14,1.56,1.04,K)
for i in range(3):box(0,0,.53,.8,.087,.045,W,i*60)
render('ColdShipment')
for name in ['Manifest','Bonds']:
 box(0,0,0,2.14,1.33,.13,L if name=='Manifest' else T)
 box(0,0,.085,2.02,1.2,.09,W)
 for j in range(6):box(-.3,.35-j*.14,.14,1.16,.033,.012,T)
 if name=='Manifest':
  box(-.88,0,.16,.21,.81,.098,A)
  disc(.56,.01,.14,.33,.03,R,12);label('X',.56,.01,.17,.44,W)
 else:
  box(.62,0,0,.24,1.39,.34,R)
  disc(.62,0,.2,.29,.063,G,14)
  label('1000',-.35,.16,.17,.295,K)
 render(name)
box(0,0,0,2,1,.38,H);box(0,0,.22,1.9,.9,.14,T)
for i in range(6):
 box(-.79+i*.31,-.51,0,.22,.22,.22,G)
 box(-.79+i*.31,.28,.32,.17,.21,.1,A)
box(-.38,-.11,.36,.8,.31,.16,K)
for x in (.23,.5,.77):disc(x,-.12,.34,.085,.1,Y)
render('Relay')
for i,y in enumerate([-.48,.48,0]):
 z=.43 if i==2 else 0
 box(0,y,z,1.87,.91,.42,A,bev=.08)
 label('Ag  999',0,y,z+.21,.225,K)
render('SilverBars')
box(0,0,0,1.8,1.42,.38,R,bev=.17);box(0,0,.2,1.67,1.29,.15,G,bev=.09);box(0,0,.28,1.55,1.2,.16,K,bev=.1)
for x,y,gem in [(-.38,.25,F),(.38,.25,B),(0,-.27,R)]:
 disc(x,y,.4,.31,.13,G,8);disc(x,y,.5,.261,.16,gem,8)
render('StolenJewels')
box(0,0,0,1.8,1.29,.69,W,bev=.16)
for x in [-.61,.61]:box(x,0,0,.24,1.31,.715,L,bev=.05)
box(0,0,0,1.83,.26,.73,Y);disc(0,0,.39,.27,.06,R,8)
render('SealedKilo')
box(0,0,0,1.78,1.46,.41,K,bev=.115);box(0,0,.23,1.62,1.29,.12,H)
box(0,.27,.31,1.12,.42,.06,K);label('07  94',0,.27,.352,.31,F)
for x in [-.55,-.27,0,.27,.55]:
 for y in [-.17,-.43]:box(x,y,.32,.21,.19,.12,Y if x==.55 else A)
render('CipherKit')
with b.data.libraries.load(str(base/'ArtSource/Environment/NightShift/Benchmark/FruitCo_Kit.blend')) as (src,dst):dst.objects=src.objects
for obj in dst.objects:
 s.collection.objects.link(obj);obj.location=(0,0,0)
 m=mat('FFFFFF');attr=m.node_tree.nodes.new('ShaderNodeVertexColor');attr.layer_name='Paint'
 m.node_tree.links.new(attr.outputs[0],m.node_tree.nodes.get('Principled BSDF').inputs[0])
 obj.data.materials.append(m)
 objects.append(obj)
 render(obj.name.replace('SM_PB_',''),'Warehouse',False,standing=True)
