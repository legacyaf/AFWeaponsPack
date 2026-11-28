# AF weapon cases

Owner, 2026-11-28, in order: "custom weapon slings capable of slotting our AF weapons, 1 sling per weapon
fitted exactly for that weapon, all black with details such as zippers pockets"; "more like a weapon case";
"add AF in orange"; "more realistic and normal, too many curves and edges"; "sit on the front chest slanted not
obstructing the arms, long way vertical"; "higher so the centre matches the character's centre torso"; "use
the vest slot instead of the backpack slot"; "the larger weapon cases should not be attachable to the belt,
only the smaller ones like the pistols".

| Class | Weapon | Case length | Deep end | Barrel end | Triangles (LOD 1) | Belt |
|---|---|---|---|---|---|---|
| `AF_WeaponCase_AF7` | `AF7_Vanguard` | 0.93 m | 0.21 m | 0.09 m | 10,034 | no |
| `AF_WeaponCase_M41` | `AFM41_Pathfinder` | 1.29 m | 0.20 m | 0.09 m | 8,825 | no |
| `AF_WeaponCase_MP40` | `AF_MP40` | 0.84 m | 0.20 m | 0.09 m | 9,713 | no |
| `AF_WeaponCase_P08` | `AF_P08` | 0.26 m | 0.15 m | 0.15 m | 4,015 | yes (`Belt_Right`) |
| `AF_WeaponCase_StG44` | `AF_StG44` | 0.92 m | 0.22 m | 0.10 m | 9,956 | no |
| `AF_WeaponCase_M107` | `AF_M107A1` | 1.58 m | 0.27 m | 0.12 m | 11,582 | no |
| `AF_WeaponCase_PK` | `AF_PeaceKeeper` | 1.03 m | 0.24 m | 0.12 m | 10,401 | no |

Sizes and triangle counts are the export's own printed figures (`CASEGAME|...`, `LOD 1 ... faces=`).

## The design

A plain black soft rifle case: a straight top, flat sides, round corners, a deep end for the stock and receiver
that tapers in one straight line to a shallower end for the barrel. On it: a main zip along the top with two
sliders, three zipped pockets on the outer side with "AF" in orange on the rear one, two webbing bands with a
carry handle between them, and on the body side two shoulder straps and belt loops. The pistol case is a small
rectangular pouch with one zipped pocket.

What is fitted to each weapon is the case's size. `blender/afsling.py` measures the weapon's working model
(`blender/<weapon>_dayz.blend`): its length, how deep its rear half and its front end are, and how thick it
is, and builds the case round those. The PeaceKeeper's separate stock is included in its outline.

Two earlier designs were shown and turned down: an open scabbard with the weapon's rear half showing, and a
case that followed the weapon's outline closely ("too many curves and edges").

## In the game

- **Slot.** The case is clothing in the `Vest` slot. The P08 case can also go on a belt, in `Belt_Right`
  (the holster's place). The long cases have no belt slot.
- **Its own weapon only.** Each case has one attachment slot, `AFCase_<weapon>` (`CfgSlots`), and only that
  weapon lists it in its `inventorySlot[]`. The weapon is hidden while inside (the case is closed) and keeps
  its magazine and attachments. The Gold variants inherit their weapon's line, so they fit the same case.
- **The weapons' own slots.** `inventorySlot[] += {...}` does not append in this build chain: the AF-7 was
  left with the case slot alone and could not be slung (build of 2026-11-28). So each weapon's line is written
  in full: `Shoulder`, `Melee` and the case slot for the rifles and submachine guns, `Pistol` and the case
  slot for the P08. The parents' slots were measured (`test/AFCaseProbe`, `docs/case_probe.txt`).
- **Two models per case.** `afcase_<weapon>.p3d` is the item (ground, hands, inventory, on a belt).
  `afcase_<weapon>_back.p3d` is the worn one (`ClothingTypes`): every point belongs to the selection
  `Spine3`, the upper spine bone, so the case follows the chest (`afcase/model.cfg`, skeleton `AF_Case_Worn`).

### Where the worn model has to be (found in three test runs)

1. Written in the player's model space, the case hung 1.2 m too high: the game moves a worn point by its
   bone's whole placement. So the points are written relative to the bone (`BONE_AT`, the standing position of
   `Spine3`, measured: -0.0097, 1.2320, -0.0426).
2. Then it was at the right height but in front of the chest with the pockets forward: the bone's own frame
   is turned half round about the upright axis against the player's model space.
3. With a half turn it sat on the back, pockets outward. The owner then asked for the chest, which is
   placement 2 again (`FRONT = True`): slanted 28 degrees, its middle at the middle of the torso (1.25 m).

## Tests

- `test/AFCaseProbe.ChernarusPlus`: bone positions, belt slots, the vanilla weapons' slots.
- `test/AFCaseTest.ChernarusPlus`: every case worn, its weapon put in, a wrong weapon and a second weapon
  tried, each weapon's slots printed, five pictures per case; then every case tried on a belt.

Last run, 2026-11-28 14:51: all seven worn in `Vest`; own weapon in, wrong and second weapon refused; weapons
keep `Shoulder`/`Melee` (P08 `Pistol`); on the belt only the P08 case attached (`Belt_Right`, pistol inside).
Pictures: `docs/img/case_ingame_*.png`.

Two things about taking the pictures: a case photographed 1.5 s after it is put on can still be plain grey
(textures not loaded; the mission now waits 6 s), and the first case's pictures have had the start menu over
the scene, so the mission photographs the AF-7 case again at the end. Two games running at once also gave
untextured pictures.

## Not tested

- Movement: only a standing player was photographed. Running, crouching, prone and aiming are unchecked, and a
  long case will pass through the legs and arms. The M107A1 case reaches from above the head to the shins.
- The female character, a second player, a server.
- The case as an item on the ground and its inventory picture.
- One build (the one with the broken weapon slots) crashed the game once; the three runs after the fix were clean.

## Known rough edges

- From the side the worn case stands a few centimetres off the chest.
- "AF" reads sideways on the worn case, because the case hangs lengthwise.
- The pistol case on the belt sits where the game puts a holster, toward the back of the right hip.
- The texture bake is used as it comes (no levels pass), at 2048.

## Loot

`server/af_ce/af_weapons_types.xml`: 3 of each case on the map, Military, Tier 3-4, category containers. They
spawn empty.

## Rebuilding

`blender -b --factory-startup --python blender/afsling.py -- 2048 [<weapon> ...]` bakes and exports (add `nobake` to
export again without baking, `model` for previews only). Convert the PNGs in `blender/textures/afcase_*` to `.paa` in
`source/AF_Weapons/afcase/data`. `python blender/afsling_game_files.py af7 m41 mp40 p08 stg44 m107 pk` writes the
materials, `model.cfg` and the generated blocks in `config.cpp`. Then `build.bat`.
