# Re-rigs the Tripo Bakunawa (one mesh) with a clean serpent skeleton and writes Tripo/SKM_Bakunawa.fbx.
#   blender --background --factory-startup --python Tools/serpent_rig.py -- <tripo.fbx> <out.fbx> [report.json]
# Why: Tripo's own auto rig ("Other") has ~11 spine bones and the head chain named Tail_*
# (docs/superpowers/specs/2026-12-16-bakunawa-model-design.md). Its head weights are still the best map of the skull
# and the lower jaw, so this reads them and throws the rest away.
#
# Model: Tripo 6b7d3af7 (Smart Mesh: quads, 16k verts; Smart UV; 4K texture + PBR), x -0.5..0.5.
# Model space (Blender, metres): X along the body, head at +X; Z up, belly at z = 0.
# Skeleton: root; spine_00..spine_NN from the skull base to the tail tip; head; jaw; tongue_0..2.
import bpy, sys, os, json, math
import numpy as np
from mathutils import Vector

argv = sys.argv[sys.argv.index("--") + 1:]
SRC, DST = argv[0], argv[1]
REPORT = argv[2] if len(argv) > 2 else None

SPINE_N = 40          # spine bones from the skull base to the tail tip
SKULL_X = 0.33        # the skull base (neck joint) along x
NECK_BLEND = (0.30, 0.36)   # spine -> head weight blend along x
HINGE = (0.410, 0.050)      # jaw hinge (x, z): just behind and above the back of the gape (the corner at x ~0.417)
# Tripo's head weights: Tail_3 = skull with the upper fangs, Tail_4 = lower jaw with its teeth and the tongue's root,
# Tail_6 = the tongue past the teeth (its fork). The tongue is split off the jaw by colour (red) and surface distance.
TRIPO_JAW = ("tripo::Tail_4", "tripo::Tail_5", "tripo::Tail_6")   # the whole chain below the skull: jaw + tongue
TRIPO_TONGUE = ("tripo::Tail_6",)
EYE = (0.452, 0.019, 0.078, 0.010)    # eye centres (x, |y|, z) and radius: their texels are bright yellow

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=SRC)
mesh = next(o for o in bpy.data.objects if o.type == 'MESH')
old_arm = next((o for o in bpy.data.objects if o.type == 'ARMATURE'), None)

# --- read the mesh and Tripo's weights, in world space ---
me = mesh.data
mw = mesh.matrix_world.copy()
V = np.array([tuple(mw @ v.co) for v in me.vertices])
NV = len(V)
gname = {g.index: g.name for g in mesh.vertex_groups}
def tripo_weight(names):
    w = np.zeros(NV)
    for v in me.vertices:
        for g in v.groups:
            if gname[g.group] in names:
                w[v.index] += g.weight
    return np.clip(w, 0.0, 1.0)
w_jaw_t = tripo_weight(TRIPO_JAW)
w_tongue_t = tripo_weight(TRIPO_TONGUE)

x0, x1 = V[:, 0].min(), V[:, 0].max()
print("RIG mesh x %.3f..%.3f, %d verts" % (x0, x1, NV))

# --- centre line and radius along x (1 cm slabs) ---
# The half-width w: the 90th percentile of |y|, median-filtered over 15 cm so the side fins (5 cm long, far out in y)
# don't count. The centre: halfway between the top and bottom of the skin in the band 0.25w < |y| < 0.75w - the
# dorsal crest (|y| ~ 0) and the fins (|y| > w) are both outside it, and for a round tube the midpoint is exact.
def medfilt(a, k=7):
    a = np.array(a); h = k // 2
    return np.array([np.median(a[max(0, i - h):i + h + 1]) for i in range(len(a))])
def smooth(a, k=5):
    a = np.array(a); h = k // 2
    return np.array([a[max(0, i - h):i + h + 1].mean() for i in range(len(a))])
xs = np.linspace(x0 + 0.005, x1 - 0.005, 98)
# 3 cm slabs: the Smart Mesh's quads run up to ~1.5 cm along the body, so a thinner slab can hold only fin verts
slabs = [V[np.abs(V[:, 0] - xc) < 0.015] for xc in xs]
rad = smooth(medfilt([np.percentile(np.abs(s[:, 1]), 90) for s in slabs], 15))
cz = []
for s, w in zip(slabs, rad):
    ay = np.abs(s[:, 1])
    band = s[(ay > 0.25 * w) & (ay < 0.75 * w)]
    if len(band) < 4:
        band = s
    cz.append(0.5 * (band[:, 2].max() + band[:, 2].min()))
cz = smooth(medfilt(cz, 9), 7)
centre_z = lambda x: float(np.interp(x, xs, cz))
radius_at = lambda x: float(np.interp(x, xs, rad))

# --- per-vertex texture colour (teeth are cream, the tongue and mouth red, the eyes bright yellow) ---
img = None
for slot in mesh.material_slots:
    if slot.material and slot.material.use_nodes:
        for n in slot.material.node_tree.nodes:
            if n.type == 'BSDF_PRINCIPLED' and n.inputs['Base Color'].links:
                img = n.inputs['Base Color'].links[0].from_node.image
print("RIG base colour", img.name)
W_, H_ = img.size
px = np.array(img.pixels[:]).reshape(H_, W_, 4)
uvl = me.uv_layers.active.data
col = np.zeros((NV, 3)); cnt = np.zeros(NV)
for loop in me.loops:
    uv = uvl[loop.index].uv
    col[loop.vertex_index] += px[min(H_ - 1, max(0, int(uv.y * H_))), min(W_ - 1, max(0, int(uv.x * W_)))][:3]
    cnt[loop.vertex_index] += 1
col /= np.maximum(cnt, 1)[:, None]
X, Y, Z = V[:, 0], V[:, 1], V[:, 2]
# teeth: cream (0.80, 0.66, 0.47), inside the mouth only (the crest's cream stays skin)
cream = (col[:, 0] > 0.65) & (col[:, 1] > 0.5) & (col[:, 2] > 0.3) & (col[:, 0] - col[:, 2] > 0.2) & (col[:, 0] - col[:, 2] < 0.45)
white = cream & (X > HINGE[0]) & (Z < 0.075) & (np.abs(Y) < 0.035)
# the mouth's red (gums, palate, tongue); the throat behind the gape and the red gill ribs keep their smooth weights
red = (col[:, 0] > 0.3) & (col[:, 0] > 1.6 * col[:, 1]) & (col[:, 0] > 1.6 * col[:, 2]) & (X > HINGE[0])

# --- head parts by distance along the surface. The mesh is one shell (teeth fused to the gums, the tongue to the
# mouth floor), and Tripo's weights leak: its jaw bone holds the tips of the upper fangs, and the tongue rides on the
# jaw bone. A tooth belongs to the side it is rooted in, a red vertex to the palate (skull), the mouth floor (jaw) or
# the tongue: whichever seed is nearest along the surface. Skin keeps Tripo's smooth jaw weight (the corner must blend).
import heapq
HEAD_X = 0.36
inhead = X > HEAD_X
skin = ~white & ~red
seeds = {
    0: np.nonzero(inhead & skin & (w_jaw_t < 0.2) & (X > 0.37))[0],                                # skull
    1: np.nonzero(inhead & skin & (w_jaw_t > 0.8))[0],                                             # jaw
    2: np.nonzero(inhead & red & (w_tongue_t > 0.5))[0],                                         # tongue past the teeth
}
adj = [[] for _ in range(NV)]
for e in me.edges:
    a, b = e.vertices
    if inhead[a] and inhead[b]:
        d = float(np.linalg.norm(V[a] - V[b]))
        adj[a].append((b, d)); adj[b].append((a, d))
def nearest_label(allowed):
    dist = np.full(NV, np.inf); lab = np.full(NV, -1)
    pq = []
    for l in allowed:
        for v in seeds[l]:
            dist[v] = 0.0; lab[v] = l; pq.append((0.0, int(v)))
    heapq.heapify(pq)
    while pq:
        d, v = heapq.heappop(pq)
        if d > dist[v]:
            continue
        for u, w in adj[v]:
            if d + w < dist[u]:
                dist[u] = d + w; lab[u] = lab[v]; heapq.heappush(pq, (d + w, u))
    return lab
lab_teeth = nearest_label((0, 1))
lab_red = nearest_label((0, 1, 2))
part_jaw = np.where(inhead & white, (lab_teeth == 1).astype(float),
                    np.where(inhead & red, (lab_red == 1).astype(float), w_jaw_t))
# the tongue: its red, plus whatever Tripo's tongue-tip bone holds (the tines' darker tips are not red)
part_tongue = np.where((inhead & red & (lab_red == 2)) | (inhead & (w_tongue_t > 0.5)), 1.0, 0.0)
print("RIG seeds skull %d jaw %d tongue %d; teeth to jaw %d of %d; tongue verts %d" % (
    len(seeds[0]), len(seeds[1]), len(seeds[2]), int(((lab_teeth == 1) & inhead & white).sum()),
    int((inhead & white).sum()), int(part_tongue.sum())))

# --- tongue centre line; the fork starts where the tongue's middle (y ~ its centre) runs out ---
tv = V[part_tongue > 0.5]
tx0, tx1 = tv[:, 0].min(), tv[:, 0].max()
yc = float(np.median(tv[:, 1]))
def tongue_pt(x):
    s = tv[np.abs(tv[:, 0] - x) < 0.003]
    if len(s) == 0:
        s = tv[np.argsort(np.abs(tv[:, 0] - x))[:20]]
    return Vector((x, 0.0, float(np.median(s[:, 2]))))
# The fork starts where the tongue's surface past x splits into two tines that both reach the tip (the quad mesh's
# rings are too sparse for a gap test across one slice).
tmask = part_tongue > 0.5
tedges = [tuple(e.vertices) for e in me.edges if tmask[e.vertices[0]] and tmask[e.vertices[1]]]
def tines(xc):
    """The pieces of the tongue past x = xc that reach the tip (lists of vertex indices)."""
    keep = tmask & (X >= xc)
    parent = {int(v): int(v) for v in np.nonzero(keep)[0]}
    def find(a):
        while parent[a] != a:
            parent[a] = parent[parent[a]]; a = parent[a]
        return a
    for a, b in tedges:
        if keep[a] and keep[b]:
            ra, rb = find(a), find(b)
            if ra != rb:
                parent[ra] = rb
    groups = {}
    for v in parent:
        groups.setdefault(find(v), []).append(v)
    return [g for g in groups.values() if X[g].max() > tx1 - 0.004]
fork_x, tine_sets = tx1, []
for x in np.arange(tx0 + 0.005, tx1, 0.0005):
    tine_sets = tines(x)
    if len(tine_sets) >= 2:
        fork_x = x
        break
T0 = tongue_pt(tx0 + 0.002)
# the split point: the tongue's middle just before the fork; the fork bone runs from it to the tines' tips (they curl
# down, so the tip is the tine point farthest from the split, not the tongue's last x)
split = tv[np.abs(tv[:, 0] - (fork_x - 0.001)) < 0.001]
T2 = Vector((fork_x, 0.0, float(np.median(split[:, 2])) if len(split) else tongue_pt(fork_x).z))
tips = [V[g][np.argmax(np.linalg.norm(V[g] - np.array([T2.x, yc, T2.z]), axis=1))] for g in tine_sets]
T3 = Vector((float(np.mean([p[0] for p in tips])), 0.0, float(np.mean([p[2] for p in tips])))) if tips else \
    Vector((tx1, 0.0, tongue_pt(tx1 - 0.002).z))
T1 = tongue_pt(0.5 * (T0.x + T2.x))
print("RIG tongue x %.3f..%.3f, centre y %.4f, fork at %.3f; T0 %s T1 %s T2 %s T3 %s" % (
    tx0, tx1, yc, fork_x, tuple(round(c, 4) for c in T0), tuple(round(c, 4) for c in T1),
    tuple(round(c, 4) for c in T2), tuple(round(c, 4) for c in T3)))

# --- skeleton ---
if old_arm:
    mesh.parent = None
    mesh.matrix_world = mw
    bpy.data.objects.remove(old_arm, do_unlink=True)
for g in list(mesh.vertex_groups):
    mesh.vertex_groups.remove(g)
for mod in list(mesh.modifiers):
    mesh.modifiers.remove(mod)

arm_data = bpy.data.armatures.new("SK_Bakunawa")
arm = bpy.data.objects.new("SK_Bakunawa", arm_data)
bpy.context.scene.collection.objects.link(arm)
bpy.context.view_layer.objects.active = arm
bpy.ops.object.mode_set(mode='EDIT')
eb = arm_data.edit_bones

def bone(name, head, tail, parent=None):
    b = eb.new(name)
    b.head, b.tail = Vector(head), Vector(tail)
    b.align_roll(Vector((0, 0, 1)))
    if parent:
        b.parent = eb[parent]
    return b

bone("root", (0, 0, 0), (0, 0, 0.05))
step = (SKULL_X - x0) / SPINE_N
spine_x = [SKULL_X - i * step for i in range(SPINE_N + 1)]
for i in range(SPINE_N):
    a, b = spine_x[i], spine_x[i + 1]
    bone("spine_%02d" % i, (a, 0, centre_z(a)), (b, 0, centre_z(b)), "root" if i == 0 else "spine_%02d" % (i - 1))
    if i:
        eb["spine_%02d" % i].use_connect = True
bone("head", (SKULL_X, 0, centre_z(SKULL_X)), (x1 - 0.02, 0, centre_z(SKULL_X)), "spine_00")
bone("jaw", (HINGE[0], 0, HINGE[1]), (x1 - 0.01, 0, HINGE[1] - 0.025), "head")
bone("tongue_0", tuple(T0), tuple(T1), "jaw")
bone("tongue_1", tuple(T1), tuple(T2), "tongue_0")
bone("tongue_2", tuple(T2), tuple(T3), "tongue_1")
for n in ("tongue_1", "tongue_2"):
    eb[n].use_connect = True
bpy.ops.object.mode_set(mode='OBJECT')

# --- weights ---
names = [b.name for b in arm_data.bones]
W = {n: np.zeros(NV) for n in names}
X = V[:, 0]

# body: cubic B-spline over the spine bones' centres (4 influences)
def bspline(d):
    d = np.abs(d)
    return np.where(d < 1, (4 - 6 * d ** 2 + 3 * d ** 3) / 6, np.where(d < 2, (2 - d) ** 3 / 6, 0.0))
t = (SKULL_X - step / 2 - X) / step          # bone i's centre sits at t = i
body = np.zeros((NV, SPINE_N))
for i in range(SPINE_N):
    body[:, i] = bspline(t - i)
body /= body.sum(1, keepdims=True) + 1e-12
# head region: smoothstep from the neck into the skull
u = np.clip((X - NECK_BLEND[0]) / (NECK_BLEND[1] - NECK_BLEND[0]), 0, 1)
h = u * u * (3 - 2 * u)
for i in range(SPINE_N):
    W["spine_%02d" % i] = body[:, i] * (1 - h)
tongue = part_tongue * h
jaw = np.minimum(np.clip(part_jaw, 0, 1) * h, h - tongue)
W["head"] = np.clip(h - jaw - tongue, 0, 1)
W["jaw"] = jaw
# tongue: root (tongue_0) blends into the middle (tongue_1, the part that stretches) over 6 mm; the fork (tongue_2)
# is rigid from fork_x on, so a stretched tongue keeps a normal-sized fork at its tip
blend01 = np.clip((X - (T1.x - 0.003)) / 0.006, 0, 1)
fork = (X >= fork_x - 0.0005).astype(float)
W["tongue_0"] = tongue * (1 - blend01) * (1 - fork)
W["tongue_1"] = tongue * blend01 * (1 - fork)
W["tongue_2"] = tongue * fork

# keep the 4 biggest, normalise
M = np.stack([W[n] for n in names], 1)
order = np.argsort(-M, 1)
mask = np.zeros_like(M, dtype=bool)
np.put_along_axis(mask, order[:, :4], True, 1)
M = np.where(mask, M, 0.0)
M[M < 0.01] = 0.0
s = M.sum(1, keepdims=True)
unweighted = int((s[:, 0] <= 0).sum())
M = M / np.maximum(s, 1e-12)
for j, n in enumerate(names):
    g = mesh.vertex_groups.new(name=n)
    idx = np.nonzero(M[:, j] > 0)[0]
    for vi in idx:
        g.add([int(vi)], float(M[vi, j]), 'REPLACE')
mod = mesh.modifiers.new("Armature", 'ARMATURE')
mod.object = arm
mesh.parent = arm

# --- eye glow mask in vertex colour R: bright yellow texels near the eye centres (the gold crest is darker) ---
bright = (col[:, 0] > 0.94) & (col[:, 1] > 0.84)
near_eye = np.sqrt((X - EYE[0]) ** 2 + (np.abs(Y) - EYE[1]) ** 2 + (Z - EYE[2]) ** 2) < EYE[3]
eye = (bright & near_eye).astype(float)
ca = me.color_attributes.new("EyeGlow", 'BYTE_COLOR', 'POINT')
for i in range(NV):
    ca.data[i].color = (eye[i], 0.0, 0.0, 1.0)
me.color_attributes.active_color = ca
print("RIG eye verts", int(eye.sum()), "unweighted", unweighted)

# --- report: the radius profile and bone rest data the game's SerpentPose uses ---
rep = {
    "length": float(x1 - x0), "x0": float(x0), "x1": float(x1), "skull_x": SKULL_X, "spine_n": SPINE_N,
    "radius": [[round(float(x), 4), round(radius_at(x), 4)] for x in np.linspace(x0, x1, 21)],
    "centre_z": [[round(float(x), 4), round(centre_z(x), 4)] for x in np.linspace(x0, x1, 21)],
    "hinge": HINGE, "fork_x": float(fork_x), "tongue": [list(map(float, T0)), list(map(float, T1)), list(map(float, T2)), list(map(float, T3))],
    "eye_verts": int(eye.sum()), "unweighted": unweighted,
    "bone_verts": {n: int((M[:, j] > 0.1).sum()) for j, n in enumerate(names)},
}
print("RIG report", json.dumps({k: rep[k] for k in ("length", "eye_verts", "unweighted")}))
if REPORT:
    with open(REPORT, "w") as f:
        json.dump(rep, f, indent=1)

# --- export: mesh + skeleton, no animation, textures stay beside it (make_assets imports them itself) ---
bpy.ops.object.select_all(action='DESELECT')
arm.select_set(True); mesh.select_set(True)
bpy.context.view_layer.objects.active = arm
bpy.ops.export_scene.fbx(filepath=DST, use_selection=True, object_types={'ARMATURE', 'MESH'},
                         add_leaf_bones=False, bake_anim=False, use_armature_deform_only=False,
                         mesh_smooth_type='FACE', path_mode='STRIP', embed_textures=False, colors_type='SRGB')
print("RIG wrote", DST)
bpy.ops.wm.save_as_mainfile(filepath=os.path.splitext(DST)[0] + ".blend")
