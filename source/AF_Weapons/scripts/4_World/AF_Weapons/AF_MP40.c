// Script classes for the AF MP40. It behaves exactly like the vanilla UMP-45 (script class
// UMP45_Base), plus the server licence check (AFLicense.c, for every AF weapon).

class AF_MP40 : UMP45_Base
{

	//! Debug menu "Spawn Ground Special": with its own magazine and a suppressor.
	override void OnDebugSpawn()
	{
		GetInventory().CreateInInventory("PistolSuppressor");
		SpawnAttachedMagazine("Mag_AFMP40_32Rnd");
	}
}

class AF_MP40_Gold : AF_MP40
{
}
