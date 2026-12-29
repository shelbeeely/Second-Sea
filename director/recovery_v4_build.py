"""Import the supplied DAE (no COLLADA add-on) and generate ORIGINAL underwater motion.
Run: blender -b -t 4 --python-exit-code 1 --python build_motion.py -- /path/JackRyan.dae /path/output
"""
import bpy, math, json, sys, xml.etree.ElementTree as ET
from pathlib import Path
from mathutils import Matrix, Vector, Quaternion, Euler
from math import sin,cos,pi
import numpy as np
arg=sys.argv[sys.argv.index('--')+1:]
src=Path(arg[0]).resolve(); out=Path(arg[1]).resolve(); out.mkdir(parents=True,exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
r=ET.parse(src).getroot()
ns={'c':r.tag.split('}')[0][1:]}
def find(e,path): return e.find(path,ns)
def all_(e,path): return e.findall(path,ns)
def arr(e,dtype=float): return np.fromstring(e.text,sep=' ',dtype=dtype)
def sources(e): return {s.get('id'):s for s in all_(e,'c:source')}
def inputs(e): return {s.get('semantic'):s.get('source')[1:] for s in all_(e,'c:input')}
def data(s): return arr(find(s,'c:float_array'))
skins=all_(r,'.//c:skin')
s=skins[0]; ss=sources(s); j=inputs(find(s,'c:joints'))
names=find(ss[j['JOINT']],'c:Name_array').text.split()
binds=np.linalg.inv(data(ss[j['INV_BIND_MATRIX']]).reshape(-1,4,4))
bind=dict(zip(names,[Matrix(m.tolist()) for m in binds]))
parents={}; order=[]
def traverse(n,p=None):
    name=n.get('name'); parents[name]=p; order.append(name)
    for c in all_(n,'c:node'): traverse(c,name)
traverse(find(r,'.//c:node[@type="JOINT"]'))
geoms={g.get('id'):g for g in all_(r,'.//c:geometry')}
# Use metric coordinates, entire imported height 1.80 m. Source +X forward, +Y left, +Z up.
allpos=[]
for g in geoms.values():
    m=find(g,'c:mesh'); mp=sources(m); v=inputs(find(m,'c:vertices'))
    allpos.append(data(mp[v['POSITION']]).reshape(-1,3))
lo=min(p[:,2].min() for p in allpos); hi=max(p[:,2].max() for p in allpos)
scale=1.8/(hi-lo)
for n,m in bind.items():
    q=m.to_quaternion(); t=m.translation*scale; bind[n]=q.to_matrix().to_4x4(); bind[n].translation=t
armd=bpy.data.armatures.new('Source skeleton + articulated palms')
arm=bpy.data.objects.new('BodyRig',armd); bpy.context.collection.objects.link(arm)
bpy.context.view_layer.objects.active=arm; arm.select_set(True); arm.show_in_front=True
bpy.ops.object.mode_set(mode='EDIT')
for n in order:
    b=armd.edit_bones.new(n); b.matrix=bind[n]
    children=[c for c,p in parents.items() if p==n]
    lens=[(bind[c].translation-bind[n].translation).length for c in children]
    b.length=max(.012,max(lens) if lens else .028)
    if parents[n]: b.parent=armd.edit_bones[parents[n]]
# serial metacarpals preserve existing phalanx bind matrices; approximate landmarks
metas=[]
P='GenericHuman'
for side in 'LR':
    wrist=armd.edit_bones[P+side+'Palm']
    for digit in range(1,6):
        prox=armd.edit_bones[P+side+'Digit'+str(digit)+'1']
        a=wrist.head.lerp(prox.head, .18); bpos=prox.head.copy()
        name=f'ANAT_{side}_meta_{digit}'
        meta=armd.edit_bones.new(name); meta.head=a; meta.tail=bpos
        meta.align_roll(prox.matrix.to_3x3().col[2]); meta.parent=wrist
        prox.parent=meta; prox.use_connect=False
        metas.append((side,digit,name,a,bpos))
bpy.ops.object.mode_set(mode='OBJECT')
armd.display_type='STICK'
# Build exact triangle positions, per-vertex UVs, source skin weights with optional palm redistribution.
meshobjs=[]; stats=[]
def material(label):
    mat=bpy.data.materials.new(label); mat.use_nodes=True
    nodes=mat.node_tree.nodes; links=mat.node_tree.links; shader=nodes.get('Principled BSDF')
    shader.inputs['Roughness'].default_value=.72
    for suffix in ['DIFF','NORM']:
        file=src.parent/(label+'_'+suffix+'.png')
        if not file.exists(): continue
        tex=nodes.new('ShaderNodeTexImage'); tex.image=bpy.data.images.load(str(file),check_existing=True)
        if suffix=='DIFF': links.new(tex.outputs['Color'],shader.inputs['Base Color'])
        else:
            tex.image.colorspace_settings.name='Non-Color'; normal=nodes.new('ShaderNodeNormalMap'); links.new(tex.outputs['Color'],normal.inputs['Color']); links.new(normal.outputs['Normal'],shader.inputs['Normal'])
    mat.diffuse_color=(.28,.34,.37,1) if 'Body' in label else (.50,.43,.37,1)
    return mat
for skin in skins:
    gid=skin.get('source')[1:]; g=geoms[gid]; m=find(g,'c:mesh'); mp=sources(m); v=inputs(find(m,'c:vertices'))
    pos=data(mp[v['POSITION']]).reshape(-1,3)*scale; uv=data(mp[v['TEXCOORD']]).reshape(-1,2)
    faces=arr(find(find(m,'c:triangles'),'c:p'),int).reshape(-1,3)
    me=bpy.data.meshes.new(g.get('name')); me.from_pydata(pos.tolist(),[],faces.tolist()); me.update()
    ob=bpy.data.objects.new('Clothed body' if gid=='Geometry' else 'Head (unanimated)',me); bpy.context.collection.objects.link(ob); meshobjs.append(ob)
    label='MaleBodyJack' if gid=='Geometry' else 'MaleHeadJack'
    ob.data.materials.append(material(label)); layer=me.uv_layers.new(name='Source UV')
    for loop in me.loops: layer.data[loop.index].uv=uv[loop.vertex_index]
    for p in me.polygons: p.use_smooth=True
    normals=data(mp[v['NORMAL']]).reshape(-1,3)
    try: me.normals_split_custom_set_from_vertices(normals.tolist())
    except Exception as ex: print('normal warning',ex)
    ss=sources(skin); wtag=find(skin,'c:vertex_weights'); wi=inputs(wtag)
    js=find(ss[wi['JOINT']],'c:Name_array').text.split(); values=data(ss[wi['WEIGHT']])
    cnt=arr(find(wtag,'c:vcount'),int); pairs=arr(find(wtag,'c:v'),int).reshape(-1,2)
    vg={b.name:ob.vertex_groups.new(name=b.name) for b in armd.bones}
    offset=0; maxerr=0; mw=0; unweighted=0
    for vi,n in enumerate(cnt):
        w={}
        for ji,idx in pairs[offset:offset+n]: w[js[ji]]=w.get(js[ji],0)+float(values[idx])
        offset+=n
        # Transfer part of existing palm influence to closest metacarpal in palm. No finger weights overwritten.
        for side in 'LR':
            palm=P+side+'Palm'; amount=w.get(palm,0)
            if amount<=0: continue
            point=Vector(pos[vi]); candidates=[]
            for si,d,nn,a,b in metas:
                if side!=si: continue
                axis=b-a; t=max(0,min(1,(point-a).dot(axis)/axis.length_squared)); dist=(point-a-axis*t).length
                candidates.append((dist,nn,t))
            dist,nn,t=min(candidates); moved=amount*.65*t; w[palm]-=moved; w[nn]=w.get(nn,0)+moved
        total=sum(w.values())
        if total<=0: unweighted+=1; continue
        maxerr=max(maxerr,abs(total-1)); mw=max(mw,len([x for x in w.values() if x>1e-7]))
        for name,val in w.items():
            if val>1e-7: vg[name].add([vi],val/total,'REPLACE')
    mod=ob.modifiers.new('Skin','ARMATURE'); mod.object=arm; mod.use_deform_preserve_volume=True
    ob.parent=arm
    stats.append({'name':ob.name,'vertices':len(pos),'triangles':len(faces),'source_weight_sum_max_error':maxerr,'unweighted':unweighted,'max_influences':mw})
# Validate unchanged bind deformation including added bones.
bpy.context.view_layer.update(); deps=bpy.context.evaluated_depsgraph_get()
resterr=0
for ob in meshobjs:
    ev=ob.evaluated_get(deps); resterr=max(resterr,max((a.co-b.co).length for a,b in zip(ob.data.vertices,ev.data.vertices)))
assert resterr<.0005,(resterr,'unexpected rest deformation')
# Original 6.4 s choreography with smooth reach, opposing leg flex, partial roll, and settle.
# Angles and direction vectors authored independently; no reference coordinates used.
knots=[
 # sec, root pitch/roll/yaw degrees, upper L/R, forearm L/R, thigh L/R, shin L/R
 (0.0,(-34, 12, -15),(-.10,.55,-.75),(.25,-.50,-.75),(.55,.18,-.35),(.75,-.20,.15),(.34,.15,-.88),(.08,-.12,-.99),(-.25,.06,-.96),(-.18,-.06,-.98)),
 (1.2,(-51, 30, -5),(.15,.74,-.45),(.40,-.52,-.64),(.72,.36,.05),(.65,-.30,.25),(.52,.21,-.76),(.23,-.18,-.96),(-.65,.12,-.65),(-.35,-.10,-.92)),
 (2.8,(-66, 62, 18),(.35,.72,.10),(.15,-.55,-.78),(.83,.22,.40),(.64,-.27,-.45),(.20,.20,-.95),(.43,-.20,-.82),(-.47,.12,-.86),(-.54,-.13,-.75)),
 (4.5,(-48, 84, 38),(.20,.62,-.74),(-.12,-.46,-.83),(.65,.28,-.38),(.36,-.23,-.79),(.06,.13,-.99),(.16,-.15,-.98),(-.25,.08,-.96),(-.35,-.07,-.93)),
 (6.4,(-27, 96, 48),(.10,.35,-.91),(.04,-.38,-.91),(.30,.18,-.80),(.20,-.16,-.88),(.08,.12,-.99),(.04,-.12,-.99),(-.14,.05,-.98),(-.12,-.05,-.99))]
controls={'description':'Original slow aquatic turn, asymmetric reach and relaxed descent; not a recovered game performance','duration_s':6.4,'fps':120,'units':'meters','axis':'+X forward, +Y left, +Z up','columns':['time_s','root_pitch_y_roll_x_yaw_z_degrees','upper_arm_L','upper_arm_R','forearm_L','forearm_R','thigh_L','thigh_R','shin_L','shin_R'],'knots':knots}
(out/'Motion_Controls.json').write_text(json.dumps(controls,indent=2))
if len(arg)>2:
    supplied=json.loads(Path(arg[2]).read_text())
    knots=supplied['knots']
    if len(knots)<2 or knots[0][0]!=0 or any(b[0]<=a[0] for a,b in zip(knots,knots[1:])) or any(len(k)!=10 or any(len(v)!=3 for v in k[1:]) for k in knots):
        raise ValueError('Expected time-ordered knots including eight limb vectors and one XYZ angle vector')
    controls.update(knots=knots,duration_s=knots[-1][0])
    (out/'Motion_Controls.json').write_text(json.dumps(controls,indent=2))
FPS=120; duration=knots[-1][0]; count=round(FPS*duration)+1
scene=bpy.context.scene; scene.render.fps=FPS; scene.frame_start=1; scene.frame_end=count
bpy.context.view_layer.objects.active=arm
bones=list(armd.bones); rest={b.name:b.matrix_local.copy() for b in bones}; pelvis=rest[P+'Pelvis'].translation
def interp(t):
    for a,b in zip(knots,knots[1:]):
        if t<=b[0]:
            u=(t-a[0])/(b[0]-a[0]); u=max(0,min(1,u)); u=u*u*(3-2*u)
            return [Vector(x).lerp(Vector(y),u) for x,y in zip(a[1:],b[1:])]
    return [Vector(x) for x in knots[-1][1:]]
def direction(n,c): return rest[c].translation-rest[n].translation
def local_dir(n,c): return rest[n].to_3x3().inverted()@direction(n,c)
def curlaxis(side,digit):
    p=P+side+'Digit'+str(digit)
    aa=direction(p+'1',p+'2'); bb=direction(p+'2',p+'3')
    axis=aa.cross(bb)
    if axis.length<1e-6: axis=Vector((0,1,0))
    return axis.normalized()
prev={}; tracks={}
for frame in range(1,count+1):
    t=(frame-1)/FPS
    vals=interp(t); ang,*vv=vals
    # pitch about lateral axis, roll about forward axis, yaw about vertical
    q=Euler((math.radians(ang[1]),math.radians(ang[0]),math.radians(ang[2])),'XYZ').to_quaternion()
    target=pelvis+Vector((.13*t,.20*sin(t*.38),-.095*t-.028*sin(t*1.3)))
    global_delta=Matrix.Translation(target)@q.to_matrix().to_4x4()@Matrix.Translation(-pelvis)
    aim={}
    for side,i in [('L',0),('R',1)]:
        p=P+side
        upper,fore,thigh,shin=vv[i],vv[2+i],vv[4+i],vv[6+i]
        for n,c,v in [('Upperarm','Forearm1',upper),('Forearm1','Palm',fore),('Thigh','Calf',thigh),('Calf','Foot',shin)]:
            aim[p+n]=(p+c,q@v.normalized())
        # relaxed wrists follow forearm with a modest droop, not hand IK
        aim[p+'Palm']=(p+'Digit31',q@(fore.normalized()+Vector((.025,0,-.16))).normalized())
        # soles stay generally pointed down/back with knees; subtle ankles
        aim[p+'Foot']=(p+'Toe1',q@Vector((.44, .12 if side=='L' else -.12,-.67)).normalized())
    pose={}; localrot={}
    for b in bones:
        n=b.name; parent=b.parent.name if b.parent else None
        base=pose[parent]@rest[parent].inverted()@rest[n] if parent else global_delta@rest[n]
        if n in aim:
            c,v=aim[n]; old=(base.to_3x3()@local_dir(n,c)).normalized()
            rot=old.rotation_difference(v); R=rot.to_matrix().to_4x4(); R.translation=base.translation-R.to_3x3()@base.translation
            base=R@base
        elif n.startswith(P+'Spine') or n==P+'Ribcage':
            # small distributed local flexion; no facial controls.
            a=math.radians(2.0+2.7*sin(t*1.2+len(n)*.1))
            axis=rest[n].to_3x3().inverted()@Vector((0,1,0))
            base=base@Quaternion(axis,a).to_matrix().to_4x4()
        elif n==P+'Neck':
            axis=rest[n].to_3x3().inverted()@Vector((0,1,0))
            base=base@Quaternion(axis,math.radians(-6+5*sin(t*.8))).to_matrix().to_4x4()
        elif 'Digit' in n:
            side=n[len(P)]; digit=int(n[-2]); part=int(n[-1])
            axis=rest[n].to_3x3().inverted()@curlaxis(side,digit)
            strength=.18+.12*sin(t*1.3+digit*.35+(0 if side=='L' else 1.4))
            a=strength*[.72,1,.58][part-1]*(.65 if digit==1 else 1)
            base=base@Quaternion(axis,a).to_matrix().to_4x4()
        elif n.startswith('ANAT_'):
            _,side,_,digit=n.split('_'); digit=int(digit)
            axis=rest[n].to_3x3().inverted()@curlaxis(side,digit)
            base=base@Quaternion(axis,(.025+.018*sin(t*1.1+digit*.4))*(digit/5)).to_matrix().to_4x4()
        pose[n]=base
        # Convert desired matrix into local animation basis.
        parentbase=pose[parent]@rest[parent].inverted()@rest[n] if parent else rest[n]
        basis=parentbase.inverted()@base
        pb=arm.pose.bones[n]; pb.rotation_mode='QUATERNION'; qq=basis.to_quaternion()
        if n in prev and qq.dot(prev[n])<0: qq.negate()
        prev[n]=qq.copy(); pb.rotation_quaternion=qq; tracks.setdefault((n,'rotation_quaternion'),[]).append(tuple(qq))
        if not parent:
            pb.location=basis.translation; tracks.setdefault((n,'location'),[]).append(tuple(basis.translation))
action=bpy.data.actions.new('Original_Underwater_Drift_120Hz'); action.use_fake_user=True
arm.animation_data_create(); arm.animation_data.action=action
for (name,prop), samples in tracks.items():
    path=arm.pose.bones[name].path_from_id(prop)
    for idx in range(len(samples[0])):
        fc=action.fcurves.new(data_path=path,index=idx,action_group=name)
        fc.keyframe_points.add(count)
        coords=[u for f,sample in enumerate(samples,1) for u in (f,sample[idx])]
        fc.keyframe_points.foreach_set('co',coords)
        for key in fc.keyframe_points:key.interpolation='LINEAR'
        fc.update()
scene.frame_set(1); bpy.context.view_layer.update()
# Animated bounds validation, checking all evaluated mesh vertices finite.
bounds=[]; worst=0
for f in [1,145,337,541,count]:
    scene.frame_set(f); deps=bpy.context.evaluated_depsgraph_get()
    points=np.array([list(o.matrix_world@v.co) for ob in meshobjs for o in [ob.evaluated_get(deps)] for v in o.data.vertices])
    assert np.isfinite(points).all()
    bounds.append({'frame':f,'min':points.min(0).tolist(),'max':points.max(0).tolist()})
    worst=max(worst,np.linalg.norm(points.max(0)-points.min(0)))
assert worst<4.0
# Save blend with a neutral review camera. Face is not rigged; camera points primarily from rear/above.
scene.frame_set(1)
bpy.ops.object.camera_add(location=(-3.4,-2.9,2.15))
cam=bpy.context.object; cam.name='Review camera'; cam.rotation_euler=(Vector((.30,.0,.76))-cam.location).to_track_quat('-Z','Y').to_euler(); cam.data.type='ORTHO'; cam.data.ortho_scale=3.1; scene.camera=cam
scene.render.engine='BLENDER_WORKBENCH'; scene.render.resolution_x=720; scene.render.resolution_y=480; scene.render.resolution_percentage=100
sh=scene.display.shading; sh.light='STUDIO'; sh.studiolight_rotate_z=.4; sh.color_type='MATERIAL'; sh.show_shadows=True; sh.show_cavity=True; sh.cavity_type='BOTH'; sh.background_type='WORLD'; scene.world=bpy.data.worlds.new('Review world'); scene.world.color=(.045,.06,.085)
bpy.ops.file.pack_all()
bpy.ops.wm.save_as_mainfile(filepath=str(out/'Underwater_Rig.blend'))
# Export only rig / mesh, no review camera. All bone influences retained.
bpy.ops.object.select_all(action='DESELECT'); arm.select_set(True)
for ob in meshobjs: ob.select_set(True)
bpy.context.view_layer.objects.active=arm
bpy.ops.export_scene.gltf(filepath=str(out/'Underwater_Rig.glb'),export_format='GLB',use_selection=True,export_skins=True,export_all_influences=True,export_animations=True,export_frame_range=True,export_frame_step=1,export_force_sampling=True)
report={'source_joint_count':len(order),'new_metacarpals':len(metas),'rig_joint_count':len(bones),'mesh_sections':stats,'metric_height_m':1.8,'rest_max_error_m':resterr,'fps':FPS,'sample_count':count,'duration_s':duration,'animated_bounds':bounds,'facial_animation':False,'motion':'original authored movement','limits':'Not a motion-capture reconstruction. No muscle, cloth or fluid simulation. FK trajectory and palm weights are approximate.'}
(out/'Validation.json').write_text(json.dumps(report,indent=2)); print('VALIDATION',json.dumps(report),flush=True)
