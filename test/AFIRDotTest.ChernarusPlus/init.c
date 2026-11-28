// Offline test mission for the AF IR red dot sight. Runs only in DayZDiag_x64.exe on this PC; it never
// connects to a server.
//
// It lays out the sight alone and on one weapon of each mount type (rail, receiver top, AK side rail,
// AF StG 44), then puts three rifles in the player's hands one after the other (M4A1: rail, AKM: side
// rail, AF StG 44: its bar), each with the sight and a battery, and aims through it with the game's
// own camera at noon; then at night, with the battery in and out. Then it photographs the row and quits.
// Start it with: test\run_test.ps1 -Mission AFIRDotTest.ChernarusPlus -TimeoutSeconds 300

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

ref TStringArray g_Held = {"M4A1", "AKM", "AF_StG44", "AF_PeaceKeeper", "Mosin9130"};
int g_HeldIndex = -1;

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
	g_AFPlayer = player;

	EntityAI alone = Lay("AF_IRDotOptic", pos, 0, "dot");
	Attach(alone, "Battery9V");
	TStringArray guns = {"M4A1", "AKM", "AF_StG44", "Mosin9130", "AF_PeaceKeeper", "SVD", "Winchester70", "AF7_Vanguard", "AFM41_Pathfinder", "SCARH"};
	for (int i = 0; i < guns.Count(); i++)
	{
		EntityAI gun = Lay(guns.Get(i), pos, i + 1, "dot_" + guns.Get(i));
		Attach(gun, "AF_IRDotOptic");
		if (gun)
		{
			EntityAI sight = gun.FindAttachmentBySlotName("weaponOptics");
			if (i % 2 == 0)
				Attach(ItemOptics.Cast(gun.GetAttachmentByType(AF_IRDotOptic)), "Battery9V");
		}
	}
	// Must NOT fit: a pistol and our own pistol.
	EntityAI pistol = Lay("FNX45", pos, guns.Count() + 1, "ref_fnx");
	Attach(pistol, "AF_IRDotOptic");
	Print("[AFTest] " + g_ShotName.Count().ToString() + " shots planned");
}

class CustomMission: MissionGameplay
{
	protected Camera m_AFCam;
	protected int m_AFIndex = -1;

	override void OnInit()
	{
		super.OnInit();
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFNextHeld, 18000, false);
	}

	ItemOptics AFOptic()
	{
		if (!g_AFHeld)
			return null;
		return ItemOptics.Cast(g_AFHeld.GetAttachmentByType(AF_IRDotOptic));
	}

	//! The next rifle into the hands, with the sight and a battery; raise, aim, picture, lower.
	void AFNextHeld()
	{
		g_HeldIndex++;
		if (g_HeldIndex >= g_Held.Count())
		{
			AFNightStart();
			return;
		}
		string type = g_Held.Get(g_HeldIndex);
		g_AFHeld = Weapon_Base.Cast(g_AFPlayer.GetHumanInventory().CreateInHands(type));
		if (!g_AFHeld)
		{
			Print("[AFTest] FAILED to put " + type + " in the player's hands");
			GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFNextHeld, 500, false);
			return;
		}
		Attach(g_AFHeld, "AF_IRDotOptic");
		Attach(AFOptic(), "Battery9V");
		g_AFPlayer.GetInputController().OverrideRaise(HumanInputControllerOverrideType.ENABLED, true);
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFAim, 3500, false);
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFAimShot, 7000, false, "ads_" + type);
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFUnaim, 8000, false);
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFShotNamed, 9500, false, "view_" + type);
		if (g_HeldIndex < g_Held.Count() - 1)
		{
			GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFDrop, 10500, false);
			GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFNextHeld, 12500, false);
		}
		else
			GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFNextHeld, 10500, false);
	}

	void AFDrop()
	{
		g_AFPlayer.GetInputController().OverrideRaise(HumanInputControllerOverrideType.DISABLED, false);
		if (g_AFHeld)
			GetGame().ObjectDelete(g_AFHeld);
		g_AFHeld = null;
	}

	//! Night, with the last rifle still in the hands: battery in (night vision and the dot), then out.
	void AFNightStart()
	{
		GetGame().GetWorld().SetDate(2026, 6, 15, 23, 30);
		Print("[AFTest] night");
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFAim, 6000, false);
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFAimShot, 10000, false, "ads_night_on");
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFMode, 11000, false, GameConstants.OPTICS_STATE_DAY);
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFAimShot, 13500, false, "ads_night_nv_switched_off");
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFMode, 14500, false, GameConstants.OPTICS_STATE_NIGHTVISION);
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFBatteryOut, 15000, false);
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFAimShot, 18000, false, "ads_night_no_battery");
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFUnaim, 19000, false);
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFShotNamed, 20500, false, "view_night_unaimed");
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFNoon, 21500, false);
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFLower, 27000, false);
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFNext, 28500, false);
	}

	void AFShotNamed(string name)
	{
		Print("[AFTest] screenshot " + name);
	}

	void AFAim()
	{
		Print("[AFTest] aiming through the sight");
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
			AF_IRDotOptic dot = AF_IRDotOptic.Cast(optic);
			bool battery = optic.FindAttachmentBySlotName("BatteryD") != null;
			state = "inOptics=" + optic.IsInOptics().ToString() + " mount=" + dot.AF_GetMount().ToString() + " working=" + optic.IsWorking().ToString();
			state = state + " mode=" + optic.GetCurrentOpticMode().ToString() + " nvType=" + optic.GetCurrentNVType().ToString() + " battery=" + battery.ToString();
			state = state + " night=" + GetGame().GetWorld().IsNight().ToString() + " infrared=" + dot.AF_InfraredOn().ToString();
			if (g_AFHeld)
				state = state + " camera in weapon " + g_AFHeld.WorldToModel(GetGame().GetCurrentCameraPosition()).ToString();
		}
		Print("[AFTest] " + name + " " + state);
		Print("[AFTest] screenshot " + name);
	}

	void AFMode(int mode)
	{
		ItemOptics optic = AFOptic();
		if (optic)
			optic.SetCurrentOpticMode(mode);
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
			Print("[AFTest] FAILED: no battery in the sight to take out");
	}

	void AFUnaim()
	{
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).Remove(this.AFHoldAim);
		g_AFPlayer.SetIronsights(false);
		ItemOptics optic = AFOptic();
		if (optic && optic.IsInOptics())
			g_AFPlayer.SwitchOptics(optic, false);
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
