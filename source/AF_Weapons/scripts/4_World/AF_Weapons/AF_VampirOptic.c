// The AF StG 44's night scope. It behaves like the vanilla night-vision scope (script class
// KazuarOptic): night picture while a charged battery is fitted, the day filter through the
// "switch mode" action. Its own: the model, the view and the reticle (config.cpp), and the lamp,
// whose filter glass glows dark red while the sight works in night mode (owner, 2026-11-28: yes,
// knowing it shows the user at night). The glow is a look only: it lights nothing.

class AF_VampirOptic : KazuarOptic
{
	static const int AF_LAMP_SELECTION = 1;      // "glow" in hiddenSelections
	static const string AF_LAMP_OFF_TEXTURE = "AF_Weapons\afstg44\data\afvampir_co.paa";
	static const string AF_LAMP_OFF_MATERIAL = "AF_Weapons\afstg44\data\afvampir.rvmat";
	static const string AF_LAMP_ON_TEXTURE = "#(argb,8,8,3)color(0.55,0.02,0.015,1.0,co)";
	static const string AF_LAMP_ON_MATERIAL = "AF_Weapons\afstg44\data\afvampir_glow.rvmat";

	protected bool m_AFLampOn;

	//! Lit: a working battery and night mode.
	bool AF_LampShouldGlow()
	{
		return IsWorking() && GetCurrentOpticMode() == GameConstants.OPTICS_STATE_NIGHTVISION;
	}

	void AF_UpdateLamp()
	{
		bool on = AF_LampShouldGlow();
		if (on == m_AFLampOn)
			return;
		m_AFLampOn = on;
		if (on)
		{
			SetObjectTexture(AF_LAMP_SELECTION, AF_LAMP_ON_TEXTURE);
			SetObjectMaterial(AF_LAMP_SELECTION, AF_LAMP_ON_MATERIAL);
		}
		else
		{
			SetObjectTexture(AF_LAMP_SELECTION, AF_LAMP_OFF_TEXTURE);
			SetObjectMaterial(AF_LAMP_SELECTION, AF_LAMP_OFF_MATERIAL);
		}
	}

	//! A moment later: the mode is set in the constructor, and a battery is still there while it is being taken out.
	void AF_UpdateLampSoon()
	{
		if (GetGame())
			GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(AF_UpdateLamp, 200, false);
	}

	override void EEInit()
	{
		super.EEInit();
		AF_UpdateLampSoon();
	}

	override void OnOpticModeChange()
	{
		super.OnOpticModeChange();
		AF_UpdateLampSoon();
	}

	override void OnVariablesSynchronized()
	{
		super.OnVariablesSynchronized();
		AF_UpdateLampSoon();
	}

	override void EEItemAttached(EntityAI item, string slot_name)
	{
		super.EEItemAttached(item, slot_name);
		AF_UpdateLampSoon();
	}

	override void EEItemDetached(EntityAI item, string slot_name)
	{
		super.EEItemDetached(item, slot_name);
		AF_UpdateLampSoon();
	}

	override void OnWorkStart()
	{
		super.OnWorkStart();
		AF_UpdateLampSoon();
	}

	override void OnWorkStop()
	{
		super.OnWorkStop();
		AF_UpdateLampSoon();
	}

	//! Debug menu "Spawn Ground Special": with its battery.
	override void OnDebugSpawn()
	{
		GetInventory().CreateAttachment("Battery9V");
	}
}
