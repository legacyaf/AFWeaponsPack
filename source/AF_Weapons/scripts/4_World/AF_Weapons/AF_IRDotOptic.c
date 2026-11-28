// The AF IR red dot sight: one sight for every weapon with an optics mount.
//
// - Mounts. The slots it fits put a sight in different places, so the model holds the sight three
//   times (rail clamp, AK side-rail arm, AF StG 44 bar). AF_Refresh shows the one for the slot the
//   sight is in and hides the other two. Loose, it shows the rail clamp.
// - Eye point. The game reads the memory point 'eyescope' (the rail sight's). For the other two the
//   aiming camera asks AF_CameraPoint (AF_IRDotCamera.c).
// - Red dot. A clear face in each tube; lit on the shown sight while a charged battery is fitted.
// - Infrared. Owner, 2026-11-28: the infrared picture must show only through the sight, not turn the
//   whole first-person view into night vision. The game's night vision is a filter over the whole
//   screen, so it is not used. Instead, while the player aims through the sight at night with a
//   charged battery and infrared on (the default), the sight throws a narrow green beam that exists
//   only on that player's own game (AF_IRDotLight): it lights what is seen through the tube and
//   nothing beside it, and no other player sees it. The vanilla "switch mode" action (sight in the
//   hands) turns infrared off and on. By day it is a plain red dot.

//! The sight's infrared beam. Made only on the aiming player's own game, so nobody else sees it.
class AF_IRDotLight : SpotLightBase
{
	void AF_IRDotLight()
	{
		SetVisibleDuringDaylight(false);
		SetRadiusTo(AF_IRDotOptic.s_AFRange);
		SetSpotLightAngle(AF_IRDotOptic.s_AFAngle);
		SetCastShadow(true);
		SetBrightnessTo(AF_IRDotOptic.s_AFBrightness);
		SetFadeOutTime(0.05);
		SetAmbientColor(0.10 * AF_IRDotOptic.s_AFAmbient, 1.0 * AF_IRDotOptic.s_AFAmbient, 0.25 * AF_IRDotOptic.s_AFAmbient);
		SetDiffuseColor(0.10, 1.0, 0.25);
	}
}

class AF_IRDotOptic : ItemOptics
{
	static const int AF_MOUNT_RAIL = 0;
	static const int AF_MOUNT_AK = 1;
	static const int AF_MOUNT_STG = 2;
	static const int AF_DOT_SELECTION = 1;       // hiddenSelections: camo, dot_rail, dot_ak, dot_stg
	static const string AF_DOT_TEXTURE = "AF_Weapons\\afoptics\\data\\afirdot_dot_ca.paa";
	static const string AF_CLEAR_TEXTURE = "dz\\weapons\\attachments\\data\\scope_alpha_clear_ca.paa";
	static const string AF_CLEAR_MATERIAL = "dz\\weapons\\attachments\\optics\\data\\forceddiffuse.rvmat";

	// The beam: a little narrower than what the tube shows (the far rim of the tube is about 3.8 degrees
	// off the axis from the eye), so its edge stays behind the tube's wall.
	// Not const: the tuning mission (test/AFIRBeamTune) tries several values in one run.
	// Tuned in game, 2026-11-28 (M4A1, night): angle 8 and 12 stay inside the tube's window, 20 spills round
	// the sight; brightness 8 reads as a clear green picture, 40 burns out to white; 0.3 m ahead lights the
	// rifle's own front sight.
	static float s_AFAngle = 11.0;               // SetSpotLightAngle value
	static float s_AFRange = 150.0;              // metres
	static float s_AFBrightness = 8.0;
	static float s_AFAhead = 0.9;                // metres in front of the eye: past the rifle, so it does not light it
	static float s_AFAmbient = 0.0;              // share of the beam's colour given as ambient light
	static bool s_AFAtEye = false;               // true: at the eye point, aimed by the two memory points

	protected AF_IRDotLight m_AFLight;
	protected bool m_AFAiming;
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

	//! Never the game's whole-screen night vision (owner): the infrared picture is the beam below.
	override int GetCurrentNVType()
	{
		return NVTypes.NONE;
	}

	//! Infrared on: charged battery, infrared mode, night.
	bool AF_InfraredOn()
	{
		return IsWorking() && GetCurrentOpticMode() == GameConstants.OPTICS_STATE_NIGHTVISION && GetGame().GetWorld().IsNight();
	}

	//! Makes or removes the beam. Only on the game of the player who is aiming through this sight.
	void AF_UpdateBeam()
	{
		bool want = m_AFAiming && AF_InfraredOn() && !GetGame().IsDedicatedServer();
		if (want)
		{
			Man owner = GetHierarchyRootPlayer();
			if (!owner || owner != GetGame().GetPlayer())
				want = false;
		}
		if (want && !m_AFLight)
		{
			vector pos, dir;
			GetCameraPoint(pos, dir);
			AF_CameraPoint(pos, dir);
			m_AFLight = AF_IRDotLight.Cast(ScriptedLightBase.CreateLight(AF_IRDotLight, "0 0 0", 0.05));
			if (m_AFLight)
			{
				// The beam's angles come from a matrix: VectorToAngles turned it round to face the shooter,
				// because in this model's space "forward" is straight along an up-down axis (2026-11-28).
				vector up = "1 0 0";
				if (Math.AbsFloat(dir[0]) > 0.9)
					up = "0 0 1";
				vector mat[3];
				Math3D.DirectionAndUpMatrix(dir, up, mat);
				vector angles = Math3D.MatrixToAngles(mat);
				float ahead = s_AFAhead;
				if (s_AFAtEye)
					ahead = 0;
				m_AFLight.AttachOnObject(this, pos + dir * ahead, angles);
			}
		}
		else if (!want && m_AFLight)
		{
			m_AFLight.FadeOut(0.05);
			m_AFLight = null;
		}
		if (m_AFAiming)
			GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(AF_UpdateBeam, 500, false);       // battery, mode, dusk
	}

	override void OnOpticEnter()
	{
		super.OnOpticEnter();
		m_AFAiming = true;
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).Remove(AF_UpdateBeam);
		AF_UpdateBeam();
	}

	override void OnOpticExit()
	{
		super.OnOpticExit();
		m_AFAiming = false;
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).Remove(AF_UpdateBeam);
		AF_UpdateBeam();
	}

	override void EEDelete(EntityAI parent)
	{
		m_AFAiming = false;
		if (m_AFLight)
		{
			m_AFLight.Destroy();
			m_AFLight = null;
		}
		super.EEDelete(parent);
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
