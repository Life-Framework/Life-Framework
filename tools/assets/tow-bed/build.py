# Builds the 1989 police wrecker body (tools/assets/tow-bed/kit.json) in headless Blender:
#   blender --background --factory-startup --python build.py -- <job.json>
# One model, TowBed: the body that replaces the vanilla green repair box on the Ural4320 tow truck. Vehicle-local
# Enfusion metres, origin of Ural4320_repair. A steel sub-frame and diamond-plate deck, two paint-white side tool boxes
# lettered POLICE TOW with a navy stripe, a headache rack with a roof light bar, a winch drum, a hydraulic boom on a
# pedestal with a sheave head, cable and hook, and a telescoping wheel lift with rubber roller pads behind the deck.
# Helpers: tools/assets/pipeline/blender/kitlib.py. All printed text is US English.
import sys, json, math
import numpy as np

job = json.load(open(sys.argv[sys.argv.index("--") + 1]))
sys.path.insert(0, job["blender_lib"])
import kitlib as K
from kitlib import noise, normal_from_height, save_material, Canvas, Part

kit, out = K.init(job)
L = kit["layout_m"]
HW, DT, DB, ZR, ZF, RT = L["half_width"], L["deck_top"], L["deck_bottom"], L["z_rear"], L["z_front"], L["rack_top"]
px = kit["texture_px"]["tile"]

# ================================================================ materials
WHITE = (0.80, 0.80, 0.78)     # the livery white (tools/livery/rows/police-tow.mjs 0.62 linear)
NAVY = (0.07, 0.12, 0.26)      # the livery navy (0.012 0.03 0.09 linear)

b, r, m, h = K.plain(px, WHITE, 0.45, 0.0, grain=0.012, bump=0.04)
dirt = np.clip(noise(px, px, 70), 0, None) * 0.05
save_material("TB_Paint", np.clip(b * (1 - dirt[:, :, None]), 0, 1), r + dirt, m, normal_from_height(h, 0.2), 1.0)
b, r, m, h = K.plain(256, NAVY, 0.40, 0.0, grain=0.015, bump=0.04)
save_material("TB_Navy", b, r, m, normal_from_height(h, 0.2), 1.0)
b, r, m, h = K.plain(256, (0.16, 0.17, 0.18), 0.55, 0.8, grain=0.03, bump=0.08)
save_material("TB_Steel", b, r, m, normal_from_height(h, 0.3), 0.5)
b, r, m, h = K.plain(128, (0.05, 0.05, 0.05), 0.80, 0.0)
save_material("TB_Rubber", b, r, m, normal_from_height(h, 0.3), 0.5)
b, r, m, h = K.plain(128, (0.30, 0.28, 0.25), 0.50, 0.9, grain=0.04)
save_material("TB_Cable", b, r, m, normal_from_height(h, 0.3), 0.3)
b, r, m, h = K.plain(64, (0.70, 0.08, 0.06), 0.12, 0.0, grain=0.01, bump=0.0)
save_material("TB_Red", b, r, m, normal_from_height(h, 0.1), 0.3)
b, r, m, h = K.plain(64, (0.08, 0.20, 0.75), 0.12, 0.0, grain=0.01, bump=0.0)
save_material("TB_Blue", b, r, m, normal_from_height(h, 0.1), 0.3)

# Diamond plate: raised lozenges, alternate cells turned a quarter, 32 px cells, one repeat = 0.25 m.
P = kit["texture_px"]["plate"]
yy, xx = np.mgrid[0:P, 0:P]
u, v = (xx % 32) / 32.0 - 0.5, (yy % 32) / 32.0 - 0.5
cell = ((xx // 32) + (yy // 32)) % 2
d0 = np.abs(u + v) * 0.5 + np.abs(u - v) * 1.5
d1 = np.abs(u - v) * 0.5 + np.abs(u + v) * 1.5
ridge = (np.where(cell == 0, d0, d1) < 0.26).astype(float)
pb = np.ones((P, P, 3)) * np.array([0.40, 0.41, 0.42]) * (1 + noise(P, P, 20)[:, :, None] * 0.04)
pb = pb * (1 + ridge[:, :, None] * 0.18)
save_material("TB_Plate", np.clip(pb, 0, 1), 0.45 + (1 - ridge) * 0.12, 0.7, normal_from_height(ridge * 0.8, 2.0), 0.25)

# The side tool box face atlas: three roll-up doors with a lift bar each, a navy stripe, POLICE TOW lettering.
SW, SH = kit["texture_px"]["side"]
R_SIDE = (0, 0, SW, SH)
cv = Canvas(SW, SH, np.array(WHITE), rough=0.45)
cv.base *= (1 + noise(SH, SW, 40)[:, :, None] * 0.015)
DARK = np.array([0.42, 0.43, 0.44])
for x0 in (0, SW // 3, 2 * SW // 3):
    cv.rect(x0 + 4, 6, x0 + SW // 3 - 4, 10, DARK, rough=0.6, height=-0.4)                      # door head
    cv.rect(x0 + 4, 8, x0 + 8, 176, DARK, rough=0.6, height=-0.4)                                # left edge seam
    cv.rect(x0 + SW // 3 - 8, 8, x0 + SW // 3 - 4, 176, DARK, rough=0.6, height=-0.4)           # right edge seam
    for ly in range(20, 170, 14):                                                                # roll-up door slats
        cv.rect(x0 + 10, ly, x0 + SW // 3 - 10, ly + 1, np.array([0.70, 0.70, 0.68]), height=-0.2)
    cx = x0 + SW // 6
    cv.rect(cx - 36, 160, cx + 36, 172, np.array([0.62, 0.63, 0.64]), rough=0.3, metal=1.0, height=0.8)   # lift bar
cv.rect(0, 186, SW, 190, np.array(NAVY))
cv.rect(0, 196, SW, SH - 6, np.array(NAVY), rough=0.4)
cv.text("POLICE TOW", 0, 74, 5, np.array(NAVY), centre_in=(SW // 3, 2 * SW // 3), height=0.2)
cv.rect(0, 0, SW, 2, DARK)
cv.save("TB_Side", strength=1.0)


# ================================================================ geometry helpers
def beam(p, za, ya, zb, yb, th, x0, x1, mat):
    # A bar in the z-y plane from (za, ya) to (zb, yb), thickness th, extruded along x from x0 to x1.
    dz, dy = zb - za, yb - ya
    n = math.hypot(dz, dy)
    nz, ny = -dy / n * th / 2, dz / n * th / 2
    p.prism([(za + nz, ya + ny), (zb + nz, yb + ny), (zb - nz, yb - ny), (za - nz, ya - ny)], x0, x1, mat)


def on_boom(t):
    # A point along the boom line from the pedestal pivot (z -1.70, y 1.80) to the sheave (z -3.55, y 2.80).
    return (-1.70 + t * (-3.55 + 1.70), 1.80 + t * (2.80 - 1.80))


def sub_frame(p, level):
    p.box((-HW + 0.03, DB, ZR), (HW - 0.03, DB + 0.10, ZF), "TB_Steel", skip=("+y",))
    p.box((-HW, DB + 0.10, ZR), (HW, DT, ZF), "TB_Plate", mats={"-x": "TB_Steel", "+x": "TB_Steel", "-z": "TB_Steel", "+z": "TB_Steel", "-y": "TB_Steel"})
    for s in (-1, 1):   # side rub rails
        lo, hi = sorted((s * (HW - 0.06), s * HW))
        p.box((lo, DT, ZR), (hi, DT + 0.10, ZF), "TB_Steel", skip=("-y",))
    p.box((-HW, DT, ZR), (HW, DT + 0.10, ZR + 0.07), "TB_Steel", skip=("-y",))      # rear lip
    if level == 0:
        for i in range(6):      # chain and tie-down rings along the rear edge
            x = -1.0 + i * 0.4
            p.cyl((x, DT, ZR + 0.12), 0.035, 0.012, "y", "TB_Steel", segs=8)


def tool_boxes(p, level):
    for s in (-1, 1):
        lo, hi = sorted((s * 0.82, s * 1.24))
        out_side = "+x" if s > 0 else "-x"
        p.box((lo, DT, -3.30), (hi, 1.95, -0.55), "TB_Paint", mats={"-y": "TB_Steel", "+y": "TB_Paint"},
              regions={out_side: ("TB_Side", R_SIDE)})
        if level == 0:   # a steel top rim and a grab handle on the front
            p.box((lo - 0.01, 1.95, -3.31), (hi + 0.01, 1.97, -0.54), "TB_Steel")
            gx = s * 1.20
            p.box((gx - 0.02, 1.40, -0.53), (gx + 0.02, 1.80, -0.49), "TB_Steel")


def rack(p, level):
    for s in (-1, 1):
        lo, hi = sorted((s * 1.12, s * 1.20))
        p.box((lo, DT, 0.42), (hi, RT, 0.56), "TB_Steel")
    p.box((-1.20, RT - 0.08, 0.42), (1.20, RT, 0.56), "TB_Steel")
    p.box((-1.20, 2.10, 0.42), (1.20, 2.18, 0.56), "TB_Steel")
    p.box((-1.12, DT, 0.44), (1.12, 1.62, 0.54), "TB_Navy")                      # the solid headboard
    if level == 2:
        return
    for s in (-1, 1):   # back braces to the deck
        lo, hi = sorted((s * 1.14, s * 1.20))
        beam(p, 0.42, RT - 0.12, -0.28, DT, 0.07, lo, hi, "TB_Steel")
    if level == 0:
        for i in range(-3, 4):      # mesh bars
            x = i * 0.28
            p.box((x - 0.025, 1.62, 0.45), (x + 0.025, 2.10, 0.53), "TB_Steel")
            p.box((x - 0.025, 2.18, 0.45), (x + 0.025, RT - 0.08, 0.53), "TB_Steel")
    # the roof light bar: two lenses on a steel base, small end caps
    p.box((-0.58, RT, 0.20), (0.58, RT + 0.04, 0.52), "TB_Steel")
    p.box((-0.55, RT + 0.04, 0.22), (0.0, RT + 0.15, 0.50), "TB_Red", skip=("-y", "+x"))
    p.box((0.0, RT + 0.04, 0.22), (0.55, RT + 0.15, 0.50), "TB_Blue", skip=("-y", "-x"))
    p.box((-0.58, RT + 0.04, 0.22), (-0.55, RT + 0.15, 0.50), "TB_Steel")
    p.box((0.55, RT + 0.04, 0.22), (0.58, RT + 0.15, 0.50), "TB_Steel")
    p.box((-0.01, RT + 0.04, 0.22), (0.01, RT + 0.15, 0.50), "TB_Steel")


def winch(p, level):
    seg = 12 if level == 0 else 8
    p.box((-0.50, DT, -0.45), (0.50, 1.32, 0.15), "TB_Steel")
    for x0, x1 in ((-0.50, -0.46), (0.46, 0.50)):
        p.box((x0, 1.32, -0.35), (x1, 1.72, 0.10), "TB_Steel")
    p.cyl((-0.46, 1.52, -0.12), 0.14, 0.92, "x", "TB_Steel", segs=seg)
    p.cyl((-0.44, 1.52, -0.12), 0.19, 0.03, "x", "TB_Steel", segs=seg)
    p.cyl((0.41, 1.52, -0.12), 0.19, 0.03, "x", "TB_Steel", segs=seg)
    p.cyl((-0.38, 1.52, -0.12), 0.165, 0.76, "x", "TB_Cable", segs=seg)
    p.cyl((0.50, 1.52, -0.12), 0.09, 0.22, "x", "TB_Navy", segs=seg)           # drive motor


def boom(p, level):
    seg = 12 if level == 0 else 8
    p.box((-0.40, DT, -2.15), (0.40, DT + 0.05, -1.30), "TB_Steel")
    p.box((-0.25, DT + 0.05, -2.05), (0.25, 1.80, -1.40), "TB_Navy")
    # the boom: an outer navy section and a steel telescoping inner one, to the sheave head
    z1, y1 = on_boom(0.74)
    beam(p, -1.70, 1.80, z1, y1, 0.24, -0.14, 0.14, "TB_Navy")
    z2, y2 = on_boom(0.40)
    z3, y3 = on_boom(1.04)
    beam(p, z2, y2, z3, y3, 0.17, -0.10, 0.10, "TB_Steel")
    p.cyl((-0.30, 1.80, -1.70), 0.06, 0.60, "x", "TB_Steel", segs=seg)           # pivot pin
    zs, ys = on_boom(1.06)
    p.cyl((-0.11, ys, zs), 0.11, 0.22, "x", "TB_Steel", segs=seg)                # sheave
    for x0, x1 in ((-0.14, -0.10), (0.10, 0.14)):
        beam(p, z3, y3, zs, ys, 0.30, x0, x1, "TB_Steel")                          # head cheeks
    if level == 2:
        return
    zm, ym = on_boom(0.36)
    for s in (-1, 1):   # two hydraulic rams from the pedestal to a bracket on the boom
        lo, hi = sorted((s * 0.27, s * 0.35))
        beam(p, -1.45, 1.45, zm, ym, 0.10, lo, hi, "TB_Steel")
        blo, bhi = sorted((s * 0.14, s * 0.35))
        p.box((blo, ym - 0.06, zm - 0.06), (bhi, ym + 0.06, zm + 0.06), "TB_Steel")
    # cable: drum top over the sheave, then down to the hook block
    cz = zs
    beam(p, -0.12, 1.69, cz, ys + 0.115, 0.025, -0.012, 0.012, "TB_Cable")
    p.cyl((0.0, 1.90, zs - 0.112), 0.012, ys - 1.90, "y", "TB_Cable", segs=6)
    p.box((-0.06, 1.74, zs - 0.16), (0.06, 1.92, zs - 0.06), "TB_Steel")          # hook block
    if level == 0:
        p.prism([(zs - 0.10, 1.74), (zs - 0.05, 1.66), (zs - 0.01, 1.60), (zs - 0.04, 1.58), (zs - 0.11, 1.62), (zs - 0.15, 1.70)],
                -0.025, 0.025, "TB_Steel")


def wheel_lift(p, level):
    seg = 10 if level == 0 else 6
    for s in (-1, 1):   # the two telescoping arms under the deck and out the back
        lo, hi = sorted((s * 0.24, s * 0.36))
        p.box((lo, 0.78, -4.94), (hi, 0.90, -2.55), "TB_Steel")
    p.box((-0.40, 0.76, -3.60), (0.40, 0.98, -2.55), "TB_Navy", skip=("+y",))     # the sleeve under the deck
    p.box((-1.14, 0.76, -4.94), (1.14, 0.90, -4.82), "TB_Steel")                   # the cross yoke
    for s in (-1, 1):
        for a, b2 in ((0.66, 0.74), (1.06, 1.14)):
            lo, hi = sorted((s * a, s * b2))
            p.box((lo, 0.78, -5.22), (hi, 0.90, -4.56), "TB_Steel")
        lo, hi = sorted((s * 0.74, s * 1.06))
        for z in (-4.62, -5.15):
            p.cyl((lo, 0.84, z), 0.075, hi - lo, "x", "TB_Rubber", segs=seg)
    if level == 0:   # the lift's pivot pin and a hydraulic cylinder to the sleeve
        p.cyl((-0.30, 0.86, -3.60), 0.045, 0.60, "x", "TB_Steel", segs=8)
        p.cyl((-0.06, 0.70, -3.95), 0.045, 1.0, "z", "TB_Steel", segs=8)


def make(level):
    p = Part("TowBed_L%d" % level)
    sub_frame(p, level)
    tool_boxes(p, level)
    rack(p, level)
    winch(p, level)
    boom(p, level)
    wheel_lift(p, level)
    return p.finish()


lods = [make(lv) for lv in range(3)]
boxes = [
    ((-HW, DB, ZR), (HW, DT + 0.02, ZF)),                       # deck
    ((0.82, DT, -3.30), (1.24, 1.95, -0.55)),                   # right tool box
    ((-1.24, DT, -3.30), (-0.82, 1.95, -0.55)),                 # left tool box
    ((-1.20, DT, 0.42), (1.20, RT + 0.15, 0.56)),               # headache rack and light bar
    ((-0.50, DT, -0.45), (0.50, 1.72, 0.15)),                   # winch
    ((-0.40, DT, -2.15), (0.40, 1.82, -1.30)),                  # boom pedestal
]
for t0, t1 in ((0.0, 0.36), (0.36, 0.72), (0.72, 1.08)):        # the boom in three stepped boxes
    za, ya = on_boom(t0)
    zb, yb = on_boom(t1)
    boxes.append(((-0.15, min(ya, yb) - 0.12, min(za, zb) - 0.06), (0.15, max(ya, yb) + 0.12, max(za, zb) + 0.06)))
boxes += [
    ((-0.40, 0.76, -4.94), (0.40, 0.98, -2.55)),               # wheel lift arms and sleeve
    ((-1.14, 0.76, -4.94), (1.14, 0.90, -4.82)),               # cross yoke
    ((-1.14, 0.76, -5.24), (-0.66, 0.92, -4.54)),              # left pads
    ((0.66, 0.76, -5.24), (1.14, 0.92, -4.54)),                # right pads
]
K.export_model("TowBed", lods, boxes)

# ================================================================ review renders
import bpy
K.review_setup()
K.show_only([o for o in bpy.data.objects if o.name == "TowBed_LOD0"])
K.shot("rear_left.png", (0, 1.8, -2.0), (-1, 0.45, -1), 10.0, res=(1100, 800))
K.shot("rear_right.png", (0, 1.8, -2.0), (1, 0.45, -1), 10.0, res=(1100, 800))
K.shot("front_left.png", (0, 1.8, -1.5), (-1, 0.45, 1), 10.0, res=(1100, 800))
K.shot("side_right.png", (0, 1.8, -2.2), (1, 0.05, 0), 12.0, ortho=9.0, res=(1100, 700))
K.shot("rear.png", (0, 1.8, -2.0), (0, 0.05, -1), 12.0, ortho=5.5, res=(900, 700))
K.shot("top.png", (0, 1.0, -2.2), (0, 1, 0.001), 12.0, ortho=8.0, res=(700, 1000))
K.shot("boom_close.png", (0, 2.2, -2.8), (-0.8, 0.5, -1), 5.0, res=(1000, 800))
K.shot("lift_close.png", (0, 1.0, -4.4), (-0.8, 0.5, -1), 4.0, res=(1000, 800))
for lv in (1, 2):
    K.show_only([o for o in bpy.data.objects if o.name == "TowBed_LOD%d" % lv])
    K.shot("lod%d.png" % lv, (0, 1.8, -2.0), (-1, 0.45, -1), 10.0, res=(900, 700))
K.finish("tow-bed")
