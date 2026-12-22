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
    bm.to_mesh(m);bm.free();m.update()
    print(name,len(m.polygons),o.dimensions[:])
    b.ops.export_scene.fbx(filepath=str(folder/(name+'.fbx')),use_selection=True,object_types={'MESH'},apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',axis_forward='-Y',axis_up='Z',mesh_smooth_type='FACE',use_triangles=True,use_tspace=True,colors_type='SRGB',bake_anim=False)
    o.location.x=len(scene.objects)*5

# Recessed compression case. Amber buckles and top handle identify searchable cargo.
block(0,0,37,99,67,74,teal)
block(0,0,4,102,70,8,black)
block(0,0,66,102,70,4,black)
block(0,0,71,103,71,8,jade)
block(0,0,75.3,75,44,1,shade)
block(0,0,76,33,15,1.8,black)
block(0,0,77,24,6,2,sun)
for s in (-1,1):
    block(s*50,0,36,2,48,39,shade)
    block(s*51,0,45,2,25,12,black)
    block(s*52,0,48,2,22,3,steel)
    block(0,s*34,37,59,2,47,shade)
    block(0,s*35.1,39,54,1,21,black)
    block(0,s*34.5,59,97,2,4,brass)
    for x in (-46,-34,34,46):
        block(x,s*34,38,6,5,70,metal if abs(x)==46 else black)
        block(x,s*35,7,7,5,12,steel)
        if abs(x)==34:
            block(x,s*36,61,10,4,23,brass)
            block(x,s*38,63,6,2,10,black)
            block(x,s*39,60,5,1,3,steel)
    for y in (-23,-15,15,23):block(s*49,y,37,4,4,52,metal)
    for x in (-42,-32,32,42):block(x,0,75,5,58,3,metal)
export('TransitCase',.65)

# Six ventilated produce cartons per layer, narrow packing tape and inspection tabs.
for layers in (3,5):
    step=105/3 if layers==3 else 165/5
    for j in range(layers):
        for a in (-1,1):
            for k in (-1,0,1):
                x=k*38.6;y=a*23.8;z=(j+.5)*step
                block(x,y,z,38.1,47.1,step-.42,[paper,pale,'BF8043'][(k+j+a)%3])
                block(x,y,z+step*.36,38.45,47.45,step*.21,wood)
                block(x,y+a*23.7,z+2,15,.65,3.8,ink)
                block(x,y+a*23.7,z-6,12,.65,6,cream if k!=0 else teal)
                if k:
                    block(x+k*19.12,y,z+1,.75,18,4,ink)
                    block(x+k*19.1,y,z-7,.75,30,6,teal)
                    block(x+k*19.5,y+9,z-7,.6,6,5,sun)
    for x in (-22,22):block(x,0,step*layers*.5,3,97,step*layers+.7,shade)
    export('FruitHigh' if layers==5 else 'FruitLow')
# Steel rail and ceiling service trays.
block(0,0,198,10,10,396,metal)
for y in (-6,6):block(0,y,198,28,3,396,shade)
for z in (12,130,265,384):
    block(0,0,z,30,18,9,teal)
    for x in (-9,9):
        for y in (-10,10):block(x,y,z,3,3,3,steel)
export('Stanchion')
for y in (-21,21):block(0,y,8,400,4,16,shade)
for x in range(-190,200,20):block(x,0,3,4,44,5,metal)
for y,c in [(-13,black),(0,rust),(13,black)]:block(0,y,9,400,9,9,c)
export('CableRun')

# Reversible wainscot and kick plate. Thin panel faces fit both sides of the partition.
block(0,0,62,99.8,4,124,teal)
block(0,0,9,100,6,18,shade)
block(0,0,119,100,6,8,brass)
block(0,0,126,100,6,5,steel)
for x in (-47,47):
    block(x,0,65,4,5,98,ink)
    for z in (24,107):block(x,0,z,2.4,6,2.4,steel)
export('WallLiner')
# Anti-slip service strip. Recessed transverse slots inside a galvanized rim.
block(0,0,.2,200,22,.4,black)
for y in (-10,10):block(0,y,.45,200,2,.45,steel)
for i in range(40):block(-97.5+i*5,0,.47,2.8,18,.5,metal)
export('Drain',.09)
# Task light and suspension clips.
block(0,0,7,182,29,9,shade)
block(0,0,3,169,25,4,steel)
for y in (-6,6):block(0,y,1,164,6,2,cream)
for x in (-85,85,-46,46):block(x,0,7,3,31,11,metal)
export('Troffer')
# Two-sided terminal with hood, keyboard and illuminated scan lines.
block(0,0,2,34,19,4,black);block(0,0,13,8,6,23,metal)
block(0,0,30,55,7,34,black)
for a in (-1,1):
    block(0,a*3.6,30,51,1,30,'0E343D')
    for i,w in enumerate([26,15,22,8,19,12]):
        block(-21+w/2,a*4.2,40-i*3.1,w,.5,1,'6FB6AD' if i!=2 else sun)
    block(16,a*4.2,32,8,.5,18,teal)
    block(21,a*4,14.5,3,1,1,sun)
block(0,0,48,57,13,2,shade)
export('ShiftTerminal')
# Panel fronts, perforations, document clips and latch.
for s in (-1,1):
    block(s*34,0,100,67,3,196,metal)
    block(s*34,0,100,61,3.5,187,shade)
    block(s*34,0,100,58,4,183,teal)
    for i in range(7):block(s*34,0,172-i*5,41,5,2,black)
    block(s*12,0,92,5,8,25,steel)
    block(s*34,0,120,21,5,12,cream)
    block(s*34,0,125,21,6,3,brass)
export('Cabinet')
# Raised two-tone caution strips, fully within the painted stripe.
block(0,0,.06,100,14,.12,black)
for x in range(-40,41,20):block(x,0,.14,10,13,.08,brass,0,-28)
export('Caution',.02)
# Box-section steel protection around columns.
block(0,0,53,41,41,106,brass)
for z in (14,70,92):block(0,0,z,42,42,10,black)
block(0,0,4,52,52,8,metal)
for x in (-22,22):
    for y in (-22,22):block(x,y,9,5,5,3,steel)
export('Boot')
b.ops.wm.save_as_mainfile(filepath=str(folder/'FruitCo_Kit.blend'),compress=True)
