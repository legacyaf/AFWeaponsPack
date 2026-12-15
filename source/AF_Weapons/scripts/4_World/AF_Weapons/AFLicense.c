// Allied Forces Weapons Pack - server licence check.
//
// On a dedicated server, the first AF weapon that is created asks the Allied Forces licence server
// whether this server (the IP the request comes from + the game port) is on the whitelist.
//
// The rule: a licence problem never deletes anything. Players' weapons, their attachments and their
// magazines always stay where they are. An unlicensed server's AF weapons are locked instead: they
// cannot fire (WeaponManager.CanFire below) until the licence is confirmed, when they unlock again.
//
//   licensed         the licence server said so (now, or in a signed answer less than 7 days old)
//   denied           the licence server said this server is not on the whitelist: locked
//   unverified       no answer for 2 minutes and no valid cached answer: locked, and it keeps asking
//
// The licence server signs every "licensed" answer (AFLicenseCrypto.c). The answer is kept in
// <profiles>\AF_WeaponsPack_License.txt and lets the server start licensed for up to 7 days while the
// licence server cannot be reached. Editing that file breaks the signature.
//
// Errors and timeouts are never a "no": the check keeps asking, waiting longer each time (30 s up to
// 10 minutes). Single-player / offline missions are not checked.
//
// The website side lives in licensing/supabase (function af-license, table af_server_whitelist).

class AFLicenseCallback : RestCallback
{
	override void OnError(int errorCode)
	{
		AFLicense.OnFailed("error " + errorCode.ToString());
	}

	override void OnTimeout()
	{
		AFLicense.OnFailed("timeout");
	}

	override void OnSuccess(string data, int dataSize)
	{
		AFLicense.OnAnswer(data);
	}
}

//! Runs AFLicense.Tick from the call queue.
class AFLicenseTicker : Managed
{
	void Tick()
	{
		AFLicense.Tick();
	}
}

class AFLicense
{
	static const string URL = "https://kbifstvpqputwqtalyxz.supabase.co/functions/v1/";
	static const string PRODUCT = "af_weapons_pack";
	static const string CACHE_FILE = "$profile:AF_WeaponsPack_License.txt";

	static const int PENDING = 0;
	static const int OK = 1;
	static const int DENIED = 2;
	static const int UNVERIFIED = 3;

	static const int UNVERIFIED_AFTER_MS = 120000;    // no answer and no valid cached answer after this long: lock
	static const int RETRY_FIRST_MS = 30000;          // first wait after a failed request; doubles each time
	static const int RETRY_MAX_MS = 600000;           // longest wait between requests
	static const int TICK_MS = 5000;
	static const int MAX_CACHE_MINUTES = 11520;       // a cached answer claiming more than 8 days ahead is refused

	protected static int s_State;
	protected static bool s_Started;
	protected static bool s_Settled;                  // the licence server gave a real answer: no more requests
	protected static bool s_Waiting;                  // a request is out
	protected static int s_StartTime;
	protected static int s_NextTry;
	protected static int s_RetryMs = RETRY_FIRST_MS;
	protected static int s_CacheExpiry;               // minutes since 1970 (UTC); 0: no valid cached answer
	protected static string s_Port;
	protected static ref AFLicenseCallback s_Callback;
	protected static ref AFLicenseTicker s_Ticker;
	protected static ref array<Weapon_Base> s_Weapons = new array<Weapon_Base>;

	static bool IsOK()
	{
		return s_State == OK;
	}

	static bool IsDenied()
	{
		return s_State == DENIED;
	}

	//! Should the pack's weapons be locked (unable to fire) right now?
	static bool IsLocked()
	{
		return s_State == DENIED || s_State == UNVERIFIED;
	}

	//! Is this one of the pack's weapons (any finish)?
	static bool IsAFWeapon(Class weapon)
	{
		if (!weapon)
			return false;
		return weapon.IsInherited(AF7_Vanguard) || weapon.IsInherited(AFM41_Pathfinder) || weapon.IsInherited(AF_MP40) || weapon.IsInherited(AF_P08) || weapon.IsInherited(AF_StG44) || weapon.IsInherited(AF_M107A1) || weapon.IsInherited(AF_PeaceKeeper);
	}

	//! Dedicated server: an AF weapon was created. Starts the check the first time and keeps the weapon locked or unlocked with it.
	static void Register(Weapon_Base weapon)
	{
		if (!weapon)
			return;
		if (s_Weapons.Find(weapon) < 0)
			s_Weapons.Insert(weapon);
		Start();
		weapon.AF_SetLocked(IsLocked());
	}

	static void Unregister(Weapon_Base weapon)
	{
		int i = s_Weapons.Find(weapon);
		if (i >= 0)
			s_Weapons.Remove(i);
	}

	static void Start()
	{
		if (s_Started)
			return;
		s_Started = true;
		s_StartTime = GetGame().GetTime();

		if (!GetGame().CommandlineGetParam("port", s_Port) || s_Port == "")
			s_Port = "2302";

		LoadCache();
		Request();

		s_Ticker = new AFLicenseTicker();
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(s_Ticker.Tick, TICK_MS, true);
	}

	//! Every 5 seconds until the licence server has answered.
	static void Tick()
	{
		if (s_Settled)
		{
			if (s_Ticker)
				GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).Remove(s_Ticker.Tick);
			return;
		}

		int now = GetGame().GetTime();
		if (s_State == PENDING && now - s_StartTime > UNVERIFIED_AFTER_MS)
			SetState(UNVERIFIED, "no answer from the licence server and no saved licence. Allied Forces weapons cannot fire until it answers; nothing is deleted");
		else if (s_State == OK && s_CacheExpiry > 0 && NowMinutes() > s_CacheExpiry)
			SetState(UNVERIFIED, "the saved licence has run out and the licence server still does not answer. Allied Forces weapons cannot fire until it answers; nothing is deleted");

		if (!s_Waiting && now >= s_NextTry)
			Request();
	}

	protected static void Request()
	{
		RestApi api = GetRestApi();
		if (!api)
			api = CreateRestApi();
		if (!api)
		{
			OnFailed("REST API not available");
			return;
		}
		if (!s_Callback)
			s_Callback = new AFLicenseCallback();

		s_Waiting = true;
		RestContext ctx = api.GetRestContext(URL);
		ctx.GET(s_Callback, "af-license?port=" + s_Port + "&v=2");
	}

	static void OnAnswer(string data)
	{
		s_Waiting = false;
		if (s_Settled)
			return;
		string answer = data.Trim();

		if (answer.IndexOf("AF_DENIED") == 0)
		{
			s_Settled = true;
			DeleteCache();
			SetState(DENIED, "this server is not on the Allied Forces whitelist. Allied Forces weapons cannot fire on this server; nothing is deleted");
			return;
		}

		if (answer == "AF_OK")
		{
			// A licence server that does not sign yet: trust the live answer as before, keep nothing.
			s_Settled = true;
			SetState(OK, "server licence OK");
			return;
		}

		if (answer.IndexOf("AF_OK;") == 0)
		{
			// A live answer is trusted as it is (it came over HTTPS from the licence server). The signature
			// only decides whether it may be kept for the next restarts.
			s_Settled = true;
			s_CacheExpiry = 0;               // a live answer: no expiry while the server runs
			int expiry;
			if (CheckSigned(answer, expiry))
				SaveCache(answer);
			else
				Print("[AF_Weapons] The licence answer's signature did not check out, so it is not saved for the next restart. Is the mod up to date?");
			SetState(OK, "server licence OK");
			return;
		}

		// AF_ERROR (the licence server had a fault) or anything unexpected: ask again later.
		int shown = answer.Length();
		if (shown > 40)
			shown = 40;
		OnFailed("licence server answered '" + answer.Substring(0, shown) + "'");
	}

	static void OnFailed(string why)
	{
		s_Waiting = false;
		if (s_Settled)
			return;
		s_NextTry = GetGame().GetTime() + s_RetryMs;
		Print("[AF_Weapons] Licence check failed (" + why + "), asking again in " + (s_RetryMs / 1000).ToString() + " s.");
		s_RetryMs = s_RetryMs * 2;
		if (s_RetryMs > RETRY_MAX_MS)
			s_RetryMs = RETRY_MAX_MS;
	}

	protected static void SetState(int state, string why)
	{
		bool changed = s_State != state;
		s_State = state;
		if (state == OK)
			Print("[AF_Weapons] " + why + ".");
		else
			Print("[AF_Weapons] NOT LICENSED: " + why + ".");
		if (!changed)
			return;
		bool locked = IsLocked();
		for (int i = s_Weapons.Count() - 1; i >= 0; i--)
		{
			Weapon_Base w = s_Weapons[i];
			if (w)
				w.AF_SetLocked(locked);
			else
				s_Weapons.Remove(i);
		}
	}

	// ------------------------------------------------------------------ the signed answer

	//! "AF_OK;af_weapons_pack;<port>;<expiry minutes>;<signature hex>": signed by the licence key, for this product and this port.
	protected static bool CheckSigned(string answer, out int expiry)
	{
		TStringArray parts = new TStringArray;
		answer.Split(";", parts);
		if (parts.Count() != 5 || parts[0] != "AF_OK" || parts[1] != PRODUCT || parts[2].ToInt() != s_Port.ToInt())
			return false;
		expiry = parts[3].ToInt();
		if (expiry <= 0)
			return false;
		string message = parts[0] + ";" + parts[1] + ";" + parts[2] + ";" + parts[3];
		return AFLicenseCrypto.Verify(message, parts[4]);
	}

	protected static void LoadCache()
	{
		if (!FileExist(CACHE_FILE))
			return;
		FileHandle f = OpenFile(CACHE_FILE, FileMode.READ);
		if (!f)
			return;
		string line;
		FGets(f, line);
		CloseFile(f);
		line = line.Trim();

		int expiry;
		if (!CheckSigned(line, expiry))
		{
			Print("[AF_Weapons] The saved licence in " + CACHE_FILE + " is not valid for this server and port; it is ignored.");
			return;
		}
		int now = NowMinutes();
		if (expiry < now || expiry > now + MAX_CACHE_MINUTES)
		{
			Print("[AF_Weapons] The saved licence in " + CACHE_FILE + " has run out; asking the licence server.");
			return;
		}
		s_CacheExpiry = expiry;
		SetState(OK, "server licence OK from the saved licence (good for " + ((expiry - now) / 60).ToString() + " more hours); checking with the licence server");
	}

	protected static void SaveCache(string answer)
	{
		FileHandle f = OpenFile(CACHE_FILE, FileMode.WRITE);
		if (!f)
		{
			Print("[AF_Weapons] Could not write " + CACHE_FILE + "; the licence will not be remembered across restarts.");
			return;
		}
		FPrint(f, answer);
		CloseFile(f);
	}

	protected static void DeleteCache()
	{
		if (FileExist(CACHE_FILE))
			DeleteFile(CACHE_FILE);
	}

	//! Minutes since 1 January 1970, UTC, from the server's clock.
	static int NowMinutes()
	{
		int year, month, day, hour, minute, second;
		GetYearMonthDayUTC(year, month, day);
		GetHourMinuteSecondUTC(hour, minute, second);
		return DaysFromCivil(year, month, day) * 1440 + hour * 60 + minute;
	}

	//! Days since 1970-01-01 for a Gregorian date (H. Hinnant's days_from_civil).
	static int DaysFromCivil(int y, int m, int d)
	{
		if (m <= 2)
			y = y - 1;
		int era = y / 400;              // years here are after 1970, so no negative rounding
		int yoe = y - era * 400;
		int mp;
		if (m > 2)
			mp = m - 3;
		else
			mp = m + 9;
		int doy = (153 * mp + 2) / 5 + d - 1;
		int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
		return era * 146097 + doe - 719468;
	}
}

// ---------------------------------------------------------------------- the weapons

modded class Weapon_Base
{
	protected bool m_AFLocked;            //!< server-set, synced: an AF weapon on an unlicensed server cannot fire

	void Weapon_Base()
	{
		if (AFLicense.IsAFWeapon(this))
			RegisterNetSyncVariableBool("m_AFLocked");
	}

	override void EEInit()
	{
		super.EEInit();
		if (GetGame().IsDedicatedServer() && AFLicense.IsAFWeapon(this))
			AFLicense.Register(this);
	}

	override void EEDelete(EntityAI parent)
	{
		if (GetGame().IsDedicatedServer() && AFLicense.IsAFWeapon(this))
			AFLicense.Unregister(this);
		super.EEDelete(parent);
	}

	void AF_SetLocked(bool locked)
	{
		if (m_AFLocked == locked)
			return;
		m_AFLocked = locked;
		SetSynchDirty();
	}

	bool AF_IsLocked()
	{
		return m_AFLocked;
	}
}

modded class WeaponManager
{
	protected static int s_AFLastLockMessage = -100000;

	override bool CanFire(Weapon_Base wpn)
	{
		if (wpn && wpn.AF_IsLocked())
		{
			// Tell the player holding it, at most every 30 seconds.
			if (!GetGame().IsDedicatedServer() && m_player && m_player == GetGame().GetPlayer())
			{
				int now = GetGame().GetTime();
				if (now - s_AFLastLockMessage > 30000)
				{
					s_AFLastLockMessage = now;
					m_player.MessageImportant("Allied Forces weapons are locked: this server's licence is not confirmed.");
				}
			}
			return false;
		}
		return super.CanFire(wpn);
	}
}
