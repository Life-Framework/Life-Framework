# Builds the numbered evidence marker (tools/assets/evidence-marker-check/kit.json) in headless Blender:
#   blender --background --factory-startup --python build.py -- <job.json>
# One model, EvidenceMarker: a yellow card folded into a tent, a big 12 and a ruler strip on both slopes. One material,
# EM_Card (the printed card atlas). Helpers: tools/assets/pipeline/blender/kitlib.py. All printed text is US English.
import sys, json, math
import numpy as np

job = json.load(open(sys.argv[sys.argv.index("--") + 1]))
sys.path.insert(0, job["blender_lib"])
import kitlib as K
from kitlib import noise, Canvas, Part, B

kit, out = K.init(job)
L = kit["layout_m"]
HW, HD, TH, T = L["tent_half_width"], L["tent_half_depth"], L["tent_height"], L["tent_thick"]
CW, CH = kit["texture_px"]["card"]

# ================================================================ material
# Card: bright yellow stock, black border, EVIDENCE, a big 12 and a ruler strip. One face region, used on both slopes.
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
cv.text("12", 0, FY + 80, 15, INK, centre_in=(FX, FX + FW))
for i in range(0, 17):  # the ruler: a tick every 10 px, a long one every fifth
    x = FX + 24 + i * 11
    cv.rect(x, FY + 268, x + 2, FY + (292 if i % 4 == 0 else 282), INK)
cv.rect(FX + 24, FY + 292, FX + 24 + 16 * 11 + 2, FY + 294, INK)
cv.height = noise(CH, CW, 2) * 0.05
cv.save("EM_Card", strength=0.4)


# ================================================================ geometry
def tent(part, solid):
    """The tent card: a chevron of two thin slopes, open at both ends, standing on its bottom edges at the origin."""
    x0, x1 = -HW, HW
    L2 = math.hypot(HD, TH)
    n2 = (TH / L2, HD / L2)  # outward normal of the +z slope in (z, y)
    p0 = (HD - T * n2[1], 0 - T * n2[0])
    iy_apex = p0[1] + p0[0] * TH / HD
    iz_base = p0[0] + p0[1] * HD / TH
    if solid:
        iy_apex, iz_base = TH, 0.0
    # the two numbered outer slopes (seen from outside, x runs right on +z and left on -z)
    part.quad("EM_Card", (x0, 0, HD), (x1, 0, HD), (x1, TH, 0), (x0, TH, 0), (0, n2[0], n2[1]), R_FACE)
    part.quad("EM_Card", (x1, 0, -HD), (x0, 0, -HD), (x0, TH, 0), (x1, TH, 0), (0, n2[0], -n2[1]), R_FACE)
    cx, cy = R_PLAIN[0] + 30, R_PLAIN[1] + 30
    uv = (cx / CW, 1 - cy / CH)
    if solid:
        cap = [(HD, 0), (0, TH), (-HD, 0)]
    else:
        cap = [(HD, 0), (0, TH), (-HD, 0), (-iz_base, 0), (0, iy_apex), (iz_base, 0)]
    for xe, nx in ((x1, 1), (x0, -1)):
        pts = [B(xe, y, zz) for zz, y in cap]
        part.face(pts, "EM_Card", want=B(nx, 0, 0), uvs=[uv] * len(pts))
    if solid:
        part.face([B(x0, 0, HD), B(x1, 0, HD), B(x1, 0, -HD), B(x0, 0, -HD)], "EM_Card", want=B(0, -1, 0), uvs=[uv] * 4)
        return
    for sz in (1, -1):
        pts = [B(x0, 0, sz * iz_base), B(x1, 0, sz * iz_base), B(x1, iy_apex, 0), B(x0, iy_apex, 0)]
        part.face(pts, "EM_Card", want=B(0, -n2[0], -sz * n2[1]), uvs=[uv] * 4)
        pts = [B(x0, 0, sz * HD), B(x1, 0, sz * HD), B(x1, 0, sz * iz_base), B(x0, 0, sz * iz_base)]
        part.face(pts, "EM_Card", want=B(0, -1, 0), uvs=[uv] * 4)


def make(level):
    p = Part("marker_L%d" % level)
    tent(p, solid=level > 0)
    return p.finish()


lods = [make(lv) for lv in range(2)]
K.export_model("EvidenceMarker", lods, [((-HW, 0.0, -HD), (HW, TH, HD))])

K.review_setup(ground=True)
K.show_only([lods[0]])
K.shot("three_quarter.png", (0, TH / 2, 0), (0.6, 0.45, 0.9), 0.35, res=(900, 800))
K.shot("tent_front.png", (0, TH / 2, 0), (0, 0.25, 1), 0.3, ortho=0.14, res=(600, 600))
K.shot("tent_back.png", (0, TH / 2, 0), (0, 0.25, -1), 0.3, ortho=0.14, res=(600, 600))
K.shot("end.png", (0, TH / 2, 0), (1, 0.25, 0), 0.3, ortho=0.14, res=(600, 600))
K.finish("evidence-marker-check")
