// The AF StG 44's night scope. It behaves like the vanilla night-vision scope (script class
// KazuarOptic): night picture while a charged battery is fitted, the day filter through the
// "switch mode" action. Only the model, the view and the reticle are its own (config.cpp).

class AF_VampirOptic : KazuarOptic
{
	//! Debug menu "Spawn Ground Special": with its battery.
	override void OnDebugSpawn()
	{
		GetInventory().CreateAttachment("Battery9V");
	}
}
