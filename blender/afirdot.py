"""
AF IR red dot sight: one sight for every weapon with an optics mount (Blender 5.3).

  blender -b --factory-startup --python blender/afirdot.py -- [tex_size] [nobake] [model]

  model   only build the three mounts side by side and render them (fast check)
  nobake  export the p3d without re-baking the textures (keeps the old LOD 1 and its selections)

A compact tube reflex sight with a small infrared illuminator on top. One item (AF_IRDotOptic) fits
several slots whose proxies sit in different places and frames, so the model holds the sight three
times, each with its own mount, and the script shows the one for the slot it is in (hide_rail,
hide_ak, hide_stg; AF_IRDotOptic.c):

  rail  weaponOptics, weaponOpticsMosin, weaponOpticsHunting: a clamp on the rail or receiver top.
        The proxy origin is the top of the rail; the sight's axis is 39 mm above it (the vanilla tube
        red dot's height, measured in game).
  ak    weaponOpticsAK: a plate on the side rail and an arm over the receiver cover. The proxy
        origin is at the side rail, 8.4 mm left of the rifle's centre line; axis 63.5 mm above it.
  stg   weaponOpticsAFStG (AF StG 44): the ZF4's mount bar; the proxy origin is the sight's axis.

Frames (measured in game, docs/optic_slot_probe.txt): the vanilla proxies expect a sight whose own
frame is x up, y rearward, z left. Our exporter writes x rearward, y up, z right. So the rail and ak
sights are built upright here (x right, y forward, z up) and then turned by VANILLA, which lands
them in the vanilla frame after export; the stg sight stays as built.

Each sight has its own eye point (eyescope, eyescope_ak, eyescope_stg): the game reads 'eyescope',
the script moves the camera for the other two (AF_IRDotCamera.c). The red dot is a clear face in the
tube (dot_rail, dot_ak, dot_stg) that the script lights.

Writes blender/textures/afirdot_*.png and source/AF_Weapons/afoptics/afirdot.p3d, and preview
renders docs/img/irdot_*.png.
"""
import importlib
import math
import os
import sys

import bmesh
import bpy
from mathutils import Matrix, Vector

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(HERE)
if HERE not in sys.path:
    sys.path.insert(0, HERE)
import af7_vanguard_detailed as d  # noqa: E402
import afm41_pathfinder_detailed as m41  # noqa: E402

PREFIX = "IRD_"
VANILLA = Matrix(((-1, 0, 0, 0), (0, 0, -1, 0), (0, -1, 0, 0), (0, 0, 0, 1)))      # upright -> vanilla proxy frame
IDENTITY = Matrix.Identity(4)
BORE = 0.0148                        # clear radius of the tube
# name: (prefix, axis height above the proxy origin, axis offset to the right, eye distance behind the
#        origin, turn, memory point suffix)
MOUNTS = {
    "rail": ("R_", 0.0390, 0.0000, 0.1900, VANILLA, ""),
    "ak": ("A_", 0.0635, 0.0084, 0.1618, VANILLA, "_ak"),
    "stg": ("S_", 0.0000, 0.0000, 0.1800, IDENTITY, "_stg"),
}
SELECTIONS = {}                      # object -> hide_<mount>, filled by build()
MEMORY = {}                          # empty -> memory point name
RAW = []                             # dot and lens faces, filled by build()


def _sight(pre, H, cx, body, mats):
    """The sight itself, upright: axis along y at (cx, H)."""
    m_body, m_black, m_filter = mats
    made = []

    def keep(ob):
        made.append(ob)
        return ob
    bm = bmesh.new()
    d.bm_lathe(bm, [(-0.0310, 0.0165), (-0.0310, 0.0185), (-0.0260, 0.0185), (-0.0240, 0.0170), (0.0240, 0.0170), (0.0260, 0.0185),
                    (0.0310, 0.0185), (0.0310, 0.0165), (0.0300, BORE), (-0.0300, BORE)], sides=32, c=(cx, H), closed=True, cap=False)
    keep(d.make(pre + "Tube", bm, body, m_body, "Sight tube, hollow: the eye looks through it."))
    bm = bmesh.new()
    d.bm_lathe(bm, [(H + 0.0150, 0.0), (H + 0.0150, 0.0065), (H + 0.0240, 0.0065), (H + 0.0252, 0.0055), (H + 0.0252, 0.0)], sides=16,
               axis="Z", c=(cx, 0.0))
    d.bm_lathe(bm, [(cx + 0.0150, 0.0), (cx + 0.0150, 0.0065), (cx + 0.0240, 0.0065), (cx + 0.0252, 0.0055), (cx + 0.0252, 0.0)], sides=16,
               axis="X", c=(0.0, H))
    keep(d.make(pre + "Turrets", bm, body, m_body, "Elevation cap on top, windage cap on the right.", bevel=0.0004))
    bm = bmesh.new()
    d.bm_lathe(bm, [(cx - 0.0290, 0.0), (cx - 0.0290, 0.0085), (cx - 0.0270, 0.0095), (cx - 0.0160, 0.0095), (cx - 0.0160, 0.0)], sides=20,
               axis="X", c=(0.0, H))
    for k in range(10):
        a = 2 * math.pi * k / 10
        d.bm_box(bm, (cx - 0.0215, 0.0098 * math.cos(a), H + 0.0098 * math.sin(a)), (0.0090, 0.0016, 0.0012), rot=(math.degrees(a) + 90, 0, 0))
    keep(d.make(pre + "Knob", bm, body, m_body, "Battery cap and brightness knob on the left.", bevel=0.0003))
    bm = bmesh.new()
    d.bm_lathe(bm, [(-0.0120, 0.0), (-0.0120, 0.0055), (0.0300, 0.0055), (0.0300, 0.0064), (0.0360, 0.0064), (0.0360, 0.0050),
                    (0.0350, 0.0050), (0.0350, 0.0)], sides=16, c=(cx - 0.0135, H + 0.0205))
    d.bm_box(bm, (cx - 0.0125, 0.0080, H + 0.0125), (0.0080, 0.0300, 0.0070))
    keep(d.make(pre + "Illuminator", bm, body, m_body, "Infrared illuminator on its saddle.", bevel=0.0003))
    bm = bmesh.new()
    d.bm_lathe(bm, [(0.0346, 0.0), (0.0346, 0.0049), (0.0352, 0.0049), (0.0352, 0.0)], sides=16, c=(cx - 0.0135, H + 0.0205))
    keep(d.make(pre + "IRLens", bm, body, m_filter, "Dark red lens of the illuminator."))
    keep(d.box(pre + "Base", body, m_body, (cx, 0.0, H - 0.0215), (0.0220, 0.0500, 0.0110), bevel=0.0010,
               note="Base block under the tube."))
    return made


def _hex(bm, x0, x1, y, z, r=0.0050):
    d.bm_lathe(bm, [(x0, 0.0), (x0, r), (x1, r), (x1, 0.0)], sides=6, axis="X", c=(y, z), smooth=False)


def _mount(name, pre, H, cx, body, m_body):
    made = []
    bm = bmesh.new()
    if name == "rail":
        d.bm_box(bm, (0.0, 0.0, 0.0090), (0.0260, 0.0500, 0.0060))                       # riser
        d.bm_box(bm, (0.0, 0.0, 0.0020), (0.0320, 0.0460, 0.0080))                       # clamp body
        for s in (-1, 1):
            d.bm_box(bm, (s * 0.0135, 0.0, -0.0050), (0.0050, 0.0460, 0.0080))           # jaws round the rail
        _hex(bm, 0.0160, 0.0210, 0.0, -0.0020)
        note = "Clamp for a rail or a receiver top."
    elif name == "ak":
        # First in-game run (2026-11-28): the plate sat inside the receiver wall and above the side rail,
        # so it is 4.5 mm further out and 10 mm lower now.
        d.bm_box(bm, (0.0005, 0.0, 0.0350), (0.0380, 0.0600, 0.0045))                    # shelf over the receiver cover
        d.bm_box(bm, (-0.0165, 0.0, 0.0080), (0.0040, 0.0600, 0.0585))                   # arm up the left side
        d.bm_box(bm, (-0.0155, 0.0, -0.0100), (0.0070, 0.0900, 0.0220))                  # plate on the side rail
        d.bm_lathe(bm, [(-0.0270, 0.0), (-0.0270, 0.0060), (-0.0190, 0.0060), (-0.0190, 0.0)], sides=12, axis="X", c=(0.0200, -0.0100))
        note = "Side-rail plate, arm and shelf (AK pattern rifles)."
    else:
        d.bm_box(bm, (0.0120, 0.0, -0.0240), (0.0120, 0.0500, 0.0080))                   # foot
        d.bm_box(bm, (0.0150, -0.0040, -0.0235), (0.0080, 0.0700, 0.0050))               # the ZF4's mount bar
        for y in (-0.0250, 0.0170):
            _hex(bm, 0.0190, 0.0236, y, -0.0235, r=0.0042)
        note = "Foot and mount bar for the AF StG 44's rail."
    made.append(d.make(pre + "Mount", bm, body, m_body, note, bevel=0.0006))
    return made


def _disc(T, cx, y, H, r, texture, material, selections, n=12):
    quads = []
    for k in range(n):
        a = [2 * math.pi * (k + t / 2.0) / n + math.pi for t in (0, 1, 2)]
        pts = [(0.0, 0.0)] + [(r * math.cos(t), r * math.sin(t)) for t in a]
        corners = tuple(tuple(T @ Vector((cx + x, y, H + z))) for x, z in pts)
        uvs = tuple((0.5 + 0.5 * x / r, 0.5 - 0.5 * z / r) for x, z in pts)
        quads.append((corners, uvs, texture, material, 3.0, selections))
    return quads


def build(preview=False):
    """preview=True: the three sights upright and side by side, for the model renders."""
    d.PREFIX = PREFIX
    old_prefix, m41.PREFIX = m41.PREFIX, PREFIX
    SELECTIONS.clear()
    MEMORY.clear()
    del RAW[:]
    optics = "dz\\weapons\\attachments\\optics\\data\\"
    clear = "dz\\weapons\\attachments\\data\\scope_alpha_clear_ca.paa"
    try:
        d.clean()
        body = d.collection("Body")
        d.collection("Moving")
        memory = d.collection("Memory")
        m_body = d.material("Body", (0.011, 0.011, 0.012), rough=0.55, metal=0.30, bump=0.02, bump_scale=1400, rough_var=0.08,
                            wear=0.25, wear_rgb=(0.30, 0.30, 0.31), scratches=0.15)
        m_black = d.material("Black", (0.004, 0.004, 0.004), rough=0.92, metal=0.0)
        m_filter = d.material("Filter", (0.014, 0.0012, 0.0012), rough=0.12, metal=0.0, rough_var=0.05)
        for i, (name, (pre, H, cx, eye, T, suffix)) in enumerate(MOUNTS.items()):
            if preview:
                T = Matrix.Translation((0.11 * (i - 1), 0.0, 0.0))
            made = _sight(pre, H, cx, body, (m_body, m_black, m_filter)) + _mount(name, pre, H, cx, body, m_body)
            for ob in made:
                ob.data.transform(T @ Matrix.Translation(ob.location))      # d.make leaves the mesh centred on its origin
                ob.location = (0.0, 0.0, 0.0)
                SELECTIONS[ob.name[len(PREFIX):]] = "hide_" + name
            e = d.empty("Mem_Eye" + suffix, memory, tuple(T @ Vector((cx, -eye, H))), "'eyescope%s' - the eye." % suffix)
            c = d.empty("Mem_Dir" + suffix, memory, tuple(T @ Vector((cx, -eye + 0.5, H))), "'cameradir%s' - the eye looks towards it." % suffix)
            MEMORY[e.name[len(PREFIX):]] = "eyescope" + suffix
            MEMORY[c.name[len(PREFIX):]] = "cameradir" + suffix
            hide = "hide_" + name
            RAW.extend(_disc(T, cx, 0.0, H, BORE - 0.0002, clear, optics + "forceddiffuse.rvmat", ("dot_" + name, hide)))
            RAW.extend(_disc(T, cx, -0.0285, H, BORE - 0.0002, clear, optics + "lensglass_standard.rvmat", (hide,)))
            RAW.extend(_disc(T, cx, 0.0285, H, BORE - 0.0002, clear, optics + "lensglass_standard.rvmat", (hide,)))
    finally:
        m41.PREFIX = old_prefix


def dot_texture(size=256):
    """Our own red dot: a small soft red disc on clear glass. blender/textures/afirdot_dot_ca.png."""
    import numpy as np
    ax = (np.arange(size) + 0.5) / size * 2.0 - 1.0
    x, v = np.meshgrid(ax, ax)
    r = np.sqrt(x * x + v * v)
    core = np.clip((0.062 - r) / 0.014, 0.0, 1.0)
    halo = np.clip((0.130 - r) / 0.130, 0.0, 1.0) ** 2 * 0.35
    rgba = np.zeros((size, size, 4), np.float32)
    rgba[..., 0] = 1.0
    rgba[..., 1] = 0.10 + 0.25 * core
    rgba[..., 2] = 0.06 + 0.15 * core
    rgba[..., 3] = np.clip(core + halo, 0.0, 1.0)
    img = bpy.data.images.new("afirdot_dot", size, size, alpha=True)
    img.pixels.foreach_set(rgba.ravel())
    img.filepath_raw = os.path.join(HERE, "textures", "afirdot_dot_ca.png")
    img.file_format = "PNG"
    img.save()
    print("WROTE", img.filepath_raw)


def tables():
    exp = importlib.import_module("afstg44_dayz_export")
    ex = exp.ex
    exp._common()
    ex.P3D_FOLDER = "afoptics"
    ex.MOD_DIR = "af_weapons\\afoptics"
    ex.PREFIX = PREFIX
    ex.ORIGIN_EMPTY = None
    ex.TEX_NAME = "afirdot"
    ex.P3D_FILE = "afirdot"
    ex.P3D_TEXTURE = ex.MOD_DIR + "\\data\\afirdot_co.paa"
    ex.P3D_MATERIAL = ex.MOD_DIR + "\\data\\afirdot.rvmat"
    ex.MASS_KG = 0.35
    ex.SKINS = (("", 0.0),)
    ex.EXTRA_SETS = ()
    ex.BODY_BONE = None
    ex.SELECTIONS = dict(SELECTIONS)
    ex.HIDE_BARREL = ()
    ex.UV_PRIORITY = {}
    ex.MEMORY = dict(MEMORY)
    ex.SPEC_VAR, ex.SPEC_CAVITY = 0.60, 0.35
    ex.PROXIES = {}
    # The rail sight's box, in the exporter's frame after the turn (x right, y forward, z up here).
    lo, hi = Vector((-0.020, -0.035, -0.008)), Vector((0.027, 0.037, 0.066))
    pts = [VANILLA @ Vector((x, y, z)) for x in (lo.x, hi.x) for y in (lo.y, hi.y) for z in (lo.z, hi.z)]
    ex.GEOMETRY = [(tuple(min(p[k] for p in pts) for k in range(3)), tuple(max(p[k] for p in pts) for k in range(3)))]
    ex.RAW_QUADS = tuple(RAW)
    return ex


def main():
    args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    size = int(args[0]) if args and args[0].isdigit() else 2048
    model_only = "model" in args
    for ob in list(bpy.data.objects):
        bpy.data.objects.remove(ob, do_unlink=True)
    scene = bpy.context.scene
    world = bpy.data.worlds.new("IRD_World")
    world.use_nodes = True
    world.node_tree.nodes["Background"].inputs[0].default_value = (0.55, 0.58, 0.63, 1.0)
    world.node_tree.nodes["Background"].inputs[1].default_value = 0.5
    scene.world = world
    if model_only:
        build(preview=True)
    else:
        dot_texture()
        build()
        ex = tables()
        ex.REBUILD = build
        lod1 = ex.export(bake="nobake" not in args, tex_size=size)
        for ob in bpy.data.collections[PREFIX + "DayZ"].objects:
            if ob.type == "MESH":
                ob.data.calc_loop_triangles()
                print("DAYZ|%s|verts=%d|tris=%d" % (ob.name, len(ob.data.vertices), len(ob.data.loop_triangles)))
        bpy.ops.wm.save_as_mainfile(filepath=os.path.join(HERE, "afirdot_dayz.blend"))
        return
    rig = bpy.data.collections.new("IRD_Render")
    scene.collection.children.link(rig)
    cam = bpy.data.objects.new("IRD_Camera", bpy.data.cameras.new("IRD_Camera"))
    cam.data.clip_start = 0.01
    rig.objects.link(cam)
    scene.camera = cam
    for nm, loc, watts, sz in (("Key", (0.5, 0.4, 0.6), 20, 0.6), ("Fill", (0.5, -0.5, 0.2), 9, 0.8),
                               ("Rim", (-0.5, 0.2, 0.5), 18, 0.5), ("Front", (0.2, 0.7, 0.2), 10, 0.6)):
        ld = bpy.data.lights.new("IRD_" + nm, "AREA")
        ld.energy, ld.size = watts, sz
        lo = bpy.data.objects.new("IRD_" + nm, ld)
        lo.location = loc
        lo.rotation_euler = (Vector((0, 0.0, 0.03)) - lo.location).to_track_quat("-Z", "Y").to_euler()
        rig.objects.link(lo)
    scene.render.engine = "BLENDER_EEVEE"
    scene.render.resolution_x, scene.render.resolution_y = 1600, 900
    try:
        scene.eevee.taa_render_samples = 48
        scene.eevee.use_raytracing = True
    except Exception as e:
        print("EEVEE_OPT", e)
    views = {"right34": ((0.30, 0.28, 0.20), (0, 0.0, 0.03), 60), "left34": ((-0.30, 0.28, 0.20), (0, 0.0, 0.03), 60),
             "rear": ((-0.10, -0.42, 0.12), (0, 0.0, 0.03), 60), "side": ((0.55, 0.0, 0.03), (0, 0.0, 0.03), 110)}
    for name, (loc, tgt, lens) in views.items():
        cam.location = loc
        cam.data.lens = lens
        cam.rotation_euler = (Vector(tgt) - cam.location).to_track_quat("-Z", "Y").to_euler()
        scene.render.filepath = os.path.join(REPO, "docs", "img", "irdot_model_" + name + ".png")
        bpy.ops.render.render(write_still=True)
        print("RENDERED", scene.render.filepath)


if __name__ == "__main__":
    main()
