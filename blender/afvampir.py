"""
AF Vampir night scope for the AF StG 44 (Blender 5.3).

  blender -b --factory-startup --python blender/afvampir.py -- [tex_size] [nobake] [model]

  model   only build the model and render it on the rifle with its procedural materials (fast check)
  nobake  export the p3d without re-baking the textures

An infrared night sight in the pattern of 1945: a fat image-converter scope with a rubber eyecup, an
infrared lamp in a dish above it, and a power box on the left with a cable up to the lamp. It is an
optic of its own (class AF_VampirOptic, slot weaponOpticsAFStG) and sits on the same rail and the same
proxy as the AF ZF4 scope: the model's origin is the rifle's scope proxy (afstg44_detailed.SCOPE_AT).
The sight's axis is AXIS_Z above that origin, so the objective clears the tangent rear sight.

Writes blender/textures/afvampir_*.png and source/AF_Weapons/afstg44/afvampir.p3d, and preview renders
docs/img/vampir_*.png. The reticle is our own picture (blender/afvampir_reticle.py).
"""
import importlib
import math
import os
import sys

import bmesh
import bpy
from mathutils import Vector

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(HERE)
if HERE not in sys.path:
    sys.path.insert(0, HERE)
import af7_vanguard_detailed as d  # noqa: E402
import afm41_pathfinder_detailed as m41  # noqa: E402
import afstg44_detailed as stg  # noqa: E402

PREFIX = "STGN_"
AXIS_Z = 0.0140                      # the sight's axis above the scope proxy
REAR, FRONT = -0.1200, 0.1300        # ends of the sight along its axis
EYE = -0.1450                        # 'eyescope': the eye, 2.5 cm behind the eyecup
RETICLE_Y, RETICLE_R = -0.0750, 0.0125
APERTURE = 0.0285                    # clear radius of the objective. The sight is a hollow model, so the
#                                      picture is what the eye sees through the far opening: the bore widens
#                                      in a straight line from the eyepiece (BORE_Y, BORE_R) to it and nothing
#                                      stands inside that cone. In game the picture is about 5.9 degrees in
#                                      radius; the reticle's black surround (RETICLE_CLEAR) trims it to 5.1.
BORE_Y, BORE_R = -0.0620, 0.0127
RETICLE_CLEAR = 0.50                 # clear part of the reticle picture, as a share of its half width
LAMP_Z = 0.0980                      # the lamp's axis above the scope proxy
LAMP_R = 0.0450
LAMP_REAR, LAMP_FRONT = 0.0000, 0.0750
BOX_AT = (-0.0370, -0.0150)          # power box: x, y of its centre
ZONES = (
    ((0.0000, REAR, AXIS_Z), (0.0220, 0.0100, 0.0220), 0.80),            # eyecup rim: the face
    ((0.0000, FRONT, AXIS_Z), (0.0340, 0.0080, 0.0340), 0.80),           # objective hood rim
    ((0.0000, LAMP_FRONT, LAMP_Z), (0.0500, 0.0080, 0.0500), 0.90),      # lamp rim: snags on everything
    ((0.0000, 0.0560, AXIS_Z), (0.0300, 0.0100, 0.0300), 0.60),          # focus ring: the fingers
    ((BOX_AT[0], BOX_AT[1], AXIS_Z), (0.0150, 0.0350, 0.0220), 0.50),    # power box: knocks and the sling
)


def _sweep(bm, path, radius, sides=10):
    """A round cable along the points of `path` (open ends are capped)."""
    pts = [Vector(p) for p in path]
    rings = []
    up = Vector((0, 0, 1))
    for i, p in enumerate(pts):
        t = (pts[min(i + 1, len(pts) - 1)] - pts[max(i - 1, 0)]).normalized()
        a = t.cross(up)
        if a.length < 1e-4:
            a = t.cross(Vector((1, 0, 0)))
        a.normalize()
        b = t.cross(a).normalized()
        up = a.cross(t)
        rings.append([bm.verts.new(p + radius * (math.cos(2 * math.pi * k / sides) * a + math.sin(2 * math.pi * k / sides) * b))
                      for k in range(sides)])
    for A, B in zip(rings, rings[1:]):
        for k in range(sides):
            f = bm.faces.new((A[k], A[(k + 1) % sides], B[(k + 1) % sides], B[k]))
            f.smooth = True
    bm.faces.new(rings[0][::-1])
    bm.faces.new(rings[-1])


def _curve(points, steps=10):
    """Catmull-Rom through `points`."""
    P = [Vector(p) for p in points]
    P = [P[0]] + P + [P[-1]]
    out = []
    for i in range(1, len(P) - 2):
        for s in range(steps):
            t = s / steps
            out.append(0.5 * ((2 * P[i]) + (-P[i - 1] + P[i + 1]) * t + (2 * P[i - 1] - 5 * P[i] + 4 * P[i + 1] - P[i + 2]) * t * t
                              + (-P[i - 1] + 3 * P[i] - 3 * P[i + 1] + P[i + 2]) * t ** 3))
    out.append(P[-2])
    return out


def build():
    d.PREFIX = PREFIX
    old_prefix, m41.PREFIX = m41.PREFIX, PREFIX
    A = AXIS_Z
    try:
        d.clean()
        body = d.collection("Body")
        d.collection("Moving")
        memory = d.collection("Memory")
        m_steel = d.material("Steel", (0.010, 0.0105, 0.011), rough=0.40, metal=0.45, bump=0.03, bump_scale=1200,
                             rough_var=0.06, machining=0.03)
        stg._phosphate(m_steel, 9.0, carried=False, zones=ZONES)
        m_black = d.material("Black", (0.004, 0.004, 0.004), rough=0.92, metal=0.0)
        m_rubber = d.material("Rubber", (0.012, 0.012, 0.012), rough=0.78, metal=0.0, bump=0.02, bump_scale=900, rough_var=0.08)
        m_filter = d.material("Filter", (0.014, 0.0012, 0.0012), rough=0.12, metal=0.0, rough_var=0.05)
        m_plate = d.material("Plate", (0.19, 0.15, 0.07), rough=0.45, metal=0.8, rough_var=0.10, scratches=0.3)

        # The sight: hollow, so that the eye looks through it. Outside and inside in two lathes.
        bm = bmesh.new()
        d.bm_lathe(bm, [(-0.0960, 0.0128), (-0.0960, 0.0150), (-0.0640, 0.0150), (-0.0600, 0.0190), (-0.0560, 0.0240),
                        (0.0380, 0.0240), (0.0420, 0.0262), (0.0780, 0.0262), (0.0830, 0.0310), (FRONT, 0.0310),
                        (FRONT, 0.0295), (FRONT - 0.0010, APERTURE + 0.0001)], sides=32, c=(0.0, A), cap=False)
        d.make("Tube", bm, body, m_steel, "Sight body: eyepiece, image-converter housing, objective and its hood.")
        bm = bmesh.new()
        d.bm_lathe(bm, [(FRONT - 0.0010, APERTURE), (BORE_Y, BORE_R), (REAR + 0.0010, BORE_R)], sides=32, c=(0.0, A), cap=False)
        for f in bm.faces:                                                   # facing the axis: seen from inside
            c = f.calc_center_median()
            if f.normal.dot(Vector((c.x, 0.0, c.z - A))) > 0.0:
                f.normal_flip()
        inside = d.make("TubeInside", bm, body, m_black, "Blackened inside of the sight: the eye looks through it.")
        me = inside.data                                                     # d.make turns the normals outwards
        flip = sum(1 for pl in me.polygons if pl.normal.dot(Vector((pl.center.x, 0.0, pl.center.z))) > 0.0) > len(me.polygons) / 2
        if flip:
            me.flip_normals()
        bm = bmesh.new()
        d.bm_lathe(bm, [(REAR + 0.0010, 0.0128), (REAR, 0.0150), (REAR, 0.0205), (REAR + 0.0050, 0.0200), (REAR + 0.0130, 0.0172),
                        (-0.0960, 0.0165), (-0.0960, 0.0128)], sides=32, c=(0.0, A), cap=False)
        d.make("Eyecup", bm, body, m_rubber, "Rubber eyecup.")
        bm = bmesh.new()
        for y in (-0.0440, -0.0320, -0.0200, -0.0080):                       # cooling ribs on the converter housing
            d.bm_lathe(bm, [(y - 0.0022, 0.0240), (y - 0.0016, 0.0254), (y + 0.0016, 0.0254), (y + 0.0022, 0.0240)], sides=32,
                       c=(0.0, A), cap=False)
        d.make("Ribs", bm, body, m_steel, "Ribs round the image-converter housing.")
        bm = bmesh.new()
        d.bm_lathe(bm, [(0.0480, 0.0262), (0.0480, 0.0283), (0.0640, 0.0283), (0.0640, 0.0262)], sides=32, c=(0.0, A), cap=False)
        for k in range(24):                                                  # knurling
            a = 2 * math.pi * k / 24
            d.bm_box(bm, (0.0289 * math.cos(a), 0.0560, A + 0.0289 * math.sin(a)), (0.0016, 0.0130, 0.0012),
                     rot=(0, -math.degrees(a) + 90, 0))
        d.make("FocusRing", bm, body, m_steel, "Knurled focus ring on the objective.", bevel=0.0003)

        # The infrared lamp: a dish with a dark red filter glass, on a post above the sight.
        bm = bmesh.new()
        d.bm_lathe(bm, [(LAMP_REAR, 0.0), (LAMP_REAR, 0.0110), (LAMP_REAR + 0.0050, 0.0200), (LAMP_REAR + 0.0180, 0.0320),
                        (LAMP_REAR + 0.0400, 0.0420), (LAMP_REAR + 0.0560, LAMP_R), (LAMP_FRONT, LAMP_R),
                        (LAMP_FRONT, LAMP_R - 0.0030), (LAMP_FRONT - 0.0040, LAMP_R - 0.0035), (LAMP_FRONT - 0.0040, 0.0)],
                   sides=36, c=(0.0, LAMP_Z))
        d.make("Lamp", bm, body, m_steel, "Infrared lamp housing: a spun dish with a rolled rim.")
        bm = bmesh.new()
        d.bm_lathe(bm, [(LAMP_FRONT - 0.0042, 0.0), (LAMP_FRONT - 0.0042, LAMP_R - 0.0036), (LAMP_FRONT - 0.0030, LAMP_R - 0.0036),
                        (LAMP_FRONT - 0.0026, 0.0)], sides=36, c=(0.0, LAMP_Z))
        d.make("LampFilter", bm, body, m_filter, "Dark red infrared filter glass.")
        bm = bmesh.new()
        d.bm_lathe(bm, [(LAMP_FRONT - 0.0030, LAMP_R - 0.0050), (LAMP_FRONT - 0.0030, LAMP_R - 0.0028), (LAMP_FRONT + 0.0012, LAMP_R - 0.0028),
                        (LAMP_FRONT + 0.0012, LAMP_R - 0.0050)], sides=36, c=(0.0, LAMP_Z), cap=False)
        for k in range(3):                                                   # filter clips
            a = math.radians(90 + 120 * k)
            d.bm_box(bm, ((LAMP_R - 0.0010) * math.cos(a), LAMP_FRONT - 0.0030, LAMP_Z + (LAMP_R - 0.0010) * math.sin(a)),
                     (0.0070, 0.0100, 0.0030), rot=(0, -math.degrees(a) + 90, 0))
        d.make("LampRing", bm, body, m_steel, "Retaining ring and three clips holding the filter.", bevel=0.0004)
        bm = bmesh.new()
        d.bm_lathe(bm, [(LAMP_REAR - 0.0140, 0.0), (LAMP_REAR - 0.0140, 0.0070), (LAMP_REAR - 0.0120, 0.0090), (LAMP_REAR + 0.0010, 0.0090),
                        (LAMP_REAR + 0.0010, 0.0)], sides=16, c=(0.0, LAMP_Z))
        d.make("LampSocket", bm, body, m_black, "Cable socket on the back of the lamp.")
        bm = bmesh.new()
        d.bm_lathe(bm, [(0.0150, 0.0240), (0.0150, 0.0275), (0.0310, 0.0275), (0.0310, 0.0240)], sides=32, c=(0.0, A), cap=False)
        d.bm_box(bm, (0.0, 0.0230, A + 0.0330), (0.0140, 0.0160, 0.0200))                 # post
        d.bm_box(bm, (0.0, 0.0300, LAMP_Z - LAMP_R + 0.0030), (0.0300, 0.0260, 0.0080))   # saddle under the dish
        d.bm_box(bm, (0.0125, 0.0230, A + 0.0300), (0.0030, 0.0120, 0.0100))              # clamp ears
        d.bm_box(bm, (-0.0125, 0.0230, A + 0.0300), (0.0030, 0.0120, 0.0100))
        d.bm_lathe(bm, [(-0.0160, 0.0), (-0.0160, 0.0035), (0.0160, 0.0035), (0.0160, 0.0)], sides=10, axis="X", c=(0.0230, A + 0.0300))
        d.make("LampBracket", bm, body, m_steel, "Clamp ring, post and saddle that carry the lamp.", bevel=0.0006)

        # Power box on the left, with its screw cap, a toggle switch and the cable up to the lamp.
        bx, by = BOX_AT
        bm = bmesh.new()
        d.bm_box(bm, (bx, by, A - 0.0020), (0.0240, 0.0640, 0.0400))
        d.bm_box(bm, (bx + 0.0125, by, A - 0.0020), (0.0050, 0.0140, 0.0200))             # strap to the sight
        d.make("PowerBox", bm, body, m_steel, "Power box: battery and transformer.", bevel=0.0014)
        bm = bmesh.new()
        d.bm_lathe(bm, [(by - 0.0440, 0.0), (by - 0.0440, 0.0090), (by - 0.0420, 0.0105), (by - 0.0320, 0.0105), (by - 0.0320, 0.0)],
                   sides=20, c=(bx, A - 0.0040))
        for k in range(10):
            a = 2 * math.pi * k / 10
            d.bm_box(bm, (bx + 0.0105 * math.cos(a), by - 0.0375, A - 0.0040 + 0.0105 * math.sin(a)), (0.0016, 0.0080, 0.0012),
                     rot=(0, -math.degrees(a) + 90, 0))
        d.make("BoxCap", bm, body, m_steel, "Knurled battery cap.", bevel=0.0003)
        bm = bmesh.new()
        d.bm_lathe(bm, [(A + 0.0180, 0.0), (A + 0.0180, 0.0050), (A + 0.0200, 0.0050), (A + 0.0200, 0.0)], sides=12, axis="Z",
                   c=(bx, by - 0.0150))
        d.bm_lathe(bm, [(A + 0.0200, 0.0), (A + 0.0200, 0.0016), (A + 0.0290, 0.0022), (A + 0.0300, 0.0014), (A + 0.0300, 0.0)], sides=8, axis="Z",
                   c=(bx, by - 0.0150))
        d.make("Switch", bm, body, m_steel, "Toggle switch on top of the power box.")
        d.box("Plate", body, m_plate, (bx - 0.0122, by + 0.0040, A - 0.0020), (0.0006, 0.0300, 0.0180), bevel=0.0002,
              note="Brass data plate on the power box.")
        bm = bmesh.new()
        path = _curve([(bx, by + 0.0200, A + 0.0180), (bx - 0.0020, by + 0.0240, A + 0.0400), (bx + 0.0060, by + 0.0100, A + 0.0640),
                       (-0.0160, -0.0260, LAMP_Z + 0.0060), (-0.0040, LAMP_REAR - 0.0260, LAMP_Z + 0.0020), (0.0, LAMP_REAR - 0.0130, LAMP_Z)])
        _sweep(bm, path, 0.0026)
        d.bm_lathe(bm, [(A + 0.0180, 0.0), (A + 0.0180, 0.0042), (A + 0.0240, 0.0036), (A + 0.0240, 0.0)], sides=10, axis="Z",
                   c=(bx, by + 0.0200))
        d.make("Cable", bm, body, m_rubber, "Rubber cable from the power box to the lamp.")

        # Mount: the same bar as the ZF4's, clamped to the rail on the right of the receiver.
        for nm, y in (("RingRear", -0.0380), ("RingFront", 0.0000)):
            bm = bmesh.new()
            d.bm_lathe(bm, [(y - 0.0060, 0.0240), (y - 0.0060, 0.0270), (y + 0.0060, 0.0270), (y + 0.0060, 0.0240)], sides=32,
                       c=(0.0, A), cap=False)
            d.bm_box(bm, (0.0135, y, -0.0150), (0.0110, 0.0120, 0.0160))
            d.make(nm, bm, body, m_steel, "Mounting ring with its foot on the mount bar.", bevel=0.0006)
        d.box("MountBar", body, m_steel, (0.0150, -0.0190, -0.0235), (0.0080, 0.0700, 0.0050), bevel=0.0008,
              note="Mount bar that clamps to the rail on the receiver.")
        bm = bmesh.new()
        for y in (-0.0380, 0.0000):
            d.bm_lathe(bm, [(0.0190, 0.0), (0.0190, 0.0042), (0.0230, 0.0042), (0.0236, 0.0036), (0.0236, 0.0)], sides=6, axis="X",
                       c=(y, -0.0235), smooth=False)
        d.make("ClampNuts", bm, body, m_steel, "Hex clamp nuts on the mount bar.")
        d.empty("Mem_EyeScope", memory, (0, EYE, A), "'eyescope' - where the eye is when aiming through the sight.")
        d.empty("Mem_CameraDir", memory, (0, EYE + 0.5, A), "'cameradir' - the eye looks from eyescope towards this point.")
    finally:
        m41.PREFIX = old_prefix


def tables():
    exp = importlib.import_module("afstg44_dayz_export")
    ex = exp.ex
    exp._common()
    ex.PREFIX = PREFIX
    ex.ORIGIN_EMPTY = None
    ex.TEX_NAME = "afvampir"
    ex.P3D_FILE = "afvampir"
    ex.P3D_TEXTURE = ex.MOD_DIR + "\\data\\afvampir_co.paa"
    ex.P3D_MATERIAL = ex.MOD_DIR + "\\data\\afvampir.rvmat"
    ex.MASS_KG = 2.3
    ex.SKINS = (("", 0.0),)
    ex.EXTRA_SETS = ()
    ex.BODY_BONE = None
    ex.SELECTIONS = {"LampFilter": "glow"}        # the filter glows while the sight works (AF_VampirOptic.c)
    ex.HIDE_BARREL = ()
    ex.UV_PRIORITY = {"Tube": 1.2, "Lamp": 1.2, "PowerBox": 1.1, "TubeInside": 0.3}
    ex.MEMORY = {"Mem_EyeScope": "eyescope", "Mem_CameraDir": "cameradir"}
    ex.SPEC_VAR, ex.SPEC_CAVITY = 0.60, 0.35
    ex.PROXIES = {}
    ex.GEOMETRY = [((-0.050, REAR, -0.026), (0.028, FRONT, AXIS_Z + 0.028)),
                   ((-0.046, LAMP_REAR - 0.014, LAMP_Z - LAMP_R), (0.046, LAMP_FRONT, LAMP_Z + LAMP_R))]

    # Our own reticle (afvampir_reticle_ca.paa) in the eyepiece, lens glass at both ends (the vanilla
    # lens glass material and its clear texture, by path). Round fans of quads, as on the ZF4.
    def disc(y, r, texture, material, uv_r=0.5, n=12):
        quads = []
        for k in range(n):
            a = [2 * math.pi * (k + t / 2.0) / n + math.pi for t in (0, 1, 2)]
            pts = [(0.0, 0.0)] + [(r * math.cos(t), r * math.sin(t)) for t in a]
            corners = tuple((x, y, AXIS_Z + z) for x, z in pts)
            uvs = tuple((0.5 + uv_r * x / r, 0.5 - uv_r * z / r) for x, z in pts)
            quads.append((corners, uvs, texture, material, 3.0))
        return tuple(quads)
    clear = "dz\\weapons\\attachments\\data\\scope_alpha_clear_ca.paa"
    ex.RAW_QUADS = (disc(RETICLE_Y, RETICLE_R, ex.MOD_DIR + "\\data\\afvampir_reticle_ca.paa", exp.OPTICS + "forceddiffuse.rvmat", 0.5)
                    + disc(REAR + 0.0040, BORE_R - 0.0001, clear, exp.OPTICS + "lensglass_standard.rvmat")
                    + disc(FRONT - 0.0040, APERTURE - 0.0004, clear, exp.OPTICS + "lensglass_standard.rvmat"))
    return ex


def reticle(size=1024):
    """Our own reticle: a pointed post from below and a bar from each side, black on clear glass, and
    black outside the lens circle. Written as blender/textures/afvampir_reticle_ca.png."""
    import numpy as np
    ax = (np.arange(size) + 0.5) / size * 2.0 - 1.0
    x, v = np.meshgrid(ax, ax)                       # v: up (Blender image rows run upwards)
    r = np.sqrt(x * x + v * v)
    px = 2.0 / size

    def soft(dist):                                  # 1 inside (dist < 0), 0 outside, one pixel of blend
        return np.clip(0.5 - dist / px, 0.0, 1.0)
    S = RETICLE_CLEAR                                # everything is drawn inside the clear circle
    post_w = np.where(v < -0.45 * S, 0.026 * S, 0.012 * S)
    post = soft(np.abs(x) - post_w) * soft(v + 0.035 * S)
    tip = soft(np.abs(x) - 0.012 * S * np.clip(-v / (0.035 * S), 0.0, 1.0)) * soft(-v - 0.035 * S) * soft(v)
    bar_h = np.where(np.abs(x) > 0.45 * S, 0.022 * S, 0.010 * S)
    bars = soft(np.abs(v) - bar_h) * soft(0.10 * S - np.abs(x))
    ink = np.maximum.reduce([post, tip, bars, soft(S - r)])
    rgba = np.zeros((size, size, 4), np.float32)
    rgba[..., 3] = ink
    img = bpy.data.images.new("afvampir_reticle", size, size, alpha=True)
    img.pixels.foreach_set(rgba.ravel())
    img.filepath_raw = os.path.join(HERE, "textures", "afvampir_reticle_ca.png")
    img.file_format = "PNG"
    img.save()
    print("WROTE", img.filepath_raw)


def main():
    args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    size = int(args[0]) if args and args[0].isdigit() else 2048
    model_only = "model" in args
    for ob in list(bpy.data.objects):
        bpy.data.objects.remove(ob, do_unlink=True)
    at = Vector(stg.SCOPE_AT)
    scene = bpy.context.scene
    world = bpy.data.worlds.new("VAMP_World")
    world.use_nodes = True
    world.node_tree.nodes["Background"].inputs[0].default_value = (0.55, 0.58, 0.63, 1.0)
    world.node_tree.nodes["Background"].inputs[1].default_value = 0.5
    scene.world = world
    shown = []
    if model_only:
        stg.build()                       # the rifle, to see the sight on it
        build()
        for cname in (PREFIX + "Body",):
            for ob in bpy.data.collections[cname].objects:
                ob.location = ob.location + at
    else:
        reticle()
        build()
        ex = tables()
        ex.REBUILD = build
        lod1 = ex.export(bake="nobake" not in args, tex_size=size)
        for ob in bpy.data.collections[PREFIX + "DayZ"].objects:
            if ob.type == "MESH":
                ob.data.calc_loop_triangles()
                print("DAYZ|%s|verts=%d|tris=%d" % (ob.name, len(ob.data.vertices), len(ob.data.loop_triangles)))
            ob.hide_render = ob is not lod1
        for ob in bpy.data.collections[PREFIX + "Body"].objects:
            ob.hide_render = True
        M = ex.export_matrix()
        at = Vector((0, 0, 0))
        shown = [M]

    def W(p):
        v = Vector(p) + (Vector(stg.SCOPE_AT) if model_only else Vector((0, 0, 0)))
        return (shown[0] @ v) if shown else v

    rig = bpy.data.collections.new("VAMP_Render")
    scene.collection.children.link(rig)
    cam = bpy.data.objects.new("VAMP_Camera", bpy.data.cameras.new("VAMP_Camera"))
    cam.data.clip_start = 0.01
    rig.objects.link(cam)
    scene.camera = cam
    for nm, loc, watts, sz in (("Key", (0.8, 0.5, 0.9), 50, 0.8), ("Fill", (0.8, -0.7, 0.3), 20, 1.2),
                               ("Rim", (-0.8, 0.3, 0.7), 45, 0.7), ("Front", (0.3, 1.0, 0.3), 24, 0.8)):
        ld = bpy.data.lights.new("VAMP_" + nm, "AREA")
        ld.energy, ld.size = watts, sz
        lo = bpy.data.objects.new("VAMP_" + nm, ld)
        lo.location = W(loc)
        lo.rotation_euler = (W((0, 0.0, 0.03)) - lo.location).to_track_quat("-Z", "Y").to_euler()
        rig.objects.link(lo)
    scene.render.engine = "BLENDER_EEVEE"
    scene.render.resolution_x, scene.render.resolution_y = 1600, 900
    try:
        scene.eevee.taa_render_samples = 48
        scene.eevee.use_raytracing = True
    except Exception as e:
        print("EEVEE_OPT", e)
    views = {"right": ((0.75, 0.0, 0.03), (0, 0.0, 0.03), 70), "left": ((-0.75, 0.0, 0.03), (0, 0.0, 0.03), 70),
             "34": ((0.42, 0.50, 0.30), (0, 0.0, 0.04), 60), "left34": ((-0.45, 0.42, 0.28), (0, 0.0, 0.04), 60),
             "rear": ((-0.20, -0.55, 0.22), (0, 0.0, 0.04), 60), "front": ((0.06, 0.70, 0.10), (0, 0.0, 0.04), 70),
             "eye": ((0.0, EYE, AXIS_Z), (0, 0.8, AXIS_Z), 60)}
    if model_only:
        views["rifle"] = ((1.7, 0.08, -0.05), (0, 0.08, -0.07), 70)
        views["shoulder"] = ((0.02, -0.42, 0.06), (0.0, 0.3, 0.0), 24)
    prefix = "vampir_model_" if model_only else "vampir_"
    for name, (loc, tgt, lens) in views.items():
        cam.location = W(loc)
        cam.data.lens = lens
        cam.rotation_euler = (W(tgt) - cam.location).to_track_quat("-Z", "Y").to_euler()
        scene.render.filepath = os.path.join(REPO, "docs", "img", prefix + name + ".png")
        bpy.ops.render.render(write_still=True)
        print("RENDERED", scene.render.filepath)
    if not model_only:
        bpy.ops.wm.save_as_mainfile(filepath=os.path.join(HERE, "afvampir_dayz.blend"))


if __name__ == "__main__":
    main()
