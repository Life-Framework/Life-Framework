# Builds the honeycomb frame (tools/assets/food-stand-ins/kit.json) in headless Blender:
#   blender --background --factory-startup --python build.py -- <job.json>
# One model, Honeycomb: a wooden frame around a slab of beeswax comb. The comb texture is a hexagon lattice with
# open amber cells and cells capped with pale wax. Helpers: tools/assets/pipeline/blender/kitlib.py.
import sys, json, math
import numpy as np

job = json.load(open(sys.argv[sys.argv.index("--") + 1]))
sys.path.insert(0, job["blender_lib"])
import kitlib as K
from kitlib import noise, blur, normal_from_height, save_material, Part

kit, out = K.init(job)
L = kit["layout_m"]
FX, FZ, BAR, FH, CH = L["frame_half_x"], L["frame_half_z"], L["frame_bar"], L["frame_h"], L["comb_h"]
px = kit["texture_px"]["tile"]
TILE = 0.06  # metres per texture repeat


# ================================================================ materials
def comb_tex():
    # Four hexagons across the tile, two rows of them (the lattice is slightly squashed to fit a square tile).
    yy, xx = np.mgrid[0:px, 0:px]
    a = px / 4.0                      # hexagon centre spacing along x; four rows of them, spaced px / 4 along y
    u, v = xx.astype(float), yy.astype(float)
    best = np.full((px, px), 1e9)
    second = np.full((px, px), 1e9)
    cid = np.zeros((px, px), dtype=int)
    for row in range(-1, 5):
        for col in range(-1, 6):
            cx = col * a + (a / 2 if row % 2 else 0)
            cy = row * (px / 4.0)
            d = np.hypot(u - cx, (v - cy) * 0.866)   # 0.866: undo the stretch so the cells stay regular
            idx = ((row % 4) * 4 + (col % 4))
            better = d < best
            second = np.where(better, best, np.minimum(second, d))
            cid = np.where(better, idx, cid)
            best = np.where(better, d, best)
    edge = np.clip((second - best) / (a * 0.18), 0, 1)       # 0 on a wall, 1 inside a cell
    wall = 1 - edge
    capped = ((cid * 7 + 3) % 10) < 4                         # about 40% of the cells are capped
    cell_t = np.clip(best / (a * 0.5), 0, 1)
    amber = np.array([0.62, 0.42, 0.10])
    deep = np.array([0.40, 0.24, 0.05])
    wax = np.array([0.74, 0.64, 0.40])
    pale = np.array([0.68, 0.54, 0.26])
    open_col = deep[None, None, :] * (1 - cell_t[:, :, None]) + amber[None, None, :] * cell_t[:, :, None]
    cap_col = pale[None, None, :] * (1 - cell_t[:, :, None] * 0.5) + wax[None, None, :] * (cell_t[:, :, None] * 0.5)
    cell = np.where(capped[:, :, None], cap_col, open_col)
    base = cell * edge[:, :, None] + wax[None, None, :] * wall[:, :, None]
    base = base * (1 + noise(px, px, 3)[:, :, None] * 0.04)
    rough = np.where(capped, 0.62, 0.30) * edge + 0.55 * wall
    height = (-0.6 * (1 - cell_t) * edge * (~capped) + 0.5 * wall + 0.1 * capped * edge) + noise(px, px, 2) * 0.03
    return np.clip(base, 0, 1), np.clip(rough, 0.05, 1), normal_from_height(blur(height, 0.8), 1.6)


b, r, n = comb_tex()
save_material("HC_Comb", b, r, 0.0, n, TILE)
wb, wr, wh = K.wood(px, (0.42, 0.31, 0.22), grain_px=5, ring=0.12, along="v", rough=0.7)
save_material("HC_Frame", wb, wr, 0.0, normal_from_height(wh, 1.2), 0.12)


# ================================================================ geometry
def make(level):
    p = Part("honeycomb_L%d" % level)
    # comb slab, filling the opening
    ix, iz = FX - BAR, FZ - BAR
    p.box((-ix, 0.0, -iz), (ix, CH, iz), "HC_Comb")
    # the four frame bars; the two ends run the full depth, the top and bottom bars fit between them
    p.box((-FX, 0.0, -FZ), (-ix, FH, FZ), "HC_Frame")
    p.box((ix, 0.0, -FZ), (FX, FH, FZ), "HC_Frame")
    p.box((-ix, 0.0, -FZ), (ix, FH, -iz), "HC_Frame")
    p.box((-ix, 0.0, iz), (ix, FH, FZ), "HC_Frame")
    if level == 0:
        # a hanging lug on each end bar, like a real frame
        p.box((-FX - 0.012, FH - 0.010, -0.014), (-FX, FH, 0.014), "HC_Frame")
        p.box((FX, FH - 0.010, -0.014), (FX + 0.012, FH, 0.014), "HC_Frame")
    return p.finish()


lods = [make(lv) for lv in range(2)]
K.export_model("Honeycomb", lods, [((-FX, 0.0, -FZ), (FX, FH, FZ))])

K.review_setup()
K.show_only([lods[0]])
K.shot("top.png", (0, 0.02, 0), (0, 1, 0.05), 0.5, ortho=0.22, res=(700, 600))
K.shot("three_quarter.png", (0, 0.02, 0), (0.6, 0.7, 1), 0.45, res=(700, 700))
K.finish("food-stand-ins")
