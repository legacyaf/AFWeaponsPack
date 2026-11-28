"""
AF universal suppressors (Blender 5.3).

  blender -b --factory-startup --python blender/afsuppressor.py -- [tex_size] [nobake] [model]

  model   only build the two designs side by side and render them (docs/img/suppressor_*.png)
  nobake  export the p3d files without re-baking the textures

Two suppressors of our own design, each marked "AF" in orange on both sides (owner, 2026-11-28: orange
"AF", two suppressors, longer lasting):

  rifle   AF_Suppressor_Rifle, 185 mm long, 39 mm across: a knurled mounting collar with a notched lock
          ring, a plain tube with turned grooves and an orange band, a stepped front cap.
  pistol  AF_Suppressor_Pistol, 135 mm long, 33 mm across: a slim tube with two knurled end caps.

HOW ONE MODEL FITS EVERY WEAPON
  Measured in game (test/AFMuzzleProbe, docs/muzzle_slot_probe.txt): a muzzle slot's proxy is not at the
  muzzle. It is anywhere from 5 cm behind it to 14 cm in front of it, differently on every weapon, and on
  some weapons it is turned half round about the bore. So the suppressor is one bone ("can") with two
  animations the script sets when it is fitted (AF_Suppressor.c, model.cfg):
    slide  moves it along the bore, 0.50 m of travel, so its rear sits just behind that weapon's muzzle;
    flip   turns it half round about the bore, so "AF" stands upright on the weapons whose proxy is turned.
  Vanilla muzzle proxies expect a part whose own frame is x down, y rearward, z right. The suppressor is
  built upright here (x right, y forward, z up, along y) and TURN puts it in that frame at export.

  Slide 0: the rear of the suppressor is 0.30 m in front of the proxy origin (REAR0). Slide 1: 0.20 m behind.
  Loose (not on a weapon) the config's start value centres it on the origin, where its collision box is.
  Its axis is 3 mm below the origin, where the bore is on the vanilla proxies.

Writes blender/textures/afsup_rifle_*.png, afsup_pistol_*.png and source/AF_Weapons/afmuzzle/*.p3d.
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

ORANGE = (0.72, 0.20, 0.02)                # the pack's orange (PeaceKeeper trim): the band and the "AF" lettering
TURN = Matrix(((1, 0, 0, 0), (0, 0, 1, 0), (0, -1, 0, 0), (0, 0, 0, 1)))      # upright -> vanilla muzzle proxy frame
REAR0 = 0.3000                             # rear of the suppressor in front of the proxy origin at slide 0
TRAVEL = 0.5000                            # how far slide 1 moves it back
AXIS_Z = -0.0030                           # the bore, below the proxy origin
KINDS = {"rifle": ("SUPR_", "afsup_rifle", 0.1850, 0.0205, 0.45), "pistol": ("SUPP_", "afsup_pistol", 0.1350, 0.0175, 0.25)}
PARTS = {}                                 # kind -> object names, filled by the builders


def _sh(prof, y0):
    return [(y + y0, r) for y, r in prof]


def _knurl(bm, y, length, radius, zc, n=30):
    for k in range(n):
        a = 2 * math.pi * k / n
        d.bm_box(bm, (radius * math.cos(a), y, zc + radius * math.sin(a)), (0.0016, length, 0.0012), rot=(0, -math.degrees(a) + 90, 0))


def _notches(bm, y, length, radius, zc, n=8, width=0.0050):
    for k in range(n):
        a = 2 * math.pi * (k + 0.5) / n
        d.bm_box(bm, (radius * math.cos(a), y, zc + radius * math.sin(a)), (width, length, 0.0030), rot=(0, -math.degrees(a) + 90, 0))


def _material(name, rgb, zc, radius, y_text, height):
    mat = d.material(name, rgb, rough=0.50, metal=0.35, bump=0.02, bump_scale=1400, rough_var=0.08, wear=0.22,
                     wear_rgb=(0.32, 0.32, 0.33), scratches=0.12)
    P = m41._Post(mat)
    img, asp = m41.stamp_image("Sup" + name, ["AF"])
    for side in (1, -1):                   # "AF" on both sides, reading the right way round from each
        P.stamp(img, asp, y_text, height, side, -height / 2.0, wrap=(radius, zc), rgb=ORANGE, strength=0.97, depth=0.00012)
    return mat


def build_rifle(zc=AXIS_Z, y0=REAR0):
    d.PREFIX = KINDS["rifle"][0]
    old_prefix, m41.PREFIX = m41.PREFIX, d.PREFIX
    try:
        d.clean()
        body = d.collection("Body")
        d.collection("Moving")
        memory = d.collection("Memory")
        R = 0.0195
        m_body = _material("RifleBody", (0.011, 0.011, 0.012), zc, R, y0 + 0.0800, 0.0150)
        m_orange = d.material("Orange", ORANGE, rough=0.45, metal=0.55, rough_var=0.06)
        m_dark = d.material("Bore", (0.004, 0.004, 0.004), rough=0.9, metal=0.0)
        made = []
        bm = bmesh.new()
        d.bm_lathe(bm, _sh([(0.0000, 0.0095), (0.0000, 0.0165), (0.0015, 0.0175), (0.0270, 0.0175), (0.0270, 0.0205), (0.0370, 0.0205),
                            (0.0385, R), (0.0500, R), (0.0505, R - 0.0008), (0.0520, R - 0.0008), (0.0525, R),
                            (0.0580, R), (0.0585, R - 0.0008), (0.0600, R - 0.0008), (0.0605, R),
                            (0.1480, R), (0.1480, R - 0.0006), (0.1540, R - 0.0006), (0.1540, R),
                            (0.1640, R), (0.1650, R - 0.0010), (0.1670, R - 0.0010), (0.1680, R),
                            (0.1820, R), (0.1850, 0.0170), (0.1850, 0.0120), (0.1810, 0.0110), (0.1810, 0.0058),
                            (0.0300, 0.0058), (0.0280, 0.0095)], y0), sides=40, c=(0.0, zc), closed=True, cap=False)
        made.append(d.make("Tube", bm, body, m_body, "Rifle suppressor: collar, lock ring, tube and front cap, bored through."))
        bm = bmesh.new()
        _knurl(bm, y0 + 0.0140, 0.0220, 0.0176, zc)
        _notches(bm, y0 + 0.0320, 0.0100, 0.0200, zc)
        made.append(d.make("Grip", bm, body, m_body, "Knurling on the mounting collar and wrench notches on the lock ring.", bevel=0.0003))
        bm = bmesh.new()
        d.bm_lathe(bm, _sh([(0.1482, R - 0.0006), (0.1482, R + 0.0002), (0.1538, R + 0.0002), (0.1538, R - 0.0006)], y0), sides=40,
                   c=(0.0, zc), cap=False)
        made.append(d.make("Band", bm, body, m_orange, "Orange anodised band."))
        bm = bmesh.new()
        _notches(bm, y0 + 0.1836, 0.0030, 0.0145, zc, n=6, width=0.0036)
        made.append(d.make("CapNotches", bm, body, m_dark, "Wrench notches in the front cap."))
        d.empty("Mem_Muzzle", memory, (0.0, y0 + 0.1850, zc), "'usti hlavne' - the suppressor's own muzzle (smoke and flash start here).")
        PARTS["rifle"] = [ob.name[len(d.PREFIX):] for ob in made]
    finally:
        m41.PREFIX = old_prefix


def build_pistol(zc=AXIS_Z, y0=REAR0):
    d.PREFIX = KINDS["pistol"][0]
    old_prefix, m41.PREFIX = m41.PREFIX, d.PREFIX
    try:
        d.clean()
        body = d.collection("Body")
        d.collection("Moving")
        memory = d.collection("Memory")
        R = 0.0165
        m_body = _material("PistolBody", (0.011, 0.011, 0.012), zc, R, y0 + 0.0520, 0.0130)
        m_orange = d.material("Orange", ORANGE, rough=0.45, metal=0.55, rough_var=0.06)
        made = []
        bm = bmesh.new()
        d.bm_lathe(bm, _sh([(0.0000, 0.0075), (0.0000, 0.0160), (0.0012, 0.0172), (0.0180, 0.0172), (0.0190, R),
                            (0.1040, R), (0.1040, R - 0.0006), (0.1090, R - 0.0006), (0.1090, R),
                            (0.1160, R), (0.1170, 0.0172), (0.1330, 0.0172), (0.1350, 0.0150), (0.1350, 0.0100),
                            (0.1320, 0.0092), (0.1320, 0.0050), (0.0200, 0.0050), (0.0180, 0.0075)], y0), sides=36, c=(0.0, zc),
                   closed=True, cap=False)
        made.append(d.make("Tube", bm, body, m_body, "Pistol and submachine-gun suppressor: a slim tube with two end caps, bored through."))
        bm = bmesh.new()
        _knurl(bm, y0 + 0.0095, 0.0130, 0.0173, zc, n=26)
        _knurl(bm, y0 + 0.1250, 0.0130, 0.0173, zc, n=26)
        made.append(d.make("Grip", bm, body, m_body, "Knurling on both end caps.", bevel=0.0003))
        bm = bmesh.new()
        d.bm_lathe(bm, _sh([(0.1042, R - 0.0006), (0.1042, R + 0.0002), (0.1088, R + 0.0002), (0.1088, R - 0.0006)], y0), sides=36,
                   c=(0.0, zc), cap=False)
        made.append(d.make("Band", bm, body, m_orange, "Orange anodised band."))
        d.empty("Mem_Muzzle", memory, (0.0, y0 + 0.1350, zc), "'usti hlavne' - the suppressor's own muzzle (smoke and flash start here).")
        PARTS["pistol"] = [ob.name[len(d.PREFIX):] for ob in made]
    finally:
        m41.PREFIX = old_prefix


BUILDERS = {"rifle": build_rifle, "pistol": build_pistol}


def tables(kind):
    prefix, name, length, radius, mass = KINDS[kind]
    exp = importlib.import_module("afstg44_dayz_export")
    ex = exp.ex
    exp._common()
    ex.P3D_FOLDER = "afmuzzle"
    ex.MOD_DIR = "af_weapons\\afmuzzle"
    ex.PREFIX = prefix
    ex.ORIGIN_EMPTY = None
    ex.EXTRA_TURN = TURN
    ex.TEX_NAME = name
    ex.P3D_FILE = name
    ex.P3D_TEXTURE = ex.MOD_DIR + "\\data\\" + name + "_co.paa"
    ex.P3D_MATERIAL = ex.MOD_DIR + "\\data\\" + name + ".rvmat"
    ex.MASS_KG = mass
    ex.SKINS = (("", 0.0),)
    ex.EXTRA_SETS = ()
    ex.BODY_BONE = None
    ex.SELECTIONS = {part: "can" for part in PARTS[kind]}          # one bone: slide and flip (model.cfg)
    ex.HIDE_BARREL = ()
    ex.UV_PRIORITY = {"Tube": 1.3}
    ex.MEMORY = {"Mem_Muzzle": "usti hlavne"}
    ex.MEMORY_BONES = {"can": ("usti hlavne",)}
    # The animation axis: from the proxy origin TRAVEL rearwards (in the upright frame, towards -y).
    ex.MEMORY_AXES = {"can_axis": ((0.0, 0.0, AXIS_Z), (0.0, -TRAVEL, AXIS_Z))}
    ex.SPEC_VAR, ex.SPEC_CAVITY = 0.60, 0.35
    ex.PROXIES = {}
    # Collision and pick-up box: where the loose item is drawn (centred on the origin), not at slide 0.
    ex.GEOMETRY = [((-radius, -length / 2.0, AXIS_Z - radius), (radius, length / 2.0, AXIS_Z + radius))]
    ex.RAW_QUADS = ()
    return ex


def main():
    args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    size = int(args[0]) if args and args[0].isdigit() else 2048
    for ob in list(bpy.data.objects):
        bpy.data.objects.remove(ob, do_unlink=True)
    scene = bpy.context.scene
    world = bpy.data.worlds.new("SUP_World")
    world.use_nodes = True
    world.node_tree.nodes["Background"].inputs[0].default_value = (0.33, 0.35, 0.38, 1.0)
    world.node_tree.nodes["Background"].inputs[1].default_value = 0.6
    scene.world = world
    if "model" not in args:
        for kind in ("rifle", "pistol"):
            BUILDERS[kind]()
            ex = tables(kind)
            ex.REBUILD = BUILDERS[kind]
            ex.export(bake="nobake" not in args, tex_size=size)
            for ob in bpy.data.collections[KINDS[kind][0] + "DayZ"].objects:
                if ob.type == "MESH":
                    ob.data.calc_loop_triangles()
                    print("DAYZ|%s|verts=%d|tris=%d" % (ob.name, len(ob.data.vertices), len(ob.data.loop_triangles)))
        bpy.ops.wm.save_as_mainfile(filepath=os.path.join(HERE, "afsuppressor_dayz.blend"))
        return
    build_rifle(zc=0.0, y0=0.0)
    build_pistol(zc=-0.0750, y0=0.0)
    rig = bpy.data.collections.new("SUP_Render")
    scene.collection.children.link(rig)
    cam = bpy.data.objects.new("SUP_Camera", bpy.data.cameras.new("SUP_Camera"))
    cam.data.clip_start = 0.01
    rig.objects.link(cam)
    scene.camera = cam
    centre = Vector((0.0, 0.09, -0.035))
    for nm, loc, watts, sz in (("Key", (0.45, 0.35, 0.45), 26, 0.5), ("Fill", (0.5, -0.3, 0.1), 10, 0.8),
                               ("Rim", (-0.5, 0.2, 0.4), 22, 0.5), ("Front", (0.2, 0.7, 0.1), 12, 0.6),
                               ("Left", (-0.45, -0.1, 0.25), 18, 0.6)):
        ld = bpy.data.lights.new("SUP_" + nm, "AREA")
        ld.energy, ld.size = watts, sz
        lo = bpy.data.objects.new("SUP_" + nm, ld)
        lo.location = centre + Vector(loc)
        lo.rotation_euler = (centre - lo.location).to_track_quat("-Z", "Y").to_euler()
        rig.objects.link(lo)
    scene.render.engine = "BLENDER_EEVEE"
    scene.render.resolution_x, scene.render.resolution_y = 1920, 1080
    try:
        scene.eevee.taa_render_samples = 64
        scene.eevee.use_raytracing = True
    except Exception as e:
        print("EEVEE_OPT", e)
    views = {"right": ((0.60, 0.09, -0.035), 62), "left": ((-0.60, 0.09, -0.035), 62),
             "front34": ((0.30, 0.36, 0.06), 62), "rear34": ((0.30, -0.20, 0.06), 62), "left34": ((-0.30, 0.36, 0.06), 62)}
    for name, (loc, lens) in views.items():
        cam.location = loc
        cam.data.lens = lens
        cam.rotation_euler = (centre - cam.location).to_track_quat("-Z", "Y").to_euler()
        scene.render.filepath = os.path.join(REPO, "docs", "img", "suppressor_" + name + ".png")
        bpy.ops.render.render(write_still=True)
        print("RENDERED", scene.render.filepath)


if __name__ == "__main__":
    main()
