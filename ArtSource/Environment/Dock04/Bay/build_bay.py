"""Original Dock 04 interior dock leveller facade, dimensions in centimetres."""
from pathlib import Path
from math import pi, sin, cos, hypot, atan2
from mathutils import Vector
import bpy, bmesh, random
from mathutils import Euler

root=Path(__file__).resolve().parent
name='SM_PB_Bay_01'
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
# Recessed header face preserves the map's dimensional text at x=31.
box(25,0,612,5,856,185,T)
box(28.6,0,614,2,676,151,D)
for z in (530,696):
    box(32,0,z,10,864,10,O)
    box(37,0,z+4,2,864,1.4,W)
    for y in range(-415,416,83):bolt(38,y,z,1.35)
# Folded channel reveals and protected roller cassette.
box(34,0,483,30,703,46,D)
rod(47,0,483,694,21,S,16,rz=pi/2)
for y in (-320,-182,0,182,320):
    rod(47,y,483,10,22.5,D,16,rz=pi/2)
    rod(47,y+4,483,2,22.75,R,16,rz=pi/2)
box(48,0,510,60,704,10,T)
box(78,0,502,4,704,16,D)
box(81,0,505,3,706,6,O)
for y in range(-340,341,68):bolt(83,y,505,1.25)
# Steel lattice transom.
box(43,0,758,8,866,110,D)
for y in range(-421,422,21):box(49,y,761,5,4,106,T)
for z in (713,807):
    box(59,0,z,30,882,14,T)
    box(74,0,z+5,2,884,3,S)
    box(74,0,z-5,2,884,3,D)
for i in range(8):
    y=-420+105*i
    beam(60,y,718 if i%2==0 else 801,y+105,801 if i%2==0 else 718,12,13,O)
    z=714 if i%2==0 else 806
    box(76,y,z,4,33,21,D)
    for j in (-10,10):bolt(78,y+j,z)
# Battered cast shoes, tracks, roll-up door supports, hazard guards.
for s in (-1,1):
    Y=402*s
    box(50,Y,229,26,76,458,D)
    box(65,Y,234,10,51,440,T)
    for d in (-1,1):
        box(63,Y+d*31,234,24,7,442,T)
        box(76,Y+d*31,234,2,3,442,S)
    box(56,Y,6,60,104,12,D)
    box(58,Y,15,53,94,7,S)
    box(71,Y,86,17,82,138,O)
    for z in (42,82,122):
        box(80,Y,z,2,76,18,D,rx=-s*.33)
    for z in (23,151):
        box(79,Y,z,11,89,8,R)
        for j in (-34,34): bolt(85,Y+j,z)
    for i in range(34):
        z=rng.uniform(22,146); y=rng.uniform(-39,39)
        box(81.4,Y+y,z,.3,rng.uniform(1,8),rng.uniform(.25,1.6),rng.choice((R,W,S)),rx=rng.uniform(-.45,.45))
    for z in (191,224,309,394):
        box(72,Y,z,4,55,10,D)
        for j in (-19,19):bolt(75,Y+j,z)
    box(62,Y,442,35,86,29,T)
    box(81,Y,445,4,88,10,O)
    for j in (-30,30):bolt(84,Y+j,445)
    # Flank lamps at x44 z481 remain visible.
    box(47,Y,522,37,84,31,D)
    box(53,Y,612,45,73,153,T)
    box(76,Y,612,3,57,119,D)
    for i in range(11):box(80,Y,563+i*9.6,8,48,4,S,ry=.24)
    for j in (-28,28):
        for z in (547,677):bolt(77,Y+j,z)
    for z in (535,690):box(75,Y,z,12,78,8,R)
    # Raised twin conduits and collars.
    for y,r,c in ((Y+42*s,3.5,S),(Y+51*s,2.5,R)):
        rod(52,y,405,752,r,c,ry=pi/2)
        for z in (90,208,320,462,564,701,765):rod(52,y,z,7,r+1,D,ry=pi/2)
    for z in (164,418):
        box(72,Y,z,6,76,8,O)
        box(75,Y,z+4,1.5,73,1,W)
    for z in (203,250,283,333,368):
        box(70,Y,z,3,7,13,D)
# Local switchgear.
box(78,391,257,16,41,60,D)
box(87,391,258,5,38,56,O)
box(90,391,272,2,30,16,W)
for j in range(7):box(91.2,381+j*3,272,1,1.4,8,D)
rod(91,391,248,5,12,D,16)
rod(95,391,248,6,8,R,16)
# cap panels at top
box(58,0,817,39,890,6,S)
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
cam=bpy.context.object;cam.data.type='ORTHO';cam.data.ortho_scale=11.7
cam.rotation_euler=(Vector((.45,0,4))-cam.location).to_track_quat('-Z','Y').to_euler();scene.camera=cam
scene.render.resolution_x=930;scene.render.resolution_y=800
scene.render.filepath=str(root.parents[3]/'Saved'/'BayReview.png')
bpy.ops.render.render(write_still=True)
