# The spike strip's link, modelled and textured in Blender: no generation credits (spec "source": "blender").
# Run by the generate stage:  blender --background --factory-startup --python model.py -- <job.json>
# job.json = { spec, raw, src, px, variants }. Writes <raw>/model.glb, <raw>/tex_*.png and <raw>/review.png.
#
# Why not Meshy (#6263): its link came back as a grating, a plate with a field of spikes that read as a
# steel mesh once seven were laid end to end. A police stinger of 1989 is a low black rubber-coated
# strip: flat hinged plates, a raised lip on each long edge, and two straight rows of short hollow steel
# spikes down the middle, one zinc hinge tube between every two plates.
#
# One link is 0.50 m long (the strip is seven of them, tiled by the clean stage along Y, stacked along Z
# for the folded carry model), 0.30 m wide and 0.06 m to the spike tips. A hinge tube sits at each end
# inside the bounding box, so two links laid end to end share a knuckle and the strip folds on it.
#
# Axes (Blender; Enfusion x = X, y = Z up, z = Y): the link lies flat, long on Y.
# Vertex colour "part" tells the bake which material a piece is: 0 black rubber, 0.5 zinc hinge, 1 spike steel.
import bpy, bmesh, json, math, os, sys
from mathutils import Vector

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "pipeline", "blender"))
import texbake

job = json.load(open(sys.argv[sys.argv.index("--") + 1]))
spec, raw, px = job["spec"], job["raw"], job["px"]
os.makedirs(raw, exist_ok=True)

RUBBER, ZINC, STEEL = 0.0, 0.5, 1.0
HALF_L, HALF_W = 0.25, 0.15            # link bounds: 0.50 m along the strip, 0.30 m across
TUBE_R = 0.0105                         # hinge tube radius; its axis lies along X at each end
TUBE_Y = HALF_L - TUBE_R                # tube centre: flush with the link's end
PLATE_Y = TUBE_Y - 0.004                # the plate stops a hair short of the tube centre line
PLATE_Z = 0.019                         # top of the plate
LIP_W, LIP_Z = 0.014, 0.027             # raised rubber lip on each long edge
SPIKE_X = (-0.052, 0.052)               # the two rows
SPIKE_Y = [-0.19, -0.095, 0.0, 0.095, 0.19]
SPIKE_BASE_R, SPIKE_TIP_Z, SPIKE_SEG = 0.0052, 0.060, 10
COLLAR_R, COLLAR_Z = 0.0092, 0.0262     # the steel collar a spike is pressed into

parts = []   # (bmesh, part id, smooth)


def piece(pid, smooth=True):
    bm = bmesh.new()
    parts.append((bm, pid, smooth))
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


def lathe_z(bm, cx, cy, profile, seg):
    """A turned part standing on Z: profile = [(z, radius)], a radius of 0 closes that end to a point."""
    rings = []
    for z, r in profile:
        if r <= 0:
            rings.append(bm.verts.new((cx, cy, z)))
        else:
            rings.append([bm.verts.new((cx + r * math.cos(2 * math.pi * s / seg), cy + r * math.sin(2 * math.pi * s / seg), z)) for s in range(seg)])
    for a in range(len(profile) - 1):
        ra, rb = rings[a], rings[a + 1]
        for s in range(seg):
            s1 = (s + 1) % seg
            if isinstance(rb, bmesh.types.BMVert):
                bm.faces.new((ra[s], ra[s1], rb))
            elif isinstance(ra, bmesh.types.BMVert):
                bm.faces.new((ra, rb[s1], rb[s]))
            else:
                bm.faces.new((ra[s], ra[s1], rb[s1], rb[s]))
    if not isinstance(rings[0], bmesh.types.BMVert):
        bm.faces.new(list(reversed(rings[0])))
    if not isinstance(rings[-1], bmesh.types.BMVert):
        bm.faces.new(rings[-1])


def tube_x(bm, cy, cz, r, x0, x1, seg=14):
    """A round tube along X, capped at both ends: a hinge knuckle."""
    a = [bm.verts.new((x0, cy + r * math.cos(2 * math.pi * s / seg), cz + r * math.sin(2 * math.pi * s / seg))) for s in range(seg)]
    b = [bm.verts.new((x1, cy + r * math.cos(2 * math.pi * s / seg), cz + r * math.sin(2 * math.pi * s / seg))) for s in range(seg)]
    for s in range(seg):
        s1 = (s + 1) % seg
        bm.faces.new((a[s], a[s1], b[s1], b[s]))
    bm.faces.new(list(reversed(a)))
    bm.faces.new(b)


# ---------------------------------------------------------------- the rubber plate and its lips
plate = piece(RUBBER)
block(plate, -HALF_W + 0.004, HALF_W - 0.004, -PLATE_Y, PLATE_Y, 0.0, PLATE_Z, bevel=0.0035, seg=2)
for sx in (-1, 1):   # a raised lip on each long edge keeps a tyre from walking the plate sideways
    x0, x1 = (sx * (HALF_W - LIP_W), sx * HALF_W) if sx > 0 else (sx * HALF_W, sx * (HALF_W - LIP_W))
    block(plate, x0, x1, -PLATE_Y + 0.006, PLATE_Y - 0.006, 0.0, LIP_Z, bevel=0.0032, seg=2)
# a shallow transverse rib between each pair of spikes: road grip and the stiffening a real strip has
for y in (-0.1425, -0.0475, 0.0475, 0.1425):
    block(plate, -0.112, 0.112, y - 0.0045, y + 0.0045, PLATE_Z - 0.001, PLATE_Z + 0.0042, bevel=0.0014, seg=2)

# ---------------------------------------------------------------- zinc hinge tubes at both ends, with pin heads
hinge = piece(ZINC)
for sy in (-1, 1):
    tube_x(hinge, sy * TUBE_Y, TUBE_R, TUBE_R, -HALF_W + 0.002, HALF_W - 0.002, seg=14)
    for sx in (-1, 1):   # a flat pin head on each tube end
        x0, x1 = (sx * (HALF_W - 0.002), sx * HALF_W) if sx > 0 else (sx * HALF_W, sx * (HALF_W - 0.002))
        block(hinge, x0, x1, sy * TUBE_Y - 0.0075, sy * TUBE_Y + 0.0075, TUBE_R - 0.0075, TUBE_R + 0.0075, bevel=0.0006, seg=1)
# two mounting straps tie the tubes to the plate
for sy in (-1, 1):
    for x in (-0.09, 0.09):
        block(hinge, x - 0.016, x + 0.016, sy * (TUBE_Y - 0.014) - 0.007, sy * (TUBE_Y - 0.014) + 0.007, PLATE_Z - 0.003, PLATE_Z + 0.0012, bevel=0.0008, seg=1)

# ---------------------------------------------------------------- the spikes: a collar and a tall cone, two rows
collars = piece(ZINC)
spikes = piece(STEEL)
for x in SPIKE_X:
    for y in SPIKE_Y:
        lathe_z(collars, x, y, [(PLATE_Z - 0.002, COLLAR_R), (COLLAR_Z - 0.0012, COLLAR_R), (COLLAR_Z, COLLAR_R - 0.0016), (COLLAR_Z + 0.0004, SPIKE_BASE_R + 0.0004)], 10)
        lathe_z(spikes, x, y, [(COLLAR_Z, SPIKE_BASE_R), (0.040, SPIKE_BASE_R * 0.62), (0.054, SPIKE_BASE_R * 0.26), (SPIKE_TIP_Z, 0.0)], SPIKE_SEG)

# ---------------------------------------------------------------- join, centre, UV
verts, faces, cols = [], [], []
for bm, pid, smooth in parts:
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

me = bpy.data.meshes.new("SpikeStrip")
me.from_pydata(verts, [], faces)
me.update()
attr = me.color_attributes.new("part", "FLOAT_COLOR", "POINT")
for i, c in enumerate(cols):
    attr.data[i].color = (c, c, c, 1.0)
obj = bpy.data.objects.new("SpikeStrip", me)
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

    def band(lo_, hi_):
        return g.math("MULTIPLY", g.ramp(pid, lo_ - 0.02, lo_), g.math("SUBTRACT", 1.0, g.ramp(pid, hi_, hi_ + 0.02)))

    zinc_m, steel_m = band(0.5, 0.5), g.ramp(pid, 0.98, 1.0)
    metal_m = g.math("MAXIMUM", zinc_m, steel_m)
    grain = g.noise(260, detail=5)
    scuff = g.noise(14, detail=6, w=2.0)
    pits = g.noise(120, detail=5, w=1.0)
    wear = g.pointiness(0.5, 0.64)
    ao = g.ao(0.006)
    crev = g.math("SUBTRACT", 1.0, ao)
    # Rubber: near-black, a little lighter where tyres and boots have scuffed it, a pale edge where it is rubbed.
    # (Values are tuned in game: the first bake read mid grey in daylight and the steel mirrored the sky white.)
    rubber = g.mix((0.010, 0.010, 0.011), (0.034, 0.034, 0.036), g.ramp(scuff, 0.52, 0.8))
    rubber = g.mix(rubber, (0.055, 0.055, 0.058), g.math("MULTIPLY", wear, 0.55))
    rubber = g.mix(rubber, (0.004, 0.004, 0.0045), g.math("MULTIPLY", g.ramp(crev, 0.3, 0.7), 0.7))
    # Zinc: grey plating, dulled by oxide.
    zinc = g.mix((0.17, 0.175, 0.19), (0.10, 0.10, 0.11), g.ramp(pits, 0.45, 0.7))
    zinc = g.mix(zinc, (0.26, 0.265, 0.28), g.math("MULTIPLY", wear, 0.5))
    # Spikes: bare steel, lighter than the rubber so the rows read from a distance, darker at the base.
    steel = g.mix((0.24, 0.245, 0.26), (0.14, 0.14, 0.15), g.ramp(pits, 0.4, 0.7))
    steel = g.mix(steel, (0.34, 0.345, 0.36), g.math("MULTIPLY", wear, 0.6))
    steel = g.mix(steel, (0.07, 0.07, 0.08), g.math("MULTIPLY", g.ramp(crev, 0.35, 0.8), 0.65))
    base = g.mix(rubber, zinc, zinc_m)
    base = g.mix(base, steel, steel_m)
    rubber_rough = g.math("ADD", 0.82, g.math("MULTIPLY", grain, 0.14))
    metal_rough = g.math("ADD", 0.52, g.math("MULTIPLY", pits, 0.2), clamp=True)
    rough = g.mix(rubber_rough, metal_rough, metal_m, kind="FLOAT")
    metal = g.math("MULTIPLY", metal_m, 0.78)
    height = g.math("ADD", g.math("MULTIPLY", grain, 0.35), g.math("MULTIPLY", scuff, 0.15))
    return {"base": base, "rough": rough, "metal": metal, "height": height, "bump_strength": 0.5, "bump_distance": 0.0008,
            "ao": g.math("ADD", 0.4, g.math("MULTIPLY", ao, 0.6))}


g = texbake.Graph("SpikeStrip_link", sets, tile=0.2)
files = texbake.bake(obj, g, kit(g), px, raw)
obj.data.materials.clear()
obj.data.materials.append(texbake.preview_material("SpikeStrip", files))
bpy.ops.object.select_all(action="DESELECT")
obj.select_set(True)
bpy.ops.export_scene.gltf(filepath=os.path.join(raw, "model.glb"), use_selection=True, export_format="GLB")

obj = texbake.fresh_scene_from(os.path.join(raw, "model.glb"))
texbake.review_scene(Vector((0, 0, 0)), 0.8)
texbake.render(os.path.join(raw, "review.png"))
print("LF_ASSET_MODEL ok")
