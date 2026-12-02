# The stun gun's dart cartridge, modelled and textured in Blender (spec "source": "blender"), no generation credits.
# Run by the generate stage:  blender --background --factory-startup --python model.py -- <job.json>
# A square two-dart cartridge as a late-1980s police stun gun takes it: a yellow polymer shell, a black label band with
# one red stripe, a black front cap with two steel dart tips and a grey base with two contact pins. No text, no brand.
# Stands on Z with the darts pointing up and the base at the bottom; the clean stage keeps that up axis.
# Material ids: 0.0 black, 0.2 grey, 0.4 yellow, 0.6 steel, 0.8 red.
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "fishing-lib"))
import geo
from geo import piece, block, lathe_z, finish

BLACK, GREY, YELLOW, STEEL, RED = 0.0, 0.2, 0.4, 0.6, 0.8
H = 0.0133   # half the square side

shell = piece(YELLOW)
block(shell, -H, H, -H, H, 0.004, 0.040, bevel=0.002, seg=2)

# Label band round the middle, with a red stripe above it.
band = piece(BLACK)
block(band, -H - 0.0003, H + 0.0003, -H - 0.0003, H + 0.0003, 0.012, 0.025, bevel=0.0006, seg=1)
stripe = piece(RED)
block(stripe, -H - 0.0003, H + 0.0003, -H - 0.0003, H + 0.0003, 0.027, 0.0295, bevel=0.0004, seg=1)

# Front cap, two dart collars and the steel dart tips.
cap = piece(BLACK)
block(cap, -H + 0.0004, H - 0.0004, -H + 0.0004, H - 0.0004, 0.040, 0.046, bevel=0.0012, seg=2)
collar = piece(GREY)
tip = piece(STEEL)
for sx in (-1, 1):
    lathe_z(collar, sx * 0.0066, 0.0, [(0.0455, 0.0048), (0.0472, 0.0048)], seg=14)
    lathe_z(tip, sx * 0.0066, 0.0, [(0.0472, 0.0026), (0.0500, 0.0026)], seg=10)

# Grey base with two contact pins.
base = piece(GREY)
block(base, -H + 0.0006, H - 0.0006, -H + 0.0006, H - 0.0006, 0.0, 0.004, bevel=0.0008, seg=1)
pins = piece(STEEL)
for sx in (-1, 1):
    lathe_z(pins, sx * 0.0066, 0.0, [(-0.003, 0.0018), (0.0, 0.0018)], seg=8)

finish("Cartridge", geo.job(), [
    (BLACK, (0.035, 0.035, 0.04), 0.7, 0.0),
    (GREY, (0.20, 0.20, 0.21), 0.6, 0.0),
    (YELLOW, (0.85, 0.64, 0.04), 0.5, 0.0),
    (STEEL, (0.60, 0.60, 0.58), 0.35, 0.9),
    (RED, (0.55, 0.05, 0.04), 0.5, 0.0),
], 0.2, center=True, tile=0.05)
