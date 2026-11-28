// Probe mission for the AF weapon cases. Offline, DayZDiag only.
// A player wearing a belt and a backpack. Through the public script API it prints: where the body's bones
// are in the player's model space while standing (a worn case is placed against them), which slots a belt
// offers and where the game puts an item on each (origin and axes in the player's model space), and the
// slot settings of a backpack and a belt. Nothing is read from game files.
// Start it with: test\run_test.ps1 -Mission AFCaseProbe.ChernarusPlus -TimeoutSeconds 120

PlayerBase g_AFPlayer;

string V(vector v)
{
	return v[0].ToString() + ", " + v[1].ToString() + ", " + v[2].ToString();
}

void AFC_Array(string path)
{
	TStringArray a = new TStringArray;
	GetGame().ConfigGetTextArray(path, a);
	string s = "";
	foreach (string v : a)
		s = s + "[" + v + "]";
	string text;
	GetGame().ConfigGetTextRaw(path, text);
	Print("[AFCase] " + path + " = " + s + " | " + text);
}

void main()
{
	GetGame().GetWorld().SetDate(2026, 6, 15, 12, 0);
	vector pos = "4660 0 10330";
	pos[1] = GetGame().SurfaceY(pos[0], pos[2]);
	PlayerBase player = PlayerBase.Cast(GetGame().CreatePlayer(NULL, "SurvivorM_Mirek", pos, 0, "NONE"));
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
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFProbe, 12000, false);
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.AFQuit, 20000, false);
	}

	void AFItem(EntityAI item, string label)
	{
		if (!item)
		{
			Print("[AFCase] " + label + " FAILED");
			return;
		}
		InventoryLocation il = new InventoryLocation;
		item.GetInventory().GetCurrentInventoryLocation(il);
		string tag = "[AFCase] " + label + " (" + item.GetType() + ")";
		Print(tag + " slot " + InventorySlots.GetSlotName(il.GetSlot()));
		vector org = g_AFPlayer.WorldToModel(item.GetPosition());
		Print(tag + " origin = " + V(org));
		Print(tag + " x axis = " + V(g_AFPlayer.WorldToModel(item.ModelToWorld("1 0 0")) - org));
		Print(tag + " y axis = " + V(g_AFPlayer.WorldToModel(item.ModelToWorld("0 1 0")) - org));
		Print(tag + " z axis = " + V(g_AFPlayer.WorldToModel(item.ModelToWorld("0 0 1")) - org));
		vector box[2];
		item.ClippingInfo(box);
		Print(tag + " box " + V(box[0]) + " .. " + V(box[1]));
	}

	void AFProbe()
	{
		PlayerBase p = g_AFPlayer;
		Print("[AFCase] player position " + V(p.GetPosition()) + " direction " + V(p.GetDirection()));
		TStringArray bones = {"Pelvis", "Spine", "Spine1", "Spine2", "Spine3", "Neck", "Neck1", "Head", "LeftShoulder", "RightShoulder",
			"LeftArm", "RightArm", "LeftUpLeg", "RightUpLeg", "LeftLeg", "RightLeg", "LeftFoot", "RightFoot", "pelvis", "spine3"};
		foreach (string b : bones)
		{
			int idx = p.GetBoneIndexByName(b);
			if (idx < 0)
			{
				Print("[AFCase] bone " + b + " not found");
				continue;
			}
			Print("[AFCase] bone " + b + " index " + idx.ToString() + " model " + V(p.GetBonePositionMS(idx)) + " world-in-model " + V(p.WorldToModel(p.GetBonePositionWS(idx))));
		}
		vector pbox[2];
		p.ClippingInfo(pbox);
		Print("[AFCase] player box " + V(pbox[0]) + " .. " + V(pbox[1]));

		TStringArray belts = {"MilitaryBelt", "CivilianBelt", "RopeBelt"};
		foreach (string bc : belts)
		{
			AFC_Array("CfgVehicles " + bc + " attachments");
			AFC_Array("CfgVehicles " + bc + " inventorySlot");
		}
		TStringArray others = {"TaloonBag_Blue", "AssaultBag_Black", "Canteen", "NylonKnifeSheath", "PlateCarrierHolster", "M4A1"};
		foreach (string oc : others)
		{
			AFC_Array("CfgVehicles " + oc + " inventorySlot");
			AFC_Array("CfgVehicles " + oc + " attachments");
		}
		AFC_Array("CfgVehicles TaloonBag_Blue itemSize");
		AFC_Array("CfgVehicles TaloonBag_Blue itemsCargoSize");
		TStringArray guns = {"Mosin9130", "UMP45", "P1", "AKM", "SCARH", "FAL", "SVD", "Winchester70", "MP5K", "FNX45"};
		foreach (string gun : guns)
			AFC_Array("CfgWeapons " + gun + " inventorySlot");
		AFC_Array("CfgWeapons M4A1 inventorySlot");
		AFC_Array("CfgWeapons AF7_Vanguard inventorySlot");

		EntityAI belt = p.GetInventory().CreateInInventory("MilitaryBelt");
		AFItem(belt, "belt");
		if (belt)
		{
			TStringArray tries = {"Canteen", "NylonKnifeSheath", "PlateCarrierHolster", "Battery9V"};
			foreach (string t : tries)
				AFItem(belt.GetInventory().CreateAttachment(t), "on belt");
		}
		AFItem(p.GetInventory().CreateInInventory("TaloonBag_Blue"), "backpack");
		AFItem(p.GetInventory().CreateInInventory("M4A1"), "rifle on the body");
		AFItem(p.GetInventory().CreateInInventory("AKM"), "second rifle on the body");

		int n = GetGame().ConfigGetChildrenCount("CfgSlots");
		for (int k = 0; k < n; k++)
		{
			string slot, low;
			GetGame().ConfigGetChildName("CfgSlots", k, slot);
			low = slot;
			low.ToLower();
			if (low.Contains("belt") || low.Contains("back") || low.Contains("hips") || low.Contains("shoulder") || low.Contains("melee"))
			{
				string nm;
				GetGame().ConfigGetText("CfgSlots " + slot + " name", nm);
				Print("[AFCase] slot class " + slot + " name " + nm);
			}
		}
		Print("[AFCase] DONE");
		Print("[AFTest] screenshot case_probe");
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
