// Script classes for the AF P08. It behaves exactly like the vanilla P1 (script class
// P1_Base), plus the server licence check (AFLicense.c, for every AF weapon).

class AF_P08 : P1_Base
{

	//! Debug menu "Spawn Ground Special": with its own magazine.
	override void OnDebugSpawn()
	{
		SpawnAttachedMagazine("Mag_AFP08_8Rnd");
	}
}

class AF_P08_Gold : AF_P08
{
}
