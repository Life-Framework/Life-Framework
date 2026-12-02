# Builds the 1989 armored cash box (tools/assets/armored-cash-box/kit.json) in headless Blender:
#   blender --background --factory-startup --python build.py -- <job.json>
# One model, ArmoredCashBox (three LODs and one box collider). Helpers: tools/assets/pipeline/blender/kitlib.py.
# Space: Enfusion metres, x right, y up, z forward; origin at the middle of the underside. The carry handles sit on the
# two ends (+x, -x), the hasp and padlock on the front (+z). All printed text is US English.
import sys, json, math
import numpy as np

job = json.load(open(sys.argv[sys.argv.index("--") + 1]))
sys.path.insert(0, job["blender_lib"])
import kitlib as K
from kitlib import noise, blur, normal_from_height, save_material, Canvas, Part

kit, out = K.init(job)
L = kit["layout_m"]
HL, HD, FT, BT, LT = L["half_length"], L["half_depth"], L["foot"], L["body_top"], L["lid_top"]
px = kit["texture_px"]["tile"]

# ================================================================ materials
OLIVE = np.array([0.40, 0.45, 0.29])

# Enamel: a dull olive-drab with broad blotches, a little grime.
b = np.ones((px, px, 3)) * OLIVE * (1 + noise(px, px, 60)[:, :, None] * 0.06 + noise(px, px, 3)[:, :, None] * 0.03)
save_material("ACB_Paint", np.clip(b, 0, 1), np.full((px, px), 0.62) + noise(px, px, 30) * 0.05, 0.1,
              normal_from_height(noise(px, px, 2) * 0.04, 0.3), 0.5)

# Bare brushed steel: the corner angles, the hasp, the handle.
b, r, m, h = K.plain(256, (0.58, 0.59, 0.60), 0.45, 0.9, grain=0.04)
streak = noise(256, 256, 60, 0.6)
save_material("ACB_Steel", np.clip(b + streak[:, :, None] * 0.03, 0, 1), r + streak * 0.04, m,
              normal_from_height(streak * 0.1, 0.5), 0.5)

# Black rubber and blackened steel: feet, handle brackets, the lid gasket line.
b, r, m, h = K.plain(128, (0.05, 0.05, 0.055), 0.7, 0.2)
save_material("ACB_Dark", b, r, m, normal_from_height(h, 0.5), 0.5)

# Brass: the padlock body.
b, r, m, h = K.plain(128, (0.70, 0.55, 0.22), 0.35, 1.0, grain=0.04)
save_material("ACB_Brass", b, r, m, normal_from_height(h, 0.4), 0.25)

# ---------------------------------------------------------------- the face atlas (1 px = 2 mm)
AW, AH = kit["texture_px"]["face"]
STENCIL = np.array([0.82, 0.78, 0.62])
cv = Canvas(AW, AH, OLIVE, rough=0.62)
cv.metal[:] = 0.1
R_LID = (0, 0, 300, 192)      # the lid top, long axis along x (0.61 x 0.39 m)
R_END = (310, 0, 190, 76)     # an end panel under the handle bracket (0.24 x 0.095 m)
R_PLATE = (310, 90, 190, 108)  # a stamped data plate (0.14 x 0.08 m)

# paint wear across the whole atlas, so every region is scuffed alike
wear = np.clip(noise(AH, AW, 14), 0, None)
cv.base *= (1 + noise(AH, AW, 40)[:, :, None] * 0.05)
cv.base[:] = cv.base * (1 - wear[:, :, None] * 0.05)

x0, y0, w, h = R_LID
cv.rect(x0 + 10, y0 + 10, x0 + w - 10, y0 + h - 10, OLIVE * 0.9, height=0.0)
cv.rect(x0 + 10, y0 + 10, x0 + w - 10, y0 + 13, OLIVE * 1.15, height=0.4)
cv.rect(x0 + 10, y0 + h - 13, x0 + w - 10, y0 + h - 10, OLIVE * 1.15, height=0.4)
cv.text("CASH", 0, y0 + 56, 9, STENCIL, centre_in=(x0, x0 + w), height=0.2)
cv.text("NO. 4", 0, y0 + 140, 3, STENCIL, centre_in=(x0, x0 + w), height=0.2)
cv.text("TWO PERSON LIFT", 0, y0 + 28, 1, STENCIL, centre_in=(x0, x0 + w))  # small caption above the title

x0, y0, w, h = R_END
cv.rect(x0, y0, x0 + w, y0 + h, OLIVE * 0.95)
cv.text("LIFT TWO", 0, y0 + 27, 3, STENCIL, centre_in=(x0, x0 + w), height=0.2)

x0, y0, w, h = R_PLATE
cv.rect(x0, y0, x0 + w, y0 + h, np.array([0.55, 0.55, 0.52]), rough=0.4, metal=0.9, height=0.5)
cv.rect(x0 + 6, y0 + 6, x0 + w - 6, y0 + h - 6, np.array([0.62, 0.62, 0.58]), rough=0.4, metal=0.9, height=0.9)
cv.text("ARMORED", 0, y0 + 20, 3, np.array([0.12, 0.12, 0.12]), centre_in=(x0, x0 + w), height=0.0)
cv.text("CASH BOX", 0, y0 + 52, 3, np.array([0.12, 0.12, 0.12]), centre_in=(x0, x0 + w), height=0.0)
cv.text("MOD 1989", 0, y0 + 80, 1, np.array([0.12, 0.12, 0.12]), centre_in=(x0, x0 + w), height=0.0)
cv.save("ACB_Face", strength=1.0)

# ================================================================ geometry
def box_model(level):
    p = Part("ArmoredCashBox_L%d" % level)
    # the body, on two black rubber skids
    p.box((-HL + 0.02, 0.0, -HD + 0.03), (HL - 0.02, FT, -HD + 0.07), "ACB_Dark")
    p.box((-HL + 0.02, 0.0, HD - 0.07), (HL - 0.02, FT, HD - 0.03), "ACB_Dark")
    # the body: end panels carry the stencil, the lid the main stencil
    p.box((-HL, FT, -HD), (HL, BT, HD), "ACB_Paint")
    if level == 2:
        p.box((-HL - 0.005, BT, -HD - 0.005), (HL + 0.005, LT, HD + 0.005), "ACB_Face", regions={"+y": ("ACB_Face", R_LID)})
        return p.finish()
    # the lid: slightly wider than the body, a black gasket line where it meets
    p.box((-HL - 0.004, BT - 0.006, -HD - 0.004), (HL + 0.004, BT + 0.004, HD + 0.004), "ACB_Dark")
    p.box((-HL - 0.005, BT + 0.004, -HD - 0.005), (HL + 0.005, LT, HD + 0.005), "ACB_Paint", regions={"+y": ("ACB_Face", R_LID)})
    # four steel corner angles, proud of the body
    ca = 0.05
    for sx in (-1, 1):
        for sz in (-1, 1):
            x_lo, x_hi = sorted((sx * (HL - ca), sx * (HL + 0.007)))
            z_lo, z_hi = sorted((sz * (HD - ca), sz * (HD + 0.007)))
            p.box((x_lo, FT, z_lo), (x_hi, LT, z_hi), "ACB_Steel")
    # stamped ribs on front and back, and on the ends (the lid keeps them off)
    if level == 0:
        for sz in (-1, 1):
            for x in (-0.20, -0.11, 0.11, 0.20):
                a, b2 = sorted((sz * HD, sz * (HD + 0.006)))
                p.box((x - 0.012, FT + 0.025, a), (x + 0.012, BT - 0.02, b2), "ACB_Paint")
        # the end stencils: a panel above each handle bracket
        for sx in (-1, 1):
            a, b2 = sorted((sx * HL, sx * (HL + 0.003)))
            side = "+x" if sx > 0 else "-x"
            p.box((a, 0.04, -0.12), (b2, 0.115, 0.12), "ACB_Paint", skip=(("-x" if sx > 0 else "+x"),),
                  regions={side: ("ACB_Face", R_END)})
    # the front: a hasp strap over the lid edge, a brass padlock hanging from a keeper, a data plate
    hz = HD + 0.0
    p.box((-0.04, 0.17, hz), (0.04, LT - 0.01, hz + 0.008), "ACB_Steel", skip=("-z",))
    p.box((-0.04, 0.17, hz), (0.04, 0.178, hz + 0.02), "ACB_Steel", skip=("-z",))
    p.box((0.07, 0.08, hz), (0.21, 0.16, hz + 0.004), "ACB_Face", skip=("-z",), regions={"+z": ("ACB_Face", R_PLATE)})
    p.box((-0.028, 0.115, hz + 0.02), (0.028, 0.17, hz + 0.05), "ACB_Brass")
    if level == 0:
        # a steel shackle: two posts and a bar over the lock body
        p.box((-0.022, 0.17, hz + 0.027), (-0.012, 0.215, hz + 0.043), "ACB_Steel")
        p.box((0.012, 0.17, hz + 0.027), (0.022, 0.215, hz + 0.043), "ACB_Steel")
        p.box((-0.022, 0.205, hz + 0.027), (0.022, 0.215, hz + 0.043), "ACB_Steel")
    # the carry handles: a black bracket plate, two steel arms and a round grip
    for sx in (-1, 1):
        a, b2 = sorted((sx * HL, sx * (HL + 0.008)))
        p.box((a, 0.115, -0.10), (b2, 0.19, 0.10), "ACB_Dark")
        ar0, ar1 = sorted((sx * (HL + 0.008), sx * (HL + 0.075)))
        for z in (-0.085, 0.085):
            p.box((ar0, 0.138, z - 0.009), (ar1, 0.158, z + 0.009), "ACB_Steel")
        segs = 12 if level == 0 else 6
        gx = sx * (HL + 0.075)
        p.cyl((gx, 0.148, -0.095), 0.012, 0.19, "z", "ACB_Steel", segs=segs)
    return p.finish()


lods = [box_model(lv) for lv in range(3)]
HX = HL + 0.087
K.export_model("ArmoredCashBox", lods, [((-HX, 0.0, -HD - 0.007), (HX, LT, HD + 0.058))])

# ================================================================ review renders
import bpy
K.review_setup()
K.show_only([o for o in bpy.data.objects if o.name == "ArmoredCashBox_LOD0"])
K.shot("front.png", (0, 0.16, 0), (0, 0.25, 1), 1.6)
K.shot("three_quarter.png", (0, 0.16, 0), (0.8, 0.55, 1), 1.5)
K.shot("end.png", (0.2, 0.16, 0), (1, 0.3, 0.1), 1.2)
K.shot("top.png", (0, 0.2, 0), (0.0, 1, 0.15), 1.4)
K.shot("back_left.png", (0, 0.16, 0), (-0.8, 0.5, -1), 1.5)
for lv in (1, 2):
    K.show_only([o for o in bpy.data.objects if o.name == "ArmoredCashBox_LOD%d" % lv])
    K.shot("lod%d.png" % lv, (0, 0.16, 0), (0.8, 0.55, 1), 1.5, res=(600, 540))
K.finish("armored-cash-box")
