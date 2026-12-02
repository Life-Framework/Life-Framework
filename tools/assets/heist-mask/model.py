# The 1989 heist mask, modelled in Blender from the base body's own head (spec "mesh.build"): a flat charcoal-black
# rubber face with eye holes and a mouth slit, painted brows, forehead creases and nose folds. No generation credits,
# no downloaded model, nothing from any film: the plain face of a novelty-shop latex mask. Run by the clothing fit stage:
#   blender --background --factory-startup --python model.py -- <job.json>
# job = { template_blend, out }. Writes <out>/heistmask.blend (objects HeistMask and HeistMask_item), HeistMask_BCR.tif,
# HeistMask_NMO.tif and review_0..2.png. The shared shell code is tools/assets/pipeline/blender/mask_shell.py.
import json, math, os, sys

argv = sys.argv
here = os.path.dirname(os.path.abspath(argv[argv.index("--python") + 1]))
sys.path.insert(0, os.path.join(here, "..", "pipeline", "blender"))
import numpy as np
import mask_shell as M

job = json.load(open(argv[argv.index("--") + 1]))

MOUTH = (0.0, 1.606, 0.024, 0.0065)   # centre x, centre z, half width, half height of the mouth slit
# The outline: centre z and half height. It reaches z 1.558, under the chin (underside z 1.575), so the smoothing that
# pulls the rim in still leaves the whole chin covered; the first cut stopped at 1.571 and showed skin below the mouth.
OVAL_Z, OVAL_H = 1.671, 0.113


def inside(c):
    # a full oval from under the chin to the hairline, ending in front of the ears
    if c.y > -0.002:
        return False
    nx, nz = c.x / 0.084, (c.z - OVAL_Z) / OVAL_H
    return abs(nx) ** 2.6 + abs(nz) ** 2.6 < 1.0


def hole(x, z):
    # a rounded opening a little bigger than each eye, and a slit over the mouth
    for ex, ez in M.EYES:
        nx, nz = (x - ex) / 0.022, (z - ez) / 0.0135
        if abs(nx) ** 2.4 + abs(nz) ** 2.0 < 1.0:
            return True
    mx, mz, hx, hz = MOUTH
    return abs((x - mx) / hx) ** 2.4 + abs((z - mz) / hz) ** 2.0 < 1.0


def paint():
    cv = M.Canvas(base_rgb=(0.022, 0.022, 0.024), rough=0.68)   # charcoal-black latex: a robber's mask must not glow in lamp light
    n = cv.n
    grain = M.value_noise(n, 8, 3) - 0.5
    patch = M.value_noise(n, 80, 5) - 0.5
    cv.rgb *= (1.0 + grain * 0.06 + patch * 0.12)[..., None]
    cv.rough += patch * 0.20 + grain * 0.05
    dark, brow, rim = (0.010, 0.010, 0.011), (0.115, 0.115, 0.120), (0.006, 0.006, 0.007)
    # a heavy flat brow: two thick slightly drooping strokes
    for s in (1, -1):
        pts = [(s * (0.010 + 0.042 * t), 1.722 + 0.006 * math.sin(math.pi * t) - 0.008 * t) for t in np.linspace(0, 1, 14)]
        cv.over(cv.stroke(pts, 0.0058, taper=(1.0, 0.5)), brow, 0.45)
    # three forehead creases, broken in the middle
    for k, z in enumerate((1.742, 1.753, 1.764)):
        for s in (1, -1):
            pts = [(s * (0.010 + 0.040 * t), z + 0.0015 * math.sin(3 * t + k)) for t in np.linspace(0, 1, 12)]
            cv.over(cv.stroke(pts, 0.0024, taper=(0.6, 0.3)), dark, 0.35, -0.2)
    # crow's feet and bags under the holes
    for ex, ez in M.EYES:
        s = 1 if ex > 0 else -1
        for k in range(2):
            pts = [(ex + s * 0.020, ez - 0.004 + 0.003 * k), (ex + s * 0.033, ez - 0.010 + 0.007 * k)]
            cv.over(cv.stroke(pts, 0.0020, taper=(1.0, 0.3)), dark, 0.35)
        bag = [(ex + s * (0.018 - 0.036 * t), ez - 0.016 - 0.003 * math.sin(math.pi * t)) for t in np.linspace(0, 1, 12)]
        cv.over(cv.stroke(bag, 0.0030, taper=(0.6, 0.6)), dark, 0.30)
    # a plain nose: a bridge shadow, a tip, nostrils
    cv.over(cv.ellipse(0.0, 1.640, 0.0085, 0.0065, soft=0.003) * 0.7, (0.150, 0.150, 0.158), 0.45)
    for s in (1, -1):
        cv.over(cv.ellipse(s * 0.0055, 1.633, 0.0022, 0.0015, soft=0.0008), rim, 0.4)
        # nose-to-mouth folds
        pts = [(s * (0.013 + 0.011 * t), 1.640 - 0.034 * t) for t in np.linspace(0, 1, 12)]
        cv.over(cv.stroke(pts, 0.0026, taper=(1.0, 0.3)), dark, 0.35)
        # cheek shading
        cv.over(cv.ellipse(s * 0.050, 1.628, 0.020, 0.014, soft=0.012) * 0.25, (0.095, 0.095, 0.100), 0.6)
    # lips: a pale line each side of the slit
    cv.over(cv.stroke([(-0.028 + 0.056 * t, 1.6155 - 0.0015 * math.sin(math.pi * t)) for t in np.linspace(0, 1, 18)], 0.0034, taper=(0.5, 0.5)), (0.105, 0.080, 0.080), 0.45)
    cv.over(cv.stroke([(-0.026 + 0.052 * t, 1.5965 + 0.0015 * math.sin(math.pi * t)) for t in np.linspace(0, 1, 18)], 0.0034, taper=(0.5, 0.5)), (0.095, 0.072, 0.072), 0.45)
    # a dark rim round every hole where the latex is cut and curls
    for ex, ez in M.EYES:
        d = np.sqrt(((cv.X - ex) / 0.022) ** 2 + ((cv.Z - ez) / 0.0135) ** 2)
        cv.over(1 - M.smooth(1.0, 1.20, d), rim, 0.45)
    mx, mz, hx, hz = MOUTH
    d = np.sqrt(((cv.X - mx) / hx) ** 2 + ((cv.Z - mz) / hz) ** 2)
    cv.over(1 - M.smooth(1.0, 1.35, d), rim, 0.45)
    # the jaw seam: a faint mould line down each side, and a worn edge round the whole oval
    for s in (1, -1):
        pts = [(s * (0.074 - 0.006 * t), 1.690 - 0.115 * t) for t in np.linspace(0, 1, 16)]
        cv.over(cv.stroke(pts, 0.0016, taper=(1.0, 0.4)), (0.085, 0.085, 0.090), 0.40, 0.2)
    scuff = np.clip((M.value_noise(n, 12, 9) - 0.60) * 4, 0, 1)
    ridge = cv.ellipse(0.0, 1.655, 0.020, 0.040, soft=0.02) + cv.ellipse(0.0, 1.735, 0.07, 0.012, soft=0.01)
    cv.over(scuff * np.clip(ridge, 0, 1) * 0.5, (0.200, 0.200, 0.210), 0.5)
    edge = np.clip(1 - ((np.abs(cv.X / 0.084) ** 2.6 + np.abs((cv.Z - OVAL_Z) / OVAL_H) ** 2.6) ** (1 / 2.6)), 0, 1)
    cv.over(1 - M.smooth(0.0, 0.05, edge), (0.078, 0.078, 0.082), 0.5)
    # the elastic strap patch, near black
    px = int(M.STRAP_UV[0] * n)
    cv.rgb[:, : px + 24] = (0.020, 0.020, 0.022)
    cv.rough[:, : px + 24] = 0.85
    cv.height[:] = M.blur(cv.height, 1)
    # Matte latex. At roughness 0.5-0.7 the near-black face showed almost nothing but its specular: worn in daylight the
    # sky reflection was the whole picture and it read as chrome. The black knitted hat it is worn through has BCR
    # roughness 0.80 on average; this maps the base 0.68 to 0.85 and the painted details (0.35-0.6) to 0.72-0.82.
    cv.rough = np.clip(cv.rough * 0.4 + 0.58, 0.72, 0.95)
    return cv


M.build(job, {
    "name": "HeistMask",
    "blend": "heistmask.blend",
    "material": "HeistMask",
    "item_material": "HeistMask_item",
    "inside": inside,
    "hole": hole,
    "smooth_iter": 8,
    "tris": 1800,
    "offset": 0.007,
    "gaps": (0.0055, 0.002),
    "smooth_after": 8,
    "thick": 0.0028,
    "strap": {"z": 1.722, "half": 0.0105, "y_start": -0.016, "offset": 0.0105, "thick": 0.002},
    "paint": paint,
})
