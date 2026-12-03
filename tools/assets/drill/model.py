# The fence drill, modelled and textured in Blender: no generation credits (spec "source": "blender").
# Run by the generate stage:  blender --background --factory-startup --python model.py -- <job.json>
# job.json = { spec, raw, src, px, variants }. Writes <raw>/model.glb, <raw>/tex_*.png,
# <raw>/review.png and <raw>/layout.json (the chuck's pivot, face box and the bit socket in Enfusion
# model space after the clean stage's centring: spec.anim copies them).
#
# Why not Meshy: its drill (2026-11-13) was a hammer drill on a clamp frame with a power cable that
# ended in the air; dropped on the ground it read as a lump. This one is the heavy pistol-grip drill
# of the concept, built so each part reads: an olive enamel motor housing with vent slots and a
# yellow rating plate (no text), a black rubber pistol grip with a trigger, a steel gearbox neck with
# a side-handle clamp and a rubber loop handle, a chuck and a long ribbed masonry bit, and a short
# cable that ends in a plug.
#
# Axes (Blender; Enfusion x = X, y = Z up, z = Y): the drill is long on Y, the bit points to +Y, the
# grip hangs down -Z, the side handle sits on the -X side. The chuck and the bit are their own meshes
# (the `chuck` bone spins them about the bit's axis); nothing else of the drill comes within the
# chuck's face box (the script counts: foreign_faces_in_box must be 0).
# Vertex colour "part" names the material of each piece: 0 olive enamel, 0.25 black rubber,
# 0.5 dark steel, 0.75 bright steel (chuck, bit), 1 yellow plate.
import bpy, bmesh, json, math, os, sys
from mathutils import Vector

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "pipeline", "blender"))
import texbake

job = json.load(open(sys.argv[sys.argv.index("--") + 1]))
spec, raw, px = job["spec"], job["raw"], job["px"]
os.makedirs(raw, exist_ok=True)

OLIVE, RUBBER, STEEL, BIT, PLATE = 0.0, 0.25, 0.5, 0.75, 1.0
AX_Z = 0.0925            # the bit's axis height
HX = 0.042               # housing half width
CHUCK_Y0 = 0.140         # the chuck starts here; the nose collar ends 3 mm short of it
TIP_Y = 0.455            # bit tip

parts = []   # (bmesh, part id, name)


def piece(pid, name):
    bm = bmesh.new()
    parts.append((bm, pid, name))
    return bm


def bevel_all(bm, offset, seg=2):
    bmesh.ops.bevel(bm, geom=list(bm.edges), offset=offset, segments=seg, profile=0.6, affect="EDGES", clamp_overlap=True)


def block(bm, x0, x1, y0, y1, z0, z1, bevel=0.0015, seg=2):
    t = bmesh.ops.create_cube(bm, size=1.0)
    for v in t["verts"]:
        v.co = Vector((x0 if v.co.x < 0 else x1, y0 if v.co.y < 0 else y1, z0 if v.co.z < 0 else z1))
    keep = set(t["verts"])
    bm.edges.ensure_lookup_table()
    edges = [e for e in bm.edges if e.verts[0] in keep and e.verts[1] in keep]
    if bevel > 0:
        bmesh.ops.bevel(bm, geom=edges, offset=bevel, segments=seg, profile=0.6, affect="EDGES", clamp_overlap=True)


def lathe_y(bm, x, z, profile, seg=16):
    """A turned part along Y: profile = [(y, radius)], a radius of 0 at an end closes it."""
    rings = []
    for y, r in profile:
        if r <= 0:
            rings.append(None)
        else:
            rings.append([bm.verts.new((x + r * math.cos(2 * math.pi * s / seg), y, z + r * math.sin(2 * math.pi * s / seg))) for s in range(seg)])
    for a in range(len(profile) - 1):
        ra, rb = rings[a], rings[a + 1]
        if ra is None or rb is None:
            continue
        for s in range(seg):
            bm.faces.new((ra[s], rb[s], rb[(s + 1) % seg], ra[(s + 1) % seg]))
    live = [r for r in rings if r is not None]
    bm.faces.new(list(reversed(live[0])))
    bm.faces.new(live[-1])


def lathe_z(bm, x, y, profile, seg=14):
    """A turned part along Z: profile = [(z, radius)]."""
    rings = []
    for z, r in profile:
        if r <= 0:
            rings.append(None)
        else:
            rings.append([bm.verts.new((x + r * math.cos(2 * math.pi * s / seg), y + r * math.sin(2 * math.pi * s / seg), z)) for s in range(seg)])
    for a in range(len(profile) - 1):
        ra, rb = rings[a], rings[a + 1]
        if ra is None or rb is None:
            continue
        for s in range(seg):
            bm.faces.new((ra[s], ra[(s + 1) % seg], rb[(s + 1) % seg], rb[s]))
    live = [r for r in rings if r is not None]
    bm.faces.new(list(reversed(live[0])))
    bm.faces.new(live[-1])


def lathe_x(bm, y, z, profile, seg=12):
    """A turned part along X: profile = [(x, radius)]."""
    rings = []
    for x, r in profile:
        rings.append([bm.verts.new((x, y + r * math.cos(2 * math.pi * s / seg), z + r * math.sin(2 * math.pi * s / seg))) for s in range(seg)])
    for a in range(len(profile) - 1):
        for s in range(seg):
            bm.faces.new((rings[a][s], rings[a + 1][s], rings[a + 1][(s + 1) % seg], rings[a][(s + 1) % seg]))
    bm.faces.new(list(reversed(rings[0])))
    bm.faces.new(rings[-1])


def sweep(bm, path, r, seg=8):
    """An open round tube along a 3D path, capped at both ends."""
    rings = []
    up = Vector((1, 0, 0))
    for i, p in enumerate(path):
        t = (path[min(i + 1, len(path) - 1)] - path[max(i - 1, 0)]).normalized()
        side = t.cross(up).normalized()
        up2 = side.cross(t).normalized()
        rings.append([bm.verts.new(p + r * (math.cos(2 * math.pi * s / seg) * side + math.sin(2 * math.pi * s / seg) * up2)) for s in range(seg)])
    for i in range(len(path) - 1):
        for s in range(seg):
            bm.faces.new((rings[i][s], rings[i + 1][s], rings[i + 1][(s + 1) % seg], rings[i][(s + 1) % seg]))
    bm.faces.new(list(reversed(rings[0])))
    bm.faces.new(rings[-1])


def hull(bm, pts, bevel=0.002):
    """A convex solid on eight points (a block with a raked face), edges rounded."""
    vs = [bm.verts.new(p) for p in pts]
    bmesh.ops.convex_hull(bm, input=vs)
    bm.edges.ensure_lookup_table()
    if bevel > 0:
        bevel_all(bm, bevel)


# ---------------------------------------------------------------- the motor housing (olive enamel)
housing = piece(OLIVE, "housing")
block(housing, -HX, HX, -0.150, 0.052, 0.050, 0.135, bevel=0.012, seg=3)
# the gearbox shoulder, olive too, stepping down to the steel neck
lathe_y(housing, 0.0, AX_Z, [(0.050, 0.0), (0.050, 0.034), (0.070, 0.033), (0.088, 0.027), (0.092, 0.0)], seg=18)

rear = piece(RUBBER, "rear")       # the rubber end cap and the seam band round the housing
block(rear, -0.036, 0.036, -0.168, -0.148, 0.058, 0.127, bevel=0.006, seg=2)
block(rear, -HX - 0.0012, HX + 0.0012, -0.088, -0.076, 0.0485, 0.1365, bevel=0.003, seg=2)
for sx in (-1, 1):                 # vent slots on both flanks
    for i in range(5):
        y0 = -0.130 + i * 0.0105
        x0 = sx * HX
        block(rear, min(x0, x0 + sx * 0.0012), max(x0, x0 + sx * 0.0012), y0, y0 + 0.0062, 0.075, 0.108, bevel=0.0004, seg=1)

plate = piece(PLATE, "plate")      # the rating plate on top, no text
block(plate, -0.022, 0.022, -0.052, -0.004, 0.1345, 0.1368, bevel=0.0006, seg=1)

# ---------------------------------------------------------------- the pistol grip (black rubber)
grip = piece(RUBBER, "grip")
hull(grip, [(-0.027, -0.118, 0.056), (0.027, -0.118, 0.056), (-0.027, -0.066, 0.056), (0.027, -0.066, 0.056),
            (-0.026, -0.146, -0.088), (0.026, -0.146, -0.088), (-0.026, -0.094, -0.088), (0.026, -0.094, -0.088)], bevel=0.0045)
trig = piece(STEEL, "trigger")
hull(trig, [(-0.0085, -0.071, 0.042), (0.0085, -0.071, 0.042), (-0.0085, -0.060, 0.044), (0.0085, -0.060, 0.044),
            (-0.0085, -0.076, 0.012), (0.0085, -0.076, 0.012), (-0.0085, -0.067, 0.008), (0.0085, -0.067, 0.008)], bevel=0.0013)
heel = piece(STEEL, "heel")        # steel butt plate on the grip's foot
hull(heel, [(-0.028, -0.147, -0.082), (0.028, -0.147, -0.082), (-0.028, -0.093, -0.082), (0.028, -0.093, -0.082),
            (-0.028, -0.150, -0.100), (0.028, -0.150, -0.100), (-0.028, -0.096, -0.100), (0.028, -0.096, -0.100)], bevel=0.003)

# ---------------------------------------------------------------- the power cable, ending in a plug
cable = piece(RUBBER, "cable")
path = [Vector((0.0, -0.148, -0.091)), Vector((0.0, -0.164, -0.092)), Vector((0.0, -0.182, -0.098)), Vector((0.0, -0.200, -0.104)),
        Vector((0.0, -0.216, -0.104)), Vector((0.0, -0.228, -0.100))]
sweep(cable, path, 0.0048, seg=8)
pplug = piece(STEEL, "plug")
block(pplug, -0.014, 0.014, -0.258, -0.226, -0.113, -0.087, bevel=0.003, seg=2)
pins = piece(BIT, "pins")
for dx in (-0.006, 0.006):
    block(pins, dx - 0.0014, dx + 0.0014, -0.276, -0.258, -0.103, -0.099, bevel=0.0003, seg=1)

# ---------------------------------------------------------------- gearbox neck and side handle
neck = piece(STEEL, "neck")
lathe_y(neck, 0.0, AX_Z, [(0.088, 0.0), (0.088, 0.027), (0.118, 0.025), (0.118, 0.030), (0.137, 0.030), (0.137, 0.0)], seg=18)
clamp = piece(STEEL, "clamp")      # the clamp ring that carries the side handle, bolted on the neck
lathe_y(clamp, 0.0, AX_Z, [(0.094, 0.0), (0.094, 0.0305), (0.112, 0.0305), (0.112, 0.0)], seg=18)
block(clamp, -0.050, -0.026, 0.094, 0.112, AX_Z - 0.0155, AX_Z + 0.0155, bevel=0.003, seg=2)
lathe_x(clamp, 0.103, AX_Z, [(-0.0705, 0.0085), (-0.050, 0.0085)], seg=10)
loop = piece(RUBBER, "loop")       # the loop handle: a vertical rubber grip with caps
lathe_z(loop, -0.0705, 0.103, [(AX_Z + 0.014, 0.0), (AX_Z + 0.014, 0.012), (AX_Z + 0.008, 0.0168), (0.04, 0.0160), (-0.02, 0.0160), (-0.034, 0.0140), (-0.040, 0.0), ], seg=14)
for_end = piece(STEEL, "handle_end")
lathe_z(for_end, -0.0705, 0.103, [(-0.040, 0.0), (-0.040, 0.0115), (-0.047, 0.0115), (-0.047, 0.0)], seg=14)

# ---------------------------------------------------------------- the chuck and the bit (their own meshes: the `chuck` bone)
chuck = piece(BIT, "chuck")
lathe_y(chuck, 0.0, AX_Z, [(CHUCK_Y0, 0.0), (CHUCK_Y0, 0.019), (CHUCK_Y0 + 0.004, 0.0235), (0.178, 0.0235), (0.186, 0.0195), (0.196, 0.0165), (0.206, 0.0145), (0.206, 0.0)], seg=16)
bitp = piece(BIT, "bit")
prof = [(0.206, 0.0)]
y = 0.206
r_hi, r_lo = 0.0072, 0.0050
k = 0
while y < TIP_Y - 0.03:
    prof.append((y, r_hi if k % 2 == 0 else r_lo))
    y += 0.0095
    k += 1
prof += [(TIP_Y - 0.026, 0.0062), (TIP_Y - 0.010, 0.0040), (TIP_Y, 0.0)]
lathe_y(bitp, 0.0, AX_Z, prof, seg=10)
# a collar of black rubber at the chuck, so the line between the spinning part and the body reads
# (kept out of the chuck's face box: it sits on the housing's nose, at the shoulder)
# ---------------------------------------------------------------- join, centre, UV
verts, faces, cols, owner = [], [], [], []
for bm, pid, name in parts:
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    idx = {}
    for v in bm.verts:
        idx[v] = len(verts)
        verts.append(tuple(v.co))
        cols.append(pid)
    for f in bm.faces:
        faces.append([idx[v] for v in f.verts])
        owner.append(name)
lo = Vector([min(v[k] for v in verts) for k in range(3)])
hi = Vector([max(v[k] for v in verts) for k in range(3)])
mid = (lo + hi) / 2
verts = [tuple(Vector(v) - mid) for v in verts]
ext = [round(float(hi[k] - lo[k]), 4) for k in range(3)]
print("LF extent (width, length, height)", ext)


def enf(v):   # Blender model-space point -> Enfusion
    return [round(float(v[0]), 5), round(float(v[2]), 5), round(float(v[1]), 5)]


def centre_of(tri):
    return sum((Vector(verts[i]) for i in tri), Vector()) / len(tri)


cs = [centre_of(t) for t, who in zip(faces, owner) if who in ("chuck", "bit")]
blo = Vector([min(c[k] for c in cs) - 0.0003 for k in range(3)])
bhi = Vector([max(c[k] for c in cs) + 0.0003 for k in range(3)])
foreign = {}
for t, who in zip(faces, owner):
    if who not in ("chuck", "bit"):
        c = centre_of(t)
        if all(blo[k] <= c[k] <= bhi[k] for k in range(3)):
            foreign[who] = foreign.get(who, 0) + 1
pivot = Vector((0.0, CHUCK_Y0 + 0.03, AX_Z)) - mid   # on the bit axis, inside the chuck
tip = Vector((0.0, TIP_Y - 0.004, AX_Z)) - mid
layout = {"extent": ext, "centre_shift": enf(-mid),
          "bones": {"chuck": {"pivot": enf(pivot), "box": enf(blo) + enf(bhi), "foreign_faces_in_box": foreign}},
          "sockets": {"fx_bit": enf(tip)}}
json.dump(layout, open(os.path.join(raw, "layout.json"), "w"), indent=1)
print("LF layout", json.dumps(layout))

me = bpy.data.meshes.new("Drill")
me.from_pydata(verts, [], faces)
me.update()
attr = me.color_attributes.new("part", "FLOAT_COLOR", "POINT")
for i, c in enumerate(cols):
    attr.data[i].color = (c, c, c, 1.0)
obj = bpy.data.objects.new("Drill", me)
bpy.context.scene.collection.objects.link(obj)
for p in me.polygons:
    p.use_smooth = len(p.vertices) <= 4
bpy.context.view_layer.objects.active = obj
obj.select_set(True)
bpy.ops.object.mode_set(mode="EDIT")
bpy.ops.mesh.select_all(action="SELECT")
bpy.ops.uv.smart_project(angle_limit=math.radians(55), island_margin=0.012, area_weight=0.0, scale_to_bounds=False)
bpy.ops.uv.pack_islands(rotate=True, margin=0.01)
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

    def band(c):
        return g.math("MULTIPLY", g.ramp(pid, c - 0.04, c - 0.02), g.math("SUBTRACT", 1.0, g.ramp(pid, c + 0.02, c + 0.04)))

    rubber_m, steel_m, bit_m, plate_m = band(0.25), band(0.5), band(0.75), g.ramp(pid, 0.96, 0.98)
    metal_m = g.math("MAXIMUM", steel_m, bit_m)
    wear = g.pointiness(0.5, 0.64)
    ao = g.ao(0.005)
    crev = g.math("SUBTRACT", 1.0, ao)
    grain = g.noise(300, detail=4)
    blotch = g.noise(40, detail=5, w=1.0)
    scratch = g.img("Metal038", "Color", data=False)
    # Olive enamel, scuffed down to grey metal on the edges and dirty in the crevices.
    olive = g.mix((0.045, 0.060, 0.028), (0.07, 0.088, 0.04), g.ramp(blotch, 0.35, 0.7))
    olive = g.mix(olive, (0.17, 0.17, 0.15), g.math("MULTIPLY", wear, 0.75))
    olive = g.mix(olive, (0.012, 0.014, 0.008), g.math("MULTIPLY", g.ramp(crev, 0.3, 0.7), 0.75))
    # Black rubber: dark, matte, a little grain.
    rubber = g.mix((0.016, 0.016, 0.018), (0.04, 0.04, 0.043), g.math("MULTIPLY", g.ramp(grain, 0.4, 0.8), 0.6))
    rubber = g.mix(rubber, (0.07, 0.07, 0.075), g.math("MULTIPLY", wear, 0.4))
    # Dark blued steel, scratched by Metal038 (CC0).
    steel = g.mix((0.03, 0.032, 0.036), (0.07, 0.073, 0.078), g.ramp(scratch, 0.2, 0.5))
    steel = g.mix(steel, (0.14, 0.145, 0.15), g.math("MULTIPLY", wear, 0.6))
    steel = g.mix(steel, (0.012, 0.012, 0.014), g.math("MULTIPLY", g.ramp(crev, 0.3, 0.7), 0.8))
    # The bit and chuck: brighter worn steel.
    bit = g.mix((0.10, 0.104, 0.11), (0.18, 0.185, 0.195), g.ramp(scratch, 0.2, 0.55))
    bit = g.mix(bit, (0.30, 0.30, 0.31), g.math("MULTIPLY", wear, 0.55))
    bit = g.mix(bit, (0.02, 0.02, 0.022), g.math("MULTIPLY", g.ramp(crev, 0.3, 0.7), 0.7))
    base = olive
    base = g.mix(base, rubber, rubber_m)
    base = g.mix(base, steel, steel_m)
    base = g.mix(base, bit, bit_m)
    base = g.mix(base, (0.44, 0.31, 0.05), plate_m)
    olive_rough = g.math("ADD", 0.42, g.math("MULTIPLY", g.ramp(blotch, 0.3, 0.8), 0.25))
    metal_rough = g.math("ADD", 0.5, g.math("ADD", g.math("MULTIPLY", g.img("Metal038", "Roughness"), 0.4), g.math("MULTIPLY", crev, 0.15)), clamp=True)
    rough = g.mix(olive_rough, 0.85, rubber_m, kind="FLOAT")
    rough = g.mix(rough, metal_rough, metal_m, kind="FLOAT")
    rough = g.mix(rough, 0.55, plate_m, kind="FLOAT")
    metal = g.math("ADD", g.math("MULTIPLY", metal_m, 0.9), g.math("MULTIPLY", g.math("MULTIPLY", wear, 0.5), g.math("SUBTRACT", 1.0, rubber_m)))
    height = g.math("ADD", g.math("MULTIPLY", g.img("Metal038", "Displacement"), 0.4), g.math("MULTIPLY", grain, 0.2))
    return {"base": base, "rough": rough, "metal": metal, "height": height, "bump_strength": 0.5, "bump_distance": 0.0005,
            "ao": g.math("ADD", 0.35, g.math("MULTIPLY", ao, 0.65))}


g = texbake.Graph("Drill_kit", sets, tile=0.2)
files = texbake.bake(obj, g, kit(g), px, raw)
obj.data.materials.clear()
obj.data.materials.append(texbake.preview_material("Drill", files))
bpy.ops.object.select_all(action="DESELECT")
obj.select_set(True)
bpy.ops.export_scene.gltf(filepath=os.path.join(raw, "model.glb"), use_selection=True, export_format="GLB")

obj = texbake.fresh_scene_from(os.path.join(raw, "model.glb"))
texbake.review_scene(Vector((0, 0, 0)), 1.5)
texbake.render(os.path.join(raw, "review.png"))
print("LF_ASSET_MODEL ok")
