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
    mod=o.modifiers.new('Edge roll','BEVEL');mod.width=bevel*.01;mod.segments=1;mod.angle_limit=.8;mod.harden_normals=True
    b.ops.object.modifier_apply(modifier=mod.name)
    bm=bmesh.new();bm.from_mesh(m)
    bmesh.ops.triangulate(bm,faces=list(bm.faces));bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces));bm.normal_update()
    uv=bm.loops.layers.uv.new('Surface')
    for f in bm.faces:
        axis=max(range(3),key=lambda i:abs(f.normal[i]))
        for l in f.loops:l[uv].uv=[v for i,v in enumerate(l.vert.co) if i!=axis]
    assert all(e.is_manifold for e in bm.edges)
    bm.to_mesh(m);bm.free();m.update()
    print(name,len(m.polygons),o.dimensions[:])
    b.ops.export_scene.fbx(filepath=str(folder/(name+'.fbx')),use_selection=True,object_types={'MESH'},apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',axis_forward='-Y',axis_up='Z',mesh_smooth_type='FACE',use_triangles=True,use_tspace=True,colors_type='SRGB',bake_anim=False)
    o.location.x=len(scene.objects)*7

# Metric modules, bevelled edges. A blue channel of one marks the luminous tubes.
from math import sin,cos,pi

dark='243639'; petrol='2B5552'; zinc='83918A'; orange='D88322'; oxide='A34327'; vent='647470'
def tube(a,b,r,c,n=12):
    a,b=Vector(a),Vector(b)
    axis=(b-a).normalized()
    u=axis.orthogonal().normalized()
    v=axis.cross(u)
    i=len(verts)
    for end in (a,b):
        for j in range(n):
            t=2*pi*j/n
            verts.append((end+r*(cos(t)*u+sin(t)*v))*.01)
            colors.append(linear(c))
    faces.extend([tuple(i+j for j in reversed(range(n))),tuple(i+n+j for j in range(n))])
    for j in range(n):
        k=(j+1)%n
        faces.append((i+j,i+k,i+n+k,i+n+j))

def xpipe(x,y,z,w,r,c,n=12):
    tube((x-w/2,y,z),(x+w/2,y,z),r,c,n)

def plate(x,z,flip):
    # Clipped shoulders on the splice gussets. Hex bolts on both sides.
    for side in [-1,1]:
        i=len(verts)
        for y in (side*8,side*10):
            for dx,dz in [(-30,0),(30,0),(15,18),(-15,18)]:
                verts.append(Vector((x+dx,y,z+dz*flip))*.01)
                colors.append(linear(zinc))
        for f in [(0,1,2,3),(4,7,6,5),(0,4,5,1),(1,5,6,2),(2,6,7,3),(3,7,4,0)]:
            faces.append(tuple(i+j for j in f))
        for dx in [-13,13]:
            tube((x+dx,side*10,z+flip*8),(x+dx,side*12,z+flip*8),3,dark,6)

# Wrap the existing 24 cm chords. Diagonals alternate at a 100 cm pitch.
for z in (10,120):
    block(0,0,z,400,26,21,petrol)
    for dz in (-9,9): block(0,0,z+dz,400,32,3,dark)
for i in range(4):
    x=-150+i*100
    block(x,0,65,121,13,14,orange,(-1)**i*42.)
    if i<3:
        block(x+50,0,65,11,15,91,petrol)
        plate(x+50,20 if i%2==0 else 110,1 if i%2==0 else -1)
for x in (-193,193):
    block(x,0,65,14,29,130,dark)
    for z in (18,65,112):
        tube((x,-16,z),(x,16,z),3,zinc,6)
export('WebTruss',.55)

# Underside of a 6 x 4 m ribbed galvanized bay.
block(0,0,16,600,400,3,vent)
for y in range(-180,200,40):
    block(0,y,12,599,10,7,'495C5C')
    block(0,y,8,599,7,2,vent)
for x in (-150,150):
    block(x,0,4,8,400,8,dark)
    block(x,0,1,15,400,2,metal)
export('RoofPan',.35)

# Serviceable twin-tube batten with porcelain sockets, latches and wire guards.
block(0,0,12,184,34,8,petrol)
block(0,0,8,180,31,1,cream)
for y in (-17,17):
    block(0,y,10,184,2,10,dark)
    block(0,y*1.068,12,176,.55,1.6,orange)
for x in (-90,90):
    block(x,0,9,4,34,12,shade)
    for y in (-7,7):block(x*.96,y,6,5,7,9,cream)
for y in (-7,7):xpipe(0,y,4.8,170,2.45,'FFF3FF',16)
for x in (-56,56):
    tube((x,-18,.75),(x,18,.75),.68,black,8)
    for y in (-18,18):
        tube((x,y,.75),(x,y,10),.68,black,8)
        block(x,y,10,4,2,5,steel)
    block(x,0,18,10,8,5,shade)
for x in (-79,79):
    for y in (-18,18):block(x,y,10,6,3,9,zinc)
export('Batten',.18)

# Red oxide sprinkler main with grooved couplers, brass drops and paired clamps.
xpipe(0,0,31,400,7,oxide,16)
for x in (-190,0,190):
    xpipe(x,0,31,8,9,dark)
    xpipe(x,0,31,5,9.4,orange if x else oxide)
    for y in [-9,9]:block(x,y,31,6,4,6,metal)
for x in (-100,100):
    xpipe(x,0,31,8,8.1,oxide)
    tube((x,0,8),(x,0,26),2.2,brass)
    tube((x,0,7),(x,0,11),3.6,metal,8)
    tube((x,0,1),(x,0,7),1.1,rust,8)
    tube((x,0,0),(x,0,1),4,brass)
for x in (-64,64):xpipe(x,0,31,5,7.3,cream)
export('FireMain',.18)

# Flanged rectangular duct with baffles, standing seams and folded return grille.
block(0,0,30,400,76,48,vent)
for x in (-196,-100,0,100,196):
    block(x,0,30,4,80,52,dark)
    block(x,0,30,2,81,53,zinc)
for y in (-37,37):
    block(0,y,10,400,4,4,zinc)
    for x in (-148,148):block(x,y*1.04,32,53,1,7,petrol)
block(0,0,4,153,60,6,metal)
block(0,0,1.7,146,52,2,black)
for x in range(-68,69,8):block(x,0,1.5,3,50,3,zinc,18)
export('Vent',.28)

# Ladder tray, power feeds, conduit, clips and equipment identification.
for y in (-22,22):
    block(0,y,8,400,3,16,petrol)
    block(0,y,2,400,5,3,zinc)
for x in range(-190,200,20):block(x,0,3,4,44,4,metal)
for y,c in [(-15,black),(-7,orange),(1,black),(11,rust),(17,metal)]:
    xpipe(0,y,9,400,3.2,c,10)
for x in (-145,0,145):
    block(x,0,14,5,44,3,dark)
    for y in (-24,24):block(x,y,8,10,2,14,brass)
export('Feeder',.2)

# Low insulated office ceiling, rails, fasteners and two rows of perforations.
block(0,0,10,200,170,6,'A4A694')
for x in (-98,0,98):block(x,0,4,4,170,8,petrol)
for y in (-83,83):block(0,y,5,200,4,5,metal)
for x in (-49,49):
    for y in (-72,72):block(x,y,6,70,2,2,vent)
export('Soffit',.2)

# Vertical service riser with handwheel, wall ears and a flanged shutoff.
tube((0,0,0),(0,0,400),7,oxide,16)
for z in (15,123,165,290,386):
    tube((0,0,z-4),(0,0,z+4),10,metal)
    if z in (123,165):tube((0,0,z-2),(0,0,z+2),10.4,orange)
    else:block(0,10,z,9,19,6,dark)
tube((0,0,132),(0,0,156),11,oxide)
tube((0,-22,144),(0,0,144),3,brass)
for i in range(16):
    def wheel(j):return (14*cos(j*pi/8),-22,144+14*sin(j*pi/8))
    tube(wheel(i),wheel(i+1),1.7,orange,8)
    if i%4==0:tube(wheel(i),(0,-22,144),1.3,orange,8)
export('Riser',.18)
b.ops.wm.save_as_mainfile(filepath=str(folder/'FruitCo_Overhead.blend'),compress=True)
