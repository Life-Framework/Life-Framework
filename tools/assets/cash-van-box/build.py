# Builds the cash van box (tools/assets/cash-van-box/kit.json) in headless Blender:
#   blender --background --factory-startup --python build.py -- <job.json>
# One model, CashVanBox (three LODs and one box collider). Helpers: tools/assets/pipeline/blender/kitlib.py.
# Space: Enfusion metres, x right, y up, z forward; origin at the middle of the underside. The lock plate and the red
# tamper seal sit on the front (+z), a hinge strip on the back (-z), one carry handle across the lid. No printed text.
import sys, json
import numpy as np

job = json.load(open(sys.argv[sys.argv.index("--") + 1]))
sys.path.insert(0, job["blender_lib"])
import kitlib as K
from kitlib import noise, normal_from_height, save_material, Part

kit, out = K.init(job)
L = kit["layout_m"]
HL, HD, FT, BT, LT = L["half_length"], L["half_depth"], L["foot"], L["body_top"], L["lid_top"]
RIBS = L["rib_x"]
px = kit["texture_px"]["tile"]

# ================================================================ materials
# Gunmetal painted steel: the body and lid, with a blotchy sheen and scuffs.
BODY = np.array([0.24, 0.26, 0.29])
b = np.ones((px, px, 3)) * BODY * (1 + noise(px, px, 50)[:, :, None] * 0.10 + noise(px, px, 4)[:, :, None] * 0.05)
scuff = np.clip(noise(px, px, 10), 0, None)
b = b + scuff[:, :, None] * 0.06
save_material("CVB_Body", np.clip(b, 0, 1), np.full((px, px), 0.55) + noise(px, px, 30) * 0.06, 0.7,
              normal_from_height(noise(px, px, 2) * 0.04, 0.3), 0.5)

# Bright brushed steel: ribs, corner guards, lock plate, handle.
b, r, m, h = K.plain(256, (0.62, 0.63, 0.65), 0.38, 0.95, grain=0.04)
streak = noise(256, 256, 60, 0.6)
save_material("CVB_Steel", np.clip(b + streak[:, :, None] * 0.03, 0, 1), r + streak * 0.04, m,
              normal_from_height(streak * 0.1, 0.5), 0.5)

# Black rubber and blackened steel: skids, handle grip, hinge pins, rivets.
b, r, m, h = K.plain(128, (0.04, 0.04, 0.045), 0.7, 0.2)
save_material("CVB_Dark", b, r, m, normal_from_height(h, 0.5), 0.5)

# Brass: the key cylinder.
b, r, m, h = K.plain(128, (0.70, 0.55, 0.22), 0.35, 1.0, grain=0.04)
save_material("CVB_Brass", b, r, m, normal_from_height(h, 0.4), 0.25)

# Red plastic: the tamper seal.
b, r, m, h = K.plain(128, (0.62, 0.07, 0.06), 0.45, 0.0)
save_material("CVB_Seal", b, r, m, normal_from_height(h, 0.4), 0.25)


# ================================================================ geometry
def box_model(level):
    p = Part("CashVanBox_L%d" % level)
    # two black rubber skids under the body
    p.box((-HL + 0.03, 0.0, -HD + 0.03), (HL - 0.03, FT, -HD + 0.08), "CVB_Dark")
    p.box((-HL + 0.03, 0.0, HD - 0.08), (HL - 0.03, FT, HD - 0.03), "CVB_Dark")
    # the body
    p.box((-HL, FT, -HD), (HL, BT, HD), "CVB_Body")
    # the lid, a little wider, over a dark gasket line
    p.box((-HL - 0.004, BT - 0.006, -HD - 0.004), (HL + 0.004, BT + 0.004, HD + 0.004), "CVB_Dark")
    p.box((-HL - 0.004, BT + 0.004, -HD - 0.004), (HL + 0.004, LT, HD + 0.004), "CVB_Body")
    # four steel corner guards, proud of the body
    ca = 0.05
    for sx in (-1, 1):
        for sz in (-1, 1):
            x_lo, x_hi = sorted((sx * (HL - ca), sx * (HL + 0.008)))
            z_lo, z_hi = sorted((sz * (HD - ca), sz * (HD + 0.008)))
            p.box((x_lo, FT, z_lo), (x_hi, LT, z_hi), "CVB_Steel")
    if level == 2:
        # lowest LOD: ribs as plain strips, lock plate, handle
        for x in RIBS:
            p.box((x - 0.012, FT, HD), (x + 0.012, BT, HD + 0.01), "CVB_Steel")
        p.box((-0.07, 0.17, HD), (0.07, 0.29, HD + 0.012), "CVB_Steel")
        p.box((-0.1, LT, -0.012), (0.1, LT + 0.05, 0.012), "CVB_Dark")
        return p.finish()
    # vertical stiffening ribs on the front and back faces
    for x in RIBS:
        for sz in (-1, 1):
            zlo, zhi = sorted((sz * HD, sz * (HD + 0.01)))
            p.box((x - 0.012, FT, zlo), (x + 0.012, BT, zhi), "CVB_Steel")
    # end ribs: one horizontal strip on each end face
    for sx in (-1, 1):
        a, b2 = sorted((sx * HL, sx * (HL + 0.008)))
        p.box((a, 0.14, -HD + 0.06), (b2, 0.17, HD - 0.06), "CVB_Steel")
        p.box((a, 0.24, -HD + 0.06), (b2, 0.27, HD - 0.06), "CVB_Steel")
    # the hinge strip along the back, with three black pin knuckles
    p.box((-HL + 0.03, BT - 0.03, -HD - 0.014), (HL - 0.03, LT, -HD), "CVB_Steel")
    if level == 0:
        for hx in (-0.2, 0.0, 0.2):
            p.cyl((hx, BT + 0.012, -HD - 0.018), 0.011, 0.05, "y", "CVB_Dark", segs=10)
    # the front lock plate across the lid edge, a brass key cylinder and a red tamper seal
    fz = HD + 0.01
    p.box((-0.075, 0.2, fz - 0.01), (0.075, LT - 0.005, fz + 0.012), "CVB_Steel", skip=("-z",))
    p.cyl((0.0, 0.31, fz + 0.012), 0.022, 0.018, "z", "CVB_Brass", segs=12 if level == 0 else 6)
    if level == 0:
        p.box((-0.003, 0.296, fz + 0.03), (0.003, 0.324, fz + 0.034), "CVB_Dark")
        # rivets on the lock plate
        for rx in (-0.06, 0.06):
            for ry in (0.215, 0.375):
                p.box((rx - 0.006, ry - 0.006, fz + 0.012), (rx + 0.006, ry + 0.006, fz + 0.018), "CVB_Dark")
    # the red tamper seal: a strap over the lid seam beside the lock, with a flat tag hanging down
    p.box((0.032, 0.36, fz + 0.012), (0.056, 0.41, fz + 0.026), "CVB_Seal")
    p.box((0.032, 0.30, fz + 0.012), (0.056, 0.36, fz + 0.02), "CVB_Seal")
    # the carry handle: two steel posts and a black round grip across the lid along x
    for sx in (-1, 1):
        x_lo, x_hi = sorted((sx * 0.092, sx * 0.11))
        p.box((x_lo, LT, -0.03), (x_hi, LT + 0.05, 0.03), "CVB_Steel")
    segs = 12 if level == 0 else 6
    p.cyl((-0.11, LT + 0.04, 0.0), 0.014, 0.22, "x", "CVB_Dark", segs=segs)
    return p.finish()


lods = [box_model(lv) for lv in range(3)]
K.export_model("CashVanBox", lods, [((-HL - 0.01, 0.0, -HD - 0.02), (HL + 0.01, LT + 0.052, HD + 0.04))])

# ================================================================ review renders
import bpy
K.review_setup()
K.show_only([o for o in bpy.data.objects if o.name == "CashVanBox_LOD0"])
K.shot("front.png", (0, 0.2, 0), (0, 0.3, 1), 1.8)
K.shot("three_quarter.png", (0, 0.2, 0), (0.8, 0.6, 1), 1.7)
K.shot("end.png", (0, 0.2, 0), (1, 0.3, 0.1), 1.4)
K.shot("top.png", (0, 0.22, 0), (0.0, 1, 0.15), 1.6)
K.shot("back_left.png", (0, 0.2, 0), (-0.8, 0.5, -1), 1.7)
for lv in (1, 2):
    K.show_only([o for o in bpy.data.objects if o.name == "CashVanBox_LOD%d" % lv])
    K.shot("lod%d.png" % lv, (0, 0.2, 0), (0.8, 0.6, 1), 1.7, res=(600, 540))
K.finish("cash-van-box")
