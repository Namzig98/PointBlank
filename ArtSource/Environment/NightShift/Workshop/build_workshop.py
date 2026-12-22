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
    return o
# Blender +Y faces the aisle, floor at Z=0. Dimensions in centimetres.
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
# Tool room. The work surface and laid-out tools together reach the original height.
enamel='24645E'; lip='508C82'; dark='15343A'; graphite='20272B'
gold='E3962A'; bone='DFD3AB'; rubber='191A1B'; nickel='98A3A1'
def screw(x,y,z,r=1.2):
    axle(x,y,z,r,1.1,nickel,6)
def label(x,y,z,w=15):
    block(x,y,z,w,1,5.4,dark)
    block(x,y+.6,z,w-2,.5,3.9,cream)
    for i in (-1,1):block(x,y+1,z+i*.72,w*(.42+i*.12),.28,.54,metal)
def citrus(x,y,z,r):
    axle(x,y,z,r,.8,bone,32)
    axle(x,y+.5,z,.85*r,.7,enamel,32)
    for i in range(4):block(x,y+.91,z,1.73*r,.38,.098*r,bone,45*i+12)
    axle(x,y+1.18,z,.15*r,.5,bone)
block(0,-3,45,292,85,78,dark)
block(0,0,83,298,97,5,graphite)
block(0,-2,8,295,87,8,metal)
for x in (-141,-46,46,141):
    for y in (-41,41):
        block(x,y,5,12,12,10,graphite)
        block(x,y,44,9,9,75,enamel)
        block(x,y,14,10,10,5,gold)
    for z in (20,76):screw(x,45.7,z)
# Deep drawers with folded steel lips, index cards and rubber pulls.
for x,count in ((-93.5,4),(93.5,3)):
    h=67/count
    for i in range(count):
        z=80-(i+.5)*h
        block(x,41,z,84,6,h-1.6,enamel if i else '31796F')
        block(x,44,z+h*.5-2,83,1.6,1.8,lip)
        block(x,44.6,z+1,40,2,5,black)
        block(x,46.4,z+2,40,3,2.2,nickel)
        for u in (-17,17):screw(x+u,48,z+2,.7)
        label(x+30,44.3,z,13)
for s in (-1,1):
    block(s*20.5,41,46.5,39.8,6,66,enamel)
    block(s*5,45,60,3.4,3,20,steel)
    for i in range(4):block(s*21,44.2,22+3.4*i,25,1,1.5,dark)
    block(s*146,-1,46,3,78,68,enamel)
    for i in range(5):block(s*147.8,-2,32+i*6,1.3,52,2,black)
    for z in (19,72):block(s*148,-2,z,2,76,3,lip)
citrus(-23,44.2,51,13)
# Laminated butcher block, steel corner caps and bolt heads.
for i in range(8):
    block(0,(i-3.5)*12.4,88.75,299,12.2,6.5,'00FF00')
for s in (-1,1):
    block(s*146,0,89,8,100,7,metal)
    for y in (-43,43):rod((s*146,y,92),(s*146,y,93.3),1.8,steel,6)
    block(s*135,49,88.6,19,2,6.6,metal)
    for u in (-6,6):screw(s*135+u,49.4,89)
# Shallow tool mat, sockets, ratchet and combination wrenches.
block(36,4,92.25,112,61,.55,black)
block(36,4,92.55,109,58,.4,'344344')
for i in range(3):
    x=4+17*i
    length=17-2*i
    block(x,3,93.45,3.7,length*2,1.4,nickel)
    block(x,3,94.2,1.8,length*1.45,.24,metal)
    for y in (3-length,3+length):
        rod((x,y,92.8),(x,y,94.6),5-i*.4,steel,12)
        rod((x,y,94.58),(x,y,94.95),3.1-i*.3,black,6)
block(57,5,93.5,3,39,1.5,steel)
block(57,-7,93.8,5,19,2.4,rust)
rod((57,23,92.8),(57,23,94.8),5.2,metal,16)
for i in range(6):
    y=-15+7.6*i
    rod((77,y,92.7),(77,y,94.7),3.4-i*.23,steel)
    rod((77,y,94.68),(77,y,95),2.2-i*.16,graphite,6)
# Parts organizer and clipped job ticket.
block(-101,-22,93,64,34,2,metal)
for i in range(4):
    for j in (-1,1):block(-101+(i-1.5)*15.7,-22+j*8.1,94,14.6,15,1.6,[dark,rust,gold,dark][i])
block(-68,21,92.5,24,34,1,'744B35')
block(-68,21,93.15,21,30,.45,bone)
block(-68,7,93.6,12,4,1,metal)
for i in range(6):block(-68,13+3.3*i,93.45,15 if i!=2 else 10,.5,.2,shade)
bench=export('Workbench',.29)
# Two independent rectifiers share a plinth. All leads stay behind the original front face.
def cable(points,r=2.1,c=rubber):
    for a,b in zip(points,points[1:]):
        v=(Vector(b)-Vector(a)).normalized()*.47
        rod(Vector(a)-v,Vector(b)+v,r,c,10)
def digit(x,z,num):
    for seg in ('abcdef','bc','abged')[num]:
        dx,dz={'a':(0,8),'b':(-5,4),'c':(-5,-4),'d':(0,-8),'e':(5,-4),'f':(5,4),'g':(0,0)}[seg]
        block(x+dx,19.6,z+dz,2.6 if dx else 12,1,8 if dx else 2.6,cream)
block(0,-2,6,320,56,12,graphite)
block(0,-3,13,318,53,4,gold)
block(0,-3,156,320,54,8,enamel)
for s in [-1,1]:
    x=s*79
    block(x,-9,83,156,42,138,dark)
    block(x,12,83,151,3,136,'1B4945')
    for u in (-74,74):
        block(x+u,15,83,6,11,138,metal)
        for z in (21,145):screw(x+u,20.6,z)
    # Cream control panel with number, analog ammeter, pilot lights and disconnect.
    block(x,15,129,140,6,44,bone)
    block(x+51,18.4,129,32,1.3,35,dark)
    digit(x+58,129,0)
    digit(x+44,129,1 if s==1 else 2)
    m=x+14
    block(m,19,129,34,4,30,black)
    block(m,21,130,30,1,24,'FCEDC4')
    for i in range(-4,5):
        t=i*pi/14
        block(m+15*sin(t),21.75,121+15*cos(t),1,.5,4 if i%2==0 else 2,rust if i>2 else dark,i*180/14)
    t=s*.4
    block(m+7*sin(t),22.2,121+7*cos(t),1.1,.5,15,rust,t*180/pi)
    axle(m,22.5,121,2,1,black)
    for i in range(3):
        k=x-14-i*10
        axle(k,19,136,4,3,black)
        axle(k,21,136,2.8,3,['56CF9A',gold,'752D1B'][i])
        block(k,18,122,6,2,9,metal)
        block(k,20,122+i%2*3,4,3,4,black)
    axle(x-52,19,130,12,4,brass)
    axle(x-52,22,130,9,4,'9C2C1D')
    block(x-52,25,130,5,4,17,red,30*s)
    for u in (-67,67):
        for z in (111,147):screw(x+u,18.3,z,1)
    # Cooling louvers, service grille, badge and high-voltage mark.
    block(x+36,14,59,64,4,87,enamel)
    block(x+36,16,45,54,2,45,black)
    for j in range(9):
        block(x+36,18,25+5*j,52,4,2.2,metal)
    label(x+36,17,96,32)
    block(x+36,17,81,22,1,20,sun)
    block(x+36,18,85,4,1,10,graphite,-29)
    block(x+36,18,81,9,1,3,graphite)
    block(x+36,18,77,4,1,10,graphite,-29)
    # Cord reel with two loops, strain relief, handle and docked plug.
    r=x-31
    axle(r,17,70,20,7,black)
    axle(r,20,70,15,7,gold)
    axle(r,24,70,9,4,metal)
    axle(r,27,70,4,2,graphite,8)
    for angle in range(4):
        screw(r+12*sin(angle*pi/2),24,70+12*cos(angle*pi/2),1.2)
    block(r,23,93,12,11,5,metal)
    block(r,28,94,12,3,12,brass)
    for j in range(2):
        pts=[]
        for i in range(25):
            t=i*pi/12
            pts.append((r+(21+j*4)*cos(t),24-j*3,59+(35+j*4)*sin(t)))
        cable(pts)
    cable([(r,20,103),(r,22,98),(r+10,24,91),(r+17,24,80)])
    cable([(r-19,24,42),(r-25,24,50),(r-31,24,59),(r-31,24,71)])
    block(r-31,19,84,14,11,26,black)
    block(r-31,24,80,10,10,18,gold)
    block(r-31,26,88,11,8,5,graphite)
    block(r-31,24,71,7,7,5,metal)
    # Ribbed end plates.
    block(s*157,-6,82,4,44,135,teal)
    for z in (25,126):
        for i in range(5):block(s*159,-5,z+4*i,2,30,2,black)
    block(s*159,-5,84,2,31,10,brass)
bank=export('ChargerBank',.31)
bench.location.x=3.6
b.ops.wm.save_as_mainfile(filepath=str(folder/'Workshop.blend'),compress=True)
