"""Blender 5.2. Original Fruit Co. kit. Coordinates in cm, floor pivots, one vertex-painted draw per mesh."""
import bpy as b, bmesh, math
from mathutils import Vector, Euler
from pathlib import Path
folder=Path(__file__).resolve().parent
b.ops.wm.read_factory_settings(use_empty=True)
scene=b.context.scene
scene.unit_settings.system='METRIC'
b.context.preferences.filepaths.save_version=0
metal='536973'; black='17252D'; shade='253B45'; teal='236462'; jade='428882'
brass='E0932E'; sun='FFBF48'; cream='E9DDC1'; rust='A9442A'; steel='A3B1AC'
wood='AE7344'; paper='C58B51'; pale='DDAC68'; ink='1F3939'; red='CE4730'
def linear(h):
    return tuple((int(h[i:i+2],16)/255)**2.2 for i in (0,2,4))+(1,)
verts=[];faces=[];colors=[]
def block(x,y,z,w,d,h,c,tilt=0,twist=0):
    i=len(verts)
    rot=Euler((0,math.radians(tilt),math.radians(twist))).to_matrix()
    for k in range(8):
        a=Vector((w*(k%2-.5),d*((k//2)%2-.5),h*(k//4-.5)))
        verts.append((rot@a+Vector((x,y,z)))*.01)
        colors.append(linear(c))
    for side in [(0,2,3,1),(4,5,7,6),(0,1,5,4),(1,3,7,5),(3,2,6,7),(2,0,4,6)]:
        faces.append(tuple(i+k for k in side))
def export(kind,bevel=.35):
    name='SM_PB_'+kind
    m=b.data.meshes.new(name)
    m.from_pydata(verts,[],faces)
    col=m.color_attributes.new(name='Paint',domain='POINT',type='FLOAT_COLOR')
    for i,c in enumerate(colors):col.data[i].color=c
    verts.clear();faces.clear();colors.clear()
    o=b.data.objects.new(name,m);scene.collection.objects.link(o)
    b.ops.object.select_all(action='DESELECT');o.select_set(True);b.context.view_layer.objects.active=o
    mod=o.modifiers.new('Edge roll','BEVEL');mod.width=bevel*.01;mod.segments=1;mod.harden_normals=True
    b.ops.object.modifier_apply(modifier=mod.name)
    bm=bmesh.new();bm.from_mesh(m)
    bmesh.ops.triangulate(bm,faces=list(bm.faces));bm.normal_update()
    uv=bm.loops.layers.uv.new('Surface')
    for f in bm.faces:
        axis=max(range(3),key=lambda i:abs(f.normal[i]))
        for l in f.loops:l[uv].uv=[v for i,v in enumerate(l.vert.co) if i!=axis]
    assert all(e.is_manifold for e in bm.edges)
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    bm.to_mesh(m);bm.free();m.update()
    print(name,len(m.polygons),o.dimensions[:])
    b.ops.export_scene.fbx(filepath=str(folder/(name+'.fbx')),use_selection=True,object_types={'MESH'},apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',axis_forward='-Y',axis_up='Z',mesh_smooth_type='FACE',use_triangles=True,use_tspace=True,colors_type='SRGB',bake_anim=False)
# X spans the opening, Z starts at the sill. Dimensions in centimetres.
from math import sin, cos, pi
def rod(a,b,r,c,n=12):
    a,b=Vector(a),Vector(b)
    axis=(b-a).normalized()
    u=axis.orthogonal().normalized()*r
    v=axis.cross(u)
    i=len(verts)
    for p in (a,b):
        for k in range(n):
            t=2*pi*k/n
            verts.append(.01*(p+cos(t)*u+sin(t)*v))
            colors.append(linear(c))
    faces.extend([tuple(range(i+n-1,i-1,-1)),tuple(range(i+n,i+2*n))])
    for k in range(n):
        j=(k+1)%n
        faces.append((i+k,i+j,i+j+n,i+k+n))
def axle(x,y,z,r,d,c,n=24):
    rod((x,y-d/2,z),(x,y+d/2,z),r,c,n)
# Slats wrap the existing gameplay slab. Pure green and magenta mark print surfaces.
block(0,0,150,302,31,300,'142327')
for s in (-1,1):
    for i in range(24):
        z=12+i*12
        block(0,s*16.4,z+5.65,301,2.1,11.3,'00FF00')
        block(0,s*17.4,z+1.2,301,1.2,1.65,'456568')
    block(0,s*16.7,6,301,4,12,'242726')
    for x in range(-140,141,28):
        axle(x,s*18.9,7,1.35,1.2,'796E5B',6)
export('ShutterLeaf',.32)
# Header with steel roll, gearbox, inspection covers, cable and switch on both faces.
block(0,0,313,336,39,24,'B06A21')
for s in (-1,1):
    rod((-158,s*20,307),(158,s*20,307),6,'594C3D',16)
    block(0,s*24,316,336,16,18,'E39123')
    block(0,s*29,307,330,6,2,'663C21')
    for side in (-1,1):
        x=side*158
        block(x,s*17,150,16,10,300,'80786B')
        block(side*151,s*21,151,3,5,298,'403E38')
        block(side*165,s*22,151,2.6,4,298,'A49B86')
        block(x,s*24,55,16,6,110,'FF00FF')
        block(x,s*26,313,15,16,24,'BC6C1E')
        for z in (5,105,139,192,246,294,307,320):
            axle(x-side*4,s*(34 if z>300 else 27 if z<110 else 22),z,1.6,1.6,'504D43',6)
    x=s*158
    rod((x,s*26,168),(x,s*26,304),1.6,'3A382E')
    block(x,s*26,162,14,11,23,'423A31')
    block(x,s*32,162,12,3,20,'CD811B')
    axle(x,s*34,163,4.5,3,'4E3F2F')
    axle(x,s*36,163,3.4,3,'FFB22A')
    rod((s*166,s*21,313),(s*193,s*21,313),9,black,16)
    for j in range(6):
        t=s*(173+3*j)
        rod((t,s*21,313),(t+s*1.5,s*21,313),10,'646052',16)
    block(s*170,s*26,302,11,14,15,metal)
    rod((x,s*26,285),(s*170,s*26,298),1.6,'3A382E')
export('ShutterFrame',.45)
b.ops.wm.save_as_mainfile(filepath=str(folder/'RollerShutter.blend'),compress=True)
