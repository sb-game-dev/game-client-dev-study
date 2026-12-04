# Blender 5.x: blender --background --python make_break_fbx.py -- <wall.json> <out.fbx>
import bpy, json, sys, math, random
from mathutils import Matrix, Vector, Quaternion

argv = sys.argv[sys.argv.index("--") + 1:]
src_json, out_fbx = argv[0], argv[1]
D = json.load(open(src_json))

FPS = 30
DURATION = 1.4
SINK_START = 1.0
SINK_SPEED = 2.0
GRAVITY = 9.8
BOUNCE = 0.3
FRICTION = 0.6
random.seed(7)

# --- reset scene
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.render.fps = FPS
scene.name = "Break"
scene.frame_start = 0
scene.frame_end = round(DURATION * FPS)

# engine(x, y-up, z) -> blender(x, y, z-up) : (ex, ez, ey)
def e2b(p):
    return Vector((p[0], p[2], p[1]))

# --- mesh
verts = [e2b(p) for p in D["pos"]]
faces = [(a, c, b) for a, b, c in D["idx"]]   # 반사 변환이므로 감는 순서 반전
me = bpy.data.meshes.new("SandbagWall")
me.from_pydata([tuple(v) for v in verts], [], faces)
me.update()

uv_layer = me.uv_layers.new(name="UVMap")
for poly in me.polygons:
    for li in poly.loop_indices:
        vi = me.loops[li].vertex_index
        u, v = D["uv"][vi]
        uv_layer.data[li].uv = (u, 1.0 - v)
me.normals_split_custom_set_from_vertices([tuple(e2b(n)) for n in D["nrm"]])

# --- material (텍스처 파일명만 FBX에 남도록 STRIP 경로로 내보냄)
tex_dir = argv[2] if len(argv) > 2 else ""
mat = bpy.data.materials.new("M_Bags_01")
mat.use_nodes = True
nt = mat.node_tree
bsdf = nt.nodes.get("Principled BSDF")
def add_img(name, non_color=False):
    n = nt.nodes.new("ShaderNodeTexImage")
    img = bpy.data.images.new(name, 4, 4)
    img.filepath = tex_dir + name
    img.source = 'FILE'
    if non_color:
        img.colorspace_settings.name = 'Non-Color'
    n.image = img
    return n
diff = add_img("T_Bags_01_C__MT4D4D4D.png")
nt.links.new(diff.outputs["Color"], bsdf.inputs["Base Color"])
nrm_tex = add_img("T_Bags_01_N.png", True)
nmap = nt.nodes.new("ShaderNodeNormalMap")
nt.links.new(nrm_tex.outputs["Color"], nmap.inputs["Color"])
nt.links.new(nmap.outputs["Normal"], bsdf.inputs["Normal"])
# MMOR -> FBX 스페큘러 슬롯 (원본 벽 모델과 같은 타입 2로 기록되도록)
mmor = add_img("T_Bags_01_MMOR.png", True)
spec_input = bsdf.inputs.get("Specular IOR Level") or bsdf.inputs.get("Specular")
nt.links.new(mmor.outputs["Color"], spec_input)
me.materials.append(mat)

mesh_obj = bpy.data.objects.new("SandbagWall", me)
scene.collection.objects.link(mesh_obj)

# --- islands
labels = D["lab"]
num_bags = max(labels) + 1
centers, half_h = [], []
for k in range(num_bags):
    pts = [verts[i] for i in range(len(verts)) if labels[i] == k]
    c = sum(pts, Vector()) / len(pts)
    centers.append(c)
    half_h.append(c.z - min(p.z for p in pts))

# --- armature
arm_data = bpy.data.armatures.new("Armature")
arm_obj = bpy.data.objects.new("Armature", arm_data)
scene.collection.objects.link(arm_obj)
bpy.context.view_layer.objects.active = arm_obj
bpy.ops.object.mode_set(mode='EDIT')
root = arm_data.edit_bones.new("Root")
root.head = (0, 0, 0)
root.tail = (0, 0, 0.3)
for k in range(num_bags):
    eb = arm_data.edit_bones.new(f"Bag_{k}")
    eb.head = centers[k]
    eb.tail = centers[k] + Vector((0, 0, 0.2))
    eb.parent = root
    eb.use_deform = True
root.use_deform = False
bpy.ops.object.mode_set(mode='OBJECT')

# --- skinning (자루 하나 = 뼈 하나, 가중치 1)
for k in range(num_bags):
    vg = mesh_obj.vertex_groups.new(name=f"Bag_{k}")
    vg.add([i for i in range(len(verts)) if labels[i] == k], 1.0, 'REPLACE')
mesh_obj.parent = arm_obj
mod = mesh_obj.modifiers.new("Armature", 'ARMATURE')
mod.object = arm_obj

# --- 흩어지는 시뮬레이션 (blender 좌표, z-up)
side = random.choice((-1.0, 1.0))
bags = []
for k in range(num_bags):
    c = centers[k]
    is_top = c.z > 0.3
    vel = Vector((random.uniform(-1.0, 1.0) + c.x * 0.6,
                  side * random.uniform(1.0, 2.5),
                  random.uniform(1.0, 2.2) + (0.5 if is_top else 0.0)))
    axis = Vector((random.uniform(-1, 1), random.uniform(-1, 1), random.uniform(-0.3, 0.3))).normalized()
    local_pts = [verts[i] - c for i in range(len(verts)) if labels[i] == k]
    bags.append({"pos": c.copy(), "vel": vel, "axis": axis, "pts": local_pts,
                 "spin": random.uniform(4.0, 9.0), "rot": Quaternion()})

frames = []
dt_frame = 1.0 / FPS
SUB = 8
t = 0.0
for f in range(scene.frame_end + 1):
    frames.append([(b["pos"].copy(), b["rot"].copy()) for b in bags])
    for _ in range(SUB):
        dt = dt_frame / SUB
        t += dt
        for b in bags:
            if t >= SINK_START:
                b["pos"].z -= SINK_SPEED * dt
                continue
            b["vel"].z -= GRAVITY * dt
            b["pos"] += b["vel"] * dt
            b["rot"] = Quaternion(b["axis"], b["spin"] * dt) @ b["rot"]
            if b.get("landed"):
                # 바닥에 닿은 뒤에는 기울기를 없애고 눕힘(Yaw만 유지)
                xa = b["rot"] @ Vector((1, 0, 0))
                flat = Quaternion((0, 0, 1), math.atan2(xa.y, xa.x))
                b["rot"] = b["rot"].slerp(flat, min(1.0, 8.0 * dt))
            rm = b["rot"].to_matrix()
            lowest = min((rm @ q).z for q in b["pts"]) + b["pos"].z
            if lowest < 0.0:
                b["pos"].z -= lowest
                b["landed"] = True
                b["vel"].z = -b["vel"].z * BOUNCE
                b["vel"].x *= FRICTION
                b["vel"].y *= FRICTION
                b["spin"] *= 0.5

# --- 키프레임 굽기
arm_obj.animation_data_create()
action = bpy.data.actions.new("Break")
arm_obj.animation_data.action = action
bpy.context.view_layer.objects.active = arm_obj
bpy.ops.object.mode_set(mode='POSE')
pbones = [arm_obj.pose.bones[f"Bag_{k}"] for k in range(num_bags)]
for pb in arm_obj.pose.bones:
    pb.rotation_mode = 'QUATERNION'
for f, states in enumerate(frames):
    scene.frame_set(f)
    for k, pb in enumerate(pbones):
        pos, rot = states[k]
        c = centers[k]
        deform = Matrix.Translation(pos) @ rot.to_matrix().to_4x4() @ Matrix.Translation(-c)
        pb.matrix = deform @ pb.bone.matrix_local
        bpy.context.view_layer.update()
        pb.keyframe_insert("location", frame=f)
        pb.keyframe_insert("rotation_quaternion", frame=f)
        pb.keyframe_insert("scale", frame=f)
    rp = arm_obj.pose.bones["Root"]
    rp.keyframe_insert("location", frame=f)
    rp.keyframe_insert("rotation_quaternion", frame=f)
    rp.keyframe_insert("scale", frame=f)
bpy.ops.object.mode_set(mode='OBJECT')
scene.frame_set(0)

bpy.ops.export_scene.fbx(
    filepath=out_fbx,
    use_selection=False,
    object_types={'ARMATURE', 'MESH'},
    apply_unit_scale=True,
    apply_scale_options='FBX_SCALE_ALL',
    axis_forward='-Z', axis_up='Y',
    use_mesh_modifiers=False,
    add_leaf_bones=False,
    bake_anim=True,
    bake_anim_use_all_bones=True,
    bake_anim_use_nla_strips=False,
    bake_anim_use_all_actions=False,
    bake_anim_force_startend_keying=True,
    bake_anim_step=1.0,
    bake_anim_simplify_factor=0.0,
    path_mode="STRIP",
    bake_space_transform=True,
    mesh_smooth_type='OFF',
)
bpy.ops.wm.save_as_mainfile(filepath=out_fbx.replace(".fbx", ".blend"))
print("EXPORTED", out_fbx, "bags", num_bags, "side", side)
