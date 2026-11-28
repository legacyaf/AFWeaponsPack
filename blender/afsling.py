"""
AF weapon slings (Blender 5.3).   blender -b --factory-startup --python blender/afsling.py -- [tex_size] [nobake] [<weapon> ...]     game export
  blender -b --factory-startup --python blender/afsling.py -- model [<weapon> ...]                   previews only
Owner, later the same day: more like a weapon case, carried on the back and/or attached to the belt.
So the case now encloses the whole weapon; the description below is of the first, open design.

  blender -b --factory-startup --python blender/afsling.py -- model <weapon> [<weapon> ...]

Owner, 2026-11-28: one sling per AF weapon, fitted exactly to that weapon, all black, with details such as
zippers and pockets, worn in the belt or the backpack slot.

Each sling is a padded scabbard built from the weapon's own outline: the weapon goes in muzzle first and
its rear half stays out. The outline is measured from the weapon's working model (blender/<weapon>_dayz.blend,
collections <prefix>Body and <prefix>Moving), so the sleeve follows that weapon's height and width along its
length. On it: a bound mouth, a zip along the spine, two webbing bands with buckles, a zipped pocket and a
flapped pouch on the outer side, two belt loops on the body side, a carry strap and a reinforced toe.

Working frame as everywhere in the pack: x right, y forward (muzzle), z up.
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

# weapon -> working file, collection prefix, where the scabbard's mouth is (y, metres), pocket length
WEAPONS = {
    "af7": ("af7_vanguard_dayz.blend", "AF7_", None, 0.150),
    "m41": ("afm41_pathfinder_dayz.blend", "M41_", None, 0.160),
    "mp40": ("afmp40_dayz.blend", "MP40_", None, 0.110),
    "p08": ("afp08_dayz.blend", "P08_", None, 0.055),
    "stg44": ("afstg44_dayz.blend", "STG_", None, 0.130),
    "m107": ("afm107_dayz.blend", "M107_", None, 0.200),
    "pk": ("afpk_dayz.blend", "PK_", None, 0.150),
}
# Parts kept as separate models in another frame: collection prefix -> matrix back to the weapon's frame.
# The PeaceKeeper's AF stock is in its slot's frame (afpk_detailed.STOCK_MATRIX, STOCK_ORIGIN).
_PK_STOCK = (Matrix.Rotation(math.radians(-90.0), 4, "X") @ Matrix.Translation(-Vector((0.0, -0.2897, 0.0715)))).inverted()
EXTRA = {"pk": {"PKS_": _PK_STOCK}}
ORANGE = (0.72, 0.20, 0.02)                # the pack's orange, as on the suppressors
GAME = False                               # True while exporting: game level of detail, no weapon in the scene
OUTLINES = {}                              # weapon -> its measured outline
CASES = {}                                 # weapon -> the size of its case as built
STEP = 0.004            # outline sampling along the weapon
PAD = 0.006             # padding between the weapon and the outside of the sleeve
RING = 28               # points round the sleeve


def load_weapon(key):
    """Brings the weapon's working model into the scene and returns its mesh objects."""
    blend, prefix = WEAPONS[key][0], WEAPONS[key][1]
    path = os.path.join(HERE, blend)
    with bpy.data.libraries.load(path) as (src, dst):
        print("COLLECTIONS|%s|%s" % (key, ",".join(src.collections)))
        wanted = [prefix + "Body", prefix + "Moving"] + [e + "Body" for e in EXTRA.get(key, {})]
        dst.collections = [c for c in src.collections if c in wanted]
    obs = []
    for col in dst.collections:
        bpy.context.scene.collection.children.link(col)
        mesh = [o for o in col.objects if o.type == "MESH"]
        for e, turn in EXTRA.get(key, {}).items():
            if col.name == e + "Body":
                bpy.context.view_layer.update()
                for ob in mesh:
                    ob.matrix_world = turn @ ob.matrix_world
        obs += mesh
    for ob in obs:                                           # the working files keep these parts out of renders
        ob.hide_render = False
        ob.hide_viewport = False
    bpy.context.view_layer.update()                          # world matrices are not valid before this
    return obs


def outline(obs):
    """top, bottom and half width of the weapon every STEP along y, sampled along its edges."""
    lo, hi = 9.0, -9.0
    pts = []
    for ob in obs:
        M = ob.matrix_world
        co = [M @ v.co for v in ob.data.vertices]
        for e in ob.data.edges:
            a, b = co[e.vertices[0]], co[e.vertices[1]]
            n = max(1, int((b - a).length / 0.003))
            for i in range(n + 1):
                pts.append(a.lerp(b, i / n))
    lo = min(p.y for p in pts)
    hi = max(p.y for p in pts)
    n = int((hi - lo) / STEP) + 1
    top, bot, half = [None] * n, [None] * n, [None] * n
    for p in pts:
        i = min(n - 1, int((p.y - lo) / STEP))
        top[i] = p.z if top[i] is None else max(top[i], p.z)
        bot[i] = p.z if bot[i] is None else min(bot[i], p.z)
        half[i] = abs(p.x) if half[i] is None else max(half[i], abs(p.x))
    for arr in (top, bot, half):
        last = next(v for v in arr if v is not None)
        for i in range(n):
            if arr[i] is None:
                arr[i] = last
            last = arr[i]
    return lo, hi, top, bot, half


def _run(arr, win, fn):
    return [fn(arr[max(0, i - win):i + win + 1]) for i in range(len(arr))]


def _avg(arr, win):
    return _run(arr, win, lambda s: sum(s) / len(s))


def ring(y, half, zb, zt, grow=0.0, n=RING, power=5.0):
    zc, hh, hw = (zb + zt) / 2.0, (zt - zb) / 2.0 + grow, half + grow
    out = []
    for k in range(n):
        t = 2 * math.pi * k / n
        c, s = math.cos(t), math.sin(t)
        out.append(Vector((hw * math.copysign(abs(c) ** (2.0 / power), c), y, zc + hh * math.copysign(abs(s) ** (2.0 / power), s))))
    return out


def loft(bm, rings, cap_end=False, closed=True):
    rows = [[bm.verts.new(p) for p in r] for r in rings]
    n = len(rows[0])
    for a, b in zip(rows, rows[1:]):
        for k in range(n if closed else n - 1):
            bm.faces.new((a[k], a[(k + 1) % n], b[(k + 1) % n], b[k]))
    if cap_end:
        bm.faces.new(rows[-1])
    return rows


def letters(bm, x, yc, zc, h, depth=0.0016):
    """'AF' as raised strokes on the outer side, reading from the outside (y runs left to right)."""
    t = h * 0.17
    lean = math.degrees(math.atan(0.34))
    slant = h / math.cos(math.radians(lean))
    ya = yc - 0.46 * h                                       # the A
    d.bm_box(bm, (x, ya - 0.17 * h, zc), (depth, t, slant), rot=(-lean, 0, 0))
    d.bm_box(bm, (x, ya + 0.17 * h, zc), (depth, t, slant), rot=(lean, 0, 0))
    d.bm_box(bm, (x, ya, zc - 0.17 * h), (depth, 0.36 * h, t * 0.9))
    yf = yc + 0.16 * h                                       # the F
    d.bm_box(bm, (x, yf, zc), (depth, t, h))
    d.bm_box(bm, (x, yf + 0.27 * h, zc + h / 2.0 - t / 2.0), (depth, 0.54 * h + t, t))
    d.bm_box(bm, (x, yf + 0.20 * h, zc + 0.04 * h), (depth, 0.40 * h + t, t * 0.9))


def smooth(ob):
    for p in ob.data.polygons:
        p.use_smooth = True
    return ob


def build(key):
    """Builds the case for one weapon. The weapon itself is moved up out of the case, to show beside it.
    Returns (objects, bounds).

    Owner, 2026-11-28 (third round): realistic and normal, fewer curves and edges. So the case is the plain
    soft rifle case everyone knows: a straight top, flat sides, a deep end for the stock and receiver that
    tapers in one straight line to a shallower end for the barrel, round corners. What is fitted to the weapon
    is its size: its length, the depth of both ends, where the taper runs and how thick it is."""
    d.PREFIX = "SL" + key.upper() + "_"
    if GAME:
        d.clean()
    obs = []
    if key not in OUTLINES or not GAME:
        obs = load_weapon(key)
        OUTLINES[key] = outline(obs)
    lo, hi, top, bot, half = OUTLINES[key]
    if GAME:                                                 # only the measurements are wanted
        for ob in obs:
            bpy.data.objects.remove(ob, do_unlink=True)
        for c in list(bpy.data.collections):
            if not c.name.startswith(d.PREFIX) and not c.name.startswith("SL"):
                bpy.data.collections.remove(c)
        obs = []
    col = d.collection("Body")
    if GAME:
        d.collection("Moving")
    m_fabric = d.material("Fabric", (0.012, 0.012, 0.013), rough=0.86, bump=0.05, bump_scale=3200, rough_var=0.10)
    m_web = d.material("Webbing", (0.022, 0.022, 0.024), rough=0.72, bump=0.05, bump_scale=1800, rough_var=0.06)
    m_trim = d.material("Trim", (0.006, 0.006, 0.007), rough=0.62, bump=0.02, bump_scale=2400)
    m_orange = d.material("Orange", ORANGE, rough=0.55, rough_var=0.05)
    m_zip = d.material("Zip", (0.035, 0.035, 0.037), rough=0.42, metal=0.85, rough_var=0.08)

    # ---- the case's size, from the weapon ----
    long_case = (hi - lo) > 0.40
    MARGIN = 0.022 if long_case else 0.012                   # room beyond the weapon at each end
    CORNER = 0.040 if long_case else 0.022                   # radius of the case's corners, seen from the side
    nw = len(top)
    T = max(top) + PAD
    deep = min(bot[:int(nw * 0.50)]) - PAD                   # the stock, grip and magazine well
    if long_case:
        shallow = min(min(bot[int(nw * 0.70):]) - PAD, T - 0.085)     # never shallower than 85 mm
        shallow = max(shallow, deep)
        f0, f1 = 0.46, 0.80                                  # the taper runs between these shares of the length
    else:
        shallow, f0, f1 = deep, 0.5, 0.9
    y0, y1 = lo - MARGIN, hi + MARGIN
    length = y1 - y0

    def line(y):
        f = (y - y0) / length
        if f <= f0:
            return deep
        if f >= f1:
            return shallow
        return deep + (shallow - deep) * (f - f0) / (f1 - f0)

    # The weapon must clear the taper: push the taper forward (later) until nothing hangs below it.
    for _ in range(40):
        low = False
        for i in range(nw):
            if bot[i] - PAD < line(lo + i * STEP) - 0.0005:
                low = True
                break
        if not low:
            break
        f0, f1 = min(f0 + 0.02, 0.90), min(f1 + 0.02, 0.97)

    def inset(y):
        dist = max(0.0, min(y - y0, y1 - y))
        return CORNER - math.sqrt(max(0.0, CORNER ** 2 - (CORNER - dist) ** 2)) if dist < CORNER else 0.0

    def ztf(y):
        return T - inset(y)

    def zbf(y):
        return line(y) + inset(y)

    # Stations along the case: close together round the corners, only where the outline bends elsewhere.
    n_even = int(round(length / STEP)) + 1
    ys = [y0 + i * STEP for i in range(n_even)]
    if GAME:
        keep = [y for y in ys if min(y - y0, y1 - y) <= CORNER + STEP]
        keep += [y0 + length * f0, y0 + length * f1]
        k_ = y0 + CORNER
        while k_ < y1 - CORNER:
            keep.append(k_)
            k_ += 0.06
        ys = sorted(set(round(y, 5) for y in keep))
    n = len(ys)
    zt, zb = [ztf(y) for y in ys], [zbf(y) for y in ys]
    thick = min(max(max(half) + PAD, 0.026 if long_case else 0.021), 0.045)
    hw = [thick] * n
    # Zip teeth are most of a long case's triangles: space them out with its length (12,000-triangle standard).
    TOOTH = 0.0056 * max(1.0, length / 0.80) if GAME else 0.0028
    made = []

    bm = bmesh.new()
    rings = [ring(y0 - 0.004, thick * 0.80, zb[0] + 0.006, zt[0] - 0.006)]
    rings += [ring(ys[i], hw[i], zb[i], zt[i]) for i in range(n)]
    rings += [ring(y1 + 0.004, thick * 0.80, zb[-1] + 0.006, zt[-1] - 0.006)]
    rows = loft(bm, rings, cap_end=True)
    bm.faces.new(list(reversed(rows[0])))
    made.append(smooth(d.make("Case", bm, col, m_fabric, "Soft rifle case sized to the weapon.")))

    # ---- two webbing bands sewn round the case; the carry handle runs between them ----
    bands = [y0 + length * f for f in ((0.30, 0.60) if long_case else ())]
    if bands:
        bm = bmesh.new()
        for yb in bands:
            loft(bm, [ring(yb + dy, thick, zbf(yb + dy), ztf(yb + dy), g)
                      for dy, g in ((-0.0130, 0.0003), (-0.0125, 0.0016), (0.0125, 0.0016), (0.0130, 0.0003))])
        made.append(d.make("Bands", bm, col, m_web, "Webbing bands sewn round the case."))

    # ---- the main zip along the top, nearly end to end ----
    z0, z1 = y0 + CORNER + 0.010, y1 - CORNER - 0.010
    bm = bmesh.new()
    bm2 = bmesh.new()
    y = z0
    while y < z1:
        d.bm_box(bm, (0.0, y, T + 0.0006), (0.0056, TOOTH * 0.5, 0.0018))
        y += TOOTH
    for sx in (-1, 1):
        strip = [[Vector((sx * 0.0032, yy_, T + 0.0009)), Vector((sx * 0.0125, yy_, T + 0.0006))]
                 for yy_ in (z0 - 0.006, z1 + 0.006)]
        vs = [[bm2.verts.new(p) for p in r] for r in strip]
        for a_, b_ in zip(vs, vs[1:]):
            bm2.faces.new((a_[0], a_[1], b_[1], b_[0]))
    made.append(d.make("ZipTeeth", bm, col, m_zip, "Teeth of the main zip."))
    tape = d.make("ZipTape", bm2, col, m_trim, "Tape of the main zip.")
    tape.modifiers.new("Solid", "SOLIDIFY").thickness = 0.0012
    made.append(tape)
    bm = bmesh.new()
    for yy, back in ((z0 + 0.012, 1), (z0 + 0.030, -1)):     # two sliders, pulls lying opposite ways
        d.bm_box(bm, (0.0, yy, T + 0.0022), (0.0094, 0.0110, 0.0040))
        d.bm_box(bm, (0.0, yy - back * 0.0125, T + 0.0034), (0.0052, 0.0200, 0.0016))
    made.append(d.make("ZipSliders", bm, col, m_zip, "Two sliders and their pulls.", bevel=0.0008, segments=2))

    # ---- outer side: plain zipped pockets; "AF" in orange on the largest ----
    def zip_pocket(tag, p0, p1, af=False):
        height = (T - max(zbf(p0), zbf(p1))) * 0.62
        zc = (T + max(zbf(p0), zbf(p1))) / 2.0 - height * 0.10
        x = thick
        bm = bmesh.new()
        d.bm_box(bm, (x + 0.0040, (p0 + p1) / 2.0, zc), (0.022, p1 - p0, height))
        made.append(d.make(tag, bm, col, m_fabric, "Zipped pocket on the outer side.", bevel=0.0060, segments=3))
        bm = bmesh.new()
        zz = zc + height * 0.30
        yy = p0 + 0.014
        while yy < p1 - 0.014:
            d.bm_box(bm, (x + 0.0152, yy, zz), (0.0016, TOOTH * 0.5, 0.0048))
            yy += TOOTH
        d.bm_box(bm, (x + 0.0160, p1 - 0.016, zz), (0.0034, 0.0100, 0.0084))
        d.bm_box(bm, (x + 0.0170, p1 - 0.016, zz - 0.0120), (0.0014, 0.0050, 0.0180))
        made.append(d.make(tag + "Zip", bm, col, m_zip, "Zip, slider and pull of the pocket.", bevel=0.0003))
        bm = bmesh.new()
        d.bm_box(bm, (x + 0.0148, (p0 + p1) / 2.0, zz), (0.0010, p1 - p0 - 0.020, 0.0150))
        made.append(d.make(tag + "Trim", bm, col, m_trim, "Zip tape.", bevel=0.0004))
        if af:
            h = min(0.048, height * 0.40, (p1 - p0) * 0.40)
            bm = bmesh.new()
            letters(bm, x + 0.0156, (p0 + p1) / 2.0, zc - height * 0.16, h)
            made.append(d.make(tag + "AF", bm, col, m_orange, "'AF' in orange on the pocket.", bevel=0.0002))

    if long_case:
        zip_pocket("PocketMain", y0 + CORNER + 0.015, bands[0] - 0.028, af=True)
        zip_pocket("PocketMid", bands[0] + 0.028, bands[1] - 0.028)
        zip_pocket("PocketLong", bands[1] + 0.028, y1 - CORNER - 0.015)
    else:
        zip_pocket("PocketMain", y0 + CORNER + 0.004, y1 - CORNER - 0.004, af=True)

    # ---- body (x-) side: belt loops, and on a long case two flat shoulder straps ----
    bm = bmesh.new()
    loops = [y0 + length * 0.12, y0 + length * 0.22] if long_case else [y0 + length * 0.25, y0 + length * 0.75]
    for yb in loops:
        d.bm_box(bm, (-thick - 0.0020, yb, (zbf(yb) + ztf(yb)) / 2.0), (0.0040, 0.036, (ztf(yb) - zbf(yb)) * 0.80))
    made.append(d.make("BeltLoops", bm, col, m_web, "Belt loops on the side that lies against the body.", bevel=0.0010))

    def ribbon(tag, mat, pts, width, axis, thick_, note):
        bm = bmesh.new()
        off = Vector(axis) * (width / 2.0)
        vs = [[bm.verts.new(p - off), bm.verts.new(p + off)] for p in pts]
        for a_, b_ in zip(vs, vs[1:]):
            bm.faces.new((a_[0], a_[1], b_[1], b_[0]))
        ob = d.make(tag, bm, col, mat, note)
        ob.modifiers.new("Solid", "SOLIDIFY").thickness = thick_
        made.append(ob)

    if long_case:
        ya, yb = y0 + length * 0.30, y0 + length * 0.82
        for tag, fz in (("StrapUpper", 0.74), ("StrapLower", 0.30)):
            pts = []
            for s_ in range(33):
                f = s_ / 32.0
                y = ya + (yb - ya) * f
                pts.append(Vector((-thick - 0.0040 - 0.022 * math.sin(math.pi * f) ** 0.7, y, zbf(y) + (ztf(y) - zbf(y)) * fz)))
            ribbon(tag, m_web, pts, 0.040, (0, 0, 1), 0.0050, "Shoulder strap: the case is carried on the back.")
    # ---- carry handle on top: between the bands on a long case, a short loop on a pistol case ----
    if long_case:
        ha, hb, rise = bands[0], bands[1], 0.045
    else:
        ha, hb, rise = y0 + length * 0.30, y0 + length * 0.70, 0.024
    pts = []
    for s_ in range(25):
        f = s_ / 24.0
        pts.append(Vector((thick * 0.55, ha + (hb - ha) * f, T + 0.0010 + rise * math.sin(math.pi * f) ** 0.6)))
    ribbon("Handle", m_web, pts, 0.026, (1, 0, 0), 0.0040, "Carry handle.")

    CASES[key] = {"y0": y0, "y1": y1, "top": T, "deep": deep, "shallow": shallow, "thick": thick, "long": long_case,
                  "parts": [ob.name[len(d.PREFIX):] for ob in made]}
    if GAME:
        memory = d.collection("Memory")
        d.empty("Mem_Centre", memory, (0.0, (y0 + y1) / 2.0, (T + deep) / 2.0), "The middle of the case.")
    # ---- the weapon, shown above its case ----
    lift = (T - min(bot)) + 0.070
    for ob in obs:
        ob.location.z += lift
    print("CASE|%s|weapon y %.3f..%.3f|case length %.3f|deep end %.3f|shallow end %.3f|thick %.3f|taper %.2f..%.2f" % (
        key, lo, hi, length, T - deep, T - shallow, 2 * thick, f0, f1))
    return obs + made, (y0, y1, deep, max(top) + lift)


def render(key, bounds, tag=""):
    scene = bpy.context.scene
    lo, hi, zmin, zmax = bounds
    centre = Vector((0.0, (lo + hi) / 2.0, (zmin + zmax) / 2.0))
    size = max(hi - lo, (zmax - zmin) * 1.9)
    rig = bpy.data.collections.new("SL_Render")
    scene.collection.children.link(rig)
    cam = bpy.data.objects.new("SL_Camera", bpy.data.cameras.new("SL_Camera"))
    cam.data.clip_start = 0.01
    rig.objects.link(cam)
    scene.camera = cam
    for nm, loc, watts, sz in (("Key", (1.3, 0.9, 1.3), 190, 1.2), ("Fill", (1.4, -0.9, 0.3), 80, 1.8), ("Rim", (-1.4, 0.6, 1.1), 170, 1.2),
                               ("Front", (0.6, 1.9, 0.3), 90, 1.4), ("Left", (-1.3, -0.3, 0.7), 140, 1.4), ("Top", (0.0, 0.0, 1.6), 120, 1.6)):
        ld = bpy.data.lights.new("SL_" + nm, "AREA")
        ld.energy, ld.size = 0.30 * watts * size * size, sz * size
        lo_ = bpy.data.objects.new("SL_" + nm, ld)
        lo_.location = centre + Vector(loc) * size
        lo_.rotation_euler = (centre - lo_.location).to_track_quat("-Z", "Y").to_euler()
        rig.objects.link(lo_)
    scene.render.engine = "BLENDER_EEVEE"
    scene.render.resolution_x, scene.render.resolution_y = 1920, 1080
    try:
        scene.eevee.taa_render_samples = 64
        scene.eevee.use_raytracing = True
    except Exception as e:
        print("EEVEE_OPT", e)
    dist = size * 2.25
    views = {"outer": (dist, 0.0, 0.0), "body": (-dist, 0.0, 0.0), "front34": (dist * 0.62, dist * 0.62, dist * 0.30),
             "rear34": (dist * 0.62, -dist * 0.62, dist * 0.30)}
    for name, off in views.items():
        cam.location = centre + Vector(off)
        cam.data.lens = 62
        cam.rotation_euler = (centre - cam.location).to_track_quat("-Z", "Y").to_euler()
        scene.render.filepath = os.path.join(REPO, "docs", "img", "sling_%s_%s%s.png" % (key, name, tag))
        bpy.ops.render.render(write_still=True)
        print("RENDERED", scene.render.filepath)
    for ob in list(rig.objects):
        bpy.data.objects.remove(ob, do_unlink=True)
    bpy.data.collections.remove(rig)


# Where a case sits on the body (measured: test/AFCaseProbe, docs/case_probe.txt). The player's model space
# is x right, y up, z forward; standing, the upper spine bone "Spine3" is at (-0.01, 1.23, -0.04).
# The case hangs down the back, stock end up, pockets outward, leaning BACK_TILT degrees.
BACK_Z = -0.195                            # the body side of the case, behind the player's origin
BACK_TOP = 1.80                            # highest point of a long case
BACK_MID = 1.28                            # middle of a case short enough to stay below BACK_TOP
BACK_TILT = 18.0
FRONT = True                               # on the chest (owner's choice) or on the back
FRONT_Z = -0.165                           # the body side of the case from the player's origin, before the frame's turn
FRONT_MID = 1.25                           # the middle of the torso: between the hips (1.00) and the neck (1.48)
FRONT_TILT = 28.0                          # slanted across the body, shoulder to opposite hip
BONE = "Spine3"
BONE_AT = (-0.0097, 1.2320, -0.0426)       # where that bone is in the standing player's model space (x, up, forward)


def _columns(cx, cy, cz):
    m = Matrix.Identity(4)
    for r in range(3):
        m[r][0], m[r][1], m[r][2] = cx[r], cy[r], cz[r]
    return m


def turn_ground(key):
    """Lying on its body side, pockets up, its middle on the origin."""
    c = CASES[key]
    centre = Vector((-c["thick"] - 0.008, (c["y0"] + c["y1"]) / 2.0, (c["top"] + c["deep"]) / 2.0))
    return _columns((0, 0, 1), (0, 1, 0), (-1, 0, 0)) @ Matrix.Translation(-centre)


def turn_back(key):
    """Into the player's model space, written in the exporter's axes (x right, y forward, z up)."""
    c = CASES[key]
    length = c["y1"] - c["y0"]
    centre = Vector((0.0, (c["y0"] + c["y1"]) / 2.0, (c["top"] + c["deep"]) / 2.0))
    upright = _columns((0, -1, 0), (0, 0, -1), (1, 0, 0))    # pockets backward, muzzle end down, zip to the right
    lean = FRONT_TILT if FRONT else BACK_TILT
    tilt = Matrix.Rotation(math.radians(lean), 4, "Y")
    # Owner, 2026-11-28: the middle of the case at the middle of the torso, whatever its length (a long case
    # then reaches above the head and below the knees). On the back a long case is kept below BACK_TOP.
    mid = FRONT_MID if FRONT else min(BACK_MID, BACK_TOP - 0.5 * length * math.cos(math.radians(lean)))
    gap = FRONT_Z if FRONT else BACK_Z
    # First in-game test (2026-11-28): the game moves a worn point by its bone's whole placement, so the
    # points are written relative to the bone, not in the player's model space: the case hung 1.2 m too high.
    place = Matrix.Translation((0.0 - BONE_AT[0], gap - c["thick"] - BONE_AT[2], mid - BONE_AT[1]))
    # The exporter turns everything a quarter round first (its weapon frame): undo that.
    # Second test: at the right height but in front of the chest, pockets forward. The bone's own frame is
    # turned half round about the upright axis against the player's model space, so the case is turned too.
    # Owner, 2026-11-28, on seeing it on the back: carry it on the FRONT of the chest, slanted, long way
    # vertical, clear of the arms. That is the placement of the second test, which needs no half turn: the
    # case hangs in front of the chest with its pockets forward. FRONT = False puts it on the back again.
    half_turn = Matrix.Identity(4) if FRONT else Matrix.Rotation(math.radians(180), 4, "Z")
    return Matrix.Rotation(math.radians(-90), 4, "Z") @ half_turn @ place @ tilt @ upright @ Matrix.Translation(-centre)


MASS = {"af7": 1.1, "m41": 1.5, "mp40": 1.0, "p08": 0.35, "stg44": 1.1, "m107": 1.9, "pk": 1.2}


def tables(key, worn):
    exp = importlib.import_module("afstg44_dayz_export")
    ex = exp.ex
    exp._common()
    c = CASES[key]
    name = "afcase_" + key
    ex.P3D_FOLDER = "afcase"
    ex.MOD_DIR = "af_weapons\\afcase"
    ex.PREFIX = "SL" + key.upper() + "_"
    ex.ORIGIN_EMPTY = None
    ex.TEX_NAME = name
    ex.P3D_FILE = name + ("_back" if worn else "")
    ex.P3D_TEXTURE = ex.MOD_DIR + "\\data\\" + name + "_co.paa"
    ex.P3D_MATERIAL = ex.MOD_DIR + "\\data\\" + name + ".rvmat"
    ex.FIRE_MATERIAL = "dz\\data\\data\\penetration\\cloth.rvmat"
    ex.MASS_KG = MASS[key]
    ex.SKINS = (("", 0.0),)
    ex.EXTRA_SETS = ()
    ex.BODY_BONE = BONE if worn else None
    ex.SELECTIONS = {}
    ex.HIDE_BARREL = ()
    ex.UV_PRIORITY = {"Case": 1.0}
    ex.MEMORY = {"Mem_Centre": "afcase_centre"}
    ex.MEMORY_BONES = {}
    ex.MEMORY_AXES = {}
    ex.PROXIES = {}
    ex.RAW_QUADS = ()
    ex.EXTRA_TURN = turn_back(key) if worn else turn_ground(key)
    ex.FRESH_LOD1 = True                    # without a bake the model is built again, not read back from its file
    # Cloth, not steel: little shine, no bare-metal highlights.
    ex.SPEC_BASE, ex.SPEC_METAL, ex.GLOSS_SCALE, ex.CO_SCALE = 0.03, 0.10, 0.55, 1.0
    ex.SPEC_WORN, ex.AO_FLOOR = 0.0, 0.35
    ex.SPEC_VAR, ex.SPEC_CAVITY = 0.30, 0.30
    ex.GEOMETRY = [((-c["thick"], c["y0"], c["deep"]), (c["thick"], c["y1"], c["top"]))]
    return ex


def export_case(key, size, bake=True):
    global GAME
    GAME = True
    try:
        build(key)
        for worn in (False, True):
            ex = tables(key, worn)
            ex.REBUILD = lambda k=key: build(k)
            ex.export(bake=bake and not worn, tex_size=size)
            for ob in bpy.data.collections[ex.PREFIX + "DayZ"].objects:
                if ob.type == "MESH":
                    ob.data.calc_loop_triangles()
                    print("DAYZ|%s|%s|verts=%d|tris=%d" % (key, ob.name, len(ob.data.vertices), len(ob.data.loop_triangles)))
        c = CASES[key]
        print("CASEGAME|%s|length=%.3f|deep=%.3f|shallow=%.3f|thick=%.3f" % (
            key, c["y1"] - c["y0"], c["top"] - c["deep"], c["top"] - c["shallow"], 2 * c["thick"]))
    finally:
        GAME = False


def main():
    args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    keys = [a for a in args if a in WEAPONS] or list(WEAPONS)
    scene = bpy.context.scene
    if "model" not in args:
        size = next((int(a) for a in args if a.isdigit()), 2048)
        for key in keys:
            for ob in list(bpy.data.objects):
                bpy.data.objects.remove(ob, do_unlink=True)
            for col in list(bpy.data.collections):
                bpy.data.collections.remove(col)
            export_case(key, size, bake="nobake" not in args)
        return
    for key in keys:
        for ob in list(bpy.data.objects):
            bpy.data.objects.remove(ob, do_unlink=True)
        for col in list(bpy.data.collections):
            bpy.data.collections.remove(col)
        world = bpy.data.worlds.new("SL_World")
        world.use_nodes = True
        world.node_tree.nodes["Background"].inputs[0].default_value = (0.42, 0.44, 0.47, 1.0)
        world.node_tree.nodes["Background"].inputs[1].default_value = 0.7
        scene.world = world
        obs, bounds = build(key)
        render(key, bounds)


if __name__ == "__main__":
    main()
