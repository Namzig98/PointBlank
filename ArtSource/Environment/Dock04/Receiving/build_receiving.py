"""Original Dock 04 interior receiving wings, dimensions in centimetres."""
from pathlib import Path
from math import pi, sin, cos, hypot, atan2
from mathutils import Vector
import bpy, bmesh, random
from mathutils import Euler

root=Path(__file__).resolve().parent
name='SM_PB_Receiving'
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.unit_settings.system='METRIC'
scene.render.engine='CYCLES'
scene.cycles.samples=5
scene.cycles.use_denoising=True
colors=[('Teal','25646A'),('Shade','152A31'),('Ochre','E49D38'),('Wheat','F1D8A1'),('Steel','789093'),('Oxide','914630')]
T,D,O,W,S,R=range(len(colors))
v=[]; faces=[]; ids=[]
rng=random.Random(404)
def part(x,y,z,points,sides,c,rx=0,ry=0,rz=0):
    n=len(v)
    mat=Euler((rx,ry,rz)).to_matrix()
    loc=Vector((x,y,z))
    v.extend((mat@Vector(p)+loc)*.01 for p in points)
    for f in sides:
        faces.append(tuple(i+n for i in f))
        ids.append(c)
def prism(x,y,z,depth,poly,c,**kw):
    m=len(poly)
    points=[(dx,b,h) for dx in (-depth/2,depth/2) for b,h in poly]
    sides=[tuple(reversed(range(m))),tuple(range(m,2*m))]
    for j in range(m):
        k=(j+1)%m
        sides.append((j,k,k+m,j+m))
    part(x,y,z,points,sides,c,**kw)
def box(x,y,z,a,b,h,c,**kw):
    prism(x,y,z,a,[(-b/2,-h/2),(b/2,-h/2),(b/2,h/2),(-b/2,h/2)],c,**kw)
def rod(x,y,z,l,r,c,count=10,**kw):
    prism(x,y,z,l,[(r*cos(i*2*pi/count),r*sin(i*2*pi/count)) for i in range(count)],c,**kw)
def bolt(x,y,z,r=1.8):
    rod(x,y,z,.8,r*1.25,D)
    rod(x+.6,y,z,1.4,r,S,6)
def beam(x,y,z,y2,z2,d,w,c):
    box(x,(y+y2)/2,(z+z2)/2,d,hypot(z2-z,y2-y),w,c,rx=atan2(z2-z,y2-y))
# Model in warehouse coordinates, then reflect each solid for UE handedness.
def bay_fan(y,z,r):
    box(26,y,z,16,r*2+41,r*2+41,D)
    box(37,y,z,7,r*2+32,r*2+32,T)
    rod(43,y,z,8,r+9,S,40)
    rod(48,y,z,4,r+3,D,40)
    for j in range(8):
        a=j*pi/4
        prism(52,y,z,3,[(9,-6),(r*.85,-28),(r*.93,2),(r*.68,12),(20,9)],S,rx=a)
    for j in range(6):
        a=j*pi/3
        beam(56,y,z,y+(r+5)*cos(a),z+(r+5)*sin(a),4,5,D)
    rod(57,y,z,6,25,D,20)
    rod(61,y,z,5,19,O,16)
    rod(65,y,z,4,7,S)
    for dy in (-r-7,r+7):
        for dz in (-r-7,r+7): bolt(41,y+dy,z+dz,3)
    for i in range(-5,6):
        dy=i*15
        box(69,y+dy,z,2.5,2.5,2*((r+6)**2-dy**2)**.5,D)
    box(48,y,z+r+21,65,r*2+60,6,O)
    box(38,y,z-r-24,45,r*2+52,10,S)

def grille(y,z,w,h):
    box(25,y,z,16,w,h,S)
    box(34,y,z,5,w-10,h-10,D)
    for dz in range(12,h-8,11):
        box(40,y,z+dz-h/2,12,w-16,4,T,ry=.45)
    for dy in (-w/2+3,w/2-3):
        for dz in (-h/2+5,h/2-5): bolt(34,y+dy,z+dz)

def riser(y,top,col):
    rod(35,y,top/2,top,11,col,12,ry=pi/2)
    for z in (37,145,258,405,top-29):
        box(21,y,z,10,52,13,D)
        rod(35,y,z,9,14,S,12,ry=pi/2)
        for s in (-1,1): bolt(26,y+s*21,z,1.7)
    for z in (201,221,top-62): rod(35,y,z,10,11.6,W,12,ry=pi/2)
    box(40,y,top+3,48,57,37,D)
    box(66,y,top+3,6,49,31,col)

# Painted kick guards, rust seam, upper siding and raised channel.
for side in (-1,1):
    near,far=(460,1410)
    c=side*(near+far)/2
    for i in range(30):
        y=side*(near+16+i*31.6)
        box(19,y,555,7,31,310,T if i%8 else D)
        box(26,y-10,555,9,4,310,S)
    for z,hue in [(395,D),(408,O),(698,D)]:
        box(41,c,z,52,950,12,hue)
    for y in range(489,1410,72):
        bolt(67,side*y,395,2.7)
    for z,col in [(675,R),(651,S)]:
        rod(43,c,z,950,7,col,10,rz=pi/2)
        for y in range(504,1400,142):
            rod(43,y*side,z,11,10,D,10,rz=pi/2)
    end=1000 if side>0 else 1408
    middle=side*(460+end)/2
    width=end-460
    box(18,middle,77,5,width,154,T)
    for z,h,col in [(9,18,D),(29,6,O),(142,8,D),(153,6,O)]:
        box(25,middle,z,15,width,h,col)
    for i in range(8):
        y=middle-width/2+(i+.5)*width/8
        box(22,y,84,2,width/8-5,100,D)
        box(23.5,y,84,1.5,width/8-11,94,T)
        bolt(25,y,119)
        for j in range(4):
            box(24.5,y+rng.uniform(-18,18),rng.uniform(44,85),.4,rng.uniform(2,15),rng.uniform(.5,1.9),rng.choice([S,R]),rx=rng.uniform(-.12,.12))

# Header frames clear the dimensional lettering and the floor path.
for y,z,w,h in [(-802,304,620,107),(705,210,478,90),(1200,325,353,80)]:
    if y==1200: box(19,y,z,6,w,h,D)
    for s in (-1,1):
        box(28,y,z+s*(h/2+4),21,w+8,6,S)
        box(28,y+s*(w/2+2),z,21,5,h+11,D)
    for s in (-1,1):
        for dz in (-h/2-4,h/2+4): bolt(39,y+s*(w/2-9),z+dz,1.5)

# Twin extraction turbines and air intakes.
for y in (-654,-955): bay_fan(y,525,91)
grille(-1326,531,148,188)
grille(657,531,257,180)
grille(1160,531,339,180)
for y,col in [(-1131,R),(-1204,O),(960,R)]: riser(y,561,col)
for y in (998,1402):
    box(26,y,138,21,41,276,D)
    box(38,y,150,6,24,251,S)
    box(42,y,54,9,35,108,O)
    for z in range(19,102,28):
        box(47,y,z,2,29,11,D,rx=.36)
    for z in (123,190,249): bolt(42,y,z,2)
box(34,1200,277,35,445,14,O)
for y in (1076,1200,1324):
    box(43,y,379,55,92,13,D)
    box(63,y,374,27,78,8,W)
# Pressure cabinets on service wing.
for y in (552,697,842):
    box(29,y,317,25,132,101,T)
    box(43,y,317,5,125,96,S)
    for dy in (-48,48):
        for z in (281,352):bolt(46,y+dy,z)
    rod(48,y-22,320,10,31,D,24)
    rod(54,y-22,320,3,26,W,24)
    a=rng.uniform(.4,2.5)
    beam(56,y-22,320,y-22+20*cos(a),320+20*sin(a),2,4,R)
    rod(57,y-22,320,3,4,D)
    for z,col in [(339,R),(317,O),(295,D)]:rod(48,y+27,z,8,8,col)
# UE FBX mirrors Y. Keep face winding and authored world dimensions.
assert all(abs(p.y)>=4.58 for p in v)
assert all(p.z>=2.699 or p.y<=10.2 or p.y>=13.8 for p in v)
for p in v:p.y=-p.y
faces=[tuple(reversed(f)) for f in faces]

mesh=bpy.data.meshes.new(name)
mesh.from_pydata(v,[],faces)
mesh.update()
obj=bpy.data.objects.new(name,mesh)
scene.collection.objects.link(obj)
for key,rgb in colors:
    m=bpy.data.materials.new('M_PB_'+key)
    m.diffuse_color=tuple((x/255)**2.2 for x in bytes.fromhex(rgb))+(1,)
    m.roughness=.53
    m.metallic=.18 if key in ('Steel','Teal') else 0
    m.use_nodes=True
    bsdf=m.node_tree.nodes.get('Principled BSDF')
    bsdf.inputs['Base Color'].default_value=m.diffuse_color
    bsdf.inputs['Roughness'].default_value=m.roughness
    bsdf.inputs['Metallic'].default_value=m.metallic
    mesh.materials.append(m)
for p,i in zip(mesh.polygons,ids):p.material_index=i
weights=mesh.attributes.new('bevel_weight_edge','FLOAT','EDGE')
adjacency = [[] for p in mesh.vertices]
for e in mesh.edges:
    for i in e.vertices:
        adjacency[i].append(e)
seen=set()
for i in range(len(adjacency)):
    if i in seen: continue
    island=[]
    frontier=[i]
    while frontier:
        j=frontier.pop()
        if j in seen: continue
        seen.add(j)
        for e in adjacency[j]:
            island.append(e)
            frontier.extend(e.vertices)
    shortest=min((mesh.vertices[e.vertices[0]].co-mesh.vertices[e.vertices[1]].co).length for e in island)
    if shortest>.015:
        for e in island:
            weights.data[e.index].value=1.0
obj.select_set(True)
bpy.context.view_layer.objects.active=obj
bev=obj.modifiers.new('Soft painted edges','BEVEL')
bev.width=.006;bev.limit_method="WEIGHT";bev.segments=1;bev.harden_normals=True
bpy.ops.object.modifier_apply(modifier=bev.name)
bm=bmesh.new();bm.from_mesh(mesh)
assert all(e.is_manifold for e in bm.edges)
bmesh.ops.triangulate(bm,faces=list(bm.faces))
bm.normal_update()
uv=bm.loops.layers.uv.new('UVMap')
for f in bm.faces:
    a,b=sorted(range(3),key=lambda i:abs(f.normal[i]))[:2]
    origin = f.calc_center_median()
    for loop in f.loops:
        co=(loop.vert.co-origin)*4
        loop[uv].uv=(co[a],co[b])
bm.to_mesh(mesh);bm.free()
mesh.update()
mesh.calc_tangents()
assert all(l.tangent.length>.99 for l in mesh.loops)
print('PB03 tris',len(mesh.loop_triangles),'bounds',obj.bound_box[0][:],obj.bound_box[6][:])
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(root/(name+'.blend')))
bpy.ops.export_scene.fbx(filepath=str(root/(name+'.fbx')),use_selection=True,object_types={'MESH'},apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',axis_forward='-Y',axis_up='Z',mesh_smooth_type='FACE',use_triangles=True,use_tspace=True,bake_anim=False,add_leaf_bones=False)
# Review scene is separate from the export.
world=bpy.data.worlds.new('Review')
world.color=(.35,.37,.4);scene.world=world
bpy.ops.object.light_add(type='AREA',location=(6,-5,10))
key=bpy.context.object;key.data.energy=1200;key.data.shape='DISK';key.data.size=5
key.rotation_euler=(Vector((.6,0,3))-key.location).to_track_quat('-Z','Y').to_euler()
bpy.ops.object.camera_add(location=(14,3.5,7.5))
cam=bpy.context.object;cam.data.type='ORTHO';cam.data.ortho_scale=32
cam.rotation_euler=(Vector((.45,0,4))-cam.location).to_track_quat('-Z','Y').to_euler();scene.camera=cam
scene.render.resolution_x=1300;scene.render.resolution_y=470
scene.render.filepath=str(root.parents[3]/'Saved'/'ReceivingReview.png')
bpy.ops.render.render(write_still=True)
