// Allied Forces Weapons Pack - checks the licence server's signature on a cached "licensed" answer.
//
// The licence server (licensing/supabase/functions/af-license) signs every "licensed" answer with
// the Allied Forces licence key (RSA 2048, PKCS#1 v1.5, SHA-256). The server keeps that answer in
// its profile folder for 7 days (AFLicense.c), so a licensed server keeps its weapons when the
// licence server cannot be reached. Only the public half of the key is here: editing the cached
// file breaks the signature, and a valid signature cannot be made without the private key.
//
// DayZ script has no cryptography, so SHA-256 and the RSA check are written out here. Numbers are
// held as 15-bit pieces ("limbs", lowest first) so that no product overflows a 32-bit int. The
// arithmetic is mirrored line for line, with overflow checks, by tools/license_ref.py, which tests
// it against real signatures. Change both together.
//
// Generated constants (tools/license_ref.py --emit) belong to the key pair whose private half is
// the af-license function's AF_LICENSE_SIGNING_KEY secret. A new key pair means new constants here.

class AFLicenseCrypto
{
	static const int BITS = 15;
	static const int MASK = 32767;
	static const int L = 137;                  // limbs in the modulus
	static const int KBYTES = 256;             // bytes in a signature
	static const int N0INV = 31567;            // -n^-1 mod 2^15

	//! The public modulus n, 15-bit limbs, lowest first.
	static ref array<int> N = {
		17489, 14502, 23181, 18254, 8418, 1407, 24666, 3942, 995, 22936, 14714, 5717, 7811, 8354, 841, 8396,
		7633, 22737, 27378, 16832, 21228, 14821, 27551, 2537, 18139, 6459, 32422, 32311, 6110, 4751, 11738, 4843,
		4171, 31814, 4149, 16094, 25662, 26018, 31869, 3061, 25551, 32025, 32631, 20261, 24805, 15839, 2030, 26322,
		28049, 26626, 29792, 8582, 29264, 29672, 11300, 22041, 9011, 29498, 25467, 5405, 19759, 19059, 31458, 13160,
		26301, 7429, 30946, 27906, 19206, 30084, 16169, 7878, 16917, 32279, 5046, 20898, 14459, 26877, 13040, 9587,
		17344, 172, 21765, 2205, 11282, 17826, 2108, 4266, 19428, 14033, 9790, 2647, 29085, 2148, 29807, 27138,
		23213, 24480, 21872, 23999, 31199, 16016, 25027, 13369, 30644, 15207, 30381, 4718, 4641, 4556, 16245, 1892,
		5504, 23280, 2156, 6112, 23087, 15549, 30298, 17711, 18023, 19059, 4651, 10768, 21030, 22834, 29389, 6539,
		25132, 7236, 24862, 11038, 31615, 31103, 12797, 4274, 204
	};

	//! R^2 mod n, R = 2^(15 L), for entering Montgomery form.
	static ref array<int> R2 = {
		4895, 14386, 17474, 24294, 27021, 9639, 3632, 1174, 26520, 14358, 14539, 1743, 31436, 5342, 8738, 9610,
		19481, 32274, 18310, 13370, 20670, 14254, 2411, 29212, 2744, 3658, 23708, 20908, 23900, 28896, 6717, 10035,
		19321, 26548, 5230, 26623, 15675, 9873, 2916, 14286, 16807, 25705, 16128, 6443, 29222, 28077, 25226, 5176,
		26162, 13071, 27220, 27352, 12799, 20000, 12807, 17438, 18680, 22905, 30843, 2781, 6397, 15799, 28283, 26916,
		2752, 19798, 31498, 4435, 27348, 24691, 555, 10242, 8249, 27686, 12803, 27541, 24351, 25949, 5088, 9608,
		12857, 23046, 2366, 19211, 11627, 16762, 20316, 22899, 7948, 2182, 11717, 22540, 17242, 20623, 18675, 8419,
		26869, 3488, 27308, 15692, 3544, 10406, 28917, 6866, 18252, 22581, 31944, 30334, 13141, 14163, 31972, 28173,
		11272, 17807, 9254, 12935, 3364, 3567, 20252, 7172, 8318, 3085, 27194, 2824, 16836, 376, 24151, 13,
		16238, 5105, 3770, 15844, 9227, 2800, 30741, 23228, 150
	};

	//! DER prefix of a SHA-256 DigestInfo (PKCS#1 v1.5).
	static ref array<int> DIGEST_INFO = {48, 49, 48, 13, 6, 9, 96, 134, 72, 1, 101, 3, 4, 2, 1, 5, 0, 4, 32};

	static ref array<int> SHA_K = {
		1116352408, 1899447441, -1245643825, -373957723, 961987163, 1508970993, -1841331548, -1424204075,
		-670586216, 310598401, 607225278, 1426881987, 1925078388, -2132889090, -1680079193, -1046744716,
		-459576895, -272742522, 264347078, 604807628, 770255983, 1249150122, 1555081692, 1996064986,
		-1740746414, -1473132947, -1341970488, -1084653625, -958395405, -710438585, 113926993, 338241895,
		666307205, 773529912, 1294757372, 1396182291, 1695183700, 1986661051, -2117940946, -1838011259,
		-1564481375, -1474664885, -1035236496, -949202525, -778901479, -694614492, -200395387, 275423344,
		430227734, 506948616, 659060556, 883997877, 958139571, 1322822218, 1537002063, 1747873779,
		1955562222, 2024104815, -2067236844, -1933114872, -1866530822, -1538233109, -1090935817, -965641998
	};

	static ref array<int> SHA_H = {
		1779033703, -1150833019, 1013904242, -1521486534, 1359893119, -1694144372, 528734635, 1541459225
	};

	//! Is sigHex (hex text, 512 digits) a valid signature by the licence key on message (plain ASCII)?
	static bool Verify(string message, string sigHex)
	{
		if (sigHex.Length() != KBYTES * 2)
			return false;
		array<int> sig = HexToBytes(sigHex);
		if (!sig)
			return false;
		array<int> s = BytesToLimbs(sig);
		if (!LessThan(s, N))
			return false;

		// s^65537 mod n: into Montgomery form, 16 squarings, then one product with s, which also leaves it.
		array<int> x = MontMul(s, R2);
		for (int i = 0; i < 16; i++)
			x = MontMul(x, x);
		x = MontMul(x, s);

		// What it must equal: 00 01 FF .. FF 00 DigestInfo SHA-256(message)
		array<int> hash = Sha256(message);
		array<int> em = new array<int>;
		em.Insert(0);
		em.Insert(1);
		int pad = KBYTES - 3 - DIGEST_INFO.Count() - 32;
		for (i = 0; i < pad; i++)
			em.Insert(255);
		em.Insert(0);
		foreach (int d : DIGEST_INFO)
			em.Insert(d);
		foreach (int hb : hash)
			em.Insert(hb);
		array<int> e = BytesToLimbs(em);

		for (i = 0; i < L; i++)
		{
			if (x[i] != e[i])
				return false;
		}
		return true;
	}

	// ------------------------------------------------------------------ numbers

	//! Hex text to bytes; null if any character is not a hex digit.
	static array<int> HexToBytes(string hex)
	{
		int len = hex.Length();
		if (len % 2 != 0)
			return null;
		array<int> bytes = new array<int>;
		for (int i = 0; i < len; i += 2)
		{
			int hi = HexDigit(hex.Get(i));
			int lo = HexDigit(hex.Get(i + 1));
			if (hi < 0 || lo < 0)
				return null;
			bytes.Insert(hi * 16 + lo);
		}
		return bytes;
	}

	static int HexDigit(string c)
	{
		int a = c.ToAscii();
		if (a >= 48 && a <= 57)
			return a - 48;          // 0-9
		if (a >= 97 && a <= 102)
			return a - 87;          // a-f
		if (a >= 65 && a <= 70)
			return a - 55;          // A-F
		return -1;
	}

	//! Big-endian bytes to L limbs, lowest first.
	static array<int> BytesToLimbs(array<int> bytes)
	{
		array<int> limbs = new array<int>;
		for (int z = 0; z < L; z++)
			limbs.Insert(0);
		int acc = 0;
		int nbits = 0;
		int k = 0;
		for (int i = bytes.Count() - 1; i >= 0; i--)
		{
			acc = acc | (bytes[i] << nbits);
			nbits += 8;
			while (nbits >= BITS && k < L)
			{
				limbs[k] = acc & MASK;
				k++;
				acc = acc >> BITS;
				nbits -= BITS;
			}
		}
		if (k < L)
			limbs[k] = acc & MASK;
		return limbs;
	}

	static bool LessThan(array<int> a, array<int> b)
	{
		for (int j = L - 1; j >= 0; j--)
		{
			if (a[j] != b[j])
				return a[j] < b[j];
		}
		return false;
	}

	//! Montgomery product a * b / R mod n (CIOS). a and b below n; the result is below n.
	static array<int> MontMul(array<int> a, array<int> b)
	{
		array<int> t = new array<int>;
		for (int z = 0; z < L + 2; z++)
			t.Insert(0);
		int s;
		int c;
		int m;
		int j;
		for (int i = 0; i < L; i++)
		{
			c = 0;
			int bi = b[i];
			for (j = 0; j < L; j++)
			{
				s = t[j] + a[j] * bi + c;
				t[j] = s & MASK;
				c = s >> BITS;
			}
			s = t[L] + c;
			t[L] = s & MASK;
			t[L + 1] = s >> BITS;

			m = (t[0] * N0INV) & MASK;
			s = t[0] + m * N[0];
			c = s >> BITS;
			for (j = 1; j < L; j++)
			{
				s = t[j] + m * N[j] + c;
				t[j - 1] = s & MASK;
				c = s >> BITS;
			}
			s = t[L] + c;
			t[L - 1] = s & MASK;
			c = s >> BITS;
			t[L] = t[L + 1] + c;
			t[L + 1] = 0;
		}

		// The result is below 2n: take n off once if it is not below n.
		bool ge = t[L] != 0;
		if (!ge)
		{
			ge = true;
			for (j = L - 1; j >= 0; j--)
			{
				if (t[j] != N[j])
				{
					ge = t[j] > N[j];
					break;
				}
			}
		}
		if (ge)
		{
			int borrow = 0;
			for (j = 0; j < L; j++)
			{
				s = t[j] - N[j] - borrow;
				if (s < 0)
				{
					s += 32768;
					borrow = 1;
				}
				else
				{
					borrow = 0;
				}
				t[j] = s;
			}
		}
		t.Resize(L);
		return t;
	}

	// ------------------------------------------------------------------ SHA-256

	//! Shift right without the sign: (x >> n) with the top n bits cleared.
	static int Lsr(int x, int n)
	{
		return (x >> n) & ((1 << (32 - n)) - 1);
	}

	static int Rotr(int x, int n)
	{
		return Lsr(x, n) | (x << (32 - n));
	}

	//! SHA-256 of a plain ASCII text (under 2^29 characters), as 32 bytes.
	static array<int> Sha256(string text)
	{
		array<int> data = new array<int>;
		int len = text.Length();
		for (int i = 0; i < len; i++)
			data.Insert(text.Get(i).ToAscii() & 255);
		int bitlen = len * 8;
		data.Insert(128);
		while (data.Count() % 64 != 56)
			data.Insert(0);
		for (i = 0; i < 4; i++)
			data.Insert(0);
		data.Insert(Lsr(bitlen, 24) & 255);
		data.Insert((bitlen >> 16) & 255);
		data.Insert((bitlen >> 8) & 255);
		data.Insert(bitlen & 255);

		array<int> h = new array<int>;
		foreach (int h0 : SHA_H)
			h.Insert(h0);
		array<int> w = new array<int>;
		for (i = 0; i < 64; i++)
			w.Insert(0);

		int t;
		for (int blk = 0; blk < data.Count(); blk += 64)
		{
			for (t = 0; t < 16; t++)
			{
				int p = blk + t * 4;
				w[t] = (data[p] << 24) | (data[p + 1] << 16) | (data[p + 2] << 8) | data[p + 3];
			}
			for (t = 16; t < 64; t++)
			{
				int x15 = w[t - 15];
				int x2 = w[t - 2];
				int s0 = Rotr(x15, 7) ^ Rotr(x15, 18) ^ Lsr(x15, 3);
				int s1 = Rotr(x2, 17) ^ Rotr(x2, 19) ^ Lsr(x2, 10);
				w[t] = w[t - 16] + s0 + w[t - 7] + s1;
			}
			int a = h[0];
			int b = h[1];
			int c = h[2];
			int d = h[3];
			int e = h[4];
			int f = h[5];
			int g = h[6];
			int hh = h[7];
			for (t = 0; t < 64; t++)
			{
				int bigS1 = Rotr(e, 6) ^ Rotr(e, 11) ^ Rotr(e, 25);
				int ch = (e & f) ^ ((e ^ -1) & g);
				int t1 = hh + bigS1 + ch + SHA_K[t] + w[t];
				int bigS0 = Rotr(a, 2) ^ Rotr(a, 13) ^ Rotr(a, 22);
				int maj = (a & b) ^ (a & c) ^ (b & c);
				int t2 = bigS0 + maj;
				hh = g;
				g = f;
				f = e;
				e = d + t1;
				d = c;
				c = b;
				b = a;
				a = t1 + t2;
			}
			h[0] = h[0] + a;
			h[1] = h[1] + b;
			h[2] = h[2] + c;
			h[3] = h[3] + d;
			h[4] = h[4] + e;
			h[5] = h[5] + f;
			h[6] = h[6] + g;
			h[7] = h[7] + hh;
		}

		array<int> digest = new array<int>;
		foreach (int word : h)
		{
			digest.Insert(Lsr(word, 24) & 255);
			digest.Insert(Lsr(word, 16) & 255);
			digest.Insert(Lsr(word, 8) & 255);
			digest.Insert(word & 255);
		}
		return digest;
	}
}
