# AF universal suppressors

Owner, 2026-11-28: "build universal suppressors, add AF somewhere on it, send me previews before proceeding";
after the previews: "make the AF orange", "two suppressors", "they should last longer".

| | AF_Suppressor_Rifle | AF_Suppressor_Pistol |
|---|---|---|
| Fits | `weaponMuzzleM4`, `weaponMuzzleAK`, `suppressorImpro`: M4 and AK pattern rifles, the SVD and AUG, and every rifle that takes the improvised suppressor (Mosin, SKS, hunting rifles, FAL, SCAR-H); AF-7, PeaceKeeper, StG 44, M41 | `pistolMuzzle`: pistols and submachine guns; AF MP40, AF P08 |
| Size | 185 mm long, 39 mm across; 0.45 kg, 3 x 1 | 135 mm, 33 mm; 0.25 kg, 3 x 1 |
| Life | `barrelArmor` 6750 (vanilla rifle suppressor 2250): three times as many shots | 1800 (vanilla pistol suppressor 600) |
| Sound, recoil, sway | inherited from the vanilla `M4_Suppressor` | inherited from the vanilla `PistolSuppressor` |
| Loot | 6 on the map, Military, Tier 3-4 | 6, Military and Police, Tier 3-4 |

Marked "AF" in orange on both sides, with an orange band. Files: `blender/afsuppressor.py`,
`source/AF_Weapons/afmuzzle/` (`afsup_rifle.p3d`, `afsup_pistol.p3d`, `model.cfg`, `data/`), `AF_Suppressor.c`.

## How one model fits every weapon

Measured in game with the public script API (`test/AFMuzzleProbe`, `docs/muzzle_slot_probe.txt`): a muzzle
slot's proxy is not at the muzzle. Its origin is from 5 cm behind the weapon's muzzle point (SKS) to 14 cm in
front of it (AKM), differently on every weapon even within one slot, and on some weapons (Mosin, SKS,
Winchester 70, CZ 61) it is turned half round about the bore. A fixed model would hang in the air in front of
one rifle and sit round the barrel of the next.

So each suppressor is one bone, `can`, with two animations (`afmuzzle/model.cfg`), set by the script when it is
fitted (`AF_SuppressorBase.AF_Fit`):

- `slide` moves it along the bore (0.50 m of travel) so that its rear is 2 cm behind that weapon's own muzzle
  point (`usti hlavne`, read from the weapon in the suppressor's space);
- `flip` turns it half round about the bore so that "AF" stands upright where the proxy is turned.

Where the game gives no usable position for the attachment (our own weapons lying on the ground reported the
weapon's origin), a short table of our six weapons gives the same two numbers. A muzzle point more than 10 cm in
front of the proxy is not believed (the vanilla AUG's is 28 cm ahead of its barrel): the suppressor then sits
where the vanilla one for that slot sits.

Vanilla muzzle proxies expect a part whose own frame is x down, y rearward, z right. The suppressor is built
upright and the exporter turns it (`ex.EXTRA_TURN`, new, with `MEMORY_AXES` and `MEMORY_BONES` for the
animation axis and the moving muzzle point).

## In-game tests (`test/AFSuppressorTest`, offline)

- All 14 rifles and 8 pistols and submachine guns in the test took the right suppressor, and it sits on the
  muzzle of each (`docs/img/suppressor_ingame_all.png`). The log has the fit of each: measured on the 16 vanilla
  weapons, from the table on our 6.
- Refused, as intended: the rifle suppressor on a pistol, the pistol one on a rifle, an improvised suppressor
  and a bayonet beside ours on an AKM.
- First run: the AUG's suppressor hung 25 cm in front of the barrel (its muzzle point); fixed as above.
- Loose on the ground it stands on end when spawned by the test, as the vanilla `M4_Suppressor` does beside it.

## Not tested

- Firing with it: the suppressed sound, the wear per shot, the smoke at its muzzle.
- In the hands and on a server: that the fit follows on every client and survives a restart.
- Weapons from other mods: they use the measured fit, which needs a `usti hlavne` point on the weapon.
