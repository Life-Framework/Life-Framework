# The moonshine still, modelled and textured in Blender: no generation credits (spec "source": "blender").
# Run by the generate stage:  blender --background --factory-startup --python model.py -- <job.json>
# job.json = { spec, raw, src, px, variants }. Writes <raw>/model.glb, <raw>/tex_*.png, <raw>/review.png.
#
# What it is: a copper pot still as a 1989 village distiller would run it. A hammered copper pot sits in a brick
# firebox with a cast-iron hob plate, an iron stove door and a flue pipe; a riveted head and a swan-neck arm run
# over to a worm tub, an oak barrel hooped in iron whose open top shows the copper coil, with a brass tap at the
# bottom where the spirit comes out. It replaces the boiler tank and furnace stand-in (#6260).
#
# Axes (Blender; Enfusion x = X, y = Z up, z = Y): long on X, pot at -X, worm tub at +X, tap and stoke door
# face -Y. Vertex colour "part" tells the bake which material a piece is:
# 0 copper, 0.2 brick, 0.4 oak, 0.6 iron, 0.8 brass.
import bpy, bmesh, json, math, os, sys
from mathutils import Vector

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "pipeline", "blender"))
import texbake

job = json.load(open(sys.argv[sys.argv.index("--") + 1]))
spec, raw, px = job["spec"], job["raw"], job["px"]
os.makedirs(raw, exist_ok=True)

COPPER, BRICK, OAK, IRON, BRASS = 0.0, 0.2, 0.4, 0.6, 0.8
POT_X = -0.25     # centre of the pot and firebox
TUB_X = 0.27      # centre of the worm tub
TUB_H = 0.80      # the tub's rim height
FIRE_H = 0.30     # the firebox top, under the hob plate
COIL_R = 0.115

parts = []        # (bmesh, part id)


def piece(pid):
    bm = bmesh.new()
    parts.append((bm, pid))
    return bm


def block(bm, x0, x1, y0, y1, z0, z1, bevel=0.003, seg=2):
    t = bmesh.ops.create_cube(bm, size=1.0)
    for v in t["verts"]:
        v.co = Vector((x0 if v.co.x < 0 else x1, y0 if v.co.y < 0 else y1, z0 if v.co.z < 0 else z1))
    keep = set(t["verts"])
    bm.edges.ensure_lookup_table()
    edges = [e for e in bm.edges if e.verts[0] in keep and e.verts[1] in keep]
    if bevel > 0:
        bmesh.ops.bevel(bm, geom=edges, offset=bevel, segments=seg, profile=0.6, affect="EDGES", clamp_overlap=True)


def lathe_z(bm, cx, cy, profile, seg=24, loop=False):
    """A turned part about a vertical axis: profile = [(z, radius)]. A radius of 0 closes that end with a flat cap
    (an n-gon); loop=True joins the last ring to the first (a hollow band)."""
    rings = []
    for z, r in profile:
        if r <= 0:
            rings.append(None)
        else:
            rings.append([bm.verts.new((cx + r * math.cos(2 * math.pi * s / seg), cy + r * math.sin(2 * math.pi * s / seg), z)) for s in range(seg)])
    pairs = list(range(len(profile) - 1))
    if loop:
        pairs.append(len(profile) - 1)
    for a in pairs:
        ra, rb = rings[a], rings[(a + 1) % len(profile)]
        if ra is None or rb is None:
            continue
        for s in range(seg):
            bm.faces.new((ra[s], ra[(s + 1) % seg], rb[(s + 1) % seg], rb[s]))
    if not loop:
        if rings[0] is None:
            bm.faces.new(list(reversed(next(r for r in rings if r is not None))))
        if rings[-1] is None:
            bm.faces.new([r for r in rings if r is not None][-1])


def sweep(bm, path, radii, seg=8, caps=True):
    """A round tube along a 3D path; radii = one number or a list per point."""
    if not isinstance(radii, list):
        radii = [radii] * len(path)
    rings = []
    up = Vector((0, 0, 1))
    for i, p in enumerate(path):
        t = (path[min(i + 1, len(path) - 1)] - path[max(i - 1, 0)]).normalized()
        ref = up if abs(t.dot(up)) < 0.95 else Vector((0, 1, 0))
        side = t.cross(ref).normalized()
        up2 = side.cross(t).normalized()
        r = radii[i]
        rings.append([bm.verts.new(p + r * (math.cos(2 * math.pi * s / seg) * side + math.sin(2 * math.pi * s / seg) * up2)) for s in range(seg)])
    for i in range(len(path) - 1):
        for s in range(seg):
            bm.faces.new((rings[i][s], rings[i + 1][s], rings[i + 1][(s + 1) % seg], rings[i][(s + 1) % seg]))
    if caps:
        bm.faces.new(list(reversed(rings[0])))
        bm.faces.new(rings[-1])


def V(x, y, z):
    return Vector((x, y, z))


# ---------------------------------------------------------------- the firebox: brick with an iron hob plate
brick = piece(BRICK)
block(brick, POT_X - 0.25, POT_X + 0.25, -0.25, 0.25, 0.0, FIRE_H, bevel=0.004, seg=1)
iron = piece(IRON)
block(iron, POT_X - 0.27, POT_X + 0.27, -0.27, 0.27, FIRE_H, FIRE_H + 0.022, bevel=0.004, seg=1)   # hob plate
block(iron, POT_X - 0.10, POT_X + 0.10, -0.262, -0.25, 0.05, 0.21, bevel=0.004, seg=1)            # stove door
block(iron, POT_X - 0.085, POT_X + 0.085, -0.277, -0.262, 0.17, 0.185, bevel=0.002, seg=1)        # door latch bar
lathe_z(iron, POT_X + 0.17, 0.17, [(0.0, 0.0), (0.0, 0.034), (0.62, 0.034), (0.64, 0.042), (0.67, 0.042), (0.67, 0.0)], seg=12)  # flue stack
POT_Z0 = FIRE_H + 0.022

# ---------------------------------------------------------------- the pot, head and arm: hammered copper
cu = piece(COPPER)
pot = [(POT_Z0 - 0.01, 0.0), (POT_Z0 - 0.01, 0.15), (POT_Z0 + 0.03, 0.205), (POT_Z0 + 0.11, 0.236), (POT_Z0 + 0.22, 0.238),
       (POT_Z0 + 0.30, 0.2), (POT_Z0 + 0.34, 0.165), (POT_Z0 + 0.34, 0.15), (POT_Z0 + 0.37, 0.15),
       (POT_Z0 + 0.375, 0.178), (POT_Z0 + 0.405, 0.178), (POT_Z0 + 0.41, 0.15)]     # body, shoulder, rim flange
head = [(POT_Z0 + 0.41, 0.15), (POT_Z0 + 0.44, 0.17), (POT_Z0 + 0.50, 0.168), (POT_Z0 + 0.57, 0.14), (POT_Z0 + 0.63, 0.1),
        (POT_Z0 + 0.67, 0.065), (POT_Z0 + 0.695, 0.045), (POT_Z0 + 0.72, 0.0)]      # the onion head
lathe_z(cu, POT_X, 0.0, pot + head[1:], seg=28)
neck = [V(POT_X, 0, 0.93), V(POT_X, 0, 1.0), V(POT_X + 0.012, 0, 1.035), V(POT_X + 0.04, 0, 1.057), V(POT_X + 0.09, 0, 1.06),
        V(POT_X + 0.15, 0, 1.04), V(POT_X + 0.23, 0, 1.0), V(POT_X + 0.31, 0, 0.95), V(0.115, 0, 0.9), V(0.145, 0, 0.85),
        V(TUB_X - COIL_R, 0, TUB_H - 0.02)]
rad = [0.034, 0.032, 0.03, 0.028, 0.026, 0.025, 0.024, 0.023, 0.022, 0.021, 0.02]
sweep(cu, neck, rad, seg=10, caps=False)
band = piece(IRON)
lathe_z(band, POT_X, 0.0, [(POT_Z0 + 0.375, 0.181), (POT_Z0 + 0.375, 0.186), (POT_Z0 + 0.405, 0.186), (POT_Z0 + 0.405, 0.181)], seg=28, loop=True)  # clamp ring
for k in range(8):                    # clamp bolts round the flange
    a = 2 * math.pi * k / 8
    bx, by = POT_X + 0.19 * math.cos(a), 0.19 * math.sin(a)
    block(band, bx - 0.008, bx + 0.008, by - 0.008, by + 0.008, POT_Z0 + 0.378, POT_Z0 + 0.402, bevel=0.002, seg=1)

# ---------------------------------------------------------------- the worm tub: an oak barrel, open at the top
oak = piece(OAK)


def tub_r(z):
    return 0.205 + 0.02 * math.sin(math.pi * min(max(z / TUB_H, 0.0), 1.0))


zs = [0.0, 0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7, TUB_H]
outer = [(0.0, 0.0)] + [(z, tub_r(z)) for z in zs]
inner = [(TUB_H, tub_r(TUB_H) - 0.016), (0.07, tub_r(0.07) - 0.016), (0.07, 0.0)]    # inside wall down to the floor
lathe_z(oak, TUB_X, 0.0, outer + inner, seg=26)
hoops = piece(IRON)
for z0 in (0.06, 0.36, 0.64, 0.76):                     # four iron hoops
    r = tub_r(z0 + 0.015) + 0.003
    lathe_z(hoops, TUB_X, 0.0, [(z0, r), (z0, r + 0.008), (z0 + 0.03, r + 0.008), (z0 + 0.03, r)], seg=26, loop=True)

# ---------------------------------------------------------------- the worm: a copper coil in the tub, out through the wall to a brass tap
worm = piece(COPPER)
pitch, turns, per = 0.058, 8.25, 18
path = []
for i in range(int(turns * per) + 1):
    k = i / per
    a = math.pi + 2 * math.pi * k
    path.append(V(TUB_X + COIL_R * math.cos(a), COIL_R * math.sin(a), TUB_H - 0.02 - pitch * k))
zlow = path[-1].z
path += [V(TUB_X, -COIL_R, zlow - 0.05), V(TUB_X, -0.15, 0.16), V(TUB_X, -0.2, 0.145), V(TUB_X, -0.255, 0.14)]
sweep(worm, path, 0.012, seg=6)
brass = piece(BRASS)
block(brass, TUB_X - 0.02, TUB_X + 0.02, -0.28, -0.25, 0.118, 0.17, bevel=0.004, seg=2)           # tap body
block(brass, TUB_X - 0.035, TUB_X + 0.035, -0.272, -0.262, 0.17, 0.182, bevel=0.003, seg=1)       # T handle
block(brass, TUB_X - 0.009, TUB_X + 0.009, -0.275, -0.262, 0.17, 0.2, bevel=0.002, seg=1)         # handle stem
block(brass, TUB_X - 0.009, TUB_X + 0.009, -0.282, -0.268, 0.085, 0.12, bevel=0.002, seg=1)       # spout

# ---------------------------------------------------------------- join, centre, UV
verts, faces, cols = [], [], []
for bm, pid in parts:
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    idx = {}
    for v in bm.verts:
        idx[v] = len(verts)
        verts.append(tuple(v.co))
        cols.append(pid)
    for f in bm.faces:
        faces.append([idx[v] for v in f.verts])
lo = Vector([min(v[k] for v in verts) for k in range(3)])
hi = Vector([max(v[k] for v in verts) for k in range(3)])
mid = Vector(((lo.x + hi.x) / 2, (lo.y + hi.y) / 2, lo.z))   # footprint centre on the ground
verts = [tuple(Vector(v) - mid) for v in verts]
print("LF extent", [round(float(hi[k] - lo[k]), 4) for k in range(3)], "centre shift", [round(float(-mid[k]), 5) for k in range(3)])
TUBC = TUB_X - mid.x   # the tub's centre in the model, for the stave seams below

me = bpy.data.meshes.new("MoonshineStill")
me.from_pydata(verts, [], faces)
me.update()
attr = me.color_attributes.new("part", "FLOAT_COLOR", "POINT")
for i, c in enumerate(cols):
    attr.data[i].color = (c, c, c, 1.0)
obj = bpy.data.objects.new("MoonshineStill", me)
bpy.context.scene.collection.objects.link(obj)
for p in me.polygons:
    p.use_smooth = len(p.vertices) <= 4
bpy.context.view_layer.objects.active = obj
obj.select_set(True)
bpy.ops.object.mode_set(mode="EDIT")
bpy.ops.mesh.select_all(action="SELECT")
bpy.ops.uv.smart_project(angle_limit=math.radians(55), island_margin=0.006, area_weight=0.0, scale_to_bounds=False)
bpy.ops.uv.pack_islands(rotate=True, margin=0.004)
bpy.ops.object.mode_set(mode="OBJECT")
print("LF tris", sum(len(p.vertices) - 2 for p in me.polygons))

# ---------------------------------------------------------------- materials by part
sets = texbake.Sets(job["src"])
texbake.cycles(16)


def kit(g):
    vc = g.node("ShaderNodeVertexColor", layer_name="part")
    sep = g.node("ShaderNodeSeparateColor")
    g.link(vc.outputs["Color"], sep.inputs["Color"])
    pid = sep.outputs[0]

    def band(lo):
        return g.math("MULTIPLY", g.ramp(pid, lo - 0.02, lo), g.math("SUBTRACT", 1.0, g.ramp(pid, lo, lo + 0.02)))

    brick_m, oak_m, iron_m, brass_m = band(0.2), band(0.4), band(0.6), band(0.8)
    xyz = g.node("ShaderNodeSeparateXYZ")
    g.link(g.raw, xyz.inputs[0])
    px_, py_, pz_ = xyz.outputs[0], xyz.outputs[1], xyz.outputs[2]
    ao = g.ao(0.012)
    crev = g.math("SUBTRACT", 1.0, ao)
    wear = g.pointiness(0.5, 0.62)
    # Copper (ambientCG Metal047B, Metal058C, CC0): bright under a warm oxide, green verdigris in the seams, smoke-black
    # on the pot's belly where the fire licks it.
    col = g.img("Metal047B", "Color", data=False)
    patina = g.math("MAXIMUM", g.ramp(g.noise(22, detail=6, w=1.0), 0.7, 0.76), g.ramp(crev, 0.3, 0.6))
    warm = g.ramp(g.noise(9, detail=3, w=7.0), 0.42, 0.68)
    cop = g.scale_color(col, (1.4, 0.98, 0.8))
    cop = g.mix(cop, g.scale_color(col, (0.8, 0.55, 0.45)), g.math("MULTIPLY", warm, 0.7))
    cop = g.mix(cop, g.img("Metal058C", "Color", data=False), g.math("MULTIPLY", patina, 0.75))
    soot = g.math("MULTIPLY", g.math("SUBTRACT", 1.0, g.ramp(pz_, 0.3, 0.5)), g.ramp(g.noise(14, detail=5), 0.3, 0.6))
    cop = g.mix(cop, (0.035, 0.028, 0.024), g.math("MULTIPLY", soot, 0.85))
    cop_rough = g.mix(g.img("Metal047B", "Roughness"), g.img("Metal058C", "Roughness"), patina, kind="FLOAT")
    cop_metal = g.math("MULTIPLY", g.img("Metal047B", "Metalness"), g.math("SUBTRACT", 1.0, g.math("MULTIPLY", patina, 0.9)), clamp=True)
    cop_h = g.math("ADD", g.img("Metal047B", "Displacement"), g.math("MULTIPLY", patina, 0.2))
    # Brick: a running bond, 21.5 x 6.5 cm bricks with 5 mm mortar. Faces turned to +-Y and +-X both use (x + y, z).
    vec = g.node("ShaderNodeCombineXYZ")
    g.link(g.math("ADD", g.math("MULTIPLY", px_, 4.0), g.math("MULTIPLY", py_, 4.0)), vec.inputs[0])
    g.link(g.math("MULTIPLY", pz_, 4.0), vec.inputs[1])
    bnode = g.node("ShaderNodeTexBrick", offset=0.5, offset_frequency=2)
    g.link(vec.outputs[0], bnode.inputs["Vector"])
    bnode.inputs["Color1"].default_value = (0.33, 0.085, 0.055, 1)
    bnode.inputs["Color2"].default_value = (0.25, 0.07, 0.05, 1)
    bnode.inputs["Mortar"].default_value = (0.42, 0.39, 0.34, 1)
    bnode.inputs["Scale"].default_value = 1.0
    bnode.inputs["Mortar Size"].default_value = 0.02
    bnode.inputs["Mortar Smooth"].default_value = 0.1
    bnode.inputs["Bias"].default_value = 0.0
    bnode.inputs["Brick Width"].default_value = 0.86
    bnode.inputs["Row Height"].default_value = 0.26
    mortar = g.math("SUBTRACT", 1.0, bnode.outputs["Fac"])
    brk = g.mix(bnode.outputs["Color"], (0.025, 0.02, 0.016), g.math("MULTIPLY", g.ramp(crev, 0.35, 0.7), 0.7))
    brk = g.mix(brk, (0.03, 0.025, 0.022), g.math("MULTIPLY", g.ramp(g.noise(9, detail=4), 0.45, 0.75), g.math("SUBTRACT", 1.0, g.ramp(pz_, 0.0, 0.3))))   # fire-stained low down
    # Oak barrel: vertical grain, dark stave seams, silvered with age and wet-dark near the foot.
    ang = g.math("DIVIDE", g.math("ARCTAN2", py_, g.math("SUBTRACT", px_, TUBC)), 2 * math.pi)
    frac = g.math("FRACT", g.math("MULTIPLY", ang, 22.0))
    seam = g.ramp(g.math("ABSOLUTE", g.math("SUBTRACT", frac, 0.5)), 0.455, 0.5)
    grain_vec = g.node("ShaderNodeCombineXYZ")
    g.link(g.math("MULTIPLY", px_, 90.0), grain_vec.inputs[0])
    g.link(g.math("MULTIPLY", py_, 90.0), grain_vec.inputs[1])
    g.link(g.math("MULTIPLY", pz_, 5.0), grain_vec.inputs[2])
    grain = g.noise(1.0, detail=5, vec=grain_vec.outputs[0])
    tone = g.noise(6, detail=3)
    oakc = g.mix((0.34, 0.2, 0.1), (0.22, 0.12, 0.06), g.ramp(grain, 0.35, 0.7))
    oakc = g.mix(oakc, (0.46, 0.38, 0.3), g.math("MULTIPLY", g.ramp(tone, 0.5, 0.8), 0.4))
    oakc = g.mix(oakc, (0.035, 0.02, 0.01), g.math("MULTIPLY", seam, 0.85))
    oakc = g.mix(oakc, (0.03, 0.02, 0.012), g.math("MULTIPLY", g.ramp(crev, 0.35, 0.7), 0.55))
    # Iron: black cast and forged plate with orange rust bloom (Metal046B, Rust009; CC0), bare steel where worn.
    rust = g.ramp(g.noise(18, detail=5, w=3.0), 0.55, 0.7)
    ir = g.scale_color(g.img("Metal046B", "Color", data=False), (0.55, 0.55, 0.58))
    ir = g.mix(ir, (0.03, 0.03, 0.034), g.ramp(g.noise(40, detail=6), 0.45, 0.65))
    ir = g.mix(ir, (0.25, 0.24, 0.23), g.math("MULTIPLY", wear, 0.5))
    ir = g.mix(ir, g.img("Rust009", "Color", data=False), g.math("MULTIPLY", rust, 0.8))
    # Brass: a dull yellow-brown, dark in the crevices.
    brs = g.mix((0.52, 0.37, 0.11), (0.09, 0.06, 0.02), g.math("MULTIPLY", g.ramp(crev, 0.3, 0.7), 0.7))
    base = cop
    base = g.mix(base, brk, brick_m)
    base = g.mix(base, oakc, oak_m)
    base = g.mix(base, ir, iron_m)
    base = g.mix(base, brs, brass_m)
    rough = g.mix(cop_rough, 0.92, brick_m, kind="FLOAT")
    rough = g.mix(rough, g.math("ADD", 0.7, g.math("MULTIPLY", grain, 0.2)), oak_m, kind="FLOAT")
    rough = g.mix(rough, g.math("ADD", 0.5, g.math("MULTIPLY", rust, 0.35)), iron_m, kind="FLOAT")
    rough = g.mix(rough, 0.38, brass_m, kind="FLOAT")
    metal = g.mix(cop_metal, 0.0, g.math("ADD", brick_m, oak_m), kind="FLOAT")
    metal = g.mix(metal, g.math("MULTIPLY", g.math("SUBTRACT", 1.0, rust), 0.85), iron_m, kind="FLOAT")
    metal = g.mix(metal, 0.9, brass_m, kind="FLOAT")
    height = g.mix(cop_h, g.math("MULTIPLY", mortar, -0.5), brick_m, kind="FLOAT")
    height = g.mix(height, g.math("SUBTRACT", g.math("MULTIPLY", grain, 0.3), g.math("MULTIPLY", seam, 0.6)), oak_m, kind="FLOAT")
    return {"base": base, "rough": rough, "metal": metal, "height": height, "bump_strength": 0.8, "bump_distance": 0.003,
            "ao": g.math("ADD", 0.35, g.math("MULTIPLY", ao, 0.65))}


g = texbake.Graph("MoonshineStill_set", sets, tile=0.25)
files = texbake.bake(obj, g, kit(g), px, raw)
obj.data.materials.clear()
obj.data.materials.append(texbake.preview_material("MoonshineStill", files))
bpy.ops.object.select_all(action="DESELECT")
obj.select_set(True)
bpy.ops.export_scene.gltf(filepath=os.path.join(raw, "model.glb"), use_selection=True, export_format="GLB")

obj = texbake.fresh_scene_from(os.path.join(raw, "model.glb"))
texbake.review_scene(Vector((0, 0, 0.5)), 2.1)
texbake.render(os.path.join(raw, "review.png"))
print("LF_ASSET_MODEL ok")
