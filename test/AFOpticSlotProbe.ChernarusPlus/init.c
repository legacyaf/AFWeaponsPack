// Probe mission for a universal optic. Offline, DayZDiag only.
// For each weapon and an optic that fits it, prints through the public script API where the game puts
// the optic (the slot's proxy: origin and axes in the weapon's model space), where that optic's eye
// point and box are, and the weapon's own eye and bore. Nothing is read from game files.
// Start it with: test\run_test.ps1 -Mission AFOpticSlotProbe.ChernarusPlus -TimeoutSeconds 120
// The lines are in test\profiles\script_*.log, each starting with [AFSlot].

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

void main()
{
	vector p = "4660 0 10330";
	TStringArray pairs = {
		"M4A1", "M68Optic", "M4A1", "ReflexOptic", "AKM", "KobraOptic", "AK74", "KobraOptic", "AK101", "KobraOptic",
		"Mosin9130", "PUScopeOptic", "SKS", "PUScopeOptic", "FNX45", "FNP45_MRDSOptic", "Winchester70", "HuntingOptic",
		"UMP45", "M68Optic", "MP5K", "M68Optic", "FAL", "M68Optic", "SCARH", "M68Optic", "SVD", "PSO1Optic", "VSS", "PSO1Optic",
		"AF7_Vanguard", "M68Optic", "AF_PeaceKeeper", "M68Optic", "AF_StG44", "AF_ZF4Optic", "AFM41_Pathfinder", "PUScopeOptic"};
	for (int i = 0; i < pairs.Count(); i += 2)
	{
		p[0] = p[0] + 2.0;
		AFS_Pair(pairs.Get(i), pairs.Get(i + 1), p);
	}
	// Which slots the vanilla sights name.
	TStringArray optics = {"M68Optic", "ReflexOptic", "KobraOptic", "PUScopeOptic", "FNP45_MRDSOptic", "HuntingOptic", "PSO1Optic", "ACOGOptic", "M4_T3NRDSOptic"};
	foreach (string oc : optics)
	{
		TStringArray slots = new TStringArray;
		GetGame().ConfigGetTextArray("CfgVehicles " + oc + " inventorySlot", slots);
		string s = "";
		foreach (string sl : slots)
			s = s + sl + " ";
		Print("[AFSlot] " + oc + " inventorySlot " + s);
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
