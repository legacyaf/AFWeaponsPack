// Offline test mission for the AF Vampir night scope (AF StG 44). Runs only in DayZDiag_x64.exe on this
// PC; it never connects to a server.
//
// It lays out the scope alone, an StG 44 with it and an StG 44 with the ZF4, puts a loaded StG 44 with the
// night scope and a battery in the player's hands, raises it and aims through the scope with the game's
// own camera: night picture at noon, the day filter, then at night with the battery in, and with the
// battery out. Then it photographs the row at noon and quits.
// Start it with: test\run_test.ps1 -Mission AFVampirTest.ChernarusPlus -TimeoutSeconds 240

ref TStringArray g_ShotName = new TStringArray;
ref TVectorArray g_ShotCam = new TVectorArray;
ref TVectorArray g_ShotTarget = new TVectorArray;
ref TFloatArray g_ShotFov = new TFloatArray;
ref TFloatArray g_ShotHour = new TFloatArray;      // -1: leave the time of day as it is
ref TFloatArray g_ShotOvercast = new TFloatArray;  // -1: leave the sky as it is
PlayerBase g_AFPlayer;
Weapon_Base g_AFHeld;
Magazine g_AFSpare;

void AddShot(string name, vector cam, vector target, float fov)
{
	g_ShotName.Insert(name);
	g_ShotCam.Insert(cam);
	g_ShotTarget.Insert(target);
	g_ShotFov.Insert(fov);
	g_ShotHour.Insert(-1);
	g_ShotOvercast.Insert(-1);
}

//! The same view as an earlier shot, under another light: `hour` (decimal) and `overcast` (0..1).
void AddLightShot(string name, string like, float hour, float overcast)
{
	int i = g_ShotName.Find(like);
	if (i < 0)
	{
		Print("[AFTest] FAILED light shot " + name + ": no shot " + like);
		return;
	}
	g_ShotName.Insert(name);
	g_ShotCam.Insert(g_ShotCam.Get(i));
	g_ShotTarget.Insert(g_ShotTarget.Get(i));
	g_ShotFov.Insert(g_ShotFov.Get(i));
	g_ShotHour.Insert(hour);
	g_ShotOvercast.Insert(overcast);
}

// Each rifle stands on the ground along the X axis, 1.6 m from the next, all on one line.
// It is photographed from both sides, low down, and once close up.
EntityAI Lay(string type, vector origin, int index, string label)
{
	vector pos = origin;
	pos[0] = pos[0] + index * 1.4;
	pos[1] = GetGame().SurfaceY(pos[0], pos[2]);
	EntityAI item = EntityAI.Cast(GetGame().CreateObjectEx(type, pos, ECE_PLACE_ON_SURFACE));
	if (!item)
	{
		Print("[AFTest] FAILED to spawn " + type);
		return null;
	}
	Print("[AFTest] spawned " + type + " as " + label);
	vector p = item.GetPosition();
	vector mid = Vector(p[0], p[1] + 0.03, p[2]);
	AddShot(label + "_a", Vector(p[0], p[1] + 0.30, p[2] - 0.95), mid, 0.80);
	AddShot(label + "_b", Vector(p[0], p[1] + 0.30, p[2] + 0.95), mid, 0.80);
	AddShot(label + "_close", Vector(p[0] + 0.05, p[1] + 0.16, p[2] - 0.38), mid, 0.80);
	AddShot(label + "_top", Vector(p[0], p[1] + 0.95, p[2] - 0.10), mid, 0.80);
	AddShot(label + "_low", Vector(p[0] + 0.30, p[1] + 0.03, p[2] - 0.40), Vector(p[0], p[1] + 0.02, p[2]), 0.80);
	return item;
}

void Attach(EntityAI parent, string type)
{
	if (!parent)
		return;
	EntityAI att = parent.GetInventory().CreateAttachment(type);
	if (att)
		Print("[AFTest] attached " + type + " to " + parent.GetType());
	else
		Print("[AFTest] FAILED to attach " + type + " to " + parent.GetType());
}

bool IsHard(float x, float z)
{
	string surface;
	GetGame().SurfaceGetType(x, z, surface);
	surface.ToLower();
	return surface.Contains("concrete") || surface.Contains("asphalt") || surface.Contains("tarmac") || surface.Contains("cp_con");
}

// A stretch of bare runway long enough for the row (grass hides rifles lying on it).
vector FindRunway(vector start)
{
	string here;
	GetGame().SurfaceGetType(start[0], start[2], here);
	Print("[AFTest] surface at the start point: " + here);
	for (int r = 0; r <= 400; r += 8)
	{
		for (int a = 0; a < 24; a++)
		{
			float x = start[0] + r * Math.Cos(a * 0.2618);
			float z = start[2] + r * Math.Sin(a * 0.2618);
			bool ok = true;
			for (int k = -2; k <= 12; k++)
			{
				if (!IsHard(x + k * 1.6, z - 2.5) || !IsHard(x + k * 1.6, z) || !IsHard(x + k * 1.6, z + 2.5))
				{
					ok = false;
					break;
				}
			}
			if (ok)
			{
				string found;
				GetGame().SurfaceGetType(x, z, found);
				Print("[AFTest] runway found " + r.ToString() + " m away, surface " + found);
				return Vector(x, GetGame().SurfaceY(x, z), z);
			}
		}
	}
	Print("[AFTest] FAILED to find bare runway; using the start point");
	return start;
}

void main()
{
	GetGame().GetWorld().SetDate(2026, 6, 15, 12, 0);
	Weather weather = GetGame().GetWeather();
	weather.GetOvercast().Set(0, 0, 0);
	weather.GetRain().Set(0, 0, 0);
	weather.GetFog().Set(0, 0, 0);

	vector pos = FindRunway("4660 0 10330");   // north-west airfield
	pos[1] = GetGame().SurfaceY(pos[0], pos[2]);

	vector stand = Vector(pos[0] - 3.0, pos[1], pos[2]);
	PlayerBase player = PlayerBase.Cast(GetGame().CreatePlayer(NULL, "SurvivorM_Mirek", stand, 0, "NONE"));
	GetGame().SelectPlayer(NULL, player);
	player.GetInventory().CreateInInventory("TShirt_Green");
	player.GetInventory().CreateInInventory("CargoPants_Green");
	player.GetInventory().CreateInInventory("AthleticShoes_Green");
	EntityAI held = player.GetHumanInventory().CreateInHands("AF_StG44");
	g_AFPlayer = player;
	g_AFHeld = Weapon_Base.Cast(held);
	if (g_AFHeld && g_AFHeld.SpawnAmmo("Mag_AFStG44_30Rnd", WeaponWithAmmoFlags.CHAMBER | WeaponWithAmmoFlags.MAX_CAPACITY_MAG))
		Print("[AFTest] held gun loaded");
	else
		Print("[AFTest] FAILED to load the held gun");
	Attach(held, "AF_VampirOptic");
	Attach(held.FindAttachmentBySlotName("weaponOpticsAFStG"), "Battery9V");

	EntityAI alone = Lay("AF_VampirOptic", pos, 0, "vamp");
	Attach(alone, "Battery9V");
	EntityAI rifle = Lay("AF_StG44", pos, 1, "stg_vamp");
	Attach(rifle, "Mag_AFStG44_30Rnd");
	Attach(rifle, "AF_VampirOptic");
	EntityAI zf = Lay("AF_StG44", pos, 2, "stg_zf4");
	Attach(zf, "Mag_AFStG44_30Rnd");
	Attach(zf, "AF_ZF4Optic");
	// Must NOT fit: the night scope on a vanilla AKM, and a second scope on a rifle that has one.
	EntityAI akm = Lay("AKM", pos, 3, "ref_akm");
	Attach(akm, "AF_VampirOptic");
	Attach(rifle, "AF_ZF4Optic");
	AddShot("player_side", Vector(stand[0] + 0.2, stand[1] + 1.3, stand[2] - 1.7), Vector(stand[0], stand[1] + 1.0, stand[2]), 0.9);
	AddShot("player_front", Vector(stand[0] + 1.7, stand[1] + 1.3, stand[2] - 0.3), Vector(stand[0], stand[1] + 1.0, stand[2]), 0.9);
	// The lamp from the front and from behind, lit (this one has a battery), at noon and at night; the
	// rifle next to it has no battery, so its lamp stays dark.
	vector vp = alone.GetPosition();
	AddShot("lamp_x1", Vector(vp[0] + 0.55, vp[1] + 0.22, vp[2] + 0.12), Vector(vp[0], vp[1] + 0.10, vp[2]), 0.8);
	AddShot("lamp_x2", Vector(vp[0] - 0.55, vp[1] + 0.22, vp[2] + 0.12), Vector(vp[0], vp[1] + 0.10, vp[2]), 0.8);
	AddLightShot("light_night_lamp_x1", "lamp_x1", 23.5, 0.0);
	AddLightShot("light_night_lamp_x2", "lamp_x2", 23.5, 0.0);
	AddLightShot("light_night_stg_vamp_a", "stg_vamp_a", 23.5, 0.0);
	AddLightShot("light_overcast_vamp_close", "vamp_close", 12.0, 0.95);
	AddLightShot("light_evening_stg_vamp_a", "stg_vamp_a", 18.75, 0.0);
	Print("[AFTest] " + g_ShotName.Count().ToString() + " shots planned");
}

class CustomMission: MissionGameplay
{
	protected Camera m_AFCam;
	protected int m_AFIndex = -1;
	protected int m_AFBurst;
	protected string m_AFBurstName;

	override void OnInit()
	{
		super.OnInit();
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFRaise, 20000, false);
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFAim, 26000, false);
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFAimShot, 29500, false, "ads_noon_night_mode");
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFMode, 30500, false, GameConstants.OPTICS_STATE_DAY);
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFAimShot, 32500, false, "ads_noon_day_filter");
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFNight, 33500, false);
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFAimShot, 41000, false, "ads_night_on");
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFBatteryOut, 42000, false);
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFAimShot, 45000, false, "ads_night_no_battery");
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFUnaim, 46000, false);
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFShotNamed, 48500, false, "view_night_unaimed");
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFNoon, 49500, false);
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFShotNamed, 56000, false, "view_noon_unaimed");
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFSide, 57000, false);
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFLower, 61500, false);
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFNext, 63000, false);
	}

	ItemOptics AFOptic()
	{
		return ItemOptics.Cast(g_AFHeld.FindAttachmentBySlotName("weaponOpticsAFStG"));
	}

	void AFShotNamed(string name)
	{
		Print("[AFTest] screenshot " + name);
	}

	//! Aim through the scope as a player does, with the game's own camera, so the night picture, the
	//! mask and the reticle are in the picture.
	void AFAim()
	{
		if (m_AFCam)
		{
			m_AFCam.SetActive(false);
			m_AFCam = null;            // not deleted: deleting the active still camera crashed DayZ (2026-11-24)
		}
		Print("[AFTest] aiming through the night scope");
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFHoldAim, 100, true);
	}

	void AFHoldAim()
	{
		ItemOptics optic = AFOptic();
		if (!g_AFPlayer.IsInIronsights())
			g_AFPlayer.SetIronsights(true);
		if (optic && !optic.IsInOptics())
			g_AFPlayer.SwitchOptics(optic, true);
	}

	void AFAimShot(string name)
	{
		ItemOptics optic = AFOptic();
		string state = "no optic";
		if (optic)
		{
			bool battery = optic.FindAttachmentBySlotName("BatteryD") != null;
			state = "inOptics=" + optic.IsInOptics().ToString() + " nvOptic=" + optic.IsNVOptic().ToString() + " working=" + optic.IsWorking().ToString();
			state = state + " mode=" + optic.GetCurrentOpticMode().ToString() + " nvType=" + optic.GetCurrentNVType().ToString() + " battery=" + battery.ToString();
		}
		Print("[AFTest] " + name + " " + state + " camera=" + GetGame().GetCurrentCameraPosition().ToString());
		Print("[AFTest] screenshot " + name);
	}

	void AFMode(int mode)
	{
		ItemOptics optic = AFOptic();
		if (optic)
			optic.SetCurrentOpticMode(mode);
	}

	void AFNight()
	{
		GetGame().GetWorld().SetDate(2026, 6, 15, 23, 30);
		AFMode(GameConstants.OPTICS_STATE_NIGHTVISION);
		Print("[AFTest] night, scope in night mode");
	}

	void AFNoon()
	{
		GetGame().GetWorld().SetDate(2026, 6, 15, 12, 0);
	}

	void AFBatteryOut()
	{
		ItemOptics optic = AFOptic();
		EntityAI battery;
		if (optic)
			battery = optic.FindAttachmentBySlotName("BatteryD");
		if (battery)
		{
			GetGame().ObjectDelete(battery);
			Print("[AFTest] battery taken out");
		}
		else
			Print("[AFTest] FAILED: no battery in the scope to take out");
	}

	void AFUnaim()
	{
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).Remove(this.AFHoldAim);
		g_AFPlayer.SetIronsights(false);
		ItemOptics optic = AFOptic();
		if (optic && optic.IsInOptics())
			g_AFPlayer.SwitchOptics(optic, false);
	}

	void AFActionCam()
	{
		if (!m_AFCam)
		{
			m_AFCam = Camera.Cast(GetGame().CreateObject("staticcamera", g_AFPlayer.GetPosition(), true));
			m_AFCam.SetActive(true);
		}
		vector hand = g_AFPlayer.GetBonePositionWS(g_AFPlayer.GetBoneIndexByName("RightHand"));
		vector dir = g_AFPlayer.GetDirection();
		vector side = Vector(dir[2], 0, -dir[0]);          // the player's right
		if (m_AFBurst % 2 == 0)
			side = side * -1.0;                             // every other picture from the left
		m_AFCam.SetPosition(hand + side * 0.55 + Vector(0, 0.16, 0) + dir * 0.06);
		m_AFCam.LookAt(hand + dir * 0.08 + Vector(0, 0.10, 0));
		m_AFCam.SetFOV(0.75);
	}

	void AFBurstStep()
	{
		if (m_AFBurst <= 0)
			return;
		AFActionCam();
		Print("[AFTest] screenshot " + m_AFBurstName + "_" + m_AFBurst.ToString());
		m_AFBurst--;
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFBurstStep, 900, false);
	}

	void AFRaise()
	{
		g_AFPlayer.GetInputController().OverrideRaise(HumanInputControllerOverrideType.ENABLED, true);
		Print("[AFTest] raising the rifle");
	}

	//! Pictures of the raised rifle from both sides. After the aiming pictures: once a still camera has
	//! been made, the game's own camera did not come back for them (first run, 2026-11-27).
	void AFSide()
	{
		m_AFBurstName = "raised";
		m_AFBurst = 4;
		AFBurstStep();
	}

	void AFLower()
	{
		g_AFPlayer.GetInputController().OverrideRaise(HumanInputControllerOverrideType.DISABLED, false);
	}

	void AFNext()
	{
		m_AFIndex++;
		if (m_AFIndex >= g_ShotName.Count())
		{
			Print("[AFTest] all shots done");
			GetGame().RequestExit(0);
			return;
		}
		if (!m_AFCam)
		{
			m_AFCam = Camera.Cast(GetGame().CreateObject("staticcamera", g_ShotCam.Get(m_AFIndex), true));
			m_AFCam.SetActive(true);
		}
		m_AFCam.SetPosition(g_ShotCam.Get(m_AFIndex));
		m_AFCam.LookAt(g_ShotTarget.Get(m_AFIndex));
		m_AFCam.SetFOV(g_ShotFov.Get(m_AFIndex));
		int wait = 2500;
		float hour = g_ShotHour.Get(m_AFIndex);
		float sky = g_ShotOvercast.Get(m_AFIndex);
		if (hour >= 0 || sky >= 0)
		{
			if (hour >= 0)
			{
				int hh = Math.Floor(hour);
				GetGame().GetWorld().SetDate(2026, 6, 15, hh, Math.Round((hour - hh) * 60));
			}
			if (sky >= 0)
				GetGame().GetWeather().GetOvercast().Set(sky, 0, 0);
			Print("[AFTest] light " + g_ShotName.Get(m_AFIndex) + " hour=" + hour.ToString() + " overcast=" + sky.ToString());
			wait = 6000;           // let the sky and the lighting settle
		}
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFShoot, wait, false);
	}

	void AFShoot()
	{
		// The game's own MakeScreenshot() wrote no file here, so run_test.ps1 captures the window
		// when it sees this line in the script log. The view is held still long enough for that.
		Print("[AFTest] screenshot " + g_ShotName.Get(m_AFIndex));
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFNext, 1800, false);
	}
};

Mission CreateCustomMission(string path)
{
	return new CustomMission();
}
