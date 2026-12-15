// Test-only (test\licence\run_licence.ps1). Checks in DayZ itself:
//  1. SHA-256 and the RSA signature check (AFLicenseCrypto.c) against known answers, and how long a check takes;
//  2. the saved-licence file: written by AFLicense.SaveCache and read back at the first weapon (-afltcache=good|bad|none);
//  3. that AF weapons on this unlicensed test server are kept (not deleted) and locked, and a vanilla weapon is not.
// Every line it logs starts with [AFLT]; the run ends with "[AFLT] DONE".
//
// The signed answer below is for port 2502 and runs out on 2026-12-22 (minutes 29964988): after that, make a new one
// with the licence key (see tools/license_ref.py) or run 2 reports "has run out" instead of "saved licence".

modded class AFLicense
{
	static void AFLT_Save(string answer)
	{
		SaveCache(answer);
	}
}

class AFLT
{
	static const string GOOD_MESSAGE = "AF_OK;af_weapons_pack;2502;29964988";
	static const string GOOD_SIG = "71d2301c5a9491efc6d9e39af4e3ec6042f749a5dcb9251f1783d32fc9eae4086c147527d764d62a39ecbb39422ab7d9f55e980e304cfc0754bbee116b75b16be03c938da97152a8c858ba931f16cf6cd764346fa7f3178d145bd3399a216fbf991feff5028b6821623fc5187f96630527a79067f56c4abaa897cef84c1c553127cfbce3649317550255ed942b64fbef22a4ba97020e92fb9a0d58ba020da81e2404bf7b9eb4b50fbddc73e7c360fc21476ae8af0a5574ffb468dea0165cb22596b485ecebc617a9378338d88de2bb67fef709848c314a2aec2cc15cf71524a14485b1e85c5313cdf1152d6a594922bc424e118c695cae2f9e9e4033582210a2";
	static const int REPORT_AFTER_MS = 160000;

	static ref array<string> s_Names = new array<string>;
	static ref array<EntityAI> s_Items = new array<EntityAI>;
	static int s_Fails;

	static void Log(string text)
	{
		Print("[AFLT] " + text);
	}

	static void Check(string name, bool ok)
	{
		if (ok)
		{
			Log("PASS " + name);
		}
		else
		{
			Log("FAIL " + name);
			s_Fails++;
		}
	}

	static string ToHex(array<int> bytes)
	{
		string digits = "0123456789abcdef";
		string hex = "";
		foreach (int b : bytes)
			hex += digits.Get(b >> 4) + digits.Get(b & 15);
		return hex;
	}

	static void Begin()
	{
		if (!GetGame().IsDedicatedServer())
			return;
		Log("start");
		RunCrypto();

		string mode;
		GetGame().CommandlineGetParam("afltcache", mode);
		if (mode == "good")
			AFLicense.AFLT_Save(GOOD_MESSAGE + ";" + GOOD_SIG);
		else if (mode == "bad")
			AFLicense.AFLT_Save(GOOD_MESSAGE + ";" + "0" + GOOD_SIG.Substring(1, GOOD_SIG.Length() - 1));
		Log("cache mode '" + mode + "'");

		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(Spawn, 5000, false);
	}

	static void RunCrypto()
	{
		string hundred = "";
		for (int i = 0; i < 100; i++)
			hundred += "x";
		Check("sha256 empty", ToHex(AFLicenseCrypto.Sha256("")) == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
		Check("sha256 abc", ToHex(AFLicenseCrypto.Sha256("abc")) == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
		Check("sha256 licence text", ToHex(AFLicenseCrypto.Sha256("AF_OK;af_weapons_pack;2302;29964959")) == "e12976c26c5ee0f3a0966e29a7abeba765a91b457b4f1217dbca06ea71f1fcff");
		Check("sha256 100 x", ToHex(AFLicenseCrypto.Sha256(hundred)) == "09ecb6ebc8bcefc733f6f2ec44f791abeed6a99edf0cc31519637898aebd52d8");

		int t0 = TickCount(0);
		bool good = AFLicenseCrypto.Verify(GOOD_MESSAGE, GOOD_SIG);
		int ticks = TickCount(t0);
		Check("verify good signature", good);
		Log("one signature check took " + ticks.ToString() + " ticks (TickCount; 10000 ticks = 1 ms on Windows)");

		string upper = GOOD_SIG;
		upper.ToUpper();
		Check("verify good signature in capitals", AFLicenseCrypto.Verify(GOOD_MESSAGE, upper));
		Check("reject other expiry", !AFLicenseCrypto.Verify("AF_OK;af_weapons_pack;2502;29964989", GOOD_SIG));
		Check("reject other port", !AFLicenseCrypto.Verify("AF_OK;af_weapons_pack;2302;29964988", GOOD_SIG));
		Check("reject changed signature", !AFLicenseCrypto.Verify(GOOD_MESSAGE, "0" + GOOD_SIG.Substring(1, GOOD_SIG.Length() - 1)));
		Check("reject short signature", !AFLicenseCrypto.Verify(GOOD_MESSAGE, GOOD_SIG.Substring(0, GOOD_SIG.Length() - 2)));
		Check("reject non-hex", !AFLicenseCrypto.Verify(GOOD_MESSAGE, "zz" + GOOD_SIG.Substring(2, GOOD_SIG.Length() - 2)));
		Log("minutes since 1970 now: " + AFLicense.NowMinutes().ToString());
	}

	static void Add(string name, EntityAI item)
	{
		s_Names.Insert(name);
		s_Items.Insert(item);
		Check("spawned " + name, item != null);
	}

	static void Spawn()
	{
		vector pos = "7500 0 7500";
		pos[1] = GetGame().SurfaceY(pos[0], pos[2]);
		Add("AF7_Vanguard on the ground", EntityAI.Cast(GetGame().CreateObjectEx("AF7_Vanguard", pos, ECE_PLACE_ON_SURFACE)));
		Add("AF_PeaceKeeper on the ground", EntityAI.Cast(GetGame().CreateObjectEx("AF_PeaceKeeper", pos + Vector(1, 0, 0), ECE_PLACE_ON_SURFACE)));
		Add("M4A1 (vanilla control)", EntityAI.Cast(GetGame().CreateObjectEx("M4A1", pos + Vector(2, 0, 0), ECE_PLACE_ON_SURFACE)));
		EntityAI chest = EntityAI.Cast(GetGame().CreateObjectEx("SeaChest", pos + Vector(4, 0, 0), ECE_PLACE_ON_SURFACE));
		if (chest)
			Add("AF_P08 in a sea chest", chest.GetInventory().CreateInInventory("AF_P08"));
		Log("spawned; report in " + (REPORT_AFTER_MS / 1000).ToString() + " s");
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(Report, REPORT_AFTER_MS, false);
	}

	static void Report()
	{
		Log("licence state: OK " + AFLicense.IsOK().ToString() + ", denied " + AFLicense.IsDenied().ToString() + ", locked " + AFLicense.IsLocked().ToString());
		for (int i = 0; i < s_Items.Count(); i++)
		{
			EntityAI item = s_Items[i];
			string name = s_Names[i];
			Check("still exists: " + name, item != null);
			Weapon_Base w = Weapon_Base.Cast(item);
			if (w)
			{
				bool isAF = AFLicense.IsAFWeapon(w);
				Log(name + ": AF weapon " + isAF.ToString() + ", locked " + w.AF_IsLocked().ToString());
				if (isAF)
					Check("locked state follows licence: " + name, w.AF_IsLocked() == AFLicense.IsLocked());
				else
					Check("vanilla weapon never locked: " + name, !w.AF_IsLocked());
			}
		}
		string mode;
		GetGame().CommandlineGetParam("afltcache", mode);
		if (mode == "good" || mode == "bad")
			Check("saved licence file kept after one denial", FileExist(AFLicense.CACHE_FILE));
		else
			Check("no saved licence file (nothing was licensed)", !FileExist(AFLicense.CACHE_FILE));
		Log("fails " + s_Fails.ToString());
		Log("DONE");
	}
}
