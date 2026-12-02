# Builds the footprint evidence piece (tools/assets/evidence-footprint/kit.json) in headless Blender:
#   blender --background --factory-startup --python build.py -- <job.json>
# One model, EvidenceFootprint: a numbered yellow evidence tent card standing beside a muddy boot print. Two materials:
# EF_Card (the printed card atlas) and EF_Mud (the crowned mud patch with a lugged sole pressed into it).
# Helpers: tools/assets/pipeline/blender/kitlib.py. All printed text is US English.
import sys, json, math
import numpy as np

job = json.load(open(sys.argv[sys.argv.index("--") + 1]))
sys.path.insert(0, job["blender_lib"])
import kitlib as K
from kitlib import noise, blur, normal_from_height, save_material, Canvas, Part, B

kit, out = K.init(job)
L = kit["layout_m"]
PX, TX = L["print_x"], L["tent_x"]
HW, HD, TH, T = L["tent_half_width"], L["tent_half_depth"], L["tent_height"], L["tent_thick"]
CW, CH = kit["texture_px"]["card"]
MW, MH = kit["texture_px"]["mud"]

# ================================================================ the boot print (half widths along z, metres)
KNOT_Z = [-0.150, -0.145, -0.130, -0.105, -0.080, -0.040, -0.005, 0.030, 0.070, 0.100, 0.125, 0.140, 0.148, 0.152]
KNOT_W = [0.000, 0.016, 0.033, 0.037, 0.034, 0.028, 0.026, 0.036, 0.046, 0.048, 0.040, 0.027, 0.012, 0.000]
UX, UZ = 0.07, 0.16  # the mud texture covers x -0.07..0.07, z -0.16..0.16
HEEL_FROM, HEEL_TO = -0.150, -0.072  # the heel block; a gap of bare mud separates it from the sole


def sole_w(z):
    return np.interp(z, KNOT_Z, KNOT_W)


# ================================================================ materials
# Card: bright yellow stock, black border, EVIDENCE, a big 3 and a ruler strip. One face region, used on both slopes.
YEL = np.array([0.98, 0.82, 0.10])
INK = np.array([0.05, 0.05, 0.05])
cv = Canvas(CW, CH, YEL, rough=0.7)
cv.base *= (1 + noise(CH, CW, 1.5)[:, :, None] * 0.018 + noise(CH, CW, 40)[:, :, None] * 0.025)
FX, FY, FW, FH = 0, 0, 220, 320
R_FACE = (FX, FY, FW, FH)
R_PLAIN = (240, 0, 60, 60)  # inner faces, edges and the end caps
cv.rect(R_PLAIN[0], 0, R_PLAIN[0] + 60, 60, YEL * 0.94)
cv.rect(FX + 8, FY + 8, FX + FW - 8, FY + 12, INK)
cv.rect(FX + 8, FY + FH - 12, FX + FW - 8, FY + FH - 8, INK)
cv.rect(FX + 8, FY + 8, FX + 12, FY + FH - 8, INK)
cv.rect(FX + FW - 12, FY + 8, FX + FW - 8, FY + FH - 8, INK)
cv.text("EVIDENCE", 0, FY + 30, 2, INK, centre_in=(FX, FX + FW))
cv.text("3", 0, FY + 80, 20, INK, centre_in=(FX, FX + FW))
for i in range(0, 17):  # the ruler: a tick every 10 px, a long one every fifth
    x = FX + 24 + i * 11
    cv.rect(x, FY + 268, x + 2, FY + (292 if i % 4 == 0 else 282), INK)
cv.rect(FX + 24, FY + 292, FX + 24 + 16 * 11 + 2, FY + 294, INK)
cv.height = noise(CH, CW, 2) * 0.05
cv.save("EF_Card", strength=0.4)

# Mud: wet brown mud with a darker lugged sole pressed in. Image row 0 is the toe (+z); pixel (c, r) is x, z below.
mud = Canvas(MW, MH, (0.33, 0.24, 0.15), rough=0.82)
cc, rr = np.meshgrid(np.arange(MW), np.arange(MH))
x = (cc + 0.5) / MW * 2 * UX - UX
z = UZ - (rr + 0.5) / MH * 2 * UZ
base = mud.base
base *= (1 + noise(MH, MW, 6)[:, :, None] * 0.08 + noise(MH, MW, 25)[:, :, None] * 0.07)
inside = np.abs(x) <= sole_w(z)
heel_gap = (z > HEEL_TO) & (z < HEEL_TO + 0.012)
inside &= ~heel_gap
# lugs: bars across the forepart, chevrons in the heel, a plain bar along the waist
bar = np.mod(z, 0.010) < 0.006
chev = np.mod(z + np.abs(x) * 0.8, 0.0085) < 0.0050
lug = np.where(z < HEEL_TO, chev, bar)
rim = np.abs(x) > sole_w(z) - 0.004
pressed = inside & (lug | rim)
raised = inside & ~(lug | rim)
base[pressed] = np.array([0.15, 0.105, 0.065]) * (1 + noise(MH, MW, 3)[pressed, None] * 0.12)
base[raised] = np.array([0.40, 0.30, 0.19]) * (1 + noise(MH, MW, 3)[raised, None] * 0.08)
# a few dried flecks and wet highlights around the print
fleck = noise(MH, MW, 4) > 1.7
base[fleck & ~inside] *= 1.25
mud.rough[inside] = 0.78
mud.rough[pressed] = 0.7
mud.rough[fleck] = 0.9
mud.height = noise(MH, MW, 5) * 0.08
mud.height[pressed] -= 0.9
mud.height[raised] += 0.25
mud.save("EF_Mud", strength=1.6)


# ================================================================ geometry
def tent(part, solid):
    """The tent card: a chevron of two thin slopes, open at both ends, standing on its bottom edges at x = TX."""
    x0, x1 = TX - HW, TX + HW
    L2 = math.hypot(HD, TH)
    n2 = (TH / L2, HD / L2)  # outward normal of the +z slope in (z, y)
    # outer front line (D, 0) -> (0, H); inner line = outer shifted inward by T along the normal
    p0 = (HD - T * n2[1], 0 - T * n2[0])
    slope = -TH / HD
    iy_apex = p0[1] + p0[0] * TH / HD
    iz_base = p0[0] + p0[1] * HD / TH
    if solid:
        iy_apex, iz_base = TH, 0.0
    plain = ("EF_Card", R_PLAIN)
    face = ("EF_Card", R_FACE)
    # the two numbered outer slopes (seen from outside, x runs right on +z and left on -z)
    part.quad("EF_Card", (x0, 0, HD), (x1, 0, HD), (x1, TH, 0), (x0, TH, 0), (0, n2[0], n2[1]), R_FACE)
    part.quad("EF_Card", (x1, 0, -HD), (x0, 0, -HD), (x0, TH, 0), (x1, TH, 0), (0, n2[0], -n2[1]), R_FACE)
    cx, cy = R_PLAIN[0] + 30, R_PLAIN[1] + 30
    uv = (cx / CW, 1 - cy / CH)
    # end caps: the chevron section at each end
    if solid:
        cap = [(HD, 0), (0, TH), (-HD, 0)]
    else:
        cap = [(HD, 0), (0, TH), (-HD, 0), (-iz_base, 0), (0, iy_apex), (iz_base, 0)]
    for xe, nx in ((x1, 1), (x0, -1)):
        pts = [B(xe, y, zz) for zz, y in cap]
        part.face(pts, "EF_Card", want=B(nx, 0, 0), uvs=[uv] * len(pts))
    if solid:
        part.face([B(x0, 0, HD), B(x1, 0, HD), B(x1, 0, -HD), B(x0, 0, -HD)], "EF_Card", want=B(0, -1, 0), uvs=[uv] * 4)
        return
    # the underside of each slope and the two bottom strips
    for sz in (1, -1):
        pts = [B(x0, 0, sz * iz_base), B(x1, 0, sz * iz_base), B(x1, iy_apex, 0), B(x0, iy_apex, 0)]
        part.face(pts, "EF_Card", want=B(0, -n2[0], -sz * n2[1]), uvs=[uv] * 4)
        pts = [B(x0, 0, sz * HD), B(x1, 0, sz * HD), B(x1, 0, sz * iz_base), B(x0, 0, sz * iz_base)]
        part.face(pts, "EF_Card", want=B(0, -1, 0), uvs=[uv] * 4)


def patch(part, steps):
    """The mud patch: strips along z, three points across (low edge, crown, low edge), uv from the sole's own x, z."""
    zs = np.linspace(-0.158, 0.158, steps + 1)
    rows = []
    for k, zz in enumerate(zs):
        taper = min(1.0, math.sqrt(max(0.0, 0.158 - abs(zz)) / 0.022))
        m = 0.011 + 0.0018 * math.sin(k * 1.7) + 0.0035 * math.sin(k * 0.55 + 1.0)
        w = (float(sole_w(zz)) + m) * taper
        rows.append((float(zz), max(w, 0.0005)))

    def v(xx, yy, zz):
        return B(PX + xx, yy, zz), ((xx + UX) / (2 * UX), (zz + UZ) / (2 * UZ))

    for k in range(steps):
        (za, wa), (zb, wb) = rows[k], rows[k + 1]
        for side in (-1, 1):
            quad = [v(side * wa, 0.0012, za), v(0, 0.0032, za), v(0, 0.0032, zb), v(side * wb, 0.0012, zb)]
            part.face([q[0] for q in quad], "EF_Mud", want=B(0, 1, 0), uvs=[q[1] for q in quad])


def make(level):
    p = Part("footprint_L%d" % level)
    tent(p, solid=level > 0)
    patch(p, 32 if level == 0 else 16)
    return p.finish()


lods = [make(lv) for lv in range(2)]
tent_box = ((TX - HW, 0.0, -HD), (TX + HW, TH, HD))
patch_box = ((PX - 0.065, 0.0, -0.158), (PX + 0.065, 0.004, 0.158))
K.export_model("EvidenceFootprint", lods, [tent_box, patch_box])

K.review_setup(ground=True)
K.show_only([lods[0]])
K.shot("top.png", (0, 0, 0), (0, 1, 0.001), 1.0, ortho=0.40, res=(700, 700))
K.shot("three_quarter.png", (0, 0.02, 0), (0.5, 0.55, 0.9), 0.55, res=(900, 800))
K.shot("tent_front.png", (TX, TH / 2, 0), (0, 0.25, 1), 0.3, ortho=0.14, res=(600, 600))
K.shot("tent_back.png", (TX, TH / 2, 0), (0, 0.25, -1), 0.3, ortho=0.14, res=(600, 600))
K.finish("evidence-footprint")
