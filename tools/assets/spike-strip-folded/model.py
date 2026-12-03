# The folded spike strip in its carry bag, modelled and textured in Blender: no generation credits (spec "source": "blender").
# Run by the generate stage:  blender --background --factory-startup --python model.py -- <job.json>
# job.json = { spec, raw, src, px, variants }. Writes <raw>/model.glb, <raw>/tex_*.png and <raw>/review.png.
#
# Why a bag (#6264): the first folded item was the deployed link's seven plates stacked, a bare brick of black
# hinged plates. An officer of 1989 carries a stinger accordion-folded in a long olive-drab canvas bag with two
# webbing handles; the first fold of plates, with its steel spikes, shows from the open end so the item still
# reads as the same stinger as the deployed strip (SpikeStrip.xob, #6263).
#
# Axes (Blender; Enfusion x = X, y = Z up, z = Y): the bag lies flat, long on Y, its open mouth and the plates at +Y.
# Vertex colour "part" tells the bake which material a piece is: 0 olive canvas, 0.2 dark canvas (base, end cap,
# pocket), 0.35 webbing, 0.5 zinc hardware, 0.75 black rubber plates, 1 spike steel.
import bpy, bmesh, json, math, os, sys
from mathutils import Vector

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "pipeline", "blender"))
import texbake

job = json.load(open(sys.argv[sys.argv.index("--") + 1]))
spec, raw, px = job["spec"], job["raw"], job["px"]
os.makedirs(raw, exist_ok=True)

CANVAS, DARK, WEB, ZINC, RUBBER, STEEL = 0.0, 0.2, 0.35, 0.5, 0.75, 1.0
BAG_X, BAG_Y0, BAG_Y1, BAG_Z = 0.095, -0.27, 0.17, 0.17     # half width, y range, height of the canvas body
PLATE_X, PLATE_Y0, PLATE_Y1 = 0.066, 0.10, 0.30             # the folded plates: half width and y range
PLATE_T, PLATE_PITCH, PLATE_Z0, PLATE_N = 0.016, 0.034, 0.022, 4
SPIKE_R, SPIKE_H, SPIKE_SEG = 0.0042, 0.020, 8

parts = []   # (bmesh, part id)


def piece(pid):
    bm = bmesh.new()
    parts.append((bm, pid))
    return bm


def block(bm, x0, x1, y0, y1, z0, z1, bevel=0.0012, seg=2):
    t = bmesh.ops.create_cube(bm, size=1.0)
    for v in t["verts"]:
        v.co = Vector((x0 if v.co.x < 0 else x1, y0 if v.co.y < 0 else y1, z0 if v.co.z < 0 else z1))
    keep = set(t["verts"])
    bm.edges.ensure_lookup_table()
    edges = [e for e in bm.edges if e.verts[0] in keep and e.verts[1] in keep]
    if bevel > 0:
        bmesh.ops.bevel(bm, geom=edges, offset=bevel, segments=seg, profile=0.6, affect="EDGES", clamp_overlap=True)


def cone_z(bm, cx, cy, z0, r, h, seg):
    top = bm.verts.new((cx, cy, z0 + h))
    ring = [bm.verts.new((cx + r * math.cos(2 * math.pi * s / seg), cy + r * math.sin(2 * math.pi * s / seg), z0)) for s in range(seg)]
    for s in range(seg):
        bm.faces.new((ring[s], ring[(s + 1) % seg], top))
    bm.faces.new(list(reversed(ring)))


def tube_x(bm, cy, cz, r, x0, x1, seg=12):
    a = [bm.verts.new((x0, cy + r * math.cos(2 * math.pi * s / seg), cz + r * math.sin(2 * math.pi * s / seg))) for s in range(seg)]
    b = [bm.verts.new((x1, cy + r * math.cos(2 * math.pi * s / seg), cz + r * math.sin(2 * math.pi * s / seg))) for s in range(seg)]
    for s in range(seg):
        s1 = (s + 1) % seg
        bm.faces.new((a[s], a[s1], b[s1], b[s]))
    bm.faces.new(list(reversed(a)))
    bm.faces.new(b)


def arch(bm, cy, x0, x1, span, rise, z0, thick, n=10):
    """A flat webbing loop standing on the bag top: an arch over y in [cy - span, cy + span], rising `rise`."""
    outer, inner = [], []
    for i in range(n + 1):
        a = math.pi * i / n
        y, z = cy + span * math.cos(a), z0 + rise * math.sin(a)
        ny, nz = rise * math.cos(a), span * math.sin(a)          # outward normal of the ellipse
        ln = math.hypot(ny, nz) or 1.0
        ny, nz = ny / ln, nz / ln
        outer.append((y, z))
        inner.append((y - ny * thick, z - nz * thick))
    ring = {}
    for name, pts in (("o", outer), ("i", inner)):
        for x in (x0, x1):
            ring[(name, x)] = [bm.verts.new((x, y, z)) for y, z in pts]
    for i in range(n):
        for name in ("o", "i"):
            a0, a1 = ring[(name, x0)], ring[(name, x1)]
            bm.faces.new((a0[i], a0[i + 1], a1[i + 1], a1[i]))
        for x in (x0, x1):
            o, p = ring[("o", x)], ring[("i", x)]
            bm.faces.new((o[i], p[i], p[i + 1], o[i + 1]))
    for i in (0, n):
        bm.faces.new((ring[("o", x0)][i], ring[("o", x1)][i], ring[("i", x1)][i], ring[("i", x0)][i]))


# ---------------------------------------------------------------- the canvas bag
body = piece(CANVAS)
block(body, -BAG_X, BAG_X, BAG_Y0, BAG_Y1, 0.012, BAG_Z, bevel=0.022, seg=3)
base = piece(DARK)       # the reinforced base and the stitched end cap
block(base, -BAG_X - 0.002, BAG_X + 0.002, BAG_Y0 - 0.002, BAG_Y1 + 0.002, 0.0, 0.026, bevel=0.012, seg=2)
block(base, -BAG_X + 0.004, BAG_X - 0.004, BAG_Y0 - 0.014, BAG_Y0 + 0.012, 0.014, BAG_Z - 0.006, bevel=0.012, seg=2)
block(base, BAG_X - 0.001, BAG_X + 0.006, -0.20, -0.09, 0.05, 0.125, bevel=0.003, seg=2)       # a pocket on the right side
block(base, -BAG_X - 0.006, -BAG_X + 0.001, -0.20, -0.09, 0.05, 0.125, bevel=0.003, seg=2)     # and on the left

# the open mouth: a dark canvas collar round the plates
for (x0, x1, z0, z1) in ((-PLATE_X - 0.016, PLATE_X + 0.016, 0.004, 0.016),
                         (-PLATE_X - 0.016, PLATE_X + 0.016, PLATE_Z0 + PLATE_PITCH * (PLATE_N - 1) + PLATE_T + 0.004, BAG_Z - 0.012)):
    block(base, x0, x1, BAG_Y1 - 0.004, BAG_Y1 + 0.016, z0, z1, bevel=0.004, seg=2)

# ---------------------------------------------------------------- webbing: two handle bands and a buckle strap
web = piece(WEB)
for cy in (-0.165, -0.015):
    block(web, -BAG_X - 0.0035, BAG_X + 0.0035, cy - 0.015, cy + 0.015, -0.0005, BAG_Z + 0.0035, bevel=0.0025, seg=2)   # band round the bag
    arch(web, cy, -0.016, 0.016, 0.052, 0.050, BAG_Z + 0.004, 0.0065)                                                  # the carry handle
block(web, -BAG_X - 0.003, BAG_X + 0.003, 0.108, 0.128, -0.0005, BAG_Z + 0.003, bevel=0.002, seg=2)                       # buckle strap near the mouth

hard = piece(ZINC)
block(hard, -0.014, 0.014, 0.1085, 0.1275, BAG_Z + 0.002, BAG_Z + 0.009, bevel=0.0012, seg=1)                             # buckle
block(hard, -0.0095, 0.0095, 0.1125, 0.1235, BAG_Z + 0.0085, BAG_Z + 0.012, bevel=0.0008, seg=1)                          # its tongue
for sx in (-1, 1):                                                                                                         # the pocket snaps
    r = piece(ZINC)
    c = sx * (BAG_X + 0.0065)
    block(r, min(c, c + sx * 0.0035), max(c, c + sx * 0.0035), -0.1585, -0.1415, 0.0825, 0.0925, bevel=0.0012, seg=1)
for cy in (-0.165, -0.015):                                                                                                # handle rivets
    for sx in (-1, 1):
        block(hard, sx * 0.016 - 0.004, sx * 0.016 + 0.004, cy - 0.054, cy - 0.046, BAG_Z + 0.0035, BAG_Z + 0.0075, bevel=0.0008, seg=1)
        block(hard, sx * 0.016 - 0.004, sx * 0.016 + 0.004, cy + 0.046, cy + 0.054, BAG_Z + 0.0035, BAG_Z + 0.0075, bevel=0.0008, seg=1)

# ---------------------------------------------------------------- the folded plates showing at the mouth
rubber = piece(RUBBER)
spikes = piece(STEEL)
tubes = piece(ZINC)
for k in range(PLATE_N):
    z0 = PLATE_Z0 + PLATE_PITCH * k
    block(rubber, -PLATE_X, PLATE_X, PLATE_Y0, PLATE_Y1, z0, z0 + PLATE_T, bevel=0.003, seg=2)
    for sx in (-1, 1):   # the raised lip on each long edge
        a, b = sx * (PLATE_X - 0.008), sx * PLATE_X
        block(rubber, min(a, b), max(a, b), PLATE_Y0 + 0.004, PLATE_Y1 - 0.004, z0, z0 + PLATE_T + 0.004, bevel=0.0016, seg=1)
    for x in (-0.026, 0.026):
        for y in (0.20, 0.25):   # two short rows; the first row stays inside the bag
            cone_z(spikes, x, y, z0 + PLATE_T, SPIKE_R, SPIKE_H, SPIKE_SEG)
    tube_x(tubes, PLATE_Y1 - 0.0085, z0 + 0.0085, 0.0085, -PLATE_X + 0.002, PLATE_X - 0.002, seg=10)   # the hinge knuckle at the end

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
mid = (lo + hi) / 2
verts = [tuple(Vector(v) - mid) for v in verts]
print("LF extent", [round(float(hi[k] - lo[k]), 4) for k in range(3)])

me = bpy.data.meshes.new("SpikeStripFolded")
me.from_pydata(verts, [], faces)
me.update()
attr = me.color_attributes.new("part", "FLOAT_COLOR", "POINT")
for i, c in enumerate(cols):
    attr.data[i].color = (c, c, c, 1.0)
obj = bpy.data.objects.new("SpikeStripFolded", me)
bpy.context.scene.collection.objects.link(obj)
for p in me.polygons:
    p.use_smooth = True
bpy.context.view_layer.objects.active = obj
obj.select_set(True)
bpy.ops.object.mode_set(mode="EDIT")
bpy.ops.mesh.select_all(action="SELECT")
bpy.ops.uv.smart_project(angle_limit=math.radians(55), island_margin=0.012, area_weight=0.0, scale_to_bounds=False)
bpy.ops.uv.pack_islands(rotate=True, margin=0.008)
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

    def is_part(v):
        d = g.math("ABSOLUTE", g.math("SUBTRACT", pid, v))
        return g.ramp(g.math("SUBTRACT", 0.07, d), 0.0, 0.035)

    m_dark, m_web, m_zinc, m_rub, m_steel = is_part(DARK), is_part(WEB), is_part(ZINC), is_part(RUBBER), is_part(STEEL)
    m_metal = g.math("MAXIMUM", m_zinc, m_steel)
    grain = g.noise(240, detail=5)
    scuff = g.noise(12, detail=6, w=2.0)
    pits = g.noise(120, detail=5, w=1.0)
    chk = g.node("ShaderNodeTexChecker")
    chk.inputs["Scale"].default_value = 340
    g.link(g.raw, chk.inputs["Vector"])
    weave = chk.outputs["Fac"]
    wear = g.pointiness(0.5, 0.64)
    ao = g.ao(0.008)
    crev = g.math("SUBTRACT", 1.0, ao)
    # Olive-drab canvas, a little lighter where it is scuffed and worn at the folds; the weave is a faint checker.
    canvas = g.mix((0.050, 0.062, 0.030), (0.085, 0.098, 0.052), g.ramp(scuff, 0.45, 0.8))
    canvas = g.mix(canvas, (0.040, 0.050, 0.024), g.math("MULTIPLY", weave, 0.35))
    canvas = g.mix(canvas, (0.11, 0.115, 0.075), g.math("MULTIPLY", wear, 0.45))
    dark = g.mix((0.024, 0.029, 0.016), (0.038, 0.044, 0.024), g.ramp(scuff, 0.5, 0.8))
    dark = g.mix(dark, (0.020, 0.024, 0.013), g.math("MULTIPLY", weave, 0.3))
    web = g.mix((0.16, 0.135, 0.085), (0.22, 0.19, 0.12), g.ramp(scuff, 0.5, 0.85))
    web = g.mix(web, (0.13, 0.11, 0.07), g.math("MULTIPLY", weave, 0.4))
    zinc = g.mix((0.17, 0.175, 0.19), (0.10, 0.10, 0.11), g.ramp(pits, 0.45, 0.7))
    zinc = g.mix(zinc, (0.26, 0.265, 0.28), g.math("MULTIPLY", wear, 0.5))
    rubber = g.mix((0.010, 0.010, 0.011), (0.034, 0.034, 0.036), g.ramp(scuff, 0.52, 0.8))
    rubber = g.mix(rubber, (0.055, 0.055, 0.058), g.math("MULTIPLY", wear, 0.55))
    steel = g.mix((0.24, 0.245, 0.26), (0.14, 0.14, 0.15), g.ramp(pits, 0.4, 0.7))
    steel = g.mix(steel, (0.34, 0.345, 0.36), g.math("MULTIPLY", wear, 0.6))
    base = canvas
    base = g.mix(base, dark, m_dark)
    base = g.mix(base, web, m_web)
    base = g.mix(base, zinc, m_zinc)
    base = g.mix(base, rubber, m_rub)
    base = g.mix(base, steel, m_steel)
    base = g.mix(base, (0.004, 0.004, 0.0045), g.math("MULTIPLY", g.ramp(crev, 0.3, 0.7), 0.55), kind="RGBA")
    fabric_rough = g.math("ADD", 0.9, g.math("MULTIPLY", grain, 0.08))
    rubber_rough = g.math("ADD", 0.82, g.math("MULTIPLY", grain, 0.14))
    metal_rough = g.math("ADD", 0.52, g.math("MULTIPLY", pits, 0.2), clamp=True)
    rough = g.mix(fabric_rough, rubber_rough, m_rub, kind="FLOAT")
    rough = g.mix(rough, metal_rough, m_metal, kind="FLOAT")
    metal = g.math("MULTIPLY", m_metal, 0.78)
    height = g.math("ADD", g.math("MULTIPLY", g.math("ADD", grain, weave), 0.25), g.math("MULTIPLY", scuff, 0.12))
    return {"base": base, "rough": rough, "metal": metal, "height": height, "bump_strength": 0.6, "bump_distance": 0.0009,
            "ao": g.math("ADD", 0.4, g.math("MULTIPLY", ao, 0.6))}


g = texbake.Graph("SpikeStripFolded", sets, tile=0.2)
files = texbake.bake(obj, g, kit(g), px, raw)
obj.data.materials.clear()
obj.data.materials.append(texbake.preview_material("SpikeStripFolded", files))
bpy.ops.object.select_all(action="DESELECT")
obj.select_set(True)
bpy.ops.export_scene.gltf(filepath=os.path.join(raw, "model.glb"), use_selection=True, export_format="GLB")

obj = texbake.fresh_scene_from(os.path.join(raw, "model.glb"))
texbake.review_scene(Vector((0, 0, 0)), 0.9)
texbake.render(os.path.join(raw, "review.png"))
print("LF_ASSET_MODEL ok")
