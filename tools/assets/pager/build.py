# Builds the Comms pager (tools/assets/pager/kit.json) in headless Blender:
#   blender --background --factory-startup --python build.py -- <job.json>
# One model, Pager: a late-1980s clip-on numeric pager. Front toward -x (like the stand-in), y up, centred on the box.
# Same axes and size as the Meshy stand-in it replaces. Helpers: tools/assets/pipeline/blender/kitlib.py.
import sys, json, math
import numpy as np

job = json.load(open(sys.argv[sys.argv.index("--") + 1]))
sys.path.insert(0, job["blender_lib"])
import kitlib as K
from kitlib import noise, normal_from_height, save_material, plain, Canvas, Part

kit, out = K.init(job)
L = kit["layout_m"]
X0, X1, XB, Z, Y = L["x0"], L["x1"], L["xb"], L["z"], L["y"]
PX = kit["texture_px"]["tile"]
FW, FH = kit["texture_px"]["face"]
FRONT_X = X0 + 0.0006           # the body front; the printed plate stands 0.6 mm proud of it
PZ, PY = 0.0265, 0.035          # half size of the printed front plate


# ================================================================ materials
def mat(name, rgb, rough, metal=0.0, grain=0.03, bump=0.15, feature=3, tile=0.2):
    base, r, m, h = plain(PX, rgb, rough, metal, grain, bump, feature)
    save_material(name, base, r, m, normal_from_height(h, 1.0), tile)
    return name


CREAM = (0.70, 0.67, 0.58)
mat("PG_Body", CREAM, 0.52, grain=0.025, bump=0.2, feature=6)              # cream beige ABS with a fine pebble
mat("PG_Dark", (0.045, 0.045, 0.05), 0.5, grain=0.02, bump=0.1)           # side buttons
mat("PG_Clip", (0.62, 0.62, 0.6), 0.3, metal=1.0, grain=0.04)              # the steel belt clip

# the front: LCD window with a number, three buttons, a lamp and a speaker slot
cv = Canvas(FW, FH, np.array(CREAM), rough=0.52)
cv.height = noise(FH, FW, 6) * 0.04
cv.rect(14, 16, 256, 142, np.array([0.015, 0.015, 0.018]), rough=0.3, height=-0.5)        # LCD bezel
cv.rect(23, 25, 247, 133, np.array([0.50, 0.57, 0.43]), rough=0.2, height=-0.7)           # window
cv.rect(23, 25, 247, 52, np.array([0.45, 0.52, 0.39]), rough=0.2)                        # status strip
DIG = np.array([0.06, 0.085, 0.05])
cv.text("MSG", 32, 32, 2, DIG, height=-0.9)
cv.text("3", 0, 32, 2, DIG, centre_in=(150, 170), height=-0.9)
cv.rect(212, 33, 232, 45, DIG)                                                            # battery frame
cv.rect(214, 35, 228, 43, np.array([0.50, 0.57, 0.43]))
cv.rect(216, 37, 223, 41, DIG)
cv.rect(232, 36, 235, 42, DIG)
cv.text("5550142", 0, 74, 4, DIG, centre_in=(23, 247), height=-1.0)                        # the number
# three buttons: read, light, delete
for i, rgb in enumerate(((0.42, 0.37, 0.28), (0.075, 0.075, 0.08), (0.42, 0.37, 0.28))):
    x0 = 28 + i * 80
    cv.rect(x0, 160, x0 + 66, 206, np.array([0.01, 0.01, 0.012]), height=-0.4)             # recess
    cv.rect(x0 + 3, 163, x0 + 63, 203, np.array(rgb), rough=0.5, height=0.5)
    cv.rect(x0 + 24, 178, x0 + 42, 188, np.array([0.80, 0.78, 0.70]) if i == 1 else np.array([0.16, 0.14, 0.11]))
cv.circle(135, 228, 6, rgb=np.array([0.60, 0.07, 0.05]), rough=0.3, height=0.3)             # message lamp
# speaker slot
cv.rect(40, 258, 230, 340, np.array([0.50, 0.45, 0.34]), rough=0.5, height=-0.3)
for i in range(6):
    cv.rect(52, 266 + i * 12, 218, 272 + i * 12, np.array([0.02, 0.02, 0.02]), rough=0.3, height=-1.0)
cv.save("PG_Face", strength=0.6)


# ================================================================ geometry
def make(level):
    p = Part("pager_L%d" % level)
    seg = 12 if level == 0 else 8
    c = 0.005
    profile = [(-Z + c, -Y), (Z - c, -Y), (Z, -Y + c), (Z, Y - c), (Z - c, Y), (-Z + c, Y), (-Z, Y - c), (-Z, -Y + c)]
    p.prism(profile, FRONT_X, XB, "PG_Body")
    # the printed front plate
    p.box((X0, -PY, -PZ), (FRONT_X, PY, PZ), "PG_Body", regions={"-x": ("PG_Face", (0, 0, FW, FH))})
    # two side buttons on the +z edge
    for y0 in (0.012, -0.006):
        p.box((-0.007, y0, Z), (0.002, y0 + 0.008, Z + 0.0015), "PG_Dark")
    # belt clip: a block at the top, a strap standing 3 mm off the back, a hook lip at the bottom
    p.box((XB, 0.026, -0.011), (XB + 0.0020, 0.036, 0.011), "PG_Clip")
    p.box((XB + 0.0020, -0.034, -0.011), (X1 - 0.0019, 0.036, 0.011), "PG_Clip")
    p.box((XB + 0.0020, -0.036, -0.011), (X1, -0.0335, 0.011), "PG_Clip")
    if level == 0:
        p.box((X1 - 0.0019, -0.022, -0.003), (X1 - 0.0013, 0.024, 0.003), "PG_Clip")       # the spring rib
        # ribbed grip on the +z edge and a battery door seam on the back
        for i in range(5):
            y = -0.026 + i * 0.0045
            p.box((-0.004, y, -Z - 0.0006), (0.006, y + 0.0018, -Z), "PG_Dark")
        p.box((XB, -0.036, 0.013), (XB + 0.0005, -0.024, 0.026), "PG_Dark")                 # battery latch
    return p.finish()


lods = [make(lv) for lv in range(2)]
K.export_model("Pager", lods, [((X0, -Y, -0.030), (X1, Y, 0.030))])

K.review_setup(ground=False)
K.show_only([lods[0]])
K.shot("iso.png", (0.0, 0.0, 0.0), (-0.8, 0.35, 0.7), 0.35, res=(800, 800))
K.shot("front.png", (0.0, 0.0, 0.0), (-1, 0.0, 0.001), 0.5, ortho=0.1, res=(700, 800))
K.shot("back.png", (0.0, 0.0, 0.0), (1, 0.1, 0.3), 0.35, res=(800, 800))
K.shot("side.png", (0.0, 0.0, 0.0), (0.001, 0.0, 1), 0.5, ortho=0.1, res=(700, 800))
K.finish("pager")
