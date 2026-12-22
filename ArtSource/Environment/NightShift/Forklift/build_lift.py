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
# +X is the travel direction. Dimensions in centimetres.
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
def panel(outline,y,w,c):
    i=len(verts)
    n=len(outline)
    for yy in (y-w/2,y+w/2):
        for x,z in outline:
            verts.append(Vector((x,yy,z))*.01)
            colors.append(linear(c))
    faces.extend([tuple(range(i,i+n)),tuple(range(i+2*n-1,i+n-1,-1))])
    for k in range(n):
        j=(k+1)%n
        faces.append((i+k,i+k+n,i+j+n,i+j))
gold='DF8A21'; ochre='B56819'; honey='F4A633'; tire='232122'; tread='353132'
iron='343339'; trim='47484A'; petrol='1E4549'; rubber='292529'; chrome='B7B6A4'
# Chassis, counterweight and engine deck.
block(-5,0,42,210,73,54,iron)
panel([(-120,56),(-111,17),(-59,17),(-54,104),(-109,104),(-116,98)],0,76,gold)
panel([(-120,61),(-116,98),(-110,104),(-66,104),(-54,64)],0,108,gold)
block(-92,0,104,42,98,4,honey)
block(-11,0,51,97,106,20,ochre)
block(-24,0,74,65,92,43,trim)
block(38,0,61,57,94,6,iron)
block(70,0,57,41,90,41,gold)
# Rear grille and tail lights.
block(-119,0,81,2,60,32,black)
for z in range(68,97,6):block(-119,0,z,2,57,2.4,ochre)
for y in (-19,0,19):block(-119,y,81,2,1.6,30,metal)
block(-115,0,39,5,36,15,iron)
for s in (-1,1):
    block(-117,s*42,82,4,15,25,iron)
    block(-119,s*42,85,2,12,14,'BE3022')
    block(-119,s*42,74,2,12,5,sun)
    # Side skirt, wheel arches, steps, orange roundel.
    panel([(-54,18),(-54,103),(-39,106),(3,95),(12,69),(41,69),(23,18)],s*49,12,gold)
    panel([(-48,17),(22,17),(25,26),(-51,26)],s*55,2,ochre)
    panel([(20,48),(36,80),(88,80),(91,73),(40,73),(27,48)],s*48,24,honey)
    block(23,s*50,65,24,19,5,trim)
    for i in range(4):block(15+i*5,s*50,68,2,19,1.5,metal)
    axle(-22,s*55,68,21,1.4,cream,32)
    axle(-22,s*56,68,18,1,gold,32)
    for i in range(4):block(-22,s*56.6,68,37,1.1,1.6,cream,45*i+12)
    axle(-22,s*57,68,3,1,cream,10)
    for z in range(73,95,5):block(-88,s*54, z,26,1.8,2.8,iron)
    # Tread blocks, pressed rims, hubs and lug nuts.
    for x,r in [(-83,29),(61,35)]:
        axle(x,s*47,r,r-2,23,tire,32)
        for j in range(20):
            t=j*pi/10
            block(x+(r-2)*sin(t),s*47,r+(r-2)*cos(t),r*.245,25,4,tread,18*j)
        for rad,dy,col in [(.76,57.8,rubber),(.64,58.4,trim),(.57,58.7,black),(.47,59,iron),(.235,59.3,metal)]:
            axle(x,s*dy,r,r*rad,1.2,col)
        for j in range(8):
            t=j*pi/4
            axle(x+.355*r*sin(t),s*59.4,r+.355*r*cos(t),1.55,1.2,chrome,6)
    # Overhead guard and front work lights.
    block(-53,s*44,149,9,8,101,petrol,7)
    block(59,s*44,137,9,8,125,petrol,-14)
    block(0,s*44,197,105,9,8,petrol)
    block(46,s*43,184,12,18,14,iron)
    block(52,s*43,184,3,15,10,'FFF2C8')
    for z in (111,190):axle(-59+(z-100)*.122,s*48,z,2,2,steel,6)
    # Mast tracks, hydraulic pistons and lift chain.
    block(91,s*37,109,14,12,196,iron)
    block(98,s*37,111,3,8,185,metal)
    block(102,s*29,114,8,8,181,trim)
    rod((91,s*19,36),(91,s*19,126),6,black)
    rod((91,s*19,126),(91,s*19,192),3,chrome)
    rod((104,s*19,66),(104,s*19,198),2.1,iron,8)
    for z in range(77,196,6):block(105,s*19,z,3,5,2,metal)
    # Tapered ground-level fork pair.
    panel([(111,3),(208,3),(207,5),(195,8),(119,9),(119,63),(111,63)],s*30,13,trim)
    block(112,s*49,61,6,5,104,iron)
    for y in (13,27,41):block(111,s*y,91,4,3,43,trim)
for z in (25,68,112):block(109,0,z,7,102,6,iron)
for z in (42,159,201):block(91,0,z,12,85,11,iron)
for x in (-46,45):block(x,0,197,10,90,8,petrol)
for y in range(-32,33,16):block(0,y,198,86,6,4,petrol)
rod((-26,0,199),(-26,0,204),9,black)
rod((-26,0,204),(-26,0,210),7,'FF830A')
# Tank and retaining bands.
axle(-88,0,122,15,76,chrome)
for s in (-1,1):
    axle(-88,s*25,122,16,6,iron)
    axle(-88,s*39,122,12,5,metal)
    axle(-88,s*42,122,6,3,brass)
    block(-88,s*25,108,30,7,7,black)
# Upholstery, steering wheel and controls.
block(-22,0,98,49,56,9,black)
block(-43,0,125,10,55,55,rubber,-10)
for y in range(-24,25,8):
    block(-18,y,106,47,7.7,10,'433933')
    block(-38,y,128,10,7.7,50,'433933',-10)
block(57,0,96,23,57,52,petrol,-9)
rod((57,0,100),(34,0,137),5,iron)
def wheel(t):return Vector((34+13*cos(t),16*sin(t),137+8*cos(t)))
for j in range(24):
    rod(wheel(j*pi/12),wheel((j+1)*pi/12),1.8,black,8)
    if j%8==0:rod((34,0,137),wheel(j*pi/12),1.4,trim,8)
block(19,34,89,24,15,44,trim)
for x in (10,19,28):
    rod((x,34,107),(x-6,34,132),1.25,steel)
    rod((x-6,34,130),(x-7,34,136),3,black)
export('DockForklift',.48)
b.ops.wm.save_as_mainfile(filepath=str(folder/'DockForklift.blend'),compress=True)
