# The flour and grain sack, modelled and textured in Blender: no generation credits (spec "source": "blender").
# Run by the generate stage:  blender --background --factory-startup --python model.py -- <job.json>
# job.json = { spec, raw, src, px, variants: [{ name, plan }] }. Writes <raw>/model.glb,
# <raw>/<Variant>/tex_*.png, the first variant again as <raw>/tex_*.png and <raw>/review_<Variant>.png.
#
# Shape: a filled sack standing on its base: a pillow-shaped belly (a squarish cross-section), a neck
# pinched and tied with cord, and a short frill above the cord. Two materials: flour is bleached cotton
# with a blue print band and flour dust on the lower folds, grain is tan burlap with a green band.
import bpy, bmesh, json, math, os, random, shutil, sys
from mathutils import Vector, noise

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "pipeline", "blender"))
import texbake

job = json.load(open(sys.argv[sys.argv.index("--") + 1]))
spec, raw, px = job["spec"], job["raw"], job["px"]
size = spec["size_m"]
L, W, H = size["length"], size["width"], size["height"]

bpy.ops.wm.read_factory_settings(use_empty=True)
me = bpy.data.meshes.new("GrainSack")
obj = bpy.data.objects.new("GrainSack", me)
bpy.context.scene.collection.objects.link(obj)

# (height 0..1, radius 0..1 of the belly, cross-section exponent: 2 is round, 3 is squarish)
PROFILE = [
    (0.000, 0.00, 3.0), (0.006, 0.55, 3.0), (0.025, 0.80, 3.0), (0.060, 0.94, 3.0), (0.120, 1.00, 2.9),
    (0.220, 1.02, 2.8), (0.340, 1.00, 2.7), (0.450, 0.94, 2.5), (0.550, 0.82, 2.4), (0.640, 0.64, 2.2),
    (0.720, 0.40, 2.1), (0.775, 0.22, 2.0), (0.805, 0.15, 2.0), (0.825, 0.135, 2.0), (0.845, 0.15, 2.0),
    (0.875, 0.26, 2.0), (0.915, 0.38, 2.0), (0.955, 0.42, 2.0), (0.985, 0.34, 2.0), (0.997, 0.16, 2.0), (1.000, 0.00, 2.0),
]
SEG = 40
rng = random.Random(1989)
bm = bmesh.new()
rings = []
for t, r, n in PROFILE:
    ring = []
    if r == 0.0:
        ring = [bm.verts.new((0, 0, t * H))] * 1
    else:
        for s in range(SEG):
            a = 2 * math.pi * s / SEG
            c, sn = math.cos(a), math.sin(a)
            x = math.copysign(abs(c) ** (2.0 / n), c) * r * W / 2
            y = math.copysign(abs(sn) ** (2.0 / n), sn) * r * L / 2
            ring.append(bm.verts.new((x, y, t * H)))
    rings.append(ring)
for i in range(len(rings) - 1):
    a, b = rings[i], rings[i + 1]
    for s in range(SEG):
        s2 = (s + 1) % SEG
        if len(a) == 1:
            bm.faces.new((a[0], b[s2], b[s]))
        elif len(b) == 1:
            bm.faces.new((a[s], a[s2], b[0]))
        else:
            bm.faces.new((a[s], a[s2], b[s2], b[s]))
bm.normal_update()
bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
for v in bm.verts:
    if v.co.z > 0.0 and v.co.z < H * 0.995:
        # cloth wrinkles: soft noise plus folds that run up the belly and fan into the neck
        ang = math.atan2(v.co.y, v.co.x)
        k = v.co.z / H
        fold = 0.010 * math.sin(ang * 7 + 3 * noise.noise(Vector((v.co.x * 4, v.co.y * 4, v.co.z * 3)))) * (0.4 + 1.2 * max(0.0, k - 0.45))
        bump = 0.014 * noise.noise(v.co * 7.0) + 0.006 * noise.noise(v.co * 22.0)
        d = Vector((v.co.x, v.co.y, 0.0))
        if d.length > 1e-5:
            v.co += d.normalized() * (fold + bump)
bm.verts.ensure_lookup_table()
bm.to_mesh(me)
bm.free()
for p in me.polygons:
    p.use_smooth = True

bpy.context.view_layer.objects.active = obj
obj.select_set(True)
bpy.ops.object.mode_set(mode="EDIT")
bpy.ops.mesh.select_all(action="SELECT")
bpy.ops.mesh.remove_doubles(threshold=1e-5)
bpy.ops.uv.smart_project(angle_limit=math.radians(66), island_margin=0.012, area_weight=0.0, scale_to_bounds=False)
bpy.ops.uv.pack_islands(rotate=True, margin=0.01)
bpy.ops.object.mode_set(mode="OBJECT")

sets = texbake.Sets(job["src"])
texbake.cycles(16)


def crevice(g):
    return g.ramp(g.math("SUBTRACT", 1.0, g.ao(0.02)), 0.15, 0.6)


def band(g, lo, hi):
    """1 between two heights (fractions of the sack), smooth at the edges."""
    sep = g.node("ShaderNodeSeparateXYZ")
    g.link(g.raw, sep.inputs[0])
    z = g.math("ADD", g.math("DIVIDE", sep.outputs[2], H), 0.0)
    up = g.ramp(z, lo - 0.006, lo)
    dn = g.math("SUBTRACT", 1.0, g.ramp(z, hi, hi + 0.006))
    return g.math("MULTIPLY", up, dn)


def height(g):
    sep = g.node("ShaderNodeSeparateXYZ")
    g.link(g.raw, sep.inputs[0])
    return g.math("DIVIDE", sep.outputs[2], H)


def flour(g):
    cotton = g.scale_color(g.img("Fabric045", "Color", data=False), (1.18, 1.16, 1.1))
    cotton = g.mix(cotton, (0.93, 0.9, 0.82), g.ramp(g.noise(5, detail=3, w=1.0), 0.45, 0.7))  # uneven bleaching
    z = height(g)
    # print: a blue band with two thin rules above and below it
    printed = g.math("MULTIPLY", band(g, 0.30, 0.50), 1.0)
    rule = g.math("ADD", band(g, 0.265, 0.275), band(g, 0.525, 0.535))
    ink = g.mix((0.10, 0.20, 0.55), (0.07, 0.14, 0.42), g.noise(60, detail=2, w=3.0))
    ink_mask = g.math("ADD", printed, rule, clamp=True)
    ink_mask = g.math("MULTIPLY", ink_mask, g.ramp(g.noise(90, detail=3, w=7.0), 0.18, 0.4))  # a worn, uneven print
    base = g.mix(cotton, ink, g.math("MULTIPLY", ink_mask, 0.92))
    cord = g.ramp(g.math("SUBTRACT", 0.04, g.math("ABSOLUTE", g.math("SUBTRACT", z, 0.825))), 0.0, 0.03)
    base = g.mix(base, (0.34, 0.22, 0.11), cord)
    dust = g.math("MULTIPLY", g.ramp(g.math("SUBTRACT", 0.35, z), 0.0, 0.3), g.ramp(g.noise(14, detail=4, w=2.0), 0.3, 0.6))
    base = g.mix(base, (0.98, 0.97, 0.94), g.math("MULTIPLY", dust, 0.75))  # flour dust on the lower folds
    base = g.mix(base, (0.35, 0.33, 0.28), g.math("MULTIPLY", crevice(g), 0.55))
    rough = g.mix(g.img("Fabric045", "Roughness"), 0.95, 0.3, kind="FLOAT")
    hgt = g.img("Fabric045", "Displacement")
    return {"base": base, "rough": rough, "metal": 0.0, "height": hgt, "bump_strength": 0.45, "bump_distance": 0.0015}


def grain(g):
    weave = g.scale_color(g.img("Fabric030", "Color", data=False), (2.3, 1.78, 1.05))  # grey linen pushed to burlap tan
    weave = g.mix(weave, (0.42, 0.31, 0.17), g.ramp(g.noise(9, detail=4, w=4.0), 0.4, 0.7))  # darker, coarser patches
    z = height(g)
    printed = band(g, 0.30, 0.50)
    rule = g.math("ADD", band(g, 0.265, 0.275), band(g, 0.525, 0.535))
    ink_mask = g.math("MULTIPLY", g.math("ADD", printed, rule, clamp=True), g.ramp(g.noise(80, detail=3, w=5.0), 0.15, 0.38))
    base = g.mix(weave, (0.09, 0.26, 0.11), g.math("MULTIPLY", ink_mask, 0.9))
    cord = g.ramp(g.math("SUBTRACT", 0.04, g.math("ABSOLUTE", g.math("SUBTRACT", z, 0.825))), 0.0, 0.03)
    base = g.mix(base, (0.12, 0.08, 0.04), cord)
    seed = g.math("MULTIPLY", g.math("LESS_THAN", g.voronoi(180), 0.08), g.ramp(g.noise(6, w=2.0), 0.45, 0.6))
    base = g.mix(base, (0.62, 0.45, 0.18), g.math("MULTIPLY", seed, 0.7))  # a few spilt grains stuck in the weave
    base = g.mix(base, (0.16, 0.11, 0.06), g.math("MULTIPLY", crevice(g), 0.6))
    rough = g.mix(g.img("Fabric030", "Roughness"), 0.97, 0.3, kind="FLOAT")
    hgt = g.img("Fabric030", "Displacement")
    return {"base": base, "rough": rough, "metal": 0.0, "height": hgt, "bump_strength": 0.8, "bump_distance": 0.0025}


RECIPES = {"Flour": flour, "Grain": grain}
baked = {}
for v in job["variants"]:
    g = texbake.Graph("GrainSack_" + v["name"], sets, tile=0.22)
    baked[v["name"]] = texbake.bake(obj, g, RECIPES[v["name"]](g), px, os.path.join(raw, v["name"]))
first = job["variants"][0]["name"]
for key, path in baked[first].items():
    shutil.copyfile(path, os.path.join(raw, "tex_%s.png" % key))

obj.data.materials.clear()
obj.data.materials.append(texbake.preview_material("GrainSack", baked[first]))
bpy.ops.object.select_all(action="DESELECT")
obj.select_set(True)
bpy.ops.export_scene.gltf(filepath=os.path.join(raw, "model.glb"), use_selection=True, export_format="GLB")

obj = texbake.fresh_scene_from(os.path.join(raw, "model.glb"))  # review what the clean stage will import
texbake.review_scene(Vector((0, 0, 0)), 1.6)
for v in job["variants"]:
    obj.data.materials.clear()
    obj.data.materials.append(texbake.remapped_material("review_" + v["name"], os.path.join(raw, v["name"]), v["plan"], px))
    texbake.render(os.path.join(raw, "review_%s.png" % v["name"]))
print("LF_ASSET_MODEL ok", len(baked), "variants")
