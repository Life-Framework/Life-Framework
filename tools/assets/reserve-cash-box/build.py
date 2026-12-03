# Builds the reserve cash box (tools/assets/reserve-cash-box/kit.json) in headless Blender:
#   blender --background --factory-startup --python build.py -- <job.json>
# One model, ReserveCashBox (three LODs and one box collider). Helpers: tools/assets/pipeline/blender/kitlib.py.
# Space: Enfusion metres, x right, y up, z forward; origin at the middle of the underside. The carry handles sit on the
# two ends (+x, -x), the hasp and padlock on the front (+z). No printed text (core asset).
import sys, json
import numpy as np

job = json.load(open(sys.argv[sys.argv.index("--") + 1]))
sys.path.insert(0, job["blender_lib"])
import kitlib as K
from kitlib import noise, normal_from_height, save_material, Part

kit, out = K.init(job)
L = kit["layout_m"]
HL, HD, FT, BT, LT = L["half_length"], L["half_depth"], L["foot"], L["body_top"], L["lid_top"]
BANDS, BW = L["band_x"], L["band_half_width"]
px = kit["texture_px"]["tile"]

# ================================================================ materials
# Blued dark steel: the body, with a slight blotchy sheen and scuffs.
BODY = np.array([0.17, 0.19, 0.22])
b = np.ones((px, px, 3)) * BODY * (1 + noise(px, px, 50)[:, :, None] * 0.10 + noise(px, px, 4)[:, :, None] * 0.05)
scuff = np.clip(noise(px, px, 10), 0, None)
b = b + scuff[:, :, None] * 0.05
save_material("RCB_Body", np.clip(b, 0, 1), np.full((px, px), 0.5) + noise(px, px, 30) * 0.06, 0.75,
              normal_from_height(noise(px, px, 2) * 0.04, 0.3), 0.5)

# Bright brushed steel: the bands, hasp and handle.
b, r, m, h = K.plain(256, (0.62, 0.63, 0.65), 0.38, 0.95, grain=0.04)
streak = noise(256, 256, 60, 0.6)
save_material("RCB_Band", np.clip(b + streak[:, :, None] * 0.03, 0, 1), r + streak * 0.04, m,
              normal_from_height(streak * 0.1, 0.5), 0.5)

# Black rubber and blackened steel: skids, handle brackets.
b, r, m, h = K.plain(128, (0.04, 0.04, 0.045), 0.7, 0.2)
save_material("RCB_Dark", b, r, m, normal_from_height(h, 0.5), 0.5)

# Brass: the padlock body.
b, r, m, h = K.plain(128, (0.70, 0.55, 0.22), 0.35, 1.0, grain=0.04)
save_material("RCB_Brass", b, r, m, normal_from_height(h, 0.4), 0.25)


# ================================================================ geometry
def box_model(level):
    p = Part("ReserveCashBox_L%d" % level)
    # two black rubber skids under the body
    p.box((-HL + 0.02, 0.0, -HD + 0.03), (HL - 0.02, FT, -HD + 0.07), "RCB_Dark")
    p.box((-HL + 0.02, 0.0, HD - 0.07), (HL - 0.02, FT, HD - 0.03), "RCB_Dark")
    # the body and a slightly wider lid
    p.box((-HL, FT, -HD), (HL, BT, HD), "RCB_Body")
    if level == 2:
        p.box((-HL - 0.004, BT, -HD - 0.004), (HL + 0.004, LT, HD + 0.004), "RCB_Body")
        for x in BANDS:
            p.box((x - BW, FT, -HD - 0.007), (x + BW, LT + 0.007, HD + 0.007), "RCB_Band")
        return p.finish()
    p.box((-HL - 0.004, BT - 0.006, -HD - 0.004), (HL + 0.004, BT + 0.004, HD + 0.004), "RCB_Dark")  # gasket line
    p.box((-HL - 0.004, BT + 0.004, -HD - 0.004), (HL + 0.004, LT, HD + 0.004), "RCB_Body")
    # three wide steel bands wrapped over the lid, front, back and base
    for x in BANDS:
        p.box((x - BW, FT, -HD - 0.007), (x + BW, LT + 0.007, HD + 0.007), "RCB_Band")
        if level == 0:
            # rivet rows near each band edge on the front and back, and on the lid
            for sz in (-1, 1):
                for rx in (-BW + 0.008, BW - 0.008):
                    for ry in (0.07, 0.14, 0.21):
                        zlo, zhi = sorted((sz * (HD + 0.007), sz * (HD + 0.013)))
                        p.box((x + rx - 0.005, ry - 0.005, zlo), (x + rx + 0.005, ry + 0.005, zhi), "RCB_Dark")
            for rz in (-0.11, 0.0, 0.11):
                for rx in (-BW + 0.008, BW - 0.008):
                    p.box((x + rx - 0.005, LT + 0.007, rz - 0.005), (x + rx + 0.005, LT + 0.012, rz + 0.005), "RCB_Dark")
    # four steel corner caps, proud of the body
    ca = 0.04
    for sx in (-1, 1):
        for sz in (-1, 1):
            x_lo, x_hi = sorted((sx * (HL - ca), sx * (HL + 0.008)))
            z_lo, z_hi = sorted((sz * (HD - ca), sz * (HD + 0.008)))
            p.box((x_lo, FT, z_lo), (x_hi, LT, z_hi), "RCB_Band")
    # the front: a hasp strap over the lid edge on the middle band, a brass padlock on a keeper
    hz = HD + 0.007
    p.box((-0.03, 0.17, hz), (0.03, LT - 0.01, hz + 0.008), "RCB_Band", skip=("-z",))
    p.box((-0.03, 0.17, hz), (0.03, 0.178, hz + 0.02), "RCB_Band", skip=("-z",))
    p.box((-0.028, 0.11, hz + 0.02), (0.028, 0.17, hz + 0.05), "RCB_Brass")
    if level == 0:
        p.box((-0.022, 0.17, hz + 0.027), (-0.012, 0.215, hz + 0.043), "RCB_Band")
        p.box((0.012, 0.17, hz + 0.027), (0.022, 0.215, hz + 0.043), "RCB_Band")
        p.box((-0.022, 0.205, hz + 0.027), (0.022, 0.215, hz + 0.043), "RCB_Band")
    # the carry handles: a black bracket plate, two steel arms and a round grip
    for sx in (-1, 1):
        a, b2 = sorted((sx * HL, sx * (HL + 0.008)))
        p.box((a, 0.115, -0.085), (b2, 0.185, 0.085), "RCB_Dark")
        ar0, ar1 = sorted((sx * (HL + 0.008), sx * (HL + 0.075)))
        for z in (-0.07, 0.07):
            p.box((ar0, 0.138, z - 0.009), (ar1, 0.158, z + 0.009), "RCB_Band")
        segs = 12 if level == 0 else 6
        gx = sx * (HL + 0.075)
        p.cyl((gx, 0.148, -0.08), 0.012, 0.16, "z", "RCB_Band", segs=segs)
    return p.finish()


lods = [box_model(lv) for lv in range(3)]
HX = HL + 0.087
K.export_model("ReserveCashBox", lods, [((-HX, 0.0, -HD - 0.007), (HX, LT + 0.012, HD + 0.058))])

# ================================================================ review renders
import bpy
K.review_setup()
K.show_only([o for o in bpy.data.objects if o.name == "ReserveCashBox_LOD0"])
K.shot("front.png", (0, 0.16, 0), (0, 0.25, 1), 1.6)
K.shot("three_quarter.png", (0, 0.16, 0), (0.8, 0.55, 1), 1.5)
K.shot("end.png", (0.2, 0.16, 0), (1, 0.3, 0.1), 1.2)
K.shot("top.png", (0, 0.2, 0), (0.0, 1, 0.15), 1.4)
K.shot("back_left.png", (0, 0.16, 0), (-0.8, 0.5, -1), 1.5)
for lv in (1, 2):
    K.show_only([o for o in bpy.data.objects if o.name == "ReserveCashBox_LOD%d" % lv])
    K.shot("lod%d.png" % lv, (0, 0.16, 0), (0.8, 0.55, 1), 1.5, res=(600, 540))
K.finish("reserve-cash-box")
