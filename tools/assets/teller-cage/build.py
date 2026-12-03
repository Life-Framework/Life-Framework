# Builds the 1989 bank teller cage (tools/assets/teller-cage/kit.json) in headless Blender:
#   blender --background --factory-startup --python build.py -- <job.json>
# One model, TellerCage: a dark mahogany counter-top screen with brass grille bars either side of a central cash
# wicket, a brass deal tray, a TELLER nameplate and a service bell. Helpers: tools/assets/pipeline/blender/kitlib.py.
# All printed text is US English.
import sys, json, math
import numpy as np

job = json.load(open(sys.argv[sys.argv.index("--") + 1]))
sys.path.insert(0, job["blender_lib"])
import bpy
import kitlib as K
from kitlib import noise, normal_from_height, save_material, Canvas, Part

kit, out = K.init(job)
L = kit["layout_m"]
HW, H, HD = L["half_width"], L["height"], L["half_depth"]
WK, WB, WT = L["wicket_half"], L["wicket_bottom"], L["wicket_top"]
px = kit["texture_px"]["tile"]
PW, PH = kit["texture_px"]["plate"]

# ================================================================ materials
# Mahogany: dark red-brown, varnished, long grain.
base, rough, hgt = K.wood(px, (0.34, 0.17, 0.10), grain_px=8, ring=0.06, rough=0.50, varnish=0.5)
save_material("TC_Wood", base, rough, 0.0, normal_from_height(hgt, 0.25), 1.0)

# Brass: warm gold, polished, with a little tarnish blotching.
b, r, m, h = K.plain(256, (0.74, 0.54, 0.22), 0.30, 0.95, grain=0.03, bump=0.1, feature=3)
tarn = np.clip(noise(256, 256, 40), 0, None) * 0.10
b = np.clip(b * (1 - tarn[:, :, None] * np.array([0.5, 0.7, 1.2])), 0, 1)
save_material("TC_Brass", b, r + tarn, m, normal_from_height(h, 0.3), 0.5)

# The nameplate: a brass plate with a darker border and the word TELLER engraved.
BRASS = np.array([0.74, 0.54, 0.22])
cv = Canvas(PW, PH, BRASS, rough=0.32)
cv.metal[:] = 0.95
cv.base *= (1 + noise(PH, PW, 2)[:, :, None] * 0.03)
cv.rect(0, 0, PW, 4, BRASS * 0.6, height=-0.5)
cv.rect(0, PH - 4, PW, PH, BRASS * 0.6, height=-0.5)
cv.rect(0, 0, 4, PH, BRASS * 0.6, height=-0.5)
cv.rect(PW - 4, 0, PW, PH, BRASS * 0.6, height=-0.5)
cv.text("TELLER", 0, 18, 4, np.array([0.12, 0.07, 0.03]), centre_in=(0, PW), height=-1.0)
cv.save("TC_Plate", strength=0.8)
R_PLATE = (0, 0, PW, PH)

# ================================================================ geometry
BARS_L = [-0.575 + 0.0465 * i for i in range(8)]   # x -0.575 .. -0.25
BARS_R = [-x for x in BARS_L]


def make(level):
    p = Part("teller_L%d" % level)
    segs = (8, 6, 4)[level]
    # base ledge, with a moulded front lip
    p.box((-HW, 0.0, -HD), (HW, 0.05, HD + 0.02), "TC_Wood")
    p.box((-HW - 0.01, 0.05, -HD), (HW + 0.01, 0.065, HD + 0.03), "TC_Wood")
    # the brass deal tray in the sill (a shallow dish with a raised lip)
    p.box((-WK, 0.065, -0.10), (WK, 0.072, HD + 0.02), "TC_Brass")
    p.box((-WK, 0.072, HD + 0.01), (WK, 0.082, HD + 0.02), "TC_Brass")
    p.box((-WK, 0.072, -0.10), (-WK + 0.01, 0.082, HD + 0.02), "TC_Brass")
    p.box((WK - 0.01, 0.072, -0.10), (WK, 0.082, HD + 0.02), "TC_Brass")
    # lower wood panels either side of the tray, a brass kick strip on the front
    for s in (-1, 1):
        x0, x1 = (-HW + 0.02, -WK - 0.02) if s < 0 else (WK + 0.02, HW - 0.02)
        p.box((x0, 0.065, -0.04), (x1, WB, 0.04), "TC_Wood")
        p.box((x0 - 0.01, WB - 0.02, -0.05), (x1 + 0.01, WB, 0.05), "TC_Wood")
        p.box((x0, 0.07, 0.04), (x1, 0.085, 0.045), "TC_Brass")
    # pillars at the ends and the wicket jambs, each with a brass cap
    for x0, x1 in ((-HW + 0.01, -HW + 0.08), (HW - 0.08, HW - 0.01), (-WK - 0.04, -WK), (WK, WK + 0.04)):
        top = WT + 0.16 if abs(x0) < 0.3 else H - 0.08
        p.box((x0, 0.065, -0.05), (x1, top, 0.05), "TC_Wood")
    for x0, x1 in ((-HW + 0.005, -HW + 0.085), (HW - 0.085, HW - 0.005)):
        p.box((x0, H - 0.085, -0.055), (x1, H - 0.075, 0.055), "TC_Brass")
    # wicket header: wood panel over the opening, framed by brass strips at the opening edge
    p.box((-WK - 0.04, WT, -0.05), (WK + 0.04, WT + 0.16, 0.05), "TC_Wood")
    p.box((-WK, WT - 0.012, -0.045), (WK, WT, 0.055), "TC_Brass")
    for s in (-1, 1):
        x = s * WK
        p.box((x - 0.006, WB, 0.04), (x + 0.006, WT, 0.055), "TC_Brass")
    # grille bars: brass rods from the sill to the top rail, two horizontal brass rods across
    for xs in (BARS_L, BARS_R):
        for x in xs:
            p.cyl((x, WB - 0.02, 0.0), 0.0065, H - 0.08 - (WB - 0.02), "y", "TC_Brass", segs=segs, caps=(False, False))
        x_lo, x_hi = min(xs) - 0.02, max(xs) + 0.02
        for y in (0.42, 0.62):
            p.cyl((x_lo, y, 0.0), 0.0085, x_hi - x_lo, "x", "TC_Brass", segs=segs, caps=(True, True))
        for x in xs:
            for y in (0.42, 0.62):
                if level < 2:
                    p.cyl((x, y, 0.0105), 0.013, 0.006, "z", "TC_Brass", segs=segs)
    # top rail, moulded, with the nameplate on its front
    p.box((-HW, H - 0.08, -0.07), (HW, H, 0.07), "TC_Wood")
    p.box((-HW - 0.015, H - 0.015, -0.085), (HW + 0.015, H, 0.085), "TC_Wood")
    p.box((-0.15, H - 0.077, 0.07), (0.15, H - 0.002, 0.074), "TC_Plate", regions={"+z": ("TC_Plate", R_PLATE)}, mats={"-z": "TC_Brass", "+x": "TC_Brass", "-x": "TC_Brass", "+y": "TC_Brass", "-y": "TC_Brass"})
    # service bell on the right of the ledge
    if level < 2:
        p.cyl((0.45, 0.065, 0.12), 0.04, 0.012, "y", "TC_Brass", segs=segs)
        p.cyl((0.45, 0.077, 0.12), 0.034, 0.03, "y", "TC_Brass", segs=segs, r2=0.014)
        p.cyl((0.45, 0.107, 0.12), 0.007, 0.012, "y", "TC_Brass", segs=segs)
    return p.finish()


lods = [make(lv) for lv in range(3)]
BOXES = [
    ((-HW, 0.0, -HD), (HW, 0.082, HD + 0.03)),
    ((-HW + 0.01, 0.082, -0.07), (-WK - 0.02, H, 0.07)),
    ((WK + 0.02, 0.082, -0.07), (HW - 0.01, H, 0.07)),
    ((-HW, WT, -0.085), (HW, H, 0.085)),
]
K.export_model("TellerCage", lods, BOXES)

# ================================================================ review renders
K.review_setup()
K.show_only([lods[0]])
K.shot("front.png", (0, 0.4, 0), (0, 0.25, 1), 2.6)
K.shot("three_quarter.png", (0, 0.4, 0), (0.8, 0.45, 1), 2.4)
K.shot("clerk.png", (0, 0.4, 0), (-0.6, 0.5, -1), 2.4)
K.shot("front_close.png", (0.15, 0.3, 0.1), (0.4, 0.3, 1), 1.0)
for lv in (1, 2):
    K.show_only([lods[lv]])
    K.shot("lod%d.png" % lv, (0, 0.4, 0), (0.8, 0.45, 1), 2.4, res=(600, 540))
K.finish("teller-cage")
