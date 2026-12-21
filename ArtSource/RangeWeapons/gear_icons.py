"""Run with Blender 5.2 -b --disable-autoexec -P ArtSource/RangeWeapons/gear_icons.py
from the project root. Export in a scratch directory, leaving game meshes alone.
"""
import bpy, os, sys, tempfile, shutil, runpy
from pathlib import Path
from mathutils import Vector

source = Path(__file__).resolve().parent
dest = source.parents[1]/'Plugins/PointBlankRange/Resources/Dock04'
dest.mkdir(parents=True, exist_ok=True)
colors = dict(Walnut=(.32,.115,.035), WalnutDark=(.18,.05,.015), Steel=(.15,.17,.19),
              Rubber=(.018,.02,.022), Earth=(.26,.19,.09), Slide=(.13,.15,.17),
              Graphite=(.045,.05,.055), Amber=(1,.38,.06), Ivory=(1,1,.85))


def bag():
    def pad(x,y,z,w,d,h,tone):
        bpy.ops.mesh.primitive_cube_add(size=1,location=(x,y,z))
        ob=bpy.context.object
        ob.dimensions=(w,d,h)
        bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
        mod=ob.modifiers.new('Edge','BEVEL')
        mod.width=min(w,d,h)*.38
        mod.segments=5
        mat=bpy.data.materials.new('Fabric')
        mat.diffuse_color=(*tone,1)
        ob.data.materials.append(mat)
    fabric=(.12,.135,.078)
    trim=(.23,.235,.14)
    dark=(.03,.035,.025)
    pad(0,0,.47,.16,.04,.04,dark)
    pad(0,0,.21,.33,.21,.49,fabric)
    pad(0,-.081,.19,.30,.15,.405,dark)
    pad(0,-.10,.20,.294,.14,.39,fabric)
    pad(0,-.16,.12,.25,.09,.24,trim)
    pad(0,-.16,.307,.25,.072,.11,trim)
    pad(0,-.198,.305,.096,.01,.04,dark)
    for i in range(4):
        pad(0,-.208,.058+.043*i,.224,.012,.026,fabric)
    for s in [-1,1]:
        pad(s*.161,0,.12,.10,.18,.247,fabric)
        pad(s*.184,0,.169,.066,.19,.036,trim)
        pad(s*.082,-.21,.19,.026,.015,.33,fabric)
        pad(s*.082,-.22,.246,.033,.02,.049,dark)
        pad(s*.082,-.231,.25,.022,.006,.011,trim)
        pad(s*.1,.06,.36,.056,.085,.215,dark)


def render(name, width, height):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene=bpy.context.scene
    if name=='Daypack':
        bag()
    else:
        for f in Path.cwd().glob('SM_'+name+'*.fbx'):
            bpy.ops.import_scene.fbx(filepath=str(f),use_custom_normals=False)
        for mat in bpy.data.materials:
            mat.diffuse_color=(*colors.get(mat.name[2:].split('.')[0],(.08,.093,.106)),1)
            mat.metallic=.38
            mat.roughness=.42
    bpy.context.view_layer.update()
    for mat in bpy.data.materials:
        shader=mat.node_tree.nodes.get('Principled BSDF')
        if shader:
            shader.inputs['Base Color'].default_value=mat.diffuse_color
            shader.inputs['Roughness'].default_value=mat.roughness
            shader.inputs['Metallic'].default_value=mat.metallic
    points=[o.matrix_world@Vector(c) for o in scene.objects for c in o.bound_box]
    lo,hi=[Vector(fn(v[i] for v in points) for i in range(3)) for fn in (min,max)]
    center=(lo+hi)/2
    bpy.ops.object.camera_add(location=center+Vector((.35 if name=='Daypack' else .09,-1,.14))*3)
    cam=scene.camera=bpy.context.object
    cam.rotation_euler=(center-cam.location).to_track_quat('-Z','Y').to_euler()
    cam.data.type='ORTHO'
    bpy.context.view_layer.update()
    local=[cam.matrix_world.inverted()@p for p in points]
    cam.data.ortho_scale=2.02*max(max(abs(p.x),abs(p.y)*width/height) for p in local)
    for pos,power in [((1,-2,3),330),((-2,-1,1),140),((0,1,2),460)]:
        bpy.ops.object.light_add(type='AREA',location=center+Vector(pos))
        light=bpy.context.object
        light.rotation_euler=(center-light.location).to_track_quat('-Z','Y').to_euler()
        light.data.energy=power*.47
        light.data.size=2
    scene.render.engine='CYCLES'
    scene.cycles.samples=6
    scene.render.resolution_x=width
    scene.render.resolution_y=height
    scene.render.resolution_percentage=100
    scene.render.film_transparent=True
    scene.render.filepath=str(dest/(name+'.png'))
    bpy.ops.render.render(write_still=True)


with tempfile.TemporaryDirectory() as tmp:
    old=Path.cwd()
    try:
        os.chdir(tmp)
        for blend in source.glob('*.blend'):
            shutil.copy(blend,tmp)
        runpy.run_path(str(source/'export.py'))
        sys.argv=['blender','--',tmp]
        runpy.run_path(str(source/'carbine.py'))
        render('Rifle',768,192)
        render('Carbine',768,208)
        render('Pistol',320,256)
        render('Daypack',288,320)
    finally:
        os.chdir(old)
