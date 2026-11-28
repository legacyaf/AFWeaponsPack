// The AF universal suppressors. They behave like the vanilla suppressors (sound, recoil, wear by the
// shot: all from config). Their own is the fit.
//
// A muzzle slot's proxy is not at the muzzle: measured in game (docs/muzzle_slot_probe.txt) it is from
// 5 cm behind the muzzle to 14 cm in front of it, differently on every weapon, and on some weapons it
// is turned half round about the bore. A fixed model would hang in front of one rifle and sit round
// the barrel of another. So the model is one bone with two animations (afmuzzle\model.cfg), and
// AF_Fit sets them when the suppressor goes on:
//   slide  so that the suppressor's rear is AF_SLEEVE behind that weapon's own muzzle point;
//   flip   so that "AF" stands upright.
// The weapon's muzzle is read from the weapon ("usti hlavne") in the suppressor's own space. Where the
// game gives no usable position for the attachment (our own weapons, lying on the ground), a short
// table of our weapons gives the same two numbers.

class AF_SuppressorBase : SuppressorBase
{
	static const float AF_REAR0 = 0.30;          // slide 0: the rear is this far in front of the proxy origin
	static const float AF_TRAVEL = 0.50;         // slide 1 is this much further back
	static const float AF_SLEEVE = 0.02;         // how far the rear sits behind the muzzle

	//! Slide for a loose suppressor (the config's start value: centred on its origin).
	float AF_LoosePhase()
	{
		return 0.5;
	}

	//! Our own weapons: how far the muzzle is behind the slot's proxy origin, and whether that proxy is turned.
	static bool AF_OwnWeapon(EntityAI parent, string slot, out float behind, out bool turned)
	{
		slot.ToLower();
		turned = false;
		if (parent.IsKindOf("AF7_Vanguard"))
		{
			behind = 0.121;
			return true;
		}
		if (parent.IsKindOf("AF_PeaceKeeper"))
		{
			behind = -0.030;
			return true;
		}
		if (parent.IsKindOf("AF_StG44"))
		{
			behind = 0.1356;
			if (slot == "suppressorimpro")
			{
				behind = 0.1115;
				turned = true;
			}
			return true;
		}
		if (parent.IsKindOf("AFM41_Pathfinder"))
		{
			behind = 0.0647;
			turned = true;
			return true;
		}
		if (parent.IsKindOf("AF_MP40"))
		{
			behind = 0.0689;
			return true;
		}
		if (parent.IsKindOf("AF_P08"))
		{
			behind = 0.0896;
			return true;
		}
		return false;
	}

	void AF_Fit()
	{
		EntityAI parent = GetHierarchyParent();
		InventoryLocation il = new InventoryLocation;
		if (!parent || !GetInventory().GetCurrentInventoryLocation(il) || il.GetType() != InventoryLocationType.ATTACHMENT)
		{
			SetAnimationPhase("slide", AF_LoosePhase());
			SetAnimationPhase("flip", 0);
			return;
		}
		string slot = InventorySlots.GetSlotName(il.GetSlot());
		float behind = 0.05;
		bool turned = false;
		string how = "default";
		if (AF_OwnWeapon(parent, slot, behind, turned))
		{
			how = "table";
		}
		else if (parent.MemoryPointExists("usti hlavne"))
		{
			// The weapon's muzzle in this suppressor's space: x down, y rearward, z right on a normal proxy.
			vector muzzle = WorldToModel(parent.ModelToWorld(parent.GetMemoryPointPos("usti hlavne")));
			if (Math.AbsFloat(muzzle[0]) < 0.03 && Math.AbsFloat(muzzle[2]) < 0.03 && Math.AbsFloat(muzzle[1]) < 0.40)
			{
				// More than 10 cm in front of the proxy is not a real muzzle: the vanilla AUG's point is 28 cm
				// ahead of its barrel, and the suppressor hung in the air there (first run, 2026-11-28). Then
				// it sits where the vanilla suppressor for that slot sits.
				if (muzzle[1] > -0.10)
					behind = muzzle[1];
				vector up = parent.ModelToWorld("0 1 0") - parent.ModelToWorld("0 0 0");
				vector mine = ModelToWorld("1 0 0") - ModelToWorld("0 0 0");
				turned = vector.Dot(up, mine) > 0;        // this model's x axis points down on a normal proxy
				how = "measured";
			}
		}
		float phase = Math.Clamp((behind + AF_SLEEVE + AF_REAR0) / AF_TRAVEL, 0, 1);
		SetAnimationPhase("slide", phase);
		if (turned)
			SetAnimationPhase("flip", 1);
		else
			SetAnimationPhase("flip", 0);
#ifdef DIAG_DEVELOPER
		Print("[AF_WeaponsPack] suppressor fit: " + GetType() + " on " + parent.GetType() + " slot " + slot + " " + how + " behind=" + behind.ToString() + " turned=" + turned.ToString() + " slide=" + phase.ToString());
#endif
	}

	//! A moment later: the attachment's place on the weapon is not settled inside the events below.
	void AF_FitSoon()
	{
		if (GetGame())
			GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(AF_Fit, 200, false);
	}

	override void EEInit()
	{
		super.EEInit();
		AF_FitSoon();
	}

	override void OnWasAttached(EntityAI parent, int slot_id)
	{
		super.OnWasAttached(parent, slot_id);
		AF_FitSoon();
	}

	override void OnWasDetached(EntityAI parent, int slot_id)
	{
		super.OnWasDetached(parent, slot_id);
		AF_FitSoon();
	}

	//! One thing on the muzzle at a time: no second suppressor, no bayonet beside it (as the vanilla suppressors).
	override bool CanPutAsAttachment(EntityAI parent)
	{
		if (!super.CanPutAsAttachment(parent))
			return false;
		TStringArray slots = {"weaponMuzzleM4", "weaponMuzzleAK", "suppressorImpro", "pistolMuzzle", "weaponBayonet", "weaponBayonetAK", "weaponBayonetMosin", "weaponBayonetSKS"};
		foreach (string s : slots)
		{
			int id = InventorySlots.GetSlotIdFromString(s);
			if (parent.IsSlotReserved(id) || parent.GetInventory().FindAttachment(id))
				return false;
		}
		return true;
	}
}

class AF_Suppressor_Rifle : AF_SuppressorBase
{
	override float AF_LoosePhase()
	{
		return 0.785;
	}
}

class AF_Suppressor_Pistol : AF_SuppressorBase
{
	override float AF_LoosePhase()
	{
		return 0.735;
	}
}
