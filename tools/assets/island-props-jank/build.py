# Builds the four island props of tools/assets/island-props-jank/kit.json in headless Blender (#6312):
#   blender --background --factory-startup --python build.py -- <job.json>
# Smokehouse (timber smoke shed), StillPress (hand screw press), DryingRack (timber rack with hooks and leaf bundles),
# ButcherLeg (a cured leg of meat). Models are in Enfusion axes (x right, y up, z forward), front is +z.
# Helpers: tools/assets/pipeline/blender/kitlib.py.
import sys, json, math
import numpy as np

job = json.load(open(sys.argv[sys.argv.index("--") + 1]))
sys.path.insert(0, job["blender_lib"])
import kitlib as K
from kitlib import noise, normal_from_height, save_material, Part

kit, out = K.init(job)
L = kit["layout_m"]
px = kit["texture_px"]["tile"]

# ================================================================ materials
def wood(name, rgb, along, grain=8, ring=0.06, rough=0.85, tile=1.0):
    base, r, h = K.wood(px, rgb, grain_px=grain, ring=ring, along=along, rough=rough)
    save_material(name, base, r, 0.0, normal_from_height(h, 0.35), tile)


wood("JK_WoodV", (0.52, 0.42, 0.31), "v", grain=7, ring=0.07)      # weathered boards, grain up the wall
wood("JK_WoodH", (0.52, 0.42, 0.31), "u", grain=7, ring=0.07)      # the same, grain along a rail
wood("JK_WoodDarkV", (0.30, 0.23, 0.17), "v", grain=6, ring=0.06)  # battens, door, posts
wood("JK_WoodDarkH", (0.30, 0.23, 0.17), "u", grain=6, ring=0.06)
wood("JK_ScrewWood", (0.62, 0.48, 0.30), "v", grain=5, ring=0.10, rough=0.7)  # the press screw: pale hardwood

b, r, m, h = K.plain(px, (0.16, 0.16, 0.17), 0.88, 0.0, grain=0.05, bump=0.25, feature=4)
save_material("JK_Roof", b, r, m, normal_from_height(h, 0.9), 1.0)             # tar paper
b, r, m, h = K.plain(px, (0.55, 0.28, 0.20), 0.9, 0.0, grain=0.12, bump=0.5, feature=6)
save_material("JK_Brick", b, r, m, normal_from_height(h, 1.1), 1.0)
b, r, m, h = K.plain(px, (0.46, 0.45, 0.42), 0.92, 0.0, grain=0.08, bump=0.4, feature=3)
save_material("JK_Stone", b, r, m, normal_from_height(h, 0.9), 1.0)            # plinth
b, r, m, h = K.plain(128, (0.10, 0.10, 0.11), 0.55, 0.9, grain=0.05, bump=0.1)
save_material("JK_Iron", b, r, m, normal_from_height(h, 0.4), 0.5)             # hooks, straps, hatch
b, r, m, h = K.plain(128, (0.03, 0.03, 0.03), 0.95, 0.0, grain=0.04)
save_material("JK_Soot", b, r, m, normal_from_height(h, 0.2), 0.5)
b, r, m, h = K.plain(128, (0.62, 0.52, 0.34), 0.95, 0.0, grain=0.08, bump=0.3, feature=8)
save_material("JK_Rope", b, r, m, normal_from_height(h, 0.8), 0.25)            # twine and rope
b, r, m, h = K.plain(px, (0.40, 0.31, 0.16), 0.9, 0.0, grain=0.18, bump=0.5, feature=10)
save_material("JK_Leaf", b, r, m, normal_from_height(h, 0.9), 0.5)             # dried tobacco leaf
b, r, m, h = K.plain(px, (0.14, 0.17, 0.19), 0.35, 0.8, grain=0.05, bump=0.1)
save_material("JK_Tin", b, r, m, normal_from_height(h, 0.3), 0.5)              # the bucket
# the cured leg: a deep red-brown with fat marbling, a pale cut face, bone
ham = np.ones((px, px, 3)) * np.array([0.46, 0.17, 0.12])
mar = noise(px, px, 10, 3)
ham = ham * (1 + noise(px, px, 18)[:, :, None] * 0.12)
ham[mar > 0.9] = np.array([0.78, 0.60, 0.52])
save_material("JK_Ham", np.clip(ham, 0, 1), 0.62 - np.clip(mar, 0, 1) * 0.1, 0.0, normal_from_height(noise(px, px, 6) * 0.2, 0.5), 0.4)
cut = np.ones((128, 128, 3)) * np.array([0.78, 0.36, 0.34]) * (1 + noise(128, 128, 5)[:, :, None] * 0.08)
save_material("JK_Cut", np.clip(cut, 0, 1), 0.45, 0.0, normal_from_height(noise(128, 128, 3) * 0.1, 0.3), 0.3)
fat = np.ones((128, 128, 3)) * np.array([0.88, 0.80, 0.68]) * (1 + noise(128, 128, 4)[:, :, None] * 0.04)
save_material("JK_Fat", np.clip(fat, 0, 1), 0.55, 0.0, normal_from_height(noise(128, 128, 3) * 0.05, 0.2), 0.3)
bone = np.ones((128, 128, 3)) * np.array([0.88, 0.85, 0.76]) * (1 + noise(128, 128, 4)[:, :, None] * 0.04)
save_material("JK_Bone", np.clip(bone, 0, 1), 0.5, 0.0, normal_from_height(noise(128, 128, 3) * 0.05, 0.2), 0.3)


# ================================================================ Smokehouse
def smokehouse(level):
    p = Part("Smokehouse_L%d" % level)
    hx, hz = L["smoke_half_x"], L["smoke_half_z"]
    wy0, wy1 = 0.3, 2.55   # floor and eave height
    t = 0.12
    # stone plinth from the old Shed_03 bottom to the floor
    p.box((-hx - 0.1, -1.0, -hz - 0.1), (hx + 0.1, wy0, hz + 0.1), "JK_Stone")
    # walls: boards run up. The front (+z) has the door and the firebox hatch.
    p.box((-hx, wy0, -hz), (hx, wy1, -hz + t), "JK_WoodV")
    p.box((-hx, wy0, -hz), (-hx + t, wy1, hz), "JK_WoodV")
    p.box((hx - t, wy0, -hz), (hx, wy1, hz), "JK_WoodV")
    p.box((-hx, wy0, hz - t), (hx, wy1, hz), "JK_WoodV")
    # gable ends (a triangle of boards each side) and the roof: two tar-paper slabs and a ridge board
    p.prism([(-hz, wy1), (0.0, 3.4), (hz, wy1)], -hx + 0.01, hx - 0.01, "JK_WoodV")
    for sgn in (-1, 1):
        a, b_ = (-2.05, 0.0) if sgn < 0 else (2.05, 0.0)
        prof = [(a, wy1 - 0.1), (b_, 3.45), (b_, 3.57), (a, wy1 + 0.02)]
        if sgn > 0:
            prof = prof[::-1]
        p.prism(prof, -hx - 0.2, hx + 0.2, "JK_Roof")
    p.box((-hx - 0.2, 3.5, -0.09), (hx + 0.2, 3.62, 0.09), "JK_WoodDarkH")
    # eave beam under the roof edge, corner posts
    for z in (-hz - 0.02, hz + 0.02):
        p.box((-hx - 0.04, wy1 - 0.14, z - 0.06), (hx + 0.04, wy1 - 0.02, z + 0.06), "JK_WoodDarkH")
    for x in (-hx, hx):
        for z in (-hz, hz):
            p.box((x - 0.08, wy0, z - 0.08), (x + 0.08, wy1, z + 0.08), "JK_WoodDarkV")
    # door in the front wall: a plank door in a frame, a Z brace and an iron latch
    dx0, dx1, dy1 = -0.5, 0.5, 2.15
    p.box((dx0 - 0.1, wy0, hz - 0.01), (dx0, dy1 + 0.1, hz + 0.05), "JK_WoodDarkV")
    p.box((dx1, wy0, hz - 0.01), (dx1 + 0.1, dy1 + 0.1, hz + 0.05), "JK_WoodDarkV")
    p.box((dx0 - 0.1, dy1, hz - 0.01), (dx1 + 0.1, dy1 + 0.1, hz + 0.05), "JK_WoodDarkH")
    p.box((dx0, wy0, hz - 0.05), (dx1, dy1, hz + 0.01), "JK_WoodDarkV")
    p.box((dx0, 0.55, hz + 0.01), (dx1, 0.68, hz + 0.05), "JK_WoodH")
    p.box((dx0, 1.80, hz + 0.01), (dx1, 1.93, hz + 0.05), "JK_WoodH")
    p.box((0.30, 1.1, hz + 0.05), (0.40, 1.16, hz + 0.09), "JK_Iron")
    for y in (0.62, 1.86):
        p.box((dx0, y - 0.03, hz + 0.05), (dx0 + 0.35, y + 0.03, hz + 0.07), "JK_Iron")
    # the firebox hatch low in the front wall: black iron plate, a sooted lintel
    p.box((-1.9, wy0 + 0.05, hz - 0.01), (-1.0, wy0 + 0.75, hz + 0.05), "JK_Iron")
    p.box((-1.85, wy0 + 0.10, hz + 0.05), (-1.05, wy0 + 0.70, hz + 0.07), "JK_Soot")
    p.box((-1.5, wy0 + 0.38, hz + 0.07), (-1.4, wy0 + 0.44, hz + 0.13), "JK_Iron")
    p.box((-1.95, wy0 + 0.75, hz - 0.01), (-0.95, wy0 + 1.15, hz + 0.02), "JK_Soot")
    # brick chimney through the ridge, with a cap; the smoke particle sits at y 3.9
    p.box((-0.3, 2.6, -0.3), (0.3, 3.8, 0.3), "JK_Brick")
    p.box((-0.38, 3.8, -0.38), (0.38, 3.9, 0.38), "JK_Stone")
    p.box((-0.18, 3.9, -0.18), (0.18, 3.97, 0.18), "JK_Soot")
    # gable vents (a dark louvred box in each end, level with the smoke space)
    for x in (-hx, hx):
        sx = 1 if x > 0 else -1
        p.box((x - 0.0 + (0.0 if sx > 0 else -0.05), 2.65, -0.3), (x + (0.05 if sx > 0 else 0.0), 3.05, 0.3), "JK_Soot")
        if level == 0:
            for i in range(4):
                y = 2.69 + i * 0.1
                p.box((x + (0.0 if sx > 0 else -0.09), y, -0.34), (x + (0.09 if sx > 0 else 0.0), y + 0.035, 0.34), "JK_WoodDarkH")
    if level == 0:
        # battens over the board joints on the front and back, and fish racks glimpsed through the door gap: none, keep it shut
        for i in range(-4, 5):
            x = i * 0.55
            if dx0 - 0.15 < x < dx1 + 0.15:
                continue
            for z in (hz, -hz):
                s = 1 if z > 0 else -1
                p.box((x - 0.03, wy0, z if s > 0 else z - 0.03), (x + 0.03, wy1, z + 0.03 if s > 0 else z), "JK_WoodDarkV")
    return p.finish()


# ================================================================ StillPress
def still_press(level):
    p = Part("StillPress_L%d" % level)
    seg = 12 if level == 0 else 8
    # the bench: four legs, a stretcher and a plank top (same height as Workbench_01's top, 1.03 m measured by the vanilla)
    for x in (-1.1, 1.0):
        for z in (-0.4, 0.45):
            p.box((x, 0.0, z - 0.05), (x + 0.1, 0.8, z + 0.05), "JK_WoodDarkV")
    p.box((-1.1, 0.25, -0.43), (1.1, 0.33, -0.37), "JK_WoodDarkH")
    p.box((-1.1, 0.25, 0.42), (1.1, 0.33, 0.48), "JK_WoodDarkH")
    p.box((-1.2, 0.8, -0.49), (1.2, 0.92, 0.55), "JK_WoodH")
    # the press frame: two posts and a heavy cross beam
    for x in (-0.45, 0.35):
        p.box((x, 0.92, -0.12), (x + 0.10, 1.62, 0.12), "JK_WoodDarkV")
    p.box((-0.52, 1.50, -0.14), (0.52, 1.70, 0.14), "JK_WoodDarkH")
    # the screw: a long pale column with thread rings, through the beam, ending in a press plate
    p.cyl((-0.05, 1.0, 0.0), 0.05, 0.98, "y", "JK_ScrewWood", segs=seg)
    if level == 0:
        for i in range(10):
            p.cyl((-0.05, 1.12 + i * 0.065, 0.0), 0.066, 0.014, "y", "JK_ScrewWood", segs=seg)
    p.box((-0.3, 0.98, -0.25), (0.2, 1.06, 0.25), "JK_WoodH")  # the press plate
    # the handle bar through the screw head with a knob at each end
    p.cyl((-0.55, 1.88, 0.0), 0.025, 1.0, "x", "JK_WoodDarkH", segs=8)
    for x in (-0.6, 0.45):
        p.cyl((x, 1.88, 0.0), 0.045, 0.15, "x", "JK_WoodDarkH", segs=8)
    # slatted cage around the pressed leaf: corner posts and slats, open at the front for the tray
    for x in (-0.33, 0.18):
        for z in (-0.22, 0.20):
            p.box((x, 0.92, z), (x + 0.03, 1.0, z + 0.03), "JK_WoodDarkV")
    for y in (0.93, 0.97):
        p.box((-0.33, y, -0.22), (0.21, y + 0.025, -0.19), "JK_WoodH")
    # a brick of pressed leaf under the plate
    p.box((-0.27, 0.92, -0.18), (0.14, 0.98, 0.18), "JK_Leaf")
    # drip tray with a spout over the front edge, and a bucket on the bench
    p.box((-0.5, 0.92, 0.30), (0.4, 0.96, 0.52), "JK_Tin")
    p.box((-0.12, 0.90, 0.52), (0.04, 0.95, 0.62), "JK_Tin")
    p.cyl((-0.82, 0.92, 0.1), 0.17, 0.30, "y", "JK_Tin", segs=seg, r2=0.2, caps=(True, False))
    p.cyl((-0.82, 1.22, 0.1), 0.21, 0.02, "y", "JK_Iron", segs=seg, r2=0.21, caps=(False, False))
    # leaf bundles stacked on the right of the bench, tied with twine
    p.cyl((0.75, 0.92, 0.0), 0.14, 0.4, "x", "JK_Leaf", segs=seg)
    p.cyl((0.82, 0.92, 0.0), 0.145, 0.03, "x", "JK_Rope", segs=seg)
    if level == 0:
        p.cyl((0.97, 0.92, 0.0), 0.145, 0.03, "x", "JK_Rope", segs=seg)
    return p.finish()


# ================================================================ DryingRack
def drying_rack(level):
    p = Part("DryingRack_L%d" % level)
    fy, top = L["rack_foot_y"], 2.0
    seg = 8 if level == 0 else 5
    for x in (-1.15, 1.15):
        p.box((x - 0.06, fy, -0.06), (x + 0.06, top, 0.06), "JK_WoodDarkV")     # post
        p.box((x - 0.06, fy, -0.5), (x + 0.06, fy + 0.1, 0.5), "JK_WoodDarkH")  # foot
        p.box((x - 0.04, 1.2, -0.07), (x + 0.04, 1.3, 0.07), "JK_WoodDarkH")    # mid peg
    p.box((-1.22, 1.88, -0.07), (1.22, top, 0.07), "JK_WoodH")                   # top beam
    p.box((-1.15, 1.2, -0.04), (1.15, 1.26, 0.04), "JK_WoodH")                   # mid rail
    # rope line under the top beam, iron hooks on it, leaf bundles hung from alternate hooks
    p.cyl((-1.15, 1.84, 0.0), 0.012, 2.3, "x", "JK_Rope", segs=6, caps=(False, False))
    for i in range(11):
        x = -0.95 + i * 0.19
        p.cyl((x, 1.70, 0.0), 0.007, 0.14, "y", "JK_Iron", segs=5, caps=(False, True))
        p.box((x - 0.012, 1.69, -0.0), (x + 0.012, 1.72, 0.04), "JK_Iron")
        if i % 2 == 0 and level < 2:
            p.cyl((x, 1.05, 0.0), 0.085, 0.66, "y", "JK_Leaf", segs=seg, r2=0.028)
            if level == 0:
                p.cyl((x, 1.62, 0.0), 0.034, 0.025, "y", "JK_Rope", segs=6)
    return p.finish()


# ================================================================ ButcherLeg
def butcher_leg(level):
    p = Part("ButcherLeg_L%d" % level)
    seg = (14, 10, 6)[level]
    cy = 0.125
    prof = [(-0.28, 0.085), (-0.24, 0.112), (-0.14, 0.125), (-0.02, 0.118), (0.10, 0.088), (0.20, 0.054), (0.27, 0.036)]
    for i in range(len(prof) - 1):
        (x0, r0), (x1, r1) = prof[i], prof[i + 1]
        p.cyl((x0, cy, 0.0), r0, x1 - x0, "x", "JK_Ham", segs=seg, r2=r1, caps=(i == 0, False), cap_mat="JK_Cut")
    p.cyl((-0.25, cy, 0.0), 0.11, 0.025, "x", "JK_Fat", segs=seg, r2=0.108, caps=(False, False))  # a fat rind at the cut end
    # the shank bone sticking out with a knuckle
    p.cyl((0.27, cy, 0.0), 0.022, 0.05, "x", "JK_Bone", segs=8)
    p.cyl((0.32, cy, 0.0), 0.034, 0.045, "x", "JK_Bone", segs=8, r2=0.026)
    # twine ties
    for x, r in ((0.08, 0.094), (0.14, 0.071)):
        p.cyl((x, cy, 0.0), r, 0.014, "x", "JK_Rope", segs=seg, caps=(False, False))
    return p.finish()


MODELS = {
    "Smokehouse": (smokehouse, [((-2.7, -1.0, -1.8), (2.7, 3.97, 1.8))]),
    "StillPress": (still_press, [((-1.2, 0.0, -0.49), (1.2, 0.92, 0.62)), ((-0.6, 0.92, -0.25), (0.5, 1.9, 0.25))]),
    "DryingRack": (drying_rack, [((-1.21, -0.772, -0.07), (-1.09, 2.0, 0.07)), ((1.09, -0.772, -0.07), (1.21, 2.0, 0.07)),
                                  ((-1.21, 1.88, -0.07), (1.21, 2.0, 0.07))]),
    "ButcherLeg": (butcher_leg, [((-0.28, 0.0, -0.125), (0.35, 0.25, 0.125))]),
}
for name, (fn, boxes) in MODELS.items():
    K.export_model(name, [fn(lv) for lv in range(3)], boxes)

# ================================================================ review renders
import bpy
K.review_setup()
VIEWS = {
    "Smokehouse": ((0, 1.5, 0), 9.0),
    "StillPress": ((0, 1.0, 0), 4.0),
    "DryingRack": ((0, 0.6, 0), 5.0),
    "ButcherLeg": ((0, 0.12, 0), 1.2),
}
for name, (target, dist) in VIEWS.items():
    K.show_only([o for o in bpy.data.objects if o.name == name + "_LOD0"])
    K.shot(name + "_front.png", target, (0, 0.25, 1), dist)
    K.shot(name + "_three_quarter.png", target, (0.8, 0.45, 1), dist)
    K.shot(name + "_back.png", target, (-0.6, 0.5, -1), dist)
K.finish("island-props-jank")
