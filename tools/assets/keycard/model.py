# The fence / armory keycard, modelled and textured in Blender: no generation credits (spec "source": "blender").
# Run by the generate stage:  blender --background --factory-startup --python model.py -- <job.json>
# job.json = { spec, raw, src, px, variants }. Writes <raw>/model.glb, <raw>/tex_*.png and <raw>/review.png.
#
# Why (#6267): the keycard used the blue ID-booklet mesh of the ID card, so a player who picked it up held a
# passport. An access card of 1989 is a credit-card-size PVC card: rounded corners, a punched slot for a lanyard
# clip, a coloured band, a foil patch, a printed bar block and a magnetic stripe on the back.
#
# Axes (Blender; Enfusion x = X, y = Z up, z = Y): the card lies flat, long on X, the face up, the slot at +Y.
# Vertex colour "part" tells the bake which material a piece is: 0 off-white PVC, 0.25 red band, 0.5 black
# (bars and magnetic stripe), 0.75 silver foil.
import bpy, bmesh, json, math, os, sys
from mathutils import Vector

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "pipeline", "blender"))
import texbake

job = json.load(open(sys.argv[sys.argv.index("--") + 1]))
spec, raw, px = job["spec"], job["raw"], job["px"]
os.makedirs(raw, exist_ok=True)

PVC, BAND, DARK, FOIL = 0.0, 0.25, 0.5, 0.75
HX, HY, T = 0.0428, 0.027, 0.0018        # half length, half width, thickness (an ISO card is 0.76 mm; thicker reads at arm's length)
R, ARC = 0.0032, 5                       # corner radius, segments per corner
INK = 0.00025                            # how far the printed pieces stand off the card
SLOT_Y, SLOT_HX, SLOT_HY = 0.0205, 0.0065, 0.0019   # the lanyard slot

parts = []   # (bmesh, part id)


def piece(pid):
    bm = bmesh.new()
    parts.append((bm, pid))
    return bm


def rrect(cx, cy, hx, hy, r, n):
    """A rounded rectangle outline, counter-clockwise from above, 4 * (n + 1) points."""
    pts = []
    for k, (sx, sy) in enumerate(((1, 1), (-1, 1), (-1, -1), (1, -1))):
        for s in range(n + 1):
            a = math.radians(90 * k + 90 * s / n)
            pts.append((cx + sx * (hx - r) + r * math.cos(a), cy + sy * (hy - r) + r * math.sin(a)))
    return pts


def block(bm, x0, x1, y0, y1, z0, z1):
    t = bmesh.ops.create_cube(bm, size=1.0)
    for v in t["verts"]:
        v.co = Vector((x0 if v.co.x < 0 else x1, y0 if v.co.y < 0 else y1, z0 if v.co.z < 0 else z1))


# ---------------------------------------------------------------- the card: outline, slot, two faces, two walls
body = piece(PVC)
outer = rrect(0, 0, HX, HY, R, ARC)
hole = rrect(0, SLOT_Y, SLOT_HX, SLOT_HY, SLOT_HY, ARC)
N = len(outer)
ot = [body.verts.new((x, y, T)) for x, y in outer]
ob = [body.verts.new((x, y, 0.0)) for x, y in outer]
ht = [body.verts.new((x, y, T)) for x, y in hole]
hb = [body.verts.new((x, y, 0.0)) for x, y in hole]
for i in range(N):
    j = (i + 1) % N
    body.faces.new((ot[i], ot[j], ht[j], ht[i]))      # face
    body.faces.new((ob[j], ob[i], hb[i], hb[j]))      # back
    body.faces.new((ob[i], ob[j], ot[j], ot[i]))      # outer wall
    body.faces.new((hb[j], hb[i], ht[i], ht[j]))      # wall of the slot

# ---------------------------------------------------------------- printed pieces on the face (+z) and the back (-z)
band = piece(BAND)
block(band, -HX, HX, 0.0045, 0.0155, T, T + INK)                        # the red band right across the face
foil = piece(FOIL)
block(foil, -0.0345, -0.0125, -0.0195, -0.0045, T, T + INK * 1.6)       # a silver foil patch
dark = piece(DARK)
for k in range(13):                                                      # a printed bar block, bars of two widths
    w = 0.0016 if k % 3 == 0 else 0.0009
    x = 0.0075 + k * 0.0024
    block(dark, x, x + w, -0.0205, -0.0065, T, T + INK)
block(dark, -HX, HX, 0.0020, 0.0125, -INK * 1.4, 0.0)                    # the magnetic stripe on the back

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

me = bpy.data.meshes.new("Keycard")
me.from_pydata(verts, [], faces)
me.update()
attr = me.color_attributes.new("part", "FLOAT_COLOR", "POINT")
for i, c in enumerate(cols):
    attr.data[i].color = (c, c, c, 1.0)
obj = bpy.data.objects.new("Keycard", me)
bpy.context.scene.collection.objects.link(obj)
for p in me.polygons:
    p.use_smooth = False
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

    m_band, m_dark, m_foil = is_part(BAND), is_part(DARK), is_part(FOIL)
    fine = g.noise(300, detail=4)
    scuff = g.noise(40, detail=6, w=2.0)
    wear = g.pointiness(0.5, 0.62)
    ao = g.ao(0.002)
    crev = g.math("SUBTRACT", 1.0, ao)
    # Off-white PVC, slightly dirtier where scuffed and a little brighter on worn edges.
    pvc = g.mix((0.62, 0.61, 0.57), (0.50, 0.49, 0.45), g.ramp(scuff, 0.45, 0.8))
    pvc = g.mix(pvc, (0.74, 0.73, 0.70), g.math("MULTIPLY", wear, 0.5))
    band = g.mix((0.46, 0.035, 0.03), (0.34, 0.025, 0.022), g.ramp(scuff, 0.5, 0.85))
    dark = g.mix((0.012, 0.012, 0.013), (0.03, 0.03, 0.032), g.ramp(scuff, 0.5, 0.85))
    foil = g.mix((0.46, 0.47, 0.50), (0.28, 0.29, 0.31), g.ramp(scuff, 0.4, 0.8))
    base = pvc
    base = g.mix(base, band, m_band)
    base = g.mix(base, dark, m_dark)
    base = g.mix(base, foil, m_foil)
    base = g.mix(base, (0.12, 0.115, 0.10), g.math("MULTIPLY", g.ramp(crev, 0.3, 0.7), 0.35), kind="RGBA")
    pvc_rough = g.math("ADD", 0.42, g.math("MULTIPLY", fine, 0.12))
    rough = g.mix(pvc_rough, 0.7, m_dark, kind="FLOAT")
    rough = g.mix(rough, 0.28, m_foil, kind="FLOAT")
    metal = g.math("MULTIPLY", m_foil, 0.7)
    height = g.math("MULTIPLY", g.math("ADD", fine, scuff), 0.2)
    return {"base": base, "rough": rough, "metal": metal, "height": height, "bump_strength": 0.3, "bump_distance": 0.0002,
            "ao": g.math("ADD", 0.55, g.math("MULTIPLY", ao, 0.45))}


g = texbake.Graph("Keycard", sets, tile=0.1)
files = texbake.bake(obj, g, kit(g), px, raw)
obj.data.materials.clear()
obj.data.materials.append(texbake.preview_material("Keycard", files))
bpy.ops.object.select_all(action="DESELECT")
obj.select_set(True)
bpy.ops.export_scene.gltf(filepath=os.path.join(raw, "model.glb"), use_selection=True, export_format="GLB")

obj = texbake.fresh_scene_from(os.path.join(raw, "model.glb"))
texbake.review_scene(Vector((0, 0, 0)), 0.22)
texbake.render(os.path.join(raw, "review.png"))
print("LF_ASSET_MODEL ok")
