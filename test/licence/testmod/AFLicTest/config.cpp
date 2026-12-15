// Test-only helper for test\licence\run_licence.ps1. Never ship or sign this.
class CfgPatches
{
	class AFLicTest
	{
		units[] = {};
		weapons[] = {};
		requiredVersion = 0.1;
		requiredAddons[] = {"AF_Weapons"};
	};
};

class CfgMods
{
	class AFLicTest
	{
		dir = "AFLicTest";
		name = "AF Weapons licence test helper";
		type = "mod";
		dependencies[] = {"World", "Mission"};
		class defs
		{
			class worldScriptModule
			{
				value = "";
				files[] = {"AFLicTest/Scripts/4_World"};
			};
			class missionScriptModule
			{
				value = "";
				files[] = {"AFLicTest/Scripts/5_Mission"};
			};
		};
	};
};
