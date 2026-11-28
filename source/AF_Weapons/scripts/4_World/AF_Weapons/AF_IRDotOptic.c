// The AF IR red dot sight: one sight for every weapon with an optics mount.
//
// - Mounts. The slots it fits put a sight in different places, so the model holds the sight three
//   times (rail clamp, AK side-rail arm, AF StG 44 bar). AF_Refresh shows the one for the slot the
//   sight is in and hides the other two. Loose, it shows the rail clamp.
// - Eye point. The game reads the memory point 'eyescope' (the rail sight's). For the other two the
//   aiming camera asks AF_CameraPoint (AF_IRDotCamera.c).
// - Red dot. A clear face in each tube; lit on the shown sight while a charged battery is fitted.
// - Night vision. With a charged battery, in night mode (the default) and when it is night, the view
//   through the sight is the game's night-vision picture. The vanilla "switch mode" action (sight
//   in the hands) turns that off and on. By day it is a plain red dot.

class AF_IRDotOptic : ItemOptics
{
	static const int AF_MOUNT_RAIL = 0;
	static const int AF_MOUNT_AK = 1;
	static const int AF_MOUNT_STG = 2;
	static const int AF_DOT_SELECTION = 1;       // hiddenSelections: camo, dot_rail, dot_ak, dot_stg
	static const string AF_DOT_TEXTURE = "AF_Weapons\\afoptics\\data\\afirdot_dot_ca.paa";
	static const string AF_CLEAR_TEXTURE = "dz\\weapons\\attachments\\data\\scope_alpha_clear_ca.paa";
	static const string AF_CLEAR_MATERIAL = "dz\\weapons\\attachments\\optics\\data\\forceddiffuse.rvmat";

	protected int m_AFMount;
	protected string m_AFDotMaterial;

	//! Which of the three sights a slot needs.
	static int AF_MountForSlot(string slot)
	{
		slot.ToLower();
		if (slot == "weaponopticsak")
			return AF_MOUNT_AK;
		if (slot == "weaponopticsafstg")
			return AF_MOUNT_STG;
		return AF_MOUNT_RAIL;
	}

	int AF_GetMount()
	{
		return m_AFMount;
	}

	//! The material the vanilla tube red dot lights its dot with (read from its config, not copied).
	string AF_DotMaterial()
	{
		if (m_AFDotMaterial == "")
		{
			GetGame().ConfigGetText("CfgVehicles M68Optic OpticsInfo opticSightMaterial", m_AFDotMaterial);
			if (m_AFDotMaterial == "")
				m_AFDotMaterial = AF_CLEAR_MATERIAL;
		}
		return m_AFDotMaterial;
	}

	void AF_Refresh()
	{
		int mount = AF_MOUNT_RAIL;
		InventoryLocation il = new InventoryLocation;
		if (GetInventory().GetCurrentInventoryLocation(il) && il.GetType() == InventoryLocationType.ATTACHMENT)
			mount = AF_MountForSlot(InventorySlots.GetSlotName(il.GetSlot()));
		m_AFMount = mount;
		bool lit = IsWorking();
		for (int i = 0; i < 3; i++)
		{
			SetSimpleHiddenSelectionState(i, i == mount);
			if (lit && i == mount)
			{
				SetObjectTexture(AF_DOT_SELECTION + i, AF_DOT_TEXTURE);
				// The vanilla dot material places the dot by the model's own axes, which fits the rail and AK
				// sights (built in the vanilla frame). The StG sight is turned, so its dot is a plain lit face.
				if (i == AF_MOUNT_STG)
					SetObjectMaterial(AF_DOT_SELECTION + i, AF_CLEAR_MATERIAL);
				else
					SetObjectMaterial(AF_DOT_SELECTION + i, AF_DotMaterial());
			}
			else
			{
				SetObjectTexture(AF_DOT_SELECTION + i, AF_CLEAR_TEXTURE);
				SetObjectMaterial(AF_DOT_SELECTION + i, AF_CLEAR_MATERIAL);
			}
		}
	}

	//! A moment later: the slot and the battery are not settled yet inside the events below.
	void AF_RefreshSoon()
	{
		if (GetGame())
			GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(AF_Refresh, 200, false);
	}

	//! The eye point of the sight that is shown, in this model's space (the game's own is the rail sight's).
	void AF_CameraPoint(inout vector pos, inout vector dir)
	{
		string suffix = "";
		if (m_AFMount == AF_MOUNT_AK)
			suffix = "_ak";
		else if (m_AFMount == AF_MOUNT_STG)
			suffix = "_stg";
		if (suffix == "" || !MemoryPointExists("eyescope" + suffix) || !MemoryPointExists("cameradir" + suffix))
			return;
		pos = GetMemoryPointPos("eyescope" + suffix);
		dir = vector.Direction(pos, GetMemoryPointPos("cameradir" + suffix)).Normalized();
	}

	// ---- night vision ----

	override void InitOpticMode()
	{
		super.InitOpticMode();
		SetCurrentOpticMode(GameConstants.OPTICS_STATE_NIGHTVISION);
	}

	override int GetCurrentNVType()
	{
		if (IsWorking() && GetCurrentOpticMode() == GameConstants.OPTICS_STATE_NIGHTVISION && GetGame().GetWorld().IsNight())
			return NVTypes.NV_OPTICS_KAZUAR_NIGHT;
		return NVTypes.NONE;
	}

	override bool IsUsableWithNV()
	{
		return true;
	}

	override void SetActions()
	{
		super.SetActions();
		AddAction(ActionToggleNVMode);
	}

	// ---- when to refresh ----

	override void EEInit()
	{
		super.EEInit();
		AF_RefreshSoon();
	}

	override void OnWasAttached(EntityAI parent, int slot_id)
	{
		super.OnWasAttached(parent, slot_id);
		AF_RefreshSoon();
	}

	override void OnWasDetached(EntityAI parent, int slot_id)
	{
		super.OnWasDetached(parent, slot_id);
		AF_RefreshSoon();
	}

	override void EEItemAttached(EntityAI item, string slot_name)
	{
		super.EEItemAttached(item, slot_name);
		AF_RefreshSoon();
	}

	override void EEItemDetached(EntityAI item, string slot_name)
	{
		super.EEItemDetached(item, slot_name);
		AF_RefreshSoon();
	}

	override void OnWorkStart()
	{
		super.OnWorkStart();
		AF_RefreshSoon();
	}

	override void OnWorkStop()
	{
		super.OnWorkStop();
		AF_RefreshSoon();
	}

	override void OnVariablesSynchronized()
	{
		super.OnVariablesSynchronized();
		AF_RefreshSoon();
	}

	//! Debug menu "Spawn Ground Special": with its battery.
	override void OnDebugSpawn()
	{
		GetInventory().CreateAttachment("Battery9V");
	}
}
