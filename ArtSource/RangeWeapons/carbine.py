"""Original low-poly game prop. Run Blender in background with -- <output folder>."""
import sys
from math import cos, sin, pi
from pathlib import Path
import bpy
import bmesh

out = Path(sys.argv[sys.argv.index('--') + 1])
out.mkdir(exist_ok=True, parents=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
verts, faces, finishes = [], [], []
black, metal, dark, bronze = 'Graphite', 'Gunmetal', 'Rubber', 'Earth'


def loft(a, b, tint):
    i, n = len(verts), len(a)
    verts.extend(a + b)
    faces.extend([list(range(i, i+n)), list(range(i+n, i+n*2))])
    for j in range(n):
        k = (j+1) % n
        faces.append([i+j, i+k, i+k+n, i+j+n])
    finishes.extend([tint] * (n+2))


def panel(points, width, tint, y=0):
    loft(*[[(x, y+s*width/2, z) for x,z in points] for s in (-1,1)], tint)


def box(x, y, z, dx, dy, dz, tint=black):
    panel([(x+a*dx/2,z+b*dz/2) for a,b in [(-1,-1),(1,-1),(1,1),(-1,1)]], dy, tint, y)


def tube(a, b, z, radius, tint, n=12):
    ring = [2*pi*(i+.5)/n for i in range(n)]
    loft(*[[(x,radius*cos(t),z+radius*sin(t)) for t in ring] for x in (a,b)], tint)


def export(part):
    name = 'SM_Carbine' + part
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata([tuple(c*.01 for c in v) for v in verts], [], faces)
    keys = sorted(set(finishes))
    for key in keys:
        mat = 'PB' + key
        mesh.materials.append(bpy.data.materials.get(mat) or bpy.data.materials.new(mat))
    for f, key in zip(mesh.polygons, finishes):
        f.material_index = keys.index(key)
    bm = bmesh.new()
    bm.from_mesh(mesh)
    bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
    bm.to_mesh(mesh)
    bm.free()
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    bpy.ops.object.select_all(action='DESELECT')
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bevel = obj.modifiers.new('Edge highlights', 'BEVEL')
    bevel.width = .00065
    bevel.segments = 1
    bevel.harden_normals = True
    bpy.ops.object.modifier_apply(modifier=bevel.name)
    bpy.ops.export_scene.fbx(filepath=str(out/(name+'.fbx')), use_selection=True,
                             axis_forward='-Y', axis_up='Z', bake_anim=False, mesh_smooth_type='FACE')
    verts.clear()
    faces.clear()
    finishes.clear()


# Open triangular stock with a separate dark shoulder pad.
tube(-41,-22,2,1.36,metal)
tube(-42,-30,2,1.76,black)
panel([(-43,3.5),(-31,3.5),(-31,1),(-40,.3),(-40,-7),(-43,-8)],3.9,bronze)
panel([(-42,-7.8),(-32,.6),(-30,.6),(-31,-1.7),(-41,-8)],3.2,bronze)
panel([(-43.2,3.6),(-42.4,3.6),(-42.4,-8.1),(-43.2,-8.1)],4,dark)
box(-33,0,-1.2,4.5,2.3,.7)
tube(-25,-24,2,1.75,black)

# Faceted receiver, sloping grip, trigger guard and magazine well.
tube(-24,-3,2.5,1.9,metal,8)
panel([(-24,2.5),(-4,2.5),(-4,-2.6),(-12,-3.3),(-13,-.15),(-23,-.15)],3.62,metal)
panel([(-24,0),(-20.45,.1),(-23.1,-8.7),(-26.8,-8.5)],2.45,black)
panel([(-27,-8.1),(-22.8,-8.3),(-22.9,-9),(-27.1,-8.8)],2.75,dark)
panel([(-21.8,-2.3),(-21.8,-2.9),(-12,-2.9),(-12,-2.3)],1.2,black)
panel([(-17,.2),(-16,.2),(-16.5,-1.5),(-15.9,-2),(-16.9,-1.7)],.6,dark)
box(-8.4,0,-2.8,8.3,3.98,.65,black)
box(-24,0,3.5,1.3,5.2,.65,black)
for side in (-1,1):
    box(-14,side*1.85,2.2,8.5,.22,1.65,black)
    box(-14,side*1.98,2.25,7.5,.09,.85,'Smoke')
    box(-13,side*2,1.25,9,.25,.23,'Steel')
    box(-19.6,side*1.92,.65,2.4,.48,.5,black)
    box(-12,side*1.93,-.5,1.45,.45,.75,black)
    for x in [-22.5,-16,-5.2]:
        box(x,side*1.87,.56,.49,.18,.5,'Smoke')

# Two-tone vented fore-end and continuous stepped rail.
tube(-4,26,2,2.45,bronze,8)
tube(-4,-2.3,2,2.58,black,8)
tube(25,26.1,2,2.5,black,8)
for side in (-1,1):
    for x in range(0,25,4):
        for z in (1.25,2.7):
            panel([(x-1.4,z-.1),(x-1.1,z-.42),(x+1.1,z-.42),(x+1.4,z-.1),
                   (x+1.4,z+.1),(x+1.1,z+.42),(x-1.1,z+.42),(x-1.4,z+.1)],.1,dark,side*2.27)
box(1,0,4.27,48,1.8,.32,black)
for x in range(-22,26):
    box(x,0,4.59,.64,2.22,.43,metal)
tube(26,41,2,.84,metal)
tube(26,28,2,1.4,black)
tube(39,40,2,1,black)
tube(40,44,2,1.18,black)
for side in (-1,1):
    for x in [41,42.1,43.2]:
        box(x,side*1.15,2,.47,.1,1,dark)

# Protected post and notched rear sight on the existing rifle sight axis.
panel([(25,2),(26.6,2),(26,5.95),(24.5,5.95)],1.6,black)
panel([(20.5,4.6),(22,4.6),(25,5.95),(24,5.95)],1.1,black)
box(25,0,6.65,.48,.32,1.5)
box(25,0,7.36,.48,.32,.28,'Amber')
box(-16,0,5.3,2.8,3.05,1.35)
for side in (-1,1):
    box(25,side*1.15,6.9,.74,.32,2.36)
    box(-16,side*.97,6.62,1.5,.65,2.1,metal)
    box(-16.8,side*.97,7.2,.12,.3,.28,'Ivory')
    box(-16,side*1.64,5.6,1.4,.52,1.45,black)
export('Body')

# Detachable, tapered magazine, with recessed-looking stamped ribs.
panel([(-12.1,0),(-5.9,0),(-5.75,-8),(-4.55,-14.4),(-10.9,-15.2),(-12,-9)],2.65,metal)
for side in (-1,1):
    for x in [-11,-9.1,-7.2]:
        panel([(x,-4),(x+.63,-4),(x+.7,-8),(x+1.7,-13.45),(x+1,-13.55),(x,-8)],.12,black,side*1.34)
panel([(-11.25,-14.3),(-4.5,-13.5),(-4.3,-14.6),(-11.1,-15.5)],3.04,black)
export('Mag')
