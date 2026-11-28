# AF IR Red Dot Sight

Owner, 2026-11-28: "lets make a infa red red dot sight that is universal".

| | |
|---|---|
| Class | `AF_IRDotOptic` (config inherits the vanilla `M68Optic`; script class on `ItemOptics`) |
| Fits | `weaponOptics` (rails: most vanilla rifles and SMGs, AF-7, PeaceKeeper), `weaponOpticsAK` (AK side rails, SVD, VSS), `weaponOpticsMosin` (Mosin, SKS, AF M41), `weaponOpticsHunting`, `weaponOpticsAFStG` (AF StG 44) |
| Does not fit | pistols, the crossbow, the M107A1 (built-in scope), the MP40 and P08 (no optics mount) |
| View | 1x red dot. At night, with a charged battery and infrared on (the default), a green infrared picture shows through the sight only; the rest of the view stays dark |
| Power | a 9 V battery (vanilla `Battery9V`). The dot is lit while a charged battery is fitted |
| Size | 0.35 kg, 2 x 1 in the inventory; one 2048 texture set (`afirdot`) |
| Files | `blender/afirdot.py`, `source/AF_Weapons/afoptics/` (`afirdot.p3d`, `model.cfg`, `data/afirdot*`), `AF_IRDotOptic.c`, `AF_IRDotCamera.c` |
| Loot | 4 on the map, Military, Tier 3-4; half spawn with a battery (`server/af_ce`) |

## How one sight fits every mount

The game gives each optics slot its own proxy: a place and a frame on the weapon. A sight is one model, so a
model made for a rail lands in the wrong place on an AK's side rail. Measured in game with the public script API
(`test/AFOpticSlotProbe`, `docs/optic_slot_probe.txt`):

- Vanilla proxies expect a sight whose own frame is x up, y rearward, z left.
- Rails: the origin is the top of the rail; the vanilla tube red dot's axis is 39 mm above it.
- AK side rail: the origin is at the side rail, 8.4 mm left of the rifle's centre line; the vanilla AK red dot's
  eye is 70 mm above it. Ours sits lower, 63.5 mm.
- Mosin and hunting slots: the origin is on the receiver top, so the rail clamp serves.
- AF StG 44: our own proxy, in our exporter's frame (x rearward, y up); the origin is the sight's axis.

So the model holds the sight three times, each with its own mount and turned for its proxy: `hide_rail`,
`hide_ak`, `hide_stg`. The script shows the one for the slot the sight is in (`SetSimpleHiddenSelectionState`)
and hides the other two. Loose, it shows the rail clamp.

The game reads one eye point from a sight (`eyescope`), the rail sight's. For the other two the aiming camera
(`AF_IRDotCamera.c`, a small addition to the game's camera classes that only acts on this sight) takes
`eyescope_ak` or `eyescope_stg`.

The red dot is a clear face in each tube (`dot_rail`, `dot_ak`, `dot_stg`). Lit, it gets our own dot picture
(`afirdot_dot_ca.paa`) and, on the rail and AK sights, the material the vanilla tube red dot uses (read from its
config at run time, not copied). That material places the dot by the model's own axes, so the turned StG sight
uses a plain lit face instead.

## In-game tests (`test/AFIRDotTest`, the game's own camera)

First run, 2026-11-28:
- It attached to M4A1, AKM, AF StG 44, Mosin 91/30, PeaceKeeper, SVD, Winchester 70, AF-7, AF M41 and SCAR-H, and
  not to the FNX-45 pistol.
- Aiming, the camera was at the right eye point for each mount (camera in weapon space: M4A1 0.218, 0.138, 0.000;
  AKM 0.228, 0.165, -0.010, the AKM's centre line; StG 44 0.230, 0.169, -0.010).
- Night: `nvType=8` (night vision) with the battery in and night mode; `nvType=0` with night mode switched off,
  and with the battery out. By day `nvType=0`.
- Found: the AK plate sat inside the receiver wall and above the side rail; the StG sight showed no dot; the dot
  was small and faint in daylight.

Second run, 2026-11-28, after a rebake with three fixes:
- AK plate 4.5 mm further out and 10 mm lower: it now sits on the side rail, outside the receiver wall.
- The StG sight's dot is a plain lit face (the vanilla dot material places the dot by the model's axes, and
  that sight is turned): the dot shows.
- Dot picture larger (core 6 % of the tube's radius, was 4 %).
- Same camera points and night-vision states as the first run. Pictures: `docs/img/irdot_ingame_*.png`.

## Infrared through the sight only (owner, 2026-11-28)

Owner: "Infrared should only be visible through the sight instead of making the whole first person view NVG".
The game's night vision is a filter over the whole screen, so it is no longer used (`GetCurrentNVType` returns
none). Instead, while the player aims through the sight at night with a charged battery and infrared on, the
sight makes a narrow green spot light (`AF_IRDotLight`) 0.9 m in front of the eye, along the sight's axis. It is
made only on the aiming player's own game, so no other player sees it, and it is narrower than the tube's
window, so it lights what is seen through the tube and nothing beside it. It goes when the player stops aiming.

- First try: the beam faced the shooter and lit the inside of the tube. In this model's space "forward" lies
  along an up-down axis, and `VectorToAngles` turned it round; the angles now come from a matrix
  (`Math3D.DirectionAndUpMatrix`, `MatrixToAngles`).
- Tuned in one run of nine settings (`test/AFIRBeamTune`, M4A1, `docs/img/irdot_beam_tuning.png`): angle 8 and
  12 stay inside the window, 20 and more spill round the sight; brightness 8 gives a clear green picture, 40
  burns out to white; 0.3 m ahead, or at the eye, lights the rifle's own front sight.
- Kept: angle 11, brightness 8, range 150 m, 0.9 m ahead, no ambient share.
- Checked at night on all three mounts (`test/AFIRBeamCheck`, `docs/img/irdot_beam_mounts.png`; run at
  brightness 10): M4A1, AKM and AF StG 44 show the green picture in the window only, and nothing when not aiming.

## Not done

- Pistols and the crossbow (their slot would need a fourth, much lower mount).
- The battery drains only while aiming (the game switches a sight on when the player looks through it).
- The infrared switch is the vanilla "switch mode" action, which needs the sight in the hands, not on a weapon.
- The infrared picture reaches about 150 m and is strongest close by; it is a light, not an amplifier.
- The infrared states were read from the log on the rail mount in the long test; the beam itself was seen on all three.
- Not tried on a server with a second player.
