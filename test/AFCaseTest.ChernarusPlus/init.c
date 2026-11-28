// Offline test mission for the AF weapon cases. Runs only in DayZDiag_x64.exe on this PC.
// A player stands on the runway. For each case in turn it is put on the player's back, its own weapon is
// put inside, and it is photographed from behind, from both sides and from the front quarter. Then each
// case is laid on the ground and photographed. The log says for each case which slot it took, whether its
// weapon went in, and whether a wrong weapon was refused.
// Start it with: test\run_test.ps1 -Mission AFCaseTest.ChernarusPlus -TimeoutSeconds 400

PlayerBase g_AFPlayer;
vector g_AFPos;
// case class, its weapon, a weapon that must not fit
ref TStringArray g_Cases = {
	"AF_WeaponCase_AF7", "AF7_Vanguard", "AKM",
	"AF_WeaponCase_M41", "AFM41_Pathfinder", "AF7_Vanguard",
	"AF_WeaponCase_MP40", "AF_MP40", "AF7_Vanguard",
	"AF_WeaponCase_P08", "AF_P08", "AF_MP40",
	"AF_WeaponCase_StG44", "AF_StG44", "AF7_Vanguard",
	"AF_WeaponCase_M107", "AF_M107A1", "AF7_Vanguard",
	"AF_WeaponCase_PK", "AF_PeaceKeeper", "AF7_Vanguard",
	// The first case again: its first pictures have had the start menu over the scene.
	"AF_WeaponCase_AF7", "AF7_Vanguard", "AKM"};

bool IsHard(float x, float z)
{
	string surface;
	GetGame().SurfaceGetType(x, z, surface);
	surface.ToLower();
	return surface.Contains("concrete") || surface.Contains("asphalt") || surface.Contains("tarmac") || surface.Contains("cp_con");
}

vector FindRunway(vector start)
{
	for (int r = 0; r <= 400; r += 8)
	{
		for (int a = 0; a < 24; a++)
		{
			float x = start[0] + r * Math.Cos(a * 0.2618);
			float z = start[2] + r * Math.Sin(a * 0.2618);
			bool ok = true;
			for (int k = -3; k <= 3; k++)
			{
				if (!IsHard(x + k * 1.6, z - 2.5) || !IsHard(x + k * 1.6, z) || !IsHard(x + k * 1.6, z + 2.5))
				{
					ok = false;
					break;
				}
			}
			if (ok)
				return Vector(x, GetGame().SurfaceY(x, z), z);
		}
	}
	Print("[AFTest] FAILED to find bare runway; using the start point");
	return start;
}

void main()
{
	GetGame().GetWorld().SetDate(2026, 6, 15, 11, 0);
	Weather weather = GetGame().GetWeather();
	weather.GetOvercast().Set(0.5, 0, 0);
	weather.GetRain().Set(0, 0, 0);
	weather.GetFog().Set(0, 0, 0);
	vector pos = FindRunway("4660 0 10330");
	pos[1] = GetGame().SurfaceY(pos[0], pos[2]);
	g_AFPos = pos;
	PlayerBase player = PlayerBase.Cast(GetGame().CreatePlayer(NULL, "SurvivorM_Mirek", pos, 0, "NONE"));
	GetGame().SelectPlayer(NULL, player);
	player.GetInventory().CreateInInventory("TShirt_White");
	player.GetInventory().CreateInInventory("CargoPants_Beige");
	player.GetInventory().CreateInInventory("AthleticShoes_Green");
	player.GetInventory().CreateInInventory("MilitaryBelt");
	g_AFPlayer = player;
}

class CustomMission: MissionGameplay
{
	protected Camera m_AFCam;
	protected int m_AFCase = -1;
	protected int m_AFView;
	protected EntityAI m_AFWorn;
	protected string m_AFTag;
	protected bool m_AFBeltDone;

	override void OnInit()
	{
		super.OnInit();
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFNextCase, 32000, false);      // the first pictures showed the start menu over the scene at 16 s
	}

	void AFNextCase()
	{
		if (m_AFWorn)
			GetGame().ObjectDelete(m_AFWorn);
		m_AFWorn = null;
		m_AFCase++;
		if (m_AFCase * 3 >= g_Cases.Count())
		{
			if (!m_AFBeltDone)
			{
				m_AFBeltDone = true;
				AFBelt();
				return;
			}
			Print("[AFTest] all shots done");
			GetGame().RequestExit(0);
			return;
		}
		string cls = g_Cases.Get(m_AFCase * 3);
		string weapon = g_Cases.Get(m_AFCase * 3 + 1);
		string wrong = g_Cases.Get(m_AFCase * 3 + 2);
		m_AFTag = cls;
		m_AFTag.Replace("AF_WeaponCase_", "");
		m_AFTag.ToLower();
		if (!GetGame().ConfigIsExisting("CfgVehicles " + cls))
		{
			Print("[AFTest] " + cls + " is not in this build; skipped");
			GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFNextCase, 50, false);
			return;
		}
		m_AFWorn = g_AFPlayer.GetInventory().CreateInInventory(cls);
		if (!m_AFWorn)
		{
			Print("[AFTest] FAILED " + cls + " could not be put on the player");
			GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFNextCase, 50, false);
			return;
		}
		InventoryLocation il = new InventoryLocation;
		m_AFWorn.GetInventory().GetCurrentInventoryLocation(il);
		string where = "not an attachment (type " + il.GetType().ToString() + ")";
		if (il.GetType() == InventoryLocationType.ATTACHMENT)
			where = "slot " + InventorySlots.GetSlotName(il.GetSlot());
		EntityAI inside = m_AFWorn.GetInventory().CreateAttachment(weapon);
		EntityAI bad = m_AFWorn.GetInventory().CreateAttachment(wrong);
		EntityAI second = m_AFWorn.GetInventory().CreateAttachment(weapon);
		TStringArray own = new TStringArray;
		GetGame().ConfigGetTextArray("CfgWeapons " + weapon + " inventorySlot", own);
		string slots = "";
		foreach (string sl : own)
			slots = slots + "[" + sl + "]";
		Print("[AFTest] " + weapon + " slots " + slots);
		string report = "[AFTest] " + cls + " worn in " + where + "; own weapon " + weapon + " inside=" + (inside != null).ToString();
		report = report + "; wrong weapon " + wrong + " inside=" + (bad != null).ToString() + "; second weapon inside=" + (second != null).ToString();
		Print(report);
		if (inside)
		{
			EntityAI mag = inside.GetInventory().CreateAttachment("Mag_STANAG_30Rnd");
			Print("[AFTest] " + cls + " weapon keeps attachments while cased: magazine=" + (mag != null).ToString());
		}
		m_AFView = -1;
		// Long enough for the case's textures to load: at 1.5 s several cases were photographed plain grey.
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFNextView, 6000, false);
	}

	//! Owner: only the small cases go on a belt. The pistol case must attach to the belt, every long case must not.
	void AFBelt()
	{
		EntityAI belt = g_AFPlayer.FindAttachmentBySlotName("Hips");
		if (!belt)
		{
			Print("[AFTest] FAILED no belt on the player");
			GetGame().RequestExit(0);
			return;
		}
		for (int i = 0; i + 2 < g_Cases.Count() - 3; i += 3)
		{
			string cls = g_Cases.Get(i);
			EntityAI on = belt.GetInventory().CreateAttachment(cls);
			string where = "";
			if (on)
			{
				InventoryLocation il = new InventoryLocation;
				on.GetInventory().GetCurrentInventoryLocation(il);
				where = " slot " + InventorySlots.GetSlotName(il.GetSlot());
				EntityAI gun = on.GetInventory().CreateAttachment(g_Cases.Get(i + 1));
				where = where + " weapon inside=" + (gun != null).ToString();
			}
			Print("[AFTest] belt: " + cls + " attached=" + (on != null).ToString() + where);
		}
		m_AFTag = "belt";
		m_AFCase = 9999;
		m_AFView = -1;
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFNextView, 6000, false);
	}

	void AFNextView()
	{
		m_AFView++;
		TStringArray names = {"back", "left", "right", "backquarter", "front"};
		TVectorArray cams = {"0 1.25 -3.0", "-3.0 1.25 0", "3.0 1.25 0", "2.0 1.5 -2.3", "1.6 1.4 2.6"};
		if (m_AFView >= names.Count())
		{
			GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFNextCase, 50, false);
			return;
		}
		vector cam = g_AFPlayer.ModelToWorld(cams.Get(m_AFView));
		if (!m_AFCam)
		{
			m_AFCam = Camera.Cast(GetGame().CreateObject("staticcamera", cam, true));
			m_AFCam.SetActive(true);
		}
		m_AFCam.SetPosition(cam);
		m_AFCam.LookAt(g_AFPlayer.ModelToWorld("0 1.0 0"));
		m_AFCam.SetFOV(0.55);
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFShoot, 2200, false, "case_" + m_AFTag + "_" + names.Get(m_AFView));
	}

	void AFShoot(string name)
	{
		Print("[AFTest] screenshot " + name);
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFNextView, 1700, false);
	}
};

Mission CreateCustomMission(string path)
{
	return new CustomMission();
}
