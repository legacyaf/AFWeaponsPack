// Night check of the AF IR red dot sight's infrared beam on each of its three mounts. Offline, DayZDiag only.
// At night it puts an M4A1 (rail), an AKM (side rail) and an AF StG 44 (its bar) in the player's hands one
// after the other, each with the sight and a battery, aims through the sight and takes a picture; then one
// picture not aiming (the beam must be off).
// Start it with: test\run_test.ps1 -Mission AFIRBeamCheck.ChernarusPlus -TimeoutSeconds 200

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

ref TStringArray g_Held = {"M4A1", "AKM", "AF_StG44"};
int g_HeldIndex = -1;

void main()
{
	GetGame().GetWorld().SetDate(2026, 6, 15, 23, 30);
	Weather weather = GetGame().GetWeather();
	weather.GetOvercast().Set(0, 0, 0);
	weather.GetRain().Set(0, 0, 0);
	weather.GetFog().Set(0, 0, 0);
	vector pos = FindRunway("4660 0 10330");
	pos[1] = GetGame().SurfaceY(pos[0], pos[2]);
	vector stand = Vector(pos[0] - 3.0, pos[1], pos[2]);
	PlayerBase player = PlayerBase.Cast(GetGame().CreatePlayer(NULL, "SurvivorM_Mirek", stand, 0, "NONE"));
	GetGame().SelectPlayer(NULL, player);
	player.GetInventory().CreateInInventory("TShirt_Green");
	player.GetInventory().CreateInInventory("CargoPants_Green");
	player.GetInventory().CreateInInventory("AthleticShoes_Green");
	g_AFPlayer = player;
}

class CustomMission: MissionGameplay
{
	override void OnInit()
	{
		super.OnInit();
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFNextHeld, 16000, false);
	}

	ItemOptics AFOptic()
	{
		if (!g_AFHeld)
			return null;
		return ItemOptics.Cast(g_AFHeld.GetAttachmentByType(AF_IRDotOptic));
	}

	void AFNextHeld()
	{
		g_HeldIndex++;
		if (g_HeldIndex >= g_Held.Count())
		{
			Print("[AFTest] all shots done");
			GetGame().RequestExit(0);
			return;
		}
		string type = g_Held.Get(g_HeldIndex);
		g_AFHeld = Weapon_Base.Cast(g_AFPlayer.GetHumanInventory().CreateInHands(type));
		Attach(g_AFHeld, "AF_IRDotOptic");
		Attach(AFOptic(), "Battery9V");
		g_AFPlayer.GetInputController().OverrideRaise(HumanInputControllerOverrideType.ENABLED, true);
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFAim, 3500, false);
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFShot, 7000, false, "night_ads_" + type);
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFUnaim, 8000, false);
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFShot, 9800, false, "night_view_" + type);
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFDrop, 10800, false);
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFNextHeld, 12800, false);
	}

	void AFDrop()
	{
		g_AFPlayer.GetInputController().OverrideRaise(HumanInputControllerOverrideType.DISABLED, false);
		if (g_AFHeld)
			GetGame().ObjectDelete(g_AFHeld);
		g_AFHeld = null;
	}

	void AFShot(string name)
	{
		AF_IRDotOptic dot = AF_IRDotOptic.Cast(AFOptic());
		if (dot)
			Print("[AFTest] " + name + " inOptics=" + dot.IsInOptics().ToString() + " mount=" + dot.AF_GetMount().ToString() + " infrared=" + dot.AF_InfraredOn().ToString());
		Print("[AFTest] screenshot " + name);
	}

	void AFAim()
	{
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

	void AFUnaim()
	{
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).Remove(this.AFHoldAim);
		g_AFPlayer.SetIronsights(false);
		ItemOptics optic = AFOptic();
		if (optic && optic.IsInOptics())
			g_AFPlayer.SwitchOptics(optic, false);
	}
};

Mission CreateCustomMission(string path)
{
	return new CustomMission();
}
