# The raw minerals (gunpowder, limestone, charcoal), modelled and textured in Blender: no generation credits
# (spec "source": "blender"). Run by the generate stage:  blender --background --factory-startup --python model.py -- <job.json>
# job.json = { spec, raw, src, px, variants: [{ name, plan }] }. Writes <raw>/model.glb,
# <raw>/<Variant>/tex_*.png, the first variant again as <raw>/tex_*.png and <raw>/review_<Variant>.png.
#
# Shape: a small heap: one wide fractured chunk with four smaller pieces resting on it. The material
# says what it is: gunpowder is a dark heap of fine glinting grains, limestone is pale cream rock with
# bedding lines, fracture faces and iron staining, charcoal is black with grey wood-grain cracks and a sheen
# on its faces. Same recipe style as tools/assets/ore-nugget.
import bpy, bmesh, json, math, os, random, shutil, sys
from mathutils import Matrix, Vector, noise

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "pipeline", "blender"))
import texbake

job = json.load(open(sys.argv[sys.argv.index("--") + 1]))
spec, raw, px = job["spec"], job["raw"], job["px"]
size = spec["size_m"]
L, W, H = size["length"], size["width"], size["height"]

bpy.ops.wm.read_factory_settings(use_empty=True)
me = bpy.data.meshes.new("RawMinerals")
obj = bpy.data.objects.new("RawMinerals", me)
bpy.context.scene.collection.objects.link(obj)

rng = random.Random(1989)
bm = bmesh.new()


def chunk(centre, scale, planes_n, plane_lo, plane_hi):
    """A fractured chunk: an icosphere whose vertices beyond random planes are pressed onto them."""
    res = bmesh.ops.create_icosphere(bm, subdivisions=3, radius=1.0)
    verts = res["verts"]
    planes = []
    for _ in range(planes_n):
        n = Vector((rng.uniform(-1, 1), rng.uniform(-1, 1), rng.uniform(-0.8, 0.8))).normalized()
        planes.append((n, rng.uniform(plane_lo, plane_hi)))
    for v in verts:
        for n, d in planes:
            k = v.co.dot(n)
            if k > d:
                v.co -= n * (k - d)
    bm.normal_update()
    off = Vector((rng.uniform(0, 9), rng.uniform(0, 9), rng.uniform(0, 9)))
    for v in verts:
        v.co += v.normal * (0.03 * noise.noise(v.co * 2.2 + off) + 0.012 * noise.noise(v.co * 9.0 + off))
    for v in verts:
        v.co = Vector((v.co.x * scale[0], v.co.y * scale[1], v.co.z * scale[2])) + Vector(centre)


chunk((0, 0, 0), (0.5, 0.65, 0.5), 16, 0.48, 0.7)
chunk((0.14, 0.2, 0.34), (0.3, 0.32, 0.27), 12, 0.45, 0.7)
chunk((-0.2, -0.05, 0.3), (0.28, 0.3, 0.26), 12, 0.45, 0.7)
chunk((0.02, -0.3, 0.2), (0.24, 0.26, 0.22), 11, 0.45, 0.7)
chunk((-0.1, 0.32, 0.18), (0.22, 0.24, 0.2), 11, 0.45, 0.7)
# Fit the heap to the box in the spec: x width, y length, z height, resting on z = 0.
lo = Vector((min(v.co.x for v in bm.verts), min(v.co.y for v in bm.verts), min(v.co.z for v in bm.verts)))
hi = Vector((max(v.co.x for v in bm.verts), max(v.co.y for v in bm.verts), max(v.co.z for v in bm.verts)))
for v in bm.verts:
    v.co = Vector((
        (v.co.x - (lo.x + hi.x) / 2) * W / (hi.x - lo.x),
        (v.co.y - (lo.y + hi.y) / 2) * L / (hi.y - lo.y),
        (v.co.z - lo.z) * H / (hi.z - lo.z),
    ))
bm.to_mesh(me)
bm.free()
for p in me.polygons:
    p.use_smooth = True

bpy.context.view_layer.objects.active = obj
obj.select_set(True)
bpy.ops.object.mode_set(mode="EDIT")
bpy.ops.mesh.select_all(action="SELECT")
bpy.ops.uv.smart_project(angle_limit=math.radians(66), island_margin=0.012, area_weight=0.0, scale_to_bounds=False)
bpy.ops.uv.pack_islands(rotate=True, margin=0.01)
bpy.ops.object.mode_set(mode="OBJECT")

sets = texbake.Sets(job["src"])
texbake.cycles(16)


def crevice(g):
    return g.ramp(g.math("SUBTRACT", 1.0, g.ao(0.008)), 0.15, 0.6)


def gunpowder(g):
    # fine black-powder grains: dark grey cells of varying brightness, a few glinting graphite flecks
    fine = g.noise(420, detail=1, rough=0.5, w=1.0)
    cells = g.node("ShaderNodeTexVoronoi", voronoi_dimensions="3D")
    cells.inputs["Scale"].default_value = 330.0
    g.link(g.raw, cells.inputs["Vector"])
    cut = g.node("ShaderNodeSeparateColor")
    g.link(cells.outputs["Color"], cut.inputs["Color"])
    tone = g.ramp(cut.outputs[0], 0.05, 0.95)  # every grain its own shade
    base = g.mix((0.03, 0.026, 0.022), (0.2, 0.17, 0.13), tone)
    glint = g.math("MULTIPLY", g.math("LESS_THAN", g.voronoi(700, randomness=1.0), 0.07), g.ramp(g.noise(30, w=4.0), 0.35, 0.6))
    base = g.mix(base, (0.55, 0.55, 0.57), glint)  # graphite glaze catching the light
    base = g.mix(base, (0.01, 0.01, 0.01), g.math("MULTIPLY", crevice(g), 0.6))
    grains = g.voronoi(330, randomness=1.0)
    rough = g.mix(0.82, 0.3, glint, kind="FLOAT")
    height = g.math("ADD", g.math("MULTIPLY", grains, 0.8), g.math("MULTIPLY", fine, 0.2))
    return {"base": base, "rough": rough, "metal": 0.0, "height": height, "bump_strength": 1.4, "bump_distance": 0.0016}


def limestone(g):
    grain = g.scale_color(g.img("Rock058", "Color", data=False), (1.9, 1.75, 1.4))  # pale, warm
    cream = g.mix((0.6, 0.54, 0.42), grain, 0.45)
    # bedding: soft bands along the vertical, a sedimentary rock's layers, wobbled by noise
    sep = g.node("ShaderNodeSeparateXYZ")
    g.link(g.raw, sep.inputs[0])
    wob = g.math("MULTIPLY", g.noise(14, detail=3, w=2.0), 0.012)
    bands = g.node("ShaderNodeTexWave", wave_type="BANDS", bands_direction="Z")
    bands.inputs["Scale"].default_value = 48.0
    bands.inputs["Distortion"].default_value = 3.0
    bands.inputs["Detail"].default_value = 2.0
    g.link(g.raw, bands.inputs["Vector"])
    bed = g.ramp(bands.outputs["Fac"], 0.55, 0.85)
    base = g.mix(cream, (0.55, 0.5, 0.38), g.math("MULTIPLY", bed, 0.7))
    stain = g.ramp(g.noise(11, detail=5, w=6.0, distortion=0.4), 0.5, 0.68)
    base = g.mix(base, g.scale_color(g.img("Rust009", "Color", data=False), (0.8, 0.6, 0.38)), g.math("MULTIPLY", stain, 0.4))  # iron staining
    pit = g.math("LESS_THAN", g.voronoi(150), 0.06)
    base = g.mix(base, (0.34, 0.3, 0.22), g.math("MULTIPLY", pit, 0.7))  # small pits and shell flecks
    base = g.mix(base, (0.26, 0.22, 0.15), g.math("MULTIPLY", crevice(g), 0.65))
    rough = g.mix(g.img("Rock058", "Roughness"), 0.92, 0.5, kind="FLOAT")
    height = g.math("ADD", g.math("MULTIPLY", g.img("Rock058", "Displacement"), 0.7), g.math("MULTIPLY", bed, 0.2))
    return {"base": base, "rough": rough, "metal": 0.0, "height": height, "bump_strength": 0.9, "bump_distance": 0.003}


def charcoal(g):
    rock = g.scale_color(g.img("Rock030", "Color", data=False), (0.2, 0.2, 0.21))  # the black char, not brown stone
    base = g.mix((0.012, 0.012, 0.013), rock, 0.5)
    # wood-grain cracks: thin grey lines that run roughly along the piece, the way charred wood splits
    stretch = g.node("ShaderNodeMapping")
    stretch.inputs["Scale"].default_value = (30.0, 9.0, 9.0)
    g.link(g.raw, stretch.inputs["Vector"])
    crack = g.ridge(g.noise(1.0, detail=5, rough=0.6, vec=stretch.outputs["Vector"], w=2.0, distortion=0.4), 0.05)
    base = g.mix(base, (0.1, 0.095, 0.09), g.math("MULTIPLY", crack, 0.8))
    ash = g.math("MULTIPLY", g.ramp(g.noise(26, detail=4, w=5.0), 0.55, 0.78), 0.45)
    base = g.mix(base, (0.16, 0.16, 0.16), ash)  # ash dust on the faces
    base = g.mix(base, (0.004, 0.004, 0.004), g.math("MULTIPLY", crevice(g), 0.6))
    # sheen: the glossy broken faces (low pointiness, smooth) against matt dusty edges
    face = g.ramp(g.noise(7, detail=2, w=8.0), 0.35, 0.62)
    rough = g.mix(0.8, 0.22, g.math("MULTIPLY", face, g.math("SUBTRACT", 1.0, ash)), kind="FLOAT")
    height = g.math("ADD", g.math("MULTIPLY", g.img("Rock030", "Displacement"), 0.5), g.math("MULTIPLY", crack, -0.3))
    return {"base": base, "rough": rough, "metal": 0.0, "height": height, "bump_strength": 0.8, "bump_distance": 0.0025}


RECIPES = {"Gunpowder": gunpowder, "Limestone": limestone, "Charcoal": charcoal}
baked = {}
for v in job["variants"]:
    g = texbake.Graph("RawMinerals_" + v["name"], sets, tile=0.14)
    baked[v["name"]] = texbake.bake(obj, g, RECIPES[v["name"]](g), px, os.path.join(raw, v["name"]))
first = job["variants"][0]["name"]
for key, path in baked[first].items():
    shutil.copyfile(path, os.path.join(raw, "tex_%s.png" % key))

obj.data.materials.clear()
obj.data.materials.append(texbake.preview_material("RawMinerals", baked[first]))
bpy.ops.object.select_all(action="DESELECT")
obj.select_set(True)
bpy.ops.export_scene.gltf(filepath=os.path.join(raw, "model.glb"), use_selection=True, export_format="GLB")

obj = texbake.fresh_scene_from(os.path.join(raw, "model.glb"))  # review what the clean stage will import
texbake.review_scene(Vector((0, 0, 0)), 0.35)
for v in job["variants"]:
    obj.data.materials.clear()
    obj.data.materials.append(texbake.remapped_material("review_" + v["name"], os.path.join(raw, v["name"]), v["plan"], px))
    texbake.render(os.path.join(raw, "review_%s.png" % v["name"]))
print("LF_ASSET_MODEL ok", len(baked), "variants")
