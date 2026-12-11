# AF Weapons Pack: in-game test checklist

Run this on the test server after every published build. It takes about ten minutes and produces the same set of evidence each time, so a problem is caught in one round.

## Before you start

1. Publish the build and update the mod on the server and your client.
2. Restart the server. The licence check only runs at start.
3. Check the server log for `[AF_Weapons] Server licence OK.` If it says `NOT LICENSED`, stop: the weapons will delete themselves. See the Mod Shop staff panel for the address the server actually called from.

## How to capture

- **Use video (MP4) or SDR screenshots where you can.** HDR screenshots (`.jxr`) clip bright areas when converted and make finishes look washed out.
- Daylight, sun behind you, for anything about colour or finish.
- One weapon at a time: spawn it, do the steps, then the next.

## The checks

Do every step for **each finish** (`AF7_Vanguard`, `AF7_Vanguard_Gold`).

| # | What to do | What to capture | What it tells us |
|---|---|---|---|
| 1 | Open the inventory view of the rifle with no attachments, side-on | Screenshot | Overall look, finish colours, AF plates |
| 2 | Hold the rifle in first person and look down at it | Screenshot | Texture sharpness, scratches, missing surfaces |
| 3 | Third person, standing, from the right and the left | 2 screenshots | Hand positions, how it sits on the body |
| 4 | Aim down the iron sights, no optic | Screenshot | Sight alignment, rear sight visible and not cut off, no blur |
| 5 | Fit an optic and aim | Screenshot | Optic height and position on the rail |
| 6 | Fire five rounds, camera on the ejection port | Short clip | Bolt movement, casing ejection, muzzle flash position |
| 7 | Reload with a 30-round STANAG | Short clip | Reload animation, magazine path into the well |
| 8 | Inventory side-on with each magazine in turn: 30-round STANAG, coupled, 60-round, CMAG, LAR | Screenshot each | Magazine fit |
| 9 | Fit a suppressor, inventory side-on | Screenshot | Suppressor position; muzzle brake hidden underneath |
| 10 | Fit a flashlight, switch it on | Screenshot | Flashlight position and beam direction |
| 11 | Drop the rifle on flat ground and walk around it | Screenshot | Ground pose, collision, shadow |
| 12 | Walk away from the dropped rifle to about 5 m, 20 m, 50 m and 100 m | Screenshot at each | LOD changes: no popping, shape holds, no holes or wrong colours (LODs 5-7 are new in 0.8.2) |
| 13 | Damage the rifle with an admin tool to Damaged and Ruined | Screenshot each | Damage overlays |
| 14 | Chamber a loose 5.56 round, then a loose .308 round | Note what happens | Both calibres chamber by hand |

## Multiplayer

With a second player on the server:

- Each of you sees the other's rifle with the right finish and attachments.
- Fire while the other watches: muzzle flash and sound come from the right place.
- One of you reloads: the magazine swap looks right from the outside.

## Performance

- Note your frame rate holding a vanilla M4, then holding the AF-7, in the same spot.
- Repeat with five AF-7s dropped on the ground nearby.

## Sending results

Send the screenshots and clips in one message with the build version. Say which step each problem belongs to, for example "step 8, 60-round sits too far back".

## AF M41 Pathfinder: first-test checks

Do these for `AFM41_Pathfinder` (and glance at `AFM41_Pathfinder_Gold` for the finish). Steps 1-4, 11-13 of the table above apply as they are. These replace the magazine and bolt steps:

| # | What to do | What to capture | What it tells us |
|---|---|---|---|
| M1 | Load five loose rounds, then cycle the bolt slowly, camera on the right side of the action | Short clip | Whether the handle lifts, and the bolt and cocking piece slide back together |
| M2 | Fire and cycle, first person | Short clip | Hand reaches the bolt knob; casing ejects from the port |
| M3 | Load with a stripper clip | Short clip | Loading animation |
| M8 | (0.8.1) Open the bolt on a loaded rifle, look down into the action; repeat on an empty rifle | 2 screenshots | Two brass rounds show in the magazine when loaded and are gone when empty |
| M9 | (0.8.1) Inventory view, left side of the receiver and both sides of the butt | 3 screenshots | Stamps are readable and the right way round: `AF M41 / 1941`, `No 07386`, the round cartouche, the boxed serial |
| M12 | (0.9.0) Both rifles, both finishes, close up in the inventory view and in first person | Screenshots | Every part is textured (no white, pink or black parts); furniture and metal both look right; checkering on the M41 wrist and fore-end |
| M13 | (0.9.0) Damage a rifle to Damaged and to Ruined (shoot it or use an admin tool) | 2 screenshots | Scratches and the ruined look appear on both the metal and the furniture |
| M10 | (0.8.3) Fit a ghillie wrap (any colour) | 2 screenshots, both sides | Wrap pieces sit on the receiver, handguard and butt as they do on the vanilla Mosin; none floating |
| M11 | (0.8.3) Hold the rifle in first and third person, and aim | 2 screenshots | The leather sling hangs under the rifle and does not cut through the hands or the arm |
| M4 | Fit a PU scope, inventory side-on and aimed | 2 screenshots | Scope sits on the receiver, not floating or sunk; scope view works |
| M5 | Fit the compensator, then the improvised suppressor, then the bayonet | Screenshot each | Muzzle attachment positions |
| M6 | Aim down the iron sights | Screenshot | Front blade centred in the rear notch |
| M7 | Carry it on the back and in the hands, third person | 2 screenshots | Length and position against the body |

## Automated in-game test (since 0.9.0)

`test\run_test.ps1` starts DayZDiag offline with the built mod and the mission in `test\AFWeaponsTest.ChernarusPlus`. The mission lays every rifle out on the north-west airfield runway (both finishes, with attachments, damaged, ruined, and the vanilla Mosin and M4 for comparison), raises the M41 in the player's hands, fires, works the bolt, moves a scripted camera through about 60 shots and quits. The script saves a picture of the game window for each shot into `test\profiles\af_*.png`. Steam must be running; it takes about four minutes. `-Mission AFMP40Test.ChernarusPlus` runs the MP40 version (raise, bolt, magazine swap), `-Mission AFP08Test.ChernarusPlus` the P08 version. The script wakes the monitor and keeps it on while it runs: with the display asleep every picture comes out black.

It covers: every part textured, both finishes, attachments fitted, damage states, hand positions when aimed, sling, bolt cycle. It does not cover: first-person view and sights, the firing animation itself (the scripted shot does not play it), reloading, sound, distance LODs beyond about 12 m, anything multiplayer or the licence check.

Result on 0.9.0 (2026-11-18): all rifles spawned, all attachments fitted, both texture sets drawn on both rifles in both finishes, damaged and ruined looks applied to metal and furniture, bolt cycle played with the cocking piece staying on the bolt. Sheets of the pictures are in `docs\img\ingame`.
## Frame-rate and LOD test

`test\run_test.ps1 -Mission AFPerfTest.ChernarusPlus -TimeoutSeconds 600` lays 1,600 of one weapon on the runway and averages the frame rate from 15, 30 and 120 m (lines `[AFPerf] <name> <metres> <fps>` in the script log). It does that for each AF weapon and the vanilla weapon it is built on, bare and with attachments (a name ending in `+`), and for the magazines alone. Then it photographs one of each AF weapon and a vanilla Mosin from 2 to 80 m (`af_pull_*.png`). This PC caps at 180 fps and 196 weapons never pulled it below the cap, hence 1,600. Keep the game window in front: in the background the game drops to about 20 fps and the numbers mean nothing.

Result on 2026-11-19 (pack 0.10.0), extra frame time for 1,600 weapons at 15 m over the empty runway (5.6 ms):

| | bare | with attachments |
|---|---|---|
| AF-7 | 2.5 ms | 6.3 ms (magazine) |
| M4A1 | 1.9 ms | 10.3 ms (handguard, stock, magazine) |
| M41 | 2.5 ms | |
| Mosin | 2.2 ms | |
| MP40 | 2.4 ms | 5.9 ms (magazine) |
| UMP-45 | 1.9 ms | 2.9 ms (magazine) |

Bare, the AF weapons cost what the vanilla ones do, although they have up to twice the triangles; the cost is per object, not per triangle. An attached magazine adds about 3.6 ms on the AF-7 and the MP40, in line with the M4A1's 2.8 ms per attachment; the UMP-45's 1.1 ms is the odd one out and was not explained. Marking LODs 1-4 `lodnoshadow` (as vanilla models do) changed nothing and was not kept.

The white dot in the middle of the pull-back pictures is the crosshair. It was once mistaken for a fault on the M41, which lay under it.
## After the texture budget and idle-script change (December 2026)

Checks for the change that shrank the textures (`docs/PIPELINE.md`, Texture budget), moved the gold floral finishes to the PeaceKeeper gold's lighting and stopped idle script work:

1. **Textures:** each weapon held, aimed and in the inventory preview, beside its vanilla base. Look for blur on the AF logo, the "legacy was here" lettering and the gold floral pattern.
2. **Gold finishes** (AF-7, M41, MP40, P08, StG 44): in sun, shade and at 20-50 m. The gold should keep its shine at a distance; check that the black parts of the gold skins have not turned brown or grey. To go back, the old values are in each gold `.rvmat`'s header comment.
3. **M107 scope:** aim in and out several times, at 6x and 12x: the reticle, zoom and range readout appear on entering and disappear on leaving, including after dropping the rifle while aimed.
4. **PeaceKeeper counter:** fire, reload, unload, swap magazines from the inventory with the rifle on the back, then take it in hand: the count is right each time, on your rifle and on another player's (`test/mp`).
5. **AFPerfTest:** run it again and add the M107, PeaceKeeper, StG 44 and the cases to the table above.
