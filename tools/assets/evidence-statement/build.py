# Builds the witness statement evidence piece (tools/assets/evidence-statement/kit.json) in headless Blender:
#   blender --background --factory-startup --python build.py -- <job.json>
# One model, EvidenceStatement: a carbon-copy statement form (white original on top, canary and pink copies below,
# each copy's ledge stepped back 3 mm) folded into a flat packet. One material, ES_Form: the printed front and the
# plain paper edges of the three sheets.
# Helpers: tools/assets/pipeline/blender/kitlib.py. All printed text is US English.
import sys, json, math
import numpy as np

job = json.load(open(sys.argv[sys.argv.index("--") + 1]))
sys.path.insert(0, job["blender_lib"])
import kitlib as K
from kitlib import noise, blur, normal_from_height, save_material, Canvas, Part, B

kit, out = K.init(job)
L = kit["layout_m"]
HW, HD = L["half_width"], L["half_depth"]
LY, LT, STEP = L["layer"], L["top_layer"], L["step"]
FW, FH = kit["texture_px"]["form"]

# ================================================================ the form atlas
PAPER = np.array([0.93, 0.93, 0.89])
CANARY = np.array([0.95, 0.80, 0.30])
PINK = np.array([0.90, 0.50, 0.58])
INK = np.array([0.08, 0.08, 0.10])
RED = np.array([0.70, 0.10, 0.10])
BLUE = np.array([0.30, 0.45, 0.70])

# top face of the white sheet covers z -HD .. HD - 2 steps; its pixel size keeps 2.37 px per mm
TOP_D = 2 * HD - 2 * STEP
R_TOP = (0, 0, FW, int(round(FW * TOP_D / (2 * HW))))  # 512 x 206
R_WHITE = (0, 216, 32, 32)  # plain white edges
R_CANARY = (40, 216, 32, 32)
R_PINK = (80, 216, 32, 32)
R_SPINE = (120, 216, 32, 32)  # the folded spine, a touch darker
TW, TH = R_TOP[2], R_TOP[3]

cv = Canvas(FW, FH, PAPER, rough=0.75)
cv.base *= (1 + noise(FH, FW, 1.5)[:, :, None] * 0.012 + noise(FH, FW, 30)[:, :, None] * 0.02)
cv.rect(R_WHITE[0], R_WHITE[1], R_WHITE[0] + 32, R_WHITE[1] + 32, PAPER * 0.97)
cv.rect(R_CANARY[0], R_CANARY[1], R_CANARY[0] + 32, R_CANARY[1] + 32, CANARY)
cv.rect(R_PINK[0], R_PINK[1], R_PINK[0] + 32, R_PINK[1] + 32, PINK)
cv.rect(R_SPINE[0], R_SPINE[1], R_SPINE[0] + 32, R_SPINE[1] + 32, PAPER * 0.84)

# printed front. Image row 0 is the far (-z, spine) edge: a soft shadow at the fold, then the form.
for r in range(0, 14):
    cv.base[r, :TW] *= 0.82 + 0.18 * (r / 14.0)
cv.rect(10, 20, TW - 10, 23, RED)  # red header rule
cv.text("ORIGINAL", 12, 27, 1, RED)
cv.text("NO. 04127", TW - 66, 27, 1, RED)
cv.text("WITNESS STATEMENT", 0, 40, 3, INK, centre_in=(0, TW))
cv.text("3-PART FORM - PRESS FIRMLY", 0, 66, 1, BLUE, centre_in=(0, TW))
cv.rect(10, 78, TW - 10, 79, RED)
# the fill-in lines: label left of a long ruled line
for y, label, x0, x1 in ((98, "NAME", 14, TW - 14), (120, "DATE", 14, 236), (120, "CASE NO.", 262, TW - 14)):
    cv.text(label, x0, y - 8, 1, INK)
    cv.rect(x0 + 6 * len(label) + 4, y, x1, y + 1, INK * 3)
for y in (140, 158):
    cv.rect(14, y, TW - 14, y + 1, BLUE)
cv.text("X", 14, 168, 2, INK)
cv.rect(34, 181, 236, 182, INK * 3)
cv.text("SIGNATURE OF WITNESS", 34, 186, 1, INK)
# a faint handwritten scrawl on the name line so the packet reads as filled in
for i in range(0, 22):
    xx = 60 + i * 9
    cv.rect(xx, 92 - (i % 3), xx + 4, 94 - (i % 3), np.array([0.12, 0.20, 0.50]))
cv.height = noise(FH, FW, 2) * 0.04
cv.save("ES_Form", strength=0.3)


# ================================================================ geometry
def sheet(part, y0, y1, z0, z1, mats, top_region, edge_region):
    """A thin sheet: top face from top_region (R_TOP or a plain colour), every other face from edge_region."""
    part.box((-HW, y0, z0), (HW, y1, z1), "ES_Form",
             regions={s: ("ES_Form", edge_region) for s in ("+x", "-x", "+z", "-z", "-y")} | {"+y": ("ES_Form", top_region)})


def make(level):
    p = Part("statement_L%d" % level)
    if level == 0:
        # pink (bottom, juts furthest at +z), canary, white (top, printed)
        sheet(p, 0.0, LY, -HD, HD, None, R_PINK, R_PINK)
        sheet(p, LY, 2 * LY, -HD, HD - STEP, None, R_CANARY, R_CANARY)
        sheet(p, 2 * LY, 2 * LY + LT, -HD, HD - 2 * STEP, None, R_TOP, R_WHITE)
    else:
        p.box((-HW, 0.0, -HD), (HW, 2 * LY + LT, HD - STEP), "ES_Form",
              regions={"+y": ("ES_Form", R_TOP), "+x": ("ES_Form", R_WHITE), "-x": ("ES_Form", R_WHITE),
                       "+z": ("ES_Form", R_CANARY), "-z": ("ES_Form", R_WHITE), "-y": ("ES_Form", R_PINK)})
    return p.finish()


lods = [make(lv) for lv in range(2)]
K.export_model("EvidenceStatement", lods, [((-HW, 0.0, -HD), (HW, 2 * LY + LT, HD))])

K.review_setup(ground=True)
K.show_only([lods[0]])
K.shot("top.png", (0, 0, 0), (0, 1, 0.001), 1.0, ortho=0.26, res=(1000, 500))
K.shot("three_quarter.png", (0, 0.003, 0), (0.45, 0.5, 0.9), 0.5, res=(900, 700))
K.shot("ledge.png", (0, 0.003, HD), (0.0, 0.2, 1), 0.3, ortho=0.06, res=(900, 300))
K.finish("evidence-statement")
