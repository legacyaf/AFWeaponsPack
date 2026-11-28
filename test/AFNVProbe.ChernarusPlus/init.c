// Config probe for the night scope. Offline, DayZDiag only.
// Prints the whole resolved config of the vanilla night-vision scope (and the PU scope for comparison)
// through the public script API (GetGame().Config...): nothing is read from game files.
// Start it with: test\run_test.ps1 -Mission AFNVProbe.ChernarusPlus -TimeoutSeconds 120
// The lines are in test\profiles\script_*.log, each starting with [AFNV].

void AFN_Dump(string path, int depth)
{
	if (depth > 5)
		return;
	int n = GetGame().ConfigGetChildrenCount(path);
	for (int i = 0; i < n; i++)
	{
		string name;
		GetGame().ConfigGetChildName(path, i, name);
		string p = path + " " + name;
		int t = GetGame().ConfigGetType(p);
		if (t == CT_CLASS)
		{
			Print("[AFNV] " + p + " {class}");
			AFN_Dump(p, depth + 1);
		}
		else if (t == CT_ARRAY)
		{
			TStringArray a = new TStringArray;
			GetGame().ConfigGetTextArray(p, a);
			string s = "";
			foreach (string v : a)
				s = s + "[" + v + "]";
			if (s == "")
			{
				TFloatArray f = new TFloatArray;
				GetGame().ConfigGetFloatArray(p, f);
				foreach (float fv : f)
					s = s + "(" + fv.ToString() + ")";
			}
			Print("[AFNV] " + p + " = " + s);
		}
		else
		{
			string text;
			GetGame().ConfigGetTextRaw(p, text);
			Print("[AFNV] " + p + " = " + text + " | " + GetGame().ConfigGetFloat(p).ToString());
		}
	}
}

void main()
{
	TStringArray all = {"KazuarOptic", "StarlightOptic", "PUScopeOptic"};
	foreach (string cls : all)
	{
		string base;
		GetGame().ConfigGetBaseName("CfgVehicles " + cls, base);
		Print("[AFNV] ==== " + cls + " : " + base);
		AFN_Dump("CfgVehicles " + cls, 0);
	}
	Print("[AFNV] slot " + "CfgSlots Slot_weaponOpticsAK");
	AFN_Dump("CfgSlots Slot_weaponOpticsAK", 0);
	Print("[AFNV] DONE");
}

class CustomMission: MissionGameplay
{
	override void OnInit()
	{
		super.OnInit();
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFQuit, 8000, false);
	}

	void AFQuit()
	{
		GetGame().RequestExit(0);
	}
};

Mission CreateCustomMission(string path)
{
	return new CustomMission();
}
