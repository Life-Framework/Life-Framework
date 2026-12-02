# The police stun gun, modelled and textured in Blender (spec "source": "blender"), no generation credits.
# Run by the generate stage:  blender --background --factory-startup --python model.py -- <job.json>
# A late-1980s two-dart stun gun: a boxy black polymer body, a yellow dart cartridge block at the front with two
# dart holes, grey side plates with a yellow warning stripe, a red safety switch on top and a slim raked grip with
# a square trigger guard. No slide, hammer, barrel or sights. No text, no brand.
# Blender axes: X width, Y length (muzzle at +Y), Z up (the grip hangs down). The clean stage fits it to the M9 grip.
# Material ids: 0.0 black polymer, 0.2 grey, 0.4 yellow, 0.6 steel, 0.8 red.
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "fishing-lib"))
import geo
from geo import piece, block, lathe_y, prism, finish

BLACK, GREY, YELLOW, STEEL, RED = 0.0, 0.2, 0.4, 0.6, 0.8

# Body: a long rectangular box.
body = piece(BLACK)
block(body, -0.017, 0.017, -0.080, 0.074, 0.086, 0.140, bevel=0.0025, seg=2)

# Rear cap with a lanyard eye.
cap = piece(GREY)
block(cap, -0.0178, 0.0178, -0.088, -0.078, 0.0875, 0.1385, bevel=0.002, seg=2)
eye = piece(STEEL)
block(eye, -0.0022, 0.0022, -0.095, -0.087, 0.1015, 0.1105, bevel=0.0008, seg=2)

# Front cartridge block, a collar and two dart ports.
collar = piece(GREY)
block(collar, -0.0165, 0.0165, 0.070, 0.0745, 0.0865, 0.1395, bevel=0.0012, seg=2)
cart = piece(YELLOW)
block(cart, -0.0155, 0.0155, 0.0745, 0.102, 0.088, 0.138, bevel=0.0018, seg=2)
ports = piece(BLACK)
tips = piece(STEEL)
for sx in (-1, 1):
    lathe_y(ports, sx * 0.0075, 0.113, [(0.1010, 0.0046), (0.1028, 0.0046)], seg=14)
    lathe_y(tips, sx * 0.0075, 0.113, [(0.1028, 0.0019), (0.1034, 0.0019)], seg=10)

# Side plates, a yellow warning stripe and four screws on each side.
plates = piece(GREY)
stripe = piece(YELLOW)
screws = piece(STEEL)
for sx in (-1, 1):
    x0, x1 = sorted((sx * 0.0165, sx * 0.0186))
    block(plates, x0, x1, -0.020, 0.066, 0.092, 0.134, bevel=0.0008, seg=1)
    s0, s1 = sorted((sx * 0.0186, sx * 0.0192))
    block(stripe, s0, s1, -0.012, 0.058, 0.108, 0.118, bevel=0.0003, seg=1)
    for y in (-0.016, 0.062):
        for z in (0.096, 0.130):
            block(screws, s0, s1, y - 0.0016, y + 0.0016, z - 0.0016, z + 0.0016, bevel=0.0004, seg=1)

# Safety switch on top, behind the middle and off to the right so the aim line over the centre stays clear.
sw = piece(RED)
block(sw, 0.006, 0.0125, -0.052, -0.036, 0.1395, 0.1445, bevel=0.0012, seg=2)

# Grip: a slim raked slab with grey side plates and a base cap.
grip = piece(BLACK)
prism(grip, [(-0.026, 0.092), (-0.080, 0.092), (-0.090, 0.0), (-0.044, 0.0)], "x", -0.0145, 0.0145)
gp = piece(GREY)
for sx in (-1, 1):
    a, b = sorted((sx * 0.0145, sx * 0.0153))
    prism(gp, [(-0.032, 0.078), (-0.077, 0.078), (-0.085, 0.014), (-0.047, 0.014)], "x", a, b)
base = piece(GREY)
block(base, -0.0155, 0.0155, -0.0915, -0.0425, 0.0, 0.007, bevel=0.0012, seg=2)

# Trigger guard (a square loop under the body) and the trigger.
guard = piece(BLACK)
block(guard, -0.0025, 0.0025, 0.006, 0.012, 0.064, 0.090, bevel=0.0006, seg=1)
block(guard, -0.0025, 0.0025, -0.032, 0.012, 0.064, 0.070, bevel=0.0006, seg=1)
trig = piece(STEEL)
block(trig, -0.0025, 0.0025, -0.020, -0.0145, 0.068, 0.0885, bevel=0.0008, seg=1)

finish("Taser", geo.job(), [
    (BLACK, (0.035, 0.035, 0.04), 0.7, 0.0),
    (GREY, (0.20, 0.20, 0.21), 0.6, 0.0),
    (YELLOW, (0.85, 0.64, 0.04), 0.5, 0.0),
    (STEEL, (0.60, 0.60, 0.58), 0.35, 0.9),
    (RED, (0.55, 0.05, 0.04), 0.5, 0.0),
], 0.45, center=True, tile=0.15)
