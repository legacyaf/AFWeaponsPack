// Probe mission for universal suppressors. Offline, DayZDiag only.
// For each weapon and a vanilla suppressor that fits it, prints through the public script API where the game
// puts the suppressor (origin and axes in the weapon's model space) and the weapon's muzzle point; then
// every muzzle slot name and the resolved config of the vanilla suppressors. Nothing is read from game files.
// Start it with: test\run_test.ps1 -Mission AFMuzzleProbe.ChernarusPlus -TimeoutSeconds 120

string V(vector v)
{
	return v[0].ToString() + ", " + v[1].ToString() + ", " + v[2].ToString();
}

void AFS_Pair(string weapon, string optic, vector at)
{
	at[1] = GetGame().SurfaceY(at[0], at[2]);
	EntityAI w = EntityAI.Cast(GetGame().CreateObjectEx(weapon, at, ECE_PLACE_ON_SURFACE));
	if (!w)
	{
		Print("[AFSlot] " + weapon + " FAILED to spawn");
		return;
	}
	EntityAI o = w.GetInventory().CreateAttachment(optic);
	if (!o)
	{
		Print("[AFSlot] " + weapon + " + " + optic + " FAILED to attach");
		return;
	}
	string tag = "[AFSlot] " + weapon + " + " + optic;
	InventoryLocation il = new InventoryLocation;
	o.GetInventory().GetCurrentInventoryLocation(il);
	Print(tag + " slot " + InventorySlots.GetSlotName(il.GetSlot()));
	TStringArray wm = {"eye", "usti hlavne", "konec hlavne"};
	foreach (string m : wm)
	{
		if (w.MemoryPointExists(m))
			Print(tag + " weapon mem " + m + " = " + V(w.GetMemoryPointPos(m)));
	}
	vector org = w.WorldToModel(o.GetPosition());
	Print(tag + " optic origin = " + V(org));
	Print(tag + " optic x axis = " + V(w.WorldToModel(o.ModelToWorld("1 0 0")) - org));
	Print(tag + " optic y axis = " + V(w.WorldToModel(o.ModelToWorld("0 1 0")) - org));
	Print(tag + " optic z axis = " + V(w.WorldToModel(o.ModelToWorld("0 0 1")) - org));
	TStringArray om = {"eyeScope", "cameraDir", "eyeScope_temp", "eyeIronsights"};
	foreach (string k : om)
	{
		if (o.MemoryPointExists(k))
			Print(tag + " optic mem " + k + " = " + V(o.GetMemoryPointPos(k)) + " | in weapon " + V(w.WorldToModel(o.ModelToWorld(o.GetMemoryPointPos(k)))));
	}
	ItemOptics io = ItemOptics.Cast(o);
	if (io)
	{
		vector cp, cd;
		io.GetCameraPoint(cp, cd);
		Print(tag + " GetCameraPoint pos " + V(cp) + " dir " + V(cd) + " zoomInit " + io.GetZoomInit().ToString() + " allowsDOF " + io.AllowsDOF().ToString());
	}
	vector box[2];
	o.ClippingInfo(box);
	Print(tag + " optic box " + V(box[0]) + " .. " + V(box[1]));
	w.ClippingInfo(box);
	Print(tag + " weapon box " + V(box[0]) + " .. " + V(box[1]));
}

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
			Print("[AFSlot] " + p + " {class}");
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
			Print("[AFSlot] " + p + " = " + s);
		}
		else
		{
			string text;
			GetGame().ConfigGetTextRaw(p, text);
			Print("[AFSlot] " + p + " = " + text + " | " + GetGame().ConfigGetFloat(p).ToString());
		}
	}
}

void main()
{
	vector p = "4660 0 10330";
	TStringArray pairs = {
		"M4A1", "M4_Suppressor", "M4A1", "ImprovisedSuppressor", "AKM", "AK_Suppressor", "AKM", "ImprovisedSuppressor", "AK74", "AK_Suppressor",
		"AK101", "AK_Suppressor", "Mosin9130", "ImprovisedSuppressor", "SKS", "ImprovisedSuppressor", "Winchester70", "ImprovisedSuppressor",
		"FNX45", "PistolSuppressor", "Glock19", "PistolSuppressor", "CZ75", "PistolSuppressor", "MP5K", "PistolSuppressor", "UMP45", "PistolSuppressor",
		"CZ61", "PistolSuppressor", "FAL", "ImprovisedSuppressor", "SCARH", "ImprovisedSuppressor", "SCARH", "M4_Suppressor", "SVD", "AK_Suppressor",
		"SVD", "ImprovisedSuppressor", "VSS", "AK_Suppressor", "AUG", "M4_Suppressor", "Deagle", "PistolSuppressor", "MKII", "PistolSuppressor",
		"AF7_Vanguard", "M4_Suppressor", "AF_PeaceKeeper", "ImprovisedSuppressor", "AF_StG44", "AK_Suppressor", "AFM41_Pathfinder", "ImprovisedSuppressor",
		"AF_MP40", "PistolSuppressor", "AF_P08", "PistolSuppressor"};
	for (int i = 0; i < pairs.Count(); i += 2)
	{
		p[0] = p[0] + 2.0;
		AFS_Pair(pairs.Get(i), pairs.Get(i + 1), p);
	}
	// Every slot whose name says muzzle, suppressor or bayonet.
	int n = GetGame().ConfigGetChildrenCount("CfgSlots");
	for (int k = 0; k < n; k++)
	{
		string slot, low;
		GetGame().ConfigGetChildName("CfgSlots", k, slot);
		low = slot;
		low.ToLower();
		if (low.Contains("muzzle") || low.Contains("suppressor") || low.Contains("bayonet"))
			Print("[AFSlot] slot " + slot);
	}
	TStringArray sups = {"M4_Suppressor", "AK_Suppressor", "PistolSuppressor", "ImprovisedSuppressor"};
	foreach (string sc : sups)
	{
		string base;
		GetGame().ConfigGetBaseName("CfgVehicles " + sc, base);
		Print("[AFSlot] ==== " + sc + " : " + base);
		AFN_Dump("CfgVehicles " + sc, 0);
	}
	Print("[AFSlot] DONE");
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
