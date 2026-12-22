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
    assert (o.dimensions-Vector((1.2,1.,.15))).length<.0001

# Four-way 120 x 100 cm shipping skid, based on NS06 Timber-Pallet.
# Butt faces carry colour codes for stencilled pigment. Boards are flush at z=15.
for x in (-52,0,52):
    block(x,0,1,16,100,2,'8C5E39')
    for y in (-42,0,42):
        block(x,y,6.25,15.8,15.8,8.5,'207575')
for y in (-42,0,42):
    block(0,y,11.5,120,16,2,'A17546')
for i in range(7):
    x=(i-3)*17.5
    block(x,0,13.75,15,100,2.5,['AB794C','99653E','BD8854','AB7347'][i%4])
    # Flush nail heads are small hexagons with an inset dark rim.
    for y in (-44,44):
        for dx in (-3.4,3.4):
            idx=len(verts)
            for z,r in ((14.8,.72),(15.0,.57)):
                for k in range(6):
                    t=k*math.pi/3
                    verts.append(Vector((x+dx+r*math.cos(t),y+r*math.sin(t),z))*.01)
                    colors.append(linear('2C2521'))
            faces.extend([tuple(idx+k for k in reversed(range(6))),tuple(idx+6+k for k in range(6))])
            for k in range(6):
                j=(k+1)%6
                faces.append((idx+k,idx+j,idx+j+6,idx+k+6))
export('TimberPallet',.18)
b.ops.wm.save_as_mainfile(filepath=str(folder/'TimberPallet.blend'),compress=True)
