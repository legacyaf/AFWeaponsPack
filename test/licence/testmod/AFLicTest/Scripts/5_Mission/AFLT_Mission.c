// Test-only. Starts the licence test once the server mission is up.
modded class MissionServer
{
	override void OnInit()
	{
		super.OnInit();
		AFLT.Begin();
	}
}
