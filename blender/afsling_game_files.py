"""Writes the game files for the AF weapon cases: materials, model.cfg, config entries. Run again at any time:
the generated block in config.cpp is replaced, the weapons' slot lines are added once.
  python blender/afsling_game_files.py af7 [m41 ...]      (only the cases whose models exist)"""
import os
import re
import sys
REPO = r"C:\GithubRepo\AFWeaponPack\AFWeaponsPack-main"
# key -> class suffix, weapon classes that go in it, display name, inventory size, weight (g), the weapon's own slots
CASES = {
    "af7": ("AF7", ["AF7_Vanguard"], "AF-7 Vanguard", (9, 3), 1100),
    "m41": ("M41", ["AFM41_Pathfinder"], "AF M41 Pathfinder", (10, 3), 1500),
    "mp40": ("MP40", ["AF_MP40"], "AF MP40", (8, 3), 1000),
    "p08": ("P08", ["AF_P08"], "AF P08", (3, 2), 350),
    "stg44": ("StG44", ["AF_StG44"], "AF StG 44", (9, 3), 1100),
    "m107": ("M107", ["AF_M107A1"], "AF M107A1", (10, 4), 1900),
    "pk": ("PK", ["AF_PeaceKeeper"], "AF PeaceKeeper", (9, 3), 1200),
}
keys = [k for k in sys.argv[1:] if k in CASES]


def write(rel, text):
    p = os.path.join(REPO, rel)
    os.makedirs(os.path.dirname(p), exist_ok=True)
    open(p, "w", encoding="utf-8", newline="\n").write(text)


# ---- materials: the Vampir scope's three, with the case's textures and cloth lighting ----
for key in keys:
    for suffix in ("", "_damage", "_destruct"):
        src = open(os.path.join(REPO, "source", "AF_Weapons", "afstg44", "data", "afvampir%s.rvmat" % suffix), encoding="utf-8").read()
        src = src.replace("afstg44", "afcase").replace("afvampir", "afcase_" + key)
        src = re.sub(r"^// .*$", "// AF weapon case (%s)%s. Written by the case generator; cloth: little shine." % (
            CASES[key][2], ", '%s' look" % suffix[1:] if suffix else ""), src, count=1, flags=re.M)
        src = re.sub(r"specular\[\] = \{[^}]*\};", "specular[] = {0.25, 0.25, 0.25, 1};", src)
        src = re.sub(r"specularPower = [0-9.]+;", "specularPower = 25;", src)
        write("source/AF_Weapons/afcase/data/afcase_%s%s.rvmat" % (key, suffix), src)

# ---- model.cfg ----
models = ""
for key in keys:
    models += """
	class afcase_%(k)s: Default
	{
		sections[] = {"camo"};
	};
	class afcase_%(k)s_back: Default
	{
		skeletonName = "AF_Case_Worn";
		sections[] = {"camo"};
	};
""" % {"k": key}
write("source/AF_Weapons/afcase/model.cfg", """// model.cfg for the AF weapon cases (blender/afsling.py).
// afcase_<weapon>.p3d       the case as an item: on the ground, in the hands, in the inventory picture.
// afcase_<weapon>_back.p3d  the same case as worn on the back: it is in the player's model space and every
//                           point belongs to the selection "Spine3", the upper spine bone, so it follows the
//                           player's back. Only the bones up to that one are named here.

class CfgSkeletons
{
	class Default
	{
		isDiscrete = 1;
		skeletonInherit = "";
		skeletonBones[] = {};
	};

	class AF_Case_Worn: Default
	{
		isDiscrete = 0;
		skeletonInherit = "";
		skeletonBones[] =
		{
			"Pelvis", "",
			"Spine", "Pelvis",
			"Spine1", "Spine",
			"Spine2", "Spine1",
			"Spine3", "Spine2"
		};
	};
};

class CfgModels
{
	class Default
	{
		sectionsInherit = "";
		sections[] = {};
		skeletonName = "";
	};

	// Class names MUST equal the p3d file names
%s};
""" % models)

# ---- config.cpp ----
p = os.path.join(REPO, "source", "AF_Weapons", "config.cpp")
s = open(p, encoding="utf-8", newline="").read()
crlf = "\r\n" in s
s = s.replace("\r\n", "\n")

# Owner, 2026-11-28: only the small cases, like the pistol's, go on a belt; the long ones never do.
BELT_CASES = ("p08",)
BELT = "\t\tinventorySlot[] = {\"Vest\", \"Belt_Right\"};      // also on a belt, in place of a holster (small cases only)\n"
items = ""
slots = ""
for key in keys:
    suffix, weapons, name, size, weight = CASES[key]
    d = "AF_Weapons\\afcase\\data\\afcase_" + key
    items += """	class AF_WeaponCase_%(suffix)s: AF_WeaponCase_Base
	{
		scope = 2;
		displayName = "%(name)s Case";
		descriptionShort = "A black Allied Forces soft case made for the %(name)s and nothing else. Zipped pockets, a carry handle and shoulder straps. Worn slanted across the chest, in the vest slot.";
		model = "\\AF_Weapons\\afcase\\afcase_%(key)s.p3d";
		attachments[] = {"AFCase_%(suffix)s"};
%(belt)s		itemSize[] = {%(w)d, %(h)d};
		weight = %(weight)d;
		hiddenSelectionsTextures[] = {"%(d)s_co.paa"};
		hiddenSelectionsMaterials[] = {"%(d)s.rvmat"};
		class ClothingTypes
		{
			male = "\\AF_Weapons\\afcase\\afcase_%(key)s_back.p3d";
			female = "\\AF_Weapons\\afcase\\afcase_%(key)s_back.p3d";
		};
		class DamageSystem
		{
			class GlobalHealth
			{
				class Health
				{
					hitpoints = 150;
					healthLevels[] =
					{
						{1.0, {"%(d)s.rvmat"}},
						{0.7, {"%(d)s.rvmat"}},
						{0.5, {"%(d)s_damage.rvmat"}},
						{0.3, {"%(d)s_damage.rvmat"}},
						{0.0, {"%(d)s_destruct.rvmat"}}
					};
				};
			};
		};
	};
""" % {"suffix": suffix, "name": name, "key": key, "w": size[0], "h": size[1], "weight": weight, "d": d,
       "belt": BELT if key in BELT_CASES else ""}
    slots += """	class Slot_AFCase_%(suffix)s
	{
		name = "AFCase_%(suffix)s";
		displayName = "%(name)s";
		ghostIcon = "set:dayz_inventory image:shoulderleft";
	};
""" % {"suffix": suffix, "name": name}

BEGIN_V, END_V = "\t// >>> AF weapon cases (generated: see docs/CASES.md)\n", "\t// <<< AF weapon cases\n"
BEGIN_S, END_S = "\t// >>> AF weapon case slots (generated)\n", "\t// <<< AF weapon case slots\n"
block_v = BEGIN_V + """	// One soft case per AF weapon, sized to it (blender/afsling.py). Worn slanted across the chest, in the vest slot (owner, 2026-11-28: the chest, then the vest slot).
	// Each has one slot that only its own weapon has (CfgSlots, and the weapon's inventorySlot[] line), so
	// nothing else goes in. The weapon is hidden while it is inside: the case is closed.
	class Clothing;
	class AF_WeaponCase_Base: Clothing
	{
		scope = 0;
		inventorySlot[] = {"Vest"};
		itemInfo[] = {"Clothing", "Vest"};
		rotationFlags = 16;
		varWetMax = 0.49;
		heatIsolation = 0.1;
		repairableWithKits[] = {2};
		repairCosts[] = {30.0};
		soundAttType = "Outdoor";
		hiddenSelections[] = {"camo"};
	};
""" + items + END_V
block_s = BEGIN_S + slots + END_S


def put(s, begin, end, block, anchor):
    if begin in s:
        a, b = s.index(begin), s.index(end) + len(end)
        return s[:a] + block + s[b:]
    assert anchor in s, anchor
    return s.replace(anchor, anchor + block, 1)


s = put(s, BEGIN_V, END_V, block_v, "class CfgVehicles\n{\n")
s = put(s, BEGIN_S, END_S, block_s, "class CfgSlots\n{\n")
# each weapon gains its case's slot, beside the slots it already has (measured: test/AFCaseProbe)
s = re.sub(r'\t\tinventorySlot\[\] \+?= \{[^}]*"AFCase_\w+"\};[^\n]*\n', "", s)      # earlier tries' lines
# "+=" does not append here: in the build of 2026-11-28 the AF-7 was left with the case slot alone. So the
# list is written in full. The inherited slots were measured in game (docs/case_probe.txt): every rifle and
# submachine gun parent has Shoulder and Melee, the P1 pistol has Pistol.
OWN = {"AF_P08": '"Pistol"'}
for key in keys:
    suffix, weapons = CASES[key][0], CASES[key][1]
    for w in weapons:
        m = re.search(r"\n\tclass %s: \w+\n\t\{\n\t\tscope = 2;\n" % re.escape(w), s)
        assert m, w
        line = '\t\tinventorySlot[] = {%s, "AFCase_%s"};      // the slots it inherits, and its AF case\n' % (OWN.get(w, '"Shoulder", "Melee"'), suffix)
        if "AFCase_" + suffix + '"};' not in s[m.end():m.end() + 300]:
            s = s[:m.end()] + line + s[m.end():]
if '"DZ_Characters_Vests"' not in s:
    s = s.replace('"DZ_Weapons_Supports"};', '"DZ_Weapons_Supports", "DZ_Characters", "DZ_Characters_Vests"};', 1)
if crlf:
    s = s.replace("\n", "\r\n")
open(p, "w", encoding="utf-8", newline="").write(s)
print("wrote game files for", keys)
