"""Châssis à l'échelle 1:1, fabrication des pièces et export natif."""
from pathlib import Path
import math
import struct
import bpy
from mathutils import Vector

bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.unit_settings.system='METRIC'
scene.unit_settings.length_unit='MILLIMETERS'
root=Path.cwd()
palette={}
def material(rgb,lit=0):
    key=tuple(rgb)+(int(lit),)
    if key not in palette:
        m=bpy.data.materials.new(name='IK • %02d'%len(palette))
        m.diffuse_color=tuple(rgb)+(1.,)
        m['glow']=int(lit)
        palette[key]=m
    return palette[key]

def body(name,verts,faces,mat):
    mesh=bpy.data.meshes.new(name)
    mesh.from_pydata(verts,[],faces)
    mesh.update()
    obj=bpy.data.objects.new(name,mesh)
    scene.collection.objects.link(obj)
    mesh.materials.append(mat)
    return obj

groups={}
for line in (root/'.work/v2/stock.txt').read_text().splitlines():
    x,y,z,r,g,b,k=map(float,line.split())
    groups.setdefault((r,g,b,k),[]).append((x,y,z))
for i,(key,v) in enumerate(groups.items()):
    body('Assemblage • %02d'%i,v,[(j,j+1,j+2)for j in range(0,len(v),3)],material(key[:3],key[3]))

ochre=material((1.,.50,.08))
black=material((.047,.062,.083))
alu=material((.56,.64,.66))
aqua=material((.18,.92,.79),3)
ivory=material((.93,.91,.86))
def block(name,p,size,mat,radius=.0007):
    bpy.ops.mesh.primitive_cube_add(size=1,location=p)
    ob=bpy.context.object
    ob.name=name
    ob.scale=size
    bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
    b=ob.modifiers.new('Chanfrein','BEVEL')
    b.width=radius
    b.segments=3
    ob.data.materials.append(mat)
    return ob
def wire(name,points,r,mat):
    c=bpy.data.curves.new(name,'CURVE')
    c.dimensions='3D'
    c.bevel_depth=r
    c.bevel_resolution=1
    c.resolution_u=5
    s=c.splines.new('BEZIER')
    s.bezier_points.add(len(points)-1)
    for pt,p in zip(s.bezier_points,points):
        pt.co=p
        pt.handle_left_type='AUTO'
        pt.handle_right_type='AUTO'
    ob=bpy.data.objects.new(name,c)
    scene.collection.objects.link(ob)
    c.materials.append(mat)

# Coque du module GNSS, protections, faisceau et optique
block('Récepteur GNSS',(0,-.071,.024),(.038,.027,.014),black,.003)
block('Antenne céramique',(0,-.071,.031),(.027,.021,.0021),ivory)
for side in [-1,1]:
    block('Patin de protection',(side*.028,.076,-.023),(.012,.036,.011),black,.003)
    block('Feu de navigation',(side*.027,.094,-.021),(.009,.002,.004),aqua)
    wire('Coaxial de transmission',[(side*.017,-.022,.008),(side*.029,-.049,.016),(side*.017,-.062,.025)],.00125,ochre)
    wire('Arceau de protection',[(side*.03,.086,-.015),(side*.031,.093,.017),(side*.021,.084,.026),(side*.018,.053,.019)],.0024,ochre)
    for i in range(7):
        block('Dissipateur',(side*.033,.022-i*.006,.004),(.006,.0025,.013),alu,.0004)
    for end in [-1,1]:
        cx,cy=side*.084,end*.084
        for distance in [.043,.058]:
            bpy.ops.mesh.primitive_cylinder_add(vertices=6,radius=.0026,depth=.002,location=(side*distance,end*distance,-.006))
            screw=bpy.context.object
            screw.name='Vis M3'
            screw.data.materials.append(alu)
        wire('Pare-chocs moteur',[(cx+.018*math.cos(j*math.pi/8),cy+.018*math.sin(j*math.pi/8),-.014)for j in range(17)],.0017,ochre)
        for j in range(4):
            a=math.pi*j/2
            block('Repère stator',(cx+.014*math.cos(a),cy+.014*math.sin(a),.006),(.003,.003,.003),aqua)
block('Plaque de série',(0,-.009,.0554),(.041,.025,.002),black)
bpy.ops.object.text_add(location=(0,-.009,.0566))
ob=bpy.context.object
ob.name='Gravure'
ob.data.body='I K  /  04'
ob.data.size=.009
ob.data.align_x='CENTER'
ob.data.align_y='CENTER'
ob.data.extrude=.00012
ob.data.materials.append(ivory)
bpy.context.view_layer.update()
for area in bpy.context.screen.areas:
    if area.type=='VIEW_3D':
        area.spaces.active.region_3d.view_distance=.57
        area.spaces.active.clip_start=.0008
        area.spaces.active.shading.color_type='MATERIAL'
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(root/'assets/IK04.blend'),compress=True)
deps=bpy.context.evaluated_depsgraph_get()
verts={}
indices=[]
for ob in scene.objects:
    eo=ob.evaluated_get(deps)
    me=eo.to_mesh()
    me.calc_loop_triangles()
    m=eo.matrix_world
    for tri in me.loop_triangles:
        mat=me.materials[tri.material_index]
        n=(m.to_3x3()@tri.normal).normalized()
        if n.length<.9:continue
        for i in tri.vertices:
            p=m@me.vertices[i].co
            vec=(p.x,p.z,-p.y,n.x,n.z,-n.y,*mat.diffuse_color[:3],float(mat['glow']))
            indices.append(verts.setdefault(vec,len(verts)))
    eo.to_mesh_clear()
with (root/'assets/IK04.mesh').open('wb') as out:
    out.write(struct.pack('<4sII',b'IK02',len(verts),len(indices)))
    for v in verts:out.write(struct.pack('<10f',*v))
    out.write(struct.pack('<%dI'%len(indices),*indices))
print(len(scene.objects),'pièces',len(indices)//3,'triangles')
