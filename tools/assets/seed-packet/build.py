# Builds the seed packets (tools/assets/seed-packet/kit.json) in headless Blender:
#   blender --background --factory-startup --python build.py -- <job.json>
# Two models, SeedPacket (cabbage) and TobaccoSeedPacket: a thin paper envelope with a printed front and back (one atlas
# each, US English) and a glued flap on the back. Helpers: tools/assets/pipeline/blender/kitlib.py.
import sys, json, math
import numpy as np

job = json.load(open(sys.argv[sys.argv.index("--") + 1]))
sys.path.insert(0, job["blender_lib"])
import kitlib as K
from kitlib import noise, blur, normal_from_height, save_material, Canvas, Part

kit, out = K.init(job)
L = kit["layout_m"]
HW, HH, HT = L["half_width"], L["half_height"], L["half_thick"]
AW, AH = kit["texture_px"]["atlas"]

# ================================================================ the print atlas (2 px = 1 mm)
CREAM = np.array([0.93, 0.90, 0.80])
GREEN = np.array([0.16, 0.42, 0.20])
BROWN = np.array([0.38, 0.22, 0.10])
GOLD = np.array([0.80, 0.64, 0.20])
INK = np.array([0.12, 0.14, 0.12])
FW, FH = int(HW * 4000), int(HH * 4000)  # 180 x 280
R_FRONT = (0, 0, FW, FH)
R_BACK = (200, 0, FW, FH)
R_FLAP = (0, 300, FW, 70)
R_EDGE = (400, 300, 40, 40)
yy, xx = np.mgrid[0:AH, 0:AW]


def paint_cabbage(cv):
    # a painted savoy cabbage head
    cx, cy = FW / 2, 140
    d = np.hypot(xx - cx, (yy - cy) * 1.1)
    ang = np.arctan2(yy - cy, xx - cx)
    for r, col in ((64, (0.30, 0.52, 0.26)), (52, (0.42, 0.64, 0.32)), (40, (0.55, 0.74, 0.40)), (26, (0.70, 0.84, 0.52))):
        wob = r + 5 * np.sin(ang * 7 + r)
        m = d <= wob
        cv.base[m] = np.array(col) * (1 + noise(AH, AW, 3)[m, None] * 0.05)
    veins = (np.abs(np.sin(ang * 9)) < 0.08) & (d < 60) & (d > 10)
    cv.base[veins] = cv.base[veins] * 0.6 + np.array([0.85, 0.92, 0.75]) * 0.4
    rim = (d > 60) & (d < 66 + 5 * np.sin(ang * 7 + 64))
    cv.base[rim] = cv.base[rim] * 0.7


def paint_tobacco(cv):
    # a painted broad tobacco leaf, tip up and tilted, with a pale midrib and side veins
    cx, cy = FW / 2, 140
    t = math.radians(18)
    u = (xx - cx) * math.cos(t) + (yy - cy) * math.sin(t)     # across the leaf
    v = -(xx - cx) * math.sin(t) + (yy - cy) * math.cos(t)    # along the leaf, + is toward the stalk
    half_len, half_wid = 66.0, 42.0
    s = np.clip(v / half_len, -1, 1)
    # widest a little below the middle, pointed tip (v < 0) and rounded base
    width = half_wid * np.sqrt(np.clip(1 - s ** 2, 0, 1)) * (1.0 + 0.25 * s)
    inside = (np.abs(v) <= half_len) & (np.abs(u) <= width)
    n = noise(AH, AW, 3)
    base = np.array([0.36, 0.52, 0.17])
    tip = np.array([0.55, 0.66, 0.24])
    k = np.clip((s + 1) / 2, 0, 1)[inside, None]
    cv.base[inside] = (tip * (1 - k) + base * k) * (1 + n[inside, None] * 0.06)
    # side veins slanting up from the midrib, then the midrib itself
    side = inside & (np.abs(np.sin((v + np.abs(u) * 0.9) * 0.28)) < 0.10) & (np.abs(u) > 3)
    cv.base[side] = cv.base[side] * 0.65 + np.array([0.80, 0.84, 0.50]) * 0.35
    mid = inside & (np.abs(u) < 3.2)
    cv.base[mid] = np.array([0.85, 0.86, 0.55])
    edge = (np.abs(v) <= half_len + 3) & (np.abs(u) <= width + 3) & ~inside
    cv.base[edge] = cv.base[edge] * 0.75
    # the short stalk
    stalk = (v > half_len - 2) & (v < half_len + 14) & (np.abs(u) < 3)
    cv.base[stalk] = np.array([0.62, 0.55, 0.30])


def print_atlas(mat, title, band, art, lines, season, uniform=False):
    cv = Canvas(AW, AH, CREAM, rough=0.85)
    cv.base *= (1 + noise(AH, AW, 1.5)[:, :, None] * 0.015 + noise(AH, AW, 30)[:, :, None] * 0.02)
    # front: a coloured band with the name, the painted crop, SEEDS and the weight
    x0 = 0
    cv.rect(x0, 0, x0 + FW, 58, band)
    cv.rect(x0, 58, x0 + FW, 62, GOLD)
    cv.text(title, 0, 16, 3, CREAM, centre_in=(x0, x0 + FW))
    art(cv)
    cv.text("SEEDS", 0, 222, 3, band, centre_in=(x0, x0 + FW))
    cv.text("NET WT 2 G", 0, 258, 1, INK, centre_in=(x0, x0 + FW))
    cv.rect(x0, FH - 6, x0 + FW, FH, band)
    # back: the planting guide
    x0 = R_BACK[0]
    cv.rect(x0, 76, x0 + FW, 104, band)   # below the 3.5 cm flap
    cv.text("PLANTING GUIDE", 0, 83, 2, CREAM, centre_in=(x0, x0 + FW))
    for i, s in enumerate(lines):
        cv.text(s, x0 + 12, 114 + i * 17, 2 if (len(s) <= 13 and not uniform) else 1, INK)
    cv.rect(x0 + 12, FH - 40, x0 + FW - 12, FH - 38, INK * 2)
    cv.text(season, x0 + 12, FH - 30, 1, INK)
    cv.rect(x0, FH - 6, x0 + FW, FH, band)
    # the flap: plain cream with a darker glue line
    cv.rect(0, 300, FW, 370, CREAM * 0.96)
    cv.rect(0, 360, FW, 366, CREAM * 0.85)
    cv.rect(R_EDGE[0], R_EDGE[1], R_EDGE[0] + 40, R_EDGE[1] + 40, CREAM * 0.97)
    cv.height = noise(AH, AW, 2) * 0.1
    cv.save(mat, strength=0.6)


print_atlas("SP_Print", "CABBAGE", GREEN, paint_cabbage,
            ["SOW IN SPRING", "OR LATE SUMMER", "DEPTH 1/2 IN", "ROWS 2 FT APART", "WATER WELL", "HARVEST IN", "ABOUT 90 DAYS"],
            "SEASON 1989")
print_atlas("SP_Tobacco", "TOBACCO", BROWN, paint_tobacco,
            ["START IN MARCH", "SET OUT IN MAY", "DEPTH 1/4 IN", "ROWS 3 FT APART", "WATER WELL", "CURE IN LATE", "SUMMER SHADE"],
            "SEASON 1989", uniform=True)


# ================================================================ geometry
def make(level, mat):
    p = Part("seed_L%d" % level)
    edge = (mat, R_EDGE)
    p.box((-HW, -HH, -HT), (HW, HH, HT), mat,
          regions={"+z": (mat, R_FRONT), "-z": (mat, R_BACK), "+x": edge, "-x": edge, "+y": edge, "-y": edge})
    if level == 0:
        # the glued flap folded over the top of the back, 3.5 cm deep
        fz = -HT - 0.0006
        p.quad(mat, (HW, HH - 0.035, fz), (-HW, HH - 0.035, fz), (-HW, HH, fz), (HW, HH, fz), (0, 0, -1), R_FLAP)
    return p.finish()


models = {}
for name, mat in (("SeedPacket", "SP_Print"), ("TobaccoSeedPacket", "SP_Tobacco")):
    models[name] = [make(lv, mat) for lv in range(2)]
    K.export_model(name, models[name], [((-HW, -HH, -HT), (HW, HH, HT))])

K.review_setup(ground=False)
for name, tag in (("SeedPacket", "cabbage"), ("TobaccoSeedPacket", "tobacco")):
    K.show_only([models[name][0]])
    K.shot("%s_front.png" % tag, (0, 0, 0), (0, 0, 1), 0.5, ortho=0.18, res=(600, 700))
    K.shot("%s_back.png" % tag, (0, 0, 0), (0, 0, -1), 0.5, ortho=0.18, res=(600, 700))
    K.shot("%s_three_quarter.png" % tag, (0, 0, 0), (0.6, 0.3, 1), 0.4, res=(700, 700))
K.finish("seed-packet")
