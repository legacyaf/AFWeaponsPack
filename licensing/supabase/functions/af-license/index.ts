// Allied Forces Weapons Pack - server licence check (Supabase Edge Function).
// This is the code deployed as "af-license" in the AlliedForces Supabase project:
//   https://kbifstvpqputwqtalyxz.supabase.co/functions/v1/af-license?port=2302&v=2
//
// A DayZ server running the mod calls it with its game port. The function looks at the
// IP the call came from plus that port and answers in plain text:
//   AF_OK;af_weapons_pack;<port>;<expiry>;<signature>
//               this ip:port is in af_server_whitelist for this product and enabled. <expiry> is
//               minutes since 1970 (UTC), 7 days ahead; <signature> is hex RSA PKCS#1 v1.5 SHA-256
//               over "AF_OK;af_weapons_pack;<port>;<expiry>" with AF_LICENSE_SIGNING_KEY. The mod
//               keeps this answer for up to 7 days so a licensed server keeps working while this
//               function cannot be reached. (Without the key the answer is a plain "AF_OK".)
//   AF_DENIED   it is not on the whitelist
//   AF_ERROR    something failed here (database, key, anything else). Mod 0.17.0 and later asks
//               again later; older versions treat it like AF_DENIED, as they treated every fault.
// Older mod versions only look for "AF_OK" in the answer, so the signed answer works for them too.
//
// "Verify JWT" must be OFF for this function (Edge Functions > af-license > Settings):
// a DayZ server cannot send an API key header.
// Secret AF_LICENSE_SIGNING_KEY: the PKCS#8 PEM private key whose public half is built into the mod
// (source/AF_Weapons/scripts/4_World/AF_Weapons/AFLicenseCrypto.c).
// Tables: ../../migrations/af_server_whitelist.sql, ../../migrations/af_mod_shop.sql
import { createClient } from "npm:@supabase/supabase-js@2";

const PRODUCT = "af_weapons_pack";
const CACHE_MINUTES = 7 * 24 * 60;

const text = (body: string, status = 200) =>
  new Response(body, {
    status,
    headers: { "content-type": "text/plain; charset=utf-8", "cache-control": "no-store" },
  });

let signingKey: Promise<CryptoKey | null> | undefined;

// Loaded once per instance; every request waits for the same load. A failed load is tried again next time.
function getSigningKey(): Promise<CryptoKey | null> {
  if (!signingKey) {
    signingKey = loadSigningKey().then((key) => {
      if (!key) signingKey = undefined;
      return key;
    });
  }
  return signingKey;
}

async function loadSigningKey(): Promise<CryptoKey | null> {
  const pem = Deno.env.get("AF_LICENSE_SIGNING_KEY") ?? "";
  if (!pem.includes("BEGIN PRIVATE KEY")) {
    console.error("AF_LICENSE_SIGNING_KEY missing or not PKCS#8 PEM; answering unsigned AF_OK");
    return null;
  }
  try {
    const b64 = pem.replace(/-----[^-]+-----/g, "").replace(/\s+/g, "");
    const der = Uint8Array.from(atob(b64), (c) => c.charCodeAt(0));
    return await crypto.subtle.importKey(
      "pkcs8",
      der,
      { name: "RSASSA-PKCS1-v1_5", hash: "SHA-256" },
      false,
      ["sign"],
    );
  } catch (e) {
    console.error("AF_LICENSE_SIGNING_KEY could not be loaded; answering unsigned AF_OK", e);
    return null;
  }
}

// A licensed server always gets AF_OK: if signing fails for any reason the answer is plain "AF_OK"
// (old and new mods both accept it; the new mod just cannot keep it for restarts).
async function okAnswer(port: number): Promise<string> {
  try {
    const key = await getSigningKey();
    if (!key) return "AF_OK";
    const expiry = Math.floor(Date.now() / 60000) + CACHE_MINUTES;
    const message = `AF_OK;${PRODUCT};${port};${expiry}`;
    const sig = new Uint8Array(
      await crypto.subtle.sign("RSASSA-PKCS1-v1_5", key, new TextEncoder().encode(message)),
    );
    const hex = Array.from(sig, (b) => b.toString(16).padStart(2, "0")).join("");
    return `${message};${hex}`;
  } catch (e) {
    console.error("signing failed; answering unsigned AF_OK", e);
    return "AF_OK";
  }
}

Deno.serve(async (req) => {
  try {
    const url = new URL(req.url);
    const portText = url.searchParams.get("port") ?? "";
    const port = Number.parseInt(portText, 10);
    // Supabase puts the real caller first in x-forwarded-for.
    const ip = (req.headers.get("x-forwarded-for") ?? "").split(",")[0].trim();
    if (!/^[0-9]{1,5}$/.test(portText) || port < 1 || port > 65535) {
      return text("AF_DENIED");
    }
    if (!ip) {
      console.error("no caller IP in x-forwarded-for");
      return text("AF_ERROR", 503);
    }
    const supabase = createClient(
      Deno.env.get("SUPABASE_URL")!,
      Deno.env.get("SUPABASE_SERVICE_ROLE_KEY")!,
    );
    const { data, error } = await supabase
      .from("af_server_whitelist")
      .select("id")
      .eq("ip", ip)
      .eq("port", port)
      .eq("product", PRODUCT)
      .eq("enabled", true)
      .limit(1);
    if (error) {
      console.error("whitelist lookup failed", error.message);
      return text("AF_ERROR", 503);
    }
    const allowed = (data?.length ?? 0) > 0;
    // Keep a trail of who asked, so unlicensed servers show up in the database.
    try {
      const log = await supabase.from("af_license_checks").insert({ ip, port, allowed });
      if (log.error) console.error("check log failed", log.error.message);
    } catch (e) {
      console.error("check log failed", e);
    }
    return text(allowed ? await okAnswer(port) : "AF_DENIED");
  } catch (e) {
    console.error("af-license error", e);
    return text("AF_ERROR", 503);
  }
});
