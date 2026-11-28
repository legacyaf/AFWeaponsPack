Allied Forces Weapons Pack - loot files for server owners
==========================================================

These files make the AF-7 Vanguard, AF M41 Pathfinder, AF MP40, AF P08, AF StG 44 and AF M107A1 spawn as loot. They only matter on the
server; players do not need them. Your server also needs a licence for the
mod to work at all (see the Workshop page).

Files
  af_weapons_types.xml            what spawns, how many, and where
  af_weapons_spawnabletypes.xml   what can spawn attached (optic, magazine)

Class names
  AF7_Vanguard        standard finish. Spawns: 3 on the map, Military, Tier 3-4.
  AF7_Vanguard_Gold   gold floral finish. Does NOT spawn by default (nominal 0).
                      Raise nominal and min in af_weapons_types.xml to change that.
  AFM41_Pathfinder    bolt-action sniper rifle (7.62x54R). Spawns: 4 on the map,
                      Military and Hunting, Tier 2-3. Can spawn with a PU scope.
  AFM41_Pathfinder_Gold  gold floral finish. Does NOT spawn by default (nominal 0).
  AF_MP40             submachine gun (9x19). Spawns: 5 on the map, Military and Police,
                      Tier 2-3. Most spawn with their magazine fitted.
  AF_MP40_Gold        gold floral finish. Does NOT spawn by default (nominal 0).
  Mag_AFMP40_32Rnd    the MP40's 32-round magazine. Spawns: 10 on the map. The MP40 takes
                      no other magazine, so do not leave this one out.
  AF_P08              service pistol (9x19). Spawns: 8 on the map, Military, Police and
                      Town, Tier 1-3. Most spawn with their magazine fitted.
  AF_P08_Gold         gold floral grips. Does NOT spawn by default (nominal 0).
  Mag_AFP08_8Rnd      the P08's 8-round magazine. Spawns: 14 on the map. The P08 takes
                      no other magazine, so do not leave this one out.
  AF_StG44            assault rifle (7.62x39). Spawns: 3 on the map, Military, Tier 3-4.
                      Most spawn with their magazine fitted, some with the ZF4 scope.
  AF_StG44_Gold       gold floral finish. Does NOT spawn by default (nominal 0).
  Mag_AFStG44_30Rnd   the StG 44's 30-round magazine. Spawns: 8 on the map. The StG 44 takes
                      no other magazine, so do not leave this one out. It holds the
                      vanilla 7.62x39 rounds.
  AF_ZF4Optic         1.5x scope that fits only the StG 44. Spawns: 2 on the map.
  AF_WeaponCase_AF7, _M41, _MP40, _P08, _StG44, _M107, _PK
                      black soft cases, one per AF weapon; each takes only its own weapon. Worn in the
                      vest slot (the P08 case also on a belt). Spawn empty: 3 of each, Military, Tier 3-4.
  AF_Suppressor_Rifle   suppressor for rifles of every pattern. Spawns: 6 on the map, Military, Tier 3-4.
  AF_Suppressor_Pistol  suppressor for pistols and submachine guns. Spawns: 6, Military and Police.
                      Both last three times as long as the vanilla suppressors.
  AF_IRDotOptic       red dot sight with an infrared picture through it at night. Fits rails, receiver tops, AK
                      side rails and the StG 44. Spawns: 4 on the map, Military, Tier 3-4.
                      It needs a 9 V battery (vanilla Battery9V); half spawn with one.
  AF_VampirOptic      3x night scope that fits only the StG 44. Spawns: 1 on the map, Military,
                      Tier 4. It needs a 9 V battery (vanilla Battery9V); half spawn with one.
  AF_M107A1           .50 BMG anti-materiel rifle. Spawns: 2 on the map, Military, Tier 4.
                      Its 6-12x scope is built in; half spawn with their magazine fitted.
  Mag_AFM107_10Rnd    the M107A1's 10-round magazine. Spawns: 4 on the map. The M107A1 takes
                      no other magazine, so do not leave this one out.
  Ammo_AF50BMG        .50 BMG rounds, the only rounds the M107A1 fires. Spawns: 6 on the map,
                      Military, Tier 3-4.
  AF_WeaponRepairKit  repair kit for the pack's weapons. Spawns: 6 on the map, Military and
                      Police, Tier 2-4. How it behaves is set in AF_WeaponsPack.json.

Settings
  The server writes AF_WeaponsPack.json into its profiles folder on first start. Recoil, sway,
  damage, jam chance, wear, the repair kit and the aim sounds are all set there, per weapon
  and for the whole pack. The mod's page lists every setting.

OPTION A - paste into your existing files (simplest)
  1. Open af_weapons_types.xml and copy everything between <types> and </types>.
     Paste it into your mission's db\types.xml, just before the final </types>.
  2. Open af_weapons_spawnabletypes.xml and copy everything between
     <spawnabletypes> and </spawnabletypes>. Paste it into your mission's
     cfgspawnabletypes.xml, just before the final </spawnabletypes>.
  3. Restart the server.

OPTION B - keep the files separate
  1. Copy this whole folder into your mission folder and name it af_ce, e.g.
       mpmissions\dayzOffline.chernarusplus\af_ce\
  2. Open cfgeconomycore.xml in the mission folder and add this inside
     <economycore>, before </economycore>:

       <ce folder="af_ce">
           <file name="af_weapons_types.xml" type="types" />
           <file name="af_weapons_spawnabletypes.xml" type="spawnabletypes" />
       </ce>

  3. Restart the server.

Use one option, not both: the same class listed twice causes warnings.

Notes
  - The usage and value tags (Military, Tier3, Tier4) are for Chernarus and
    Livonia. Other maps may use different tag names; match them to your map's
    cfglimitsdefinition.xml or the rifle will not spawn.
  - Ammo: the rifle takes 5.56x45 from STANAG and CMAG magazines, and
    .308 Winchester from LAR magazines. Those are vanilla items and already spawn.
