"""Blender 5.2 background script. Arguments after -- are source FBX and project Saved/OpHead."""
import sys
from pathlib import Path
import bpy
import bmesh

src, out = map(Path, sys.argv[sys.argv.index('--') + 1:])
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=str(src), use_image_search=False)
mesh, = bpy.context.scene.objects
assert mesh.name == 'Low' and len(mesh.data.uv_layers)
# The supplied Low has negative signed volume and inward-facing triangles.
# Correct only this derived mesh, retaining the original UV loops.
bm = bmesh.new()
bm.from_mesh(mesh.data)
if bm.calc_volume(signed=True) < 0:
    bmesh.ops.reverse_faces(bm, faces=list(bm.faces))
bm.normal_update()
bm.to_mesh(mesh.data)
bm.free()
if mesh.data.has_custom_normals:
    bpy.context.view_layer.objects.active = mesh
    bpy.ops.mesh.customdata_custom_splitnormals_clear()
for poly in mesh.data.polygons:
    poly.use_smooth = True
mesh.data.materials.clear()
mesh.data.materials.append(bpy.data.materials.new('OperatorColor'))
mesh.name = 'SK_PB_OperatorA'
scene = bpy.context.scene
scene.unit_settings.system = 'METRIC'
scene.unit_settings.scale_length = 0.01

# Centimetres in SKM_Manny_Simple reference space, before Unreal flips Y.
# These independent influences are driven by component-space pose deltas.
arm = bpy.data.armatures.new('OperatorRig')
rig = bpy.data.objects.new('Armature', arm)
scene.collection.objects.link(rig)
bpy.context.view_layer.objects.active = rig
bpy.ops.object.mode_set(mode='EDIT')
root = arm.edit_bones.new('fit_root')
root.head, root.tail = (0,0,0),(0,1,0)
groups = []
for name,y,z in [('spine_05',-.525,141.10),('neck_01',1.567,152.80),
                 ('neck_02',.348,157.77),('head',-.663,162.58)]:
    bone = arm.edit_bones.new(name)
    bone.parent = root
    bone.head, bone.tail = (0,y,z),(0,y+1,z)
    groups.append(mesh.vertex_groups.new(name=name))
bpy.ops.object.mode_set(mode='OBJECT')

def smooth(a,b,t):
    u = max(0,min(1,(t-a)/(b-a)))
    return u*u*(3-2*u)

for v in mesh.data.vertices:
    x,y,z = v.co
    # Keep the forward jaw rigid and give the back of the collar a low pivot.
    jaw = smooth(.10,.25,-y)
    neck = smooth(.025,.19,z)
    upper = smooth(.10,.29,z)
    head = max(smooth(.22,.38,z),jaw*smooth(.10,.195,z))
    weights = [(1-neck)*(1-head), neck*(1-upper)*(1-head), neck*upper*(1-head), head]
    for group,w in zip(groups,weights):
        if w>0.0001:
            group.add([v.index],w,'REPLACE')
    # Taper the buried rear hem so it stays inside the upper back plate.
    hem = (1-smooth(.025,.16,z))*smooth(.08,.30,y)
    v.co = (32*x,33.5*y-1.5-2.7*hem,148.5+33.5*z)
mesh.modifiers.new('Skin','ARMATURE').object = rig
mesh.parent = rig
bpy.ops.object.select_all(action='SELECT')
bpy.ops.export_scene.fbx(filepath=str(out/'SK_PB_OperatorA.fbx'), use_selection=True,
    axis_forward='Y',axis_up='Z',add_leaf_bones=False,bake_anim=False,mesh_smooth_type='FACE')
