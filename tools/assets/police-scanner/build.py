# Builds the Fence police scanner (tools/assets/police-scanner/kit.json) in headless Blender:
#   blender --background --factory-startup --python build.py -- <job.json>
# One model, PoliceScanner: an upright late-1980s hand-held scanner. Front toward -x (like the stand-in), y up, centred on the body.
# Same axes and size as the Meshy stand-in it replaces. Helpers: tools/assets/pipeline/blender/kitlib.py.
import sys, json, math
import numpy as np

job = json.load(open(sys.argv[sys.argv.index("--") + 1]))
sys.path.insert(0, job["blender_lib"])
import kitlib as K
from kitlib import noise, normal_from_height, save_material, plain, Canvas, Part

kit, out = K.init(job)
L = kit["layout_m"]
X, Z, Y0, Y1, YT = L["x"], L["z"], L["y0"], L["y1"], L["y_top"]
PX = kit["texture_px"]["tile"]
FW, FH = kit["texture_px"]["face"]


# ================================================================ materials
def mat(name, rgb, rough, metal=0.0, grain=0.03, bump=0.15, feature=3, tile=0.2):
    base, r, m, h = plain(PX, rgb, rough, metal, grain, bump, feature)
    save_material(name, base, r, m, normal_from_height(h, 1.0), tile)
    return name


mat("SC_Body", (0.032, 0.033, 0.038), 0.46, grain=0.02, bump=0.18, feature=6)    # black ABS with a fine pebble
mat("SC_Grey", (0.15, 0.155, 0.16), 0.55, grain=0.02, bump=0.1)                    # grey buttons and the back plate
mat("SC_Rubber", (0.016, 0.016, 0.018), 0.82, grain=0.02, bump=0.2, feature=8)    # antenna and knob grip
mat("SC_Metal", (0.62, 0.62, 0.6), 0.32, metal=1.0, grain=0.04)                    # antenna socket and ring

# the front: LCD window with a frequency, mode lamps, a 3 x 4 keypad and a speaker grille
BG = np.array([0.032, 0.033, 0.038])
cv = Canvas(FW, FH, BG, rough=0.46)
cv.height = noise(FH, FW, 6) * 0.04
# LCD bezel and window
cv.rect(18, 22, 238, 112, np.array([0.012, 0.012, 0.014]), rough=0.3, height=-0.5)
cv.rect(26, 30, 230, 104, np.array([0.50, 0.60, 0.36]), rough=0.2, height=-0.7)
cv.rect(26, 30, 230, 40, np.array([0.44, 0.54, 0.31]), rough=0.2)                     # darker status strip
DIG = np.array([0.07, 0.10, 0.05])
cv.text("154.725", 0, 52, 4, DIG, centre_in=(26, 230), height=-0.9)
for i in range(5):                                                                        # signal bars
    h = 3 + i * 2
    cv.rect(36 + i * 8, 36 - h + 4, 41 + i * 8, 40, DIG)
cv.text("CH", 196, 33, 1, DIG)
# mode lamps
for i, rgb in enumerate(((0.55, 0.05, 0.04), (0.60, 0.40, 0.04), (0.08, 0.40, 0.10))):
    cv.circle(52 + i * 76, 132, 7, rgb=np.array(rgb), rough=0.3, height=0.3)
# keypad 3 x 4
KEY = np.array([0.17, 0.175, 0.18])
labels = ("1", "2", "3", "4", "5", "6", "7", "8", "9", "-", "0", "*")
for r in range(4):
    for c in range(3):
        x0, y0 = 24 + c * 72, 156 + r * 46
        accent = labels[r * 3 + c] in ("-", "*")
        rgb = np.array([0.62, 0.28, 0.06]) if labels[r * 3 + c] == "*" else KEY
        cv.rect(x0, y0, x0 + 64, y0 + 36, np.array([0.01, 0.01, 0.012]), height=-0.4)   # recess
        cv.rect(x0 + 3, y0 + 3, x0 + 61, y0 + 33, rgb, rough=0.55, height=0.5)
        cv.text(labels[r * 3 + c], 0, y0 + 11, 2, np.array([0.80, 0.80, 0.78]), centre_in=(x0 + 3, x0 + 61))
# speaker grille
cv.rect(24, 348, 232, 442, np.array([0.115, 0.118, 0.122]), rough=0.5, height=-0.3)
for i in range(9):
    cv.rect(34, 356 + i * 9, 222, 361 + i * 9, np.array([0.0, 0.0, 0.0]), rough=0.3, height=-1.0)
cv.save("SC_Face", strength=0.6)


# ================================================================ geometry
def make(level):
    p = Part("scanner_L%d" % level)
    seg = 14 if level == 0 else 8
    # body with the printed front
    p.box((-X, Y0, -Z), (X, Y1, Z), "SC_Body", regions={"-x": ("SC_Face", (0, 0, FW, FH))})
    # shoulder (the head that carries the antenna and knobs)
    p.box((-X - 0.0006, Y1, -Z - 0.0008), (X + 0.0006, Y1 + 0.012, Z + 0.0008), "SC_Body")
    p.box((-X - 0.0016, Y1 + 0.003, -Z + 0.004), (-X - 0.0006, Y1 + 0.009, Z - 0.004), "SC_Grey")   # trim strip
    # antenna: socket ring, then the rubber whip
    ay = Y1 + 0.012
    p.cyl((0.0, ay, 0.0), 0.0082, 0.004, "y", "SC_Metal", segs=seg)
    p.cyl((0.0, ay + 0.004, 0.0), 0.0058, YT - ay - 0.004, "y", "SC_Rubber", segs=seg, r2=0.0042)
    # two knobs on the shoulder: volume (left) and squelch (right)
    for z, r, h in ((-0.0235, 0.0085, 0.011), (0.0245, 0.0068, 0.009)):
        p.cyl((-0.004, ay, z), r, h, "y", "SC_Grey", segs=seg)
        p.cyl((-0.004, ay + h, z), r - 0.0012, 0.0012, "y", "SC_Rubber", segs=seg)
    # side buttons on the +z side and a back plate with a belt clip (back = +x)
    p.box((-0.008, Y1 - 0.030, Z), (0.003, Y1 - 0.018, Z + 0.0022), "SC_Grey")
    p.box((-0.008, Y1 - 0.046, Z), (0.003, Y1 - 0.036, Z + 0.0022), "SC_Grey")
    p.box((X, Y0 + 0.006, -Z + 0.004), (X + 0.0022, Y1 - 0.012, Z - 0.004), "SC_Grey")
    p.box((X + 0.0022, Y0 + 0.014, -0.010), (X + 0.0048, Y1 - 0.026, 0.010), "SC_Metal")
    if level == 0:
        # ribbed grip on both sides
        for i in range(7):
            y = Y0 + 0.012 + i * 0.0085
            for s in (-1, 1):
                z0 = Z if s > 0 else -Z - 0.0009
                p.box((-0.013, y, z0), (0.013, y + 0.0028, z0 + 0.0009), "SC_Rubber")
        # battery door latch on the back plate
        p.box((X + 0.0022, Y0 + 0.008, -0.006), (X + 0.0034, Y0 + 0.014, 0.006), "SC_Body")
    return p.finish()


lods = [make(lv) for lv in range(2)]
K.export_model("PoliceScanner", lods, [((-X - 0.0016, Y0, -Z - 0.001), (X + 0.005, YT, Z + 0.0022))])

K.review_setup(ground=False)
K.show_only([lods[0]])
K.shot("iso.png", (0.0, 0.0, 0.0), (-0.8, 0.35, 0.7), 0.5, res=(800, 900))
K.shot("front.png", (0.0, 0.0, 0.0), (-1, 0.0, 0.001), 0.5, ortho=0.2, res=(600, 900))
K.shot("back.png", (0.0, 0.0, 0.0), (1, 0.1, 0.3), 0.5, res=(700, 900))
K.shot("side.png", (0.0, 0.0, 0.0), (0.001, 0.0, 1), 0.5, ortho=0.2, res=(600, 900))
K.finish("police-scanner")
