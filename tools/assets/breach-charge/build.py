# Builds the Fence improvised breaching charge (tools/assets/breach-charge/kit.json) in headless Blender:
#   blender --background --factory-startup --python build.py -- <job.json>
# One model, Charge: three paper-wrapped blocks in a triangle, taped, a blasting cap with two leads, a wind-up timer
# and a flat battery. Long axis x, centred on the origin, like the vanilla demo block it replaces.
# Helpers: tools/assets/pipeline/blender/kitlib.py.
import sys, json, math
import numpy as np

job = json.load(open(sys.argv[sys.argv.index("--") + 1]))
sys.path.insert(0, job["blender_lib"])
import kitlib as K
from kitlib import noise, normal_from_height, save_material, plain, Canvas, Part

kit, out = K.init(job)
L = kit["layout_m"]
R, LEN = L["stick_r"], L["stick_len"]
PX = kit["texture_px"]["tile"]
FW, FH = kit["texture_px"]["face"]

# ================================================================ materials
def mat(name, rgb, rough, metal=0.0, grain=0.03, bump=0.15, feature=3, tile=0.2):
    base, r, m, h = plain(PX, rgb, rough, metal, grain, bump, feature)
    save_material(name, base, r, m, normal_from_height(h, 1.0), tile)
    return name

# wrapping paper: kraft with long streaks and creases
base, r, m, h = plain(PX, (0.36, 0.37, 0.24), 0.9, 0.0, 0.05, 0.2, 3)
streak = noise(PX, PX, PX * 0.8, 2)
base = base * (1 + streak[:, :, None] * 0.07)
save_material("BC_Paper", np.clip(base, 0, 1), r, m, normal_from_height(h + streak * 0.2, 1.2), 0.18)
mat("BC_End", (0.74, 0.69, 0.46), 0.8, grain=0.06)                  # the cast yellow face at each block end
mat("BC_Tape", (0.045, 0.045, 0.05), 0.42, grain=0.015, bump=0.08)  # black electrician's tape
mat("BC_Case", (0.13, 0.15, 0.10), 0.55, grain=0.025)               # olive-black plastic timer case
mat("BC_Metal", (0.66, 0.66, 0.64), 0.34, metal=1.0, grain=0.04)    # blasting cap
mat("BC_Red", (0.62, 0.06, 0.05), 0.5, grain=0.015)
mat("BC_Blue", (0.07, 0.11, 0.42), 0.5, grain=0.015)

# the timer face: a white dial with twelve ticks, a long and a short hand and a red alarm mark, on the case plastic
cv = Canvas(FW, FH, np.array([0.13, 0.15, 0.10]), rough=0.55)
R_FACE = (4, 4, 120, 88)
cx, cy = 64, 48
cv.circle(cx, cy, 40, rgb=np.array([0.86, 0.84, 0.76]), rough=0.45)
cv.circle(cx, cy, 40, rgb=np.array([0.55, 0.55, 0.52]), ring=3, metal=1.0, rough=0.35)
for k in range(12):
    a = k * math.pi / 6
    for t in np.linspace(30, 36, 8):
        cv.rect(cx + math.sin(a) * t - 1, cy - math.cos(a) * t - 1, cx + math.sin(a) * t + 1, cy - math.cos(a) * t + 1,
                np.array([0.08, 0.08, 0.08]))
HAND = np.array([0.06, 0.06, 0.06])
for t in range(0, 27):      # long hand to 12:40
    a = math.radians(240)
    cv.rect(cx + math.sin(a) * t - 1, cy - math.cos(a) * t - 1, cx + math.sin(a) * t + 1, cy - math.cos(a) * t + 1, HAND)
for t in range(0, 17):      # short hand to 4
    a = math.radians(120)
    cv.rect(cx + math.sin(a) * t - 1, cy - math.cos(a) * t - 1, cx + math.sin(a) * t + 2, cy - math.cos(a) * t + 2, HAND)
cv.circle(cx, cy, 3, rgb=np.array([0.7, 0.1, 0.08]))
cv.rect(20, 94, 108, 100, np.array([0.7, 0.1, 0.08]))   # the red alarm slider under the dial
cv.height = noise(FH, FW, 2) * 0.05
cv.save("BC_Face", strength=0.5)

# ================================================================ geometry
YC = 0.0                           # centre of the bundle's circumscribed circle (the triangle's centroid)
GAP = 0.0005
SY = math.sqrt(3) * (R + GAP)      # height of the top block above the bottom two
STICK_Y0 = YC - SY / 3             # bottom block centres
sticks = [(-(R + GAP), STICK_Y0), (R + GAP, STICK_Y0), (0.0, STICK_Y0 + SY)]  # (z, y)
TOP_Y = STICK_Y0 + SY + R          # top of the top block
RT = R * 2.19                      # the tape band radius
CASE_Y0, CASE_Y1 = TOP_Y - 0.0003, TOP_Y + 0.0225
X0 = -LEN / 2


def make(level):
    p = Part("charge_L%d" % level)
    segs = 14 if level == 0 else 8
    # three paper-wrapped blocks; the top one pokes a centimetre further out at the cap end, as if hand-stacked
    for i, (z, y) in enumerate(sticks):
        ln = LEN + (0.012 if i == 2 else 0.0)
        p.cyl((X0, y, z), R, ln, "x", "BC_Paper", segs=segs, cap_mat="BC_End")
    # tape: three bands round the bundle
    bands = (-0.085, 0.085) if level else (-0.09, -0.045, 0.085)
    for bx in bands:
        p.cyl((bx, YC, 0.0), RT, 0.022, "x", "BC_Tape", segs=16 if level == 0 else 10, caps=(False, False))
    # blasting cap in the top block's end, with its crimped neck
    cap_x = X0 + LEN + 0.012
    p.cyl((cap_x - 0.002, STICK_Y0 + SY, 0.0), 0.0045, 0.038, "x", "BC_Metal", segs=10 if level == 0 else 6)
    # the timer: olive plastic case with the dial on top, held by a tape band across it
    p.box((-0.03, CASE_Y0, -0.022), (0.03, CASE_Y1, 0.022), "BC_Case", regions={"+y": ("BC_Face", R_FACE)})
    p.cyl((-0.02, CASE_Y1, 0.0), 0.0045, 0.006, "y", "BC_Metal", segs=8, caps=(False, True))  # winding key
    p.box((0.012, CASE_Y1, 0.0155), (0.021, CASE_Y1 + 0.0035, 0.0245), "BC_Red")           # arming button
    p.box((-0.034, CASE_Y0 + 0.012, -0.024), (-0.026, CASE_Y1 - 0.003, 0.024), "BC_Tape")   # tape across the case end
    if level == 0:
        # a flat 9 V battery on the +z side with a tape strap, and the two leads
        by0, by1 = YC - 0.0095, YC + 0.0095
        bz0 = RT - 0.002
        p.box((0.045, by0, bz0), (0.093, by1, bz0 + 0.0165), "BC_Blue")
        p.box((0.0905, by0 + 0.002, bz0 + 0.0165), (0.0925, by1 - 0.002, bz0 + 0.0185), "BC_Metal")
        p.box((0.065, by0 - 0.001, bz0 - 0.001), (0.071, by1 + 0.001, bz0 + 0.0175), "BC_Tape")
        w = 0.0032
        for z, m_ in ((-0.0045, "BC_Red"), (0.0045, "BC_Blue")):
            ex = cap_x + 0.034            # end of the cap
            ytop = STICK_Y0 + SY
            p.box((ex - 0.001, ytop - w / 2, z - w / 2), (ex + 0.007, ytop + w / 2, z + w / 2), m_)
            p.box((ex + 0.004, ytop - w / 2, z - w / 2), (ex + 0.007, CASE_Y0 + 0.008, z + w / 2), m_)
            p.box((0.03, CASE_Y0 + 0.005, z - w / 2), (ex + 0.007, CASE_Y0 + 0.008, z + w / 2), m_)
    return p.finish()


lods = [make(lv) for lv in range(2)]
K.export_model("Charge", lods, [((X0, -RT, -RT), (X0 + LEN + 0.012 + 0.036, CASE_Y1 + 0.004, RT + 0.0165))])

K.review_setup(ground=False)
K.show_only([lods[0]])
K.shot("iso.png", (0.02, 0, 0), (0.55, 0.45, 0.8), 0.6, res=(900, 700))
K.shot("top.png", (0.02, 0, 0), (0, 1, 0.001), 0.6, ortho=0.4, res=(900, 600))
K.shot("front.png", (0.02, 0, 0), (0, 0.1, 1), 0.6, ortho=0.4, res=(900, 500))
K.shot("end.png", (0.02, 0, 0), (1, 0.2, 0.2), 0.6, res=(700, 700))
K.finish("breach-charge")
