"""Reference model of the Enforce Script licence-signature check (AFLicenseCrypto.c).

Every operation mirrors the script line for line, using 32-bit signed int semantics, and asserts
that no intermediate value leaves the range the script relies on. It is checked against Python's
own big integers, hashlib and the cryptography library.

    python3 -I tools/license_ref.py <key.pem>          # runs the tests (key.pem: the private signing key)
    python3 -I tools/license_ref.py <key.pem> --emit   # prints the constants for the script
    python3 -I tools/license_ref.py <key.pem|pub.pem> --check-script source/AF_Weapons/scripts/4_World/AF_Weapons/AFLicenseCrypto.c
                                                       # checks the script's constants belong to this key

The private key is never in this repository; it is the af-license function's AF_LICENSE_SIGNING_KEY secret.
--check-script also accepts the public key.
"""
import hashlib, os, random, sys
from cryptography.hazmat.primitives import hashes, serialization
from cryptography.hazmat.primitives.asymmetric import padding

INT_MIN, INT_MAX = -2**31, 2**31 - 1
BITS, MASK = 15, 0x7FFF


def i32(x):
    """Wrap to signed 32 bit, as Enforce int arithmetic does."""
    x &= 0xFFFFFFFF
    return x - 2**32 if x & 0x80000000 else x


def chk(x):
    assert INT_MIN <= x <= INT_MAX, x
    return x


def shr(x, n):
    """Enforce '>>' on int: arithmetic shift (sign-extending)."""
    return x >> n


# ---------------------------------------------------------------- SHA-256 (script: AFSha256)
K = [0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
     0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
     0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
     0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
     0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
     0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
     0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
     0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2]
H0 = [0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19]
K_S = [i32(k) for k in K]
H0_S = [i32(h) for h in H0]


def rotr(x, n):
    # script: ((x >> n) & ((1 << (32 - n)) - 1)) | (x << (32 - n))
    return i32((shr(x, n) & ((1 << (32 - n)) - 1)) | i32(x << (32 - n)))


def lsr(x, n):
    # script: (x >> n) & ((1 << (32 - n)) - 1)
    return shr(x, n) & ((1 << (32 - n)) - 1)


def sha256_bytes(msg_bytes):
    data = list(msg_bytes)
    bitlen = len(data) * 8
    data.append(0x80)
    while len(data) % 64 != 56:
        data.append(0)
    # length: messages are short, so the top 4 bytes are 0
    for _ in range(4):
        data.append(0)
    data += [(bitlen >> 24) & 255, (bitlen >> 16) & 255, (bitlen >> 8) & 255, bitlen & 255]
    h = list(H0_S)
    w = [0] * 64
    for blk in range(0, len(data), 64):
        for t in range(16):
            b = blk + t * 4
            w[t] = i32((data[b] << 24) | (data[b + 1] << 16) | (data[b + 2] << 8) | data[b + 3])
        for t in range(16, 64):
            s0 = rotr(w[t - 15], 7) ^ rotr(w[t - 15], 18) ^ lsr(w[t - 15], 3)
            s1 = rotr(w[t - 2], 17) ^ rotr(w[t - 2], 19) ^ lsr(w[t - 2], 10)
            w[t] = i32(w[t - 16] + s0 + w[t - 7] + s1)
        a, b_, c, d, e, f, g, hh = h
        for t in range(64):
            S1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25)
            ch = (e & f) ^ (~e & g)
            t1 = i32(hh + S1 + ch + K_S[t] + w[t])
            S0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22)
            maj = (a & b_) ^ (a & c) ^ (b_ & c)
            t2 = i32(S0 + maj)
            hh, g, f, e, d, c, b_, a = g, f, e, i32(d + t1), c, b_, a, i32(t1 + t2)
        h = [i32(x + y) for x, y in zip(h, [a, b_, c, d, e, f, g, hh])]
    out = []
    for x in h:
        out += [lsr(x, 24) & 255, lsr(x, 16) & 255, lsr(x, 8) & 255, x & 255]
    return out


# ---------------------------------------------------------------- big numbers (script: AFBigNum)
def bytes_to_limbs(bs, L):
    """Big-endian bytes -> L little-endian 15-bit limbs (script: AFLicenseCrypto.BytesToLimbs)."""
    limbs = [0] * L
    acc = 0
    nbits = 0
    k = 0
    for i in range(len(bs) - 1, -1, -1):
        acc = chk(acc | (bs[i] << nbits))
        nbits += 8
        while nbits >= BITS and k < L:
            limbs[k] = acc & MASK
            k += 1
            acc = shr(acc, BITS)
            nbits -= BITS
    if k < L:
        limbs[k] = acc & MASK
    return limbs


def limbs_to_int(l):
    return sum(v << (BITS * i) for i, v in enumerate(l))


def int_to_limbs(x, L):
    return [(x >> (BITS * i)) & MASK for i in range(L)]


def mont_mul(a, b, n, n0inv, L):
    """CIOS Montgomery product a*b*R^-1 mod n, R = 2^(15L) (script: AFLicenseCrypto.MontMul)."""
    t = [0] * (L + 2)
    for i in range(L):
        C = 0
        bi = b[i]
        for j in range(L):
            s = chk(t[j] + chk(a[j] * bi) + C)
            t[j] = s & MASK
            C = shr(s, BITS)
        s = chk(t[L] + C)
        t[L] = s & MASK
        t[L + 1] = shr(s, BITS)
        m = chk(t[0] * n0inv) & MASK
        s = chk(t[0] + chk(m * n[0]))
        C = shr(s, BITS)
        for j in range(1, L):
            s = chk(t[j] + chk(m * n[j]) + C)
            t[j - 1] = s & MASK
            C = shr(s, BITS)
        s = chk(t[L] + C)
        t[L - 1] = s & MASK
        C = shr(s, BITS)
        t[L] = chk(t[L + 1] + C)
        t[L + 1] = 0
    # t < 2n: subtract n once if t >= n
    ge = t[L] != 0
    if not ge:
        ge = True
        for j in range(L - 1, -1, -1):
            if t[j] != n[j]:
                ge = t[j] > n[j]
                break
    if ge:
        borrow = 0
        for j in range(L):
            s = chk(t[j] - n[j] - borrow)
            if s < 0:
                s += 1 << BITS
                borrow = 1
            else:
                borrow = 0
            t[j] = s
    return t[:L]


def less_than(a, b, L):
    for j in range(L - 1, -1, -1):
        if a[j] != b[j]:
            return a[j] < b[j]
    return False


DIGEST_INFO = bytes.fromhex("3031300d060960864801650304020105000420")


def verify(message, sig_hex, n, n0inv, r2, L, kbytes):
    """Script: AFLicenseCrypto.Verify(message, sigHex)."""
    if len(sig_hex) != kbytes * 2:
        return False
    try:
        sig = bytes.fromhex(sig_hex)
    except ValueError:
        return False
    s = bytes_to_limbs(list(sig), L)
    if not less_than(s, n, L):
        return False
    x = mont_mul(s, r2, n, n0inv, L)          # s*R
    for _ in range(16):
        x = mont_mul(x, x, n, n0inv, L)       # s^(2^16)*R
    x = mont_mul(x, s, n, n0inv, L)           # s^65537
    h = sha256_bytes(message.encode("ascii"))
    em = [0, 1] + [0xFF] * (kbytes - 3 - len(DIGEST_INFO) - 32) + [0] + list(DIGEST_INFO) + h
    assert len(em) == kbytes
    e = bytes_to_limbs(em, L)
    return x == e


def setup(pem_path):
    raw = open(pem_path, "rb").read()
    if b"PRIVATE KEY" in raw:
        key = serialization.load_pem_private_key(raw, None)
        pub = key.public_key().public_numbers()
    else:
        key = None
        pub = serialization.load_pem_public_key(raw).public_numbers()
    assert pub.e == 65537
    nint = pub.n
    kbytes = (nint.bit_length() + 7) // 8
    L = (nint.bit_length() + BITS - 1) // BITS
    n = int_to_limbs(nint, L)
    n0inv = (-pow(n[0], -1, 1 << BITS)) % (1 << BITS)
    R = 1 << (BITS * L)
    r2 = int_to_limbs((R * R) % nint, L)
    return key, nint, n, n0inv, r2, L, kbytes


def check_script(path, n, n0inv, r2, L, kbytes):
    import re
    src = open(path).read()
    def arr(name):
        m = re.search(r"static ref array<int> " + name + r" = \{(.*?)\};", src, re.S)
        return [int(v) for v in re.findall(r"-?\d+", m.group(1))]
    def const(name):
        return int(re.search(r"static const int " + name + r" = (-?\d+);", src).group(1))
    assert const("L") == L and const("KBYTES") == kbytes and const("N0INV") == n0inv, "sizes differ"
    assert arr("N") == n, "modulus differs: the script was built for another key"
    assert arr("R2") == r2, "R2 differs"
    assert arr("SHA_K") == K_S and arr("SHA_H") == H0_S, "SHA-256 constants differ"
    assert bytes(arr("DIGEST_INFO")) == DIGEST_INFO, "DigestInfo differs"
    print("script constants match this key")


def main():
    key, nint, n, n0inv, r2, L, kbytes = setup(sys.argv[1])
    if "--check-script" in sys.argv:
        check_script(sys.argv[sys.argv.index("--check-script") + 1], n, n0inv, r2, L, kbytes)
        return
    assert key is not None, "the tests need the private key"
    if "--emit" in sys.argv:
        print("L", L, "KBYTES", kbytes, "N0INV", n0inv)
        print("N", ",".join(map(str, n)))
        print("R2", ",".join(map(str, r2)))
        return
    # SHA-256
    rnd = random.Random(1)
    for ln in list(range(0, 130)) + [200, 300]:
        m = bytes(rnd.randrange(32, 127) for _ in range(ln))
        assert bytes(sha256_bytes(m)) == hashlib.sha256(m).digest(), ln
    # Montgomery against Python ints
    R = 1 << (BITS * L)
    Rinv = pow(R, -1, nint)
    for _ in range(200):
        a = rnd.randrange(nint); b = rnd.randrange(nint)
        got = limbs_to_int(mont_mul(int_to_limbs(a, L), int_to_limbs(b, L), n, n0inv, L))
        assert got == (a * b * Rinv) % nint
    for a, b in [(nint - 1, nint - 1), (0, nint - 1), (1, 1)]:
        got = limbs_to_int(mont_mul(int_to_limbs(a, L), int_to_limbs(b, L), n, n0inv, L))
        assert got == (a * b * Rinv) % nint
    # Signatures
    def sign(msg):
        return key.sign(msg.encode(), padding.PKCS1v15(), hashes.SHA256()).hex()
    ok = 0
    for port in [2302, 2402, 1, 65535]:
        for exp in [1765000000, 1999999999]:
            msg = f"AF_OK;af_weapons_pack;{port};{exp}"
            sig = sign(msg)
            assert verify(msg, sig, n, n0inv, r2, L, kbytes); ok += 1
            assert verify(msg, sig.upper(), n, n0inv, r2, L, kbytes)
            assert not verify(msg.replace(str(exp), str(exp + 1)), sig, n, n0inv, r2, L, kbytes)
            assert not verify(f"AF_OK;af_weapons_pack;{port + 1};{exp}", sig, n, n0inv, r2, L, kbytes)
            bad = list(sig); bad[100] = "0" if bad[100] != "0" else "1"
            assert not verify(msg, "".join(bad), n, n0inv, r2, L, kbytes)
            assert not verify(msg, sig[:-2], n, n0inv, r2, L, kbytes)
            assert not verify(msg, "zz" + sig[2:], n, n0inv, r2, L, kbytes)
            assert not verify(msg, format(nint, "x").zfill(kbytes * 2), n, n0inv, r2, L, kbytes)
    print(f"all checks passed: sha256 132 lengths, 203 montgomery products, {ok} signatures and their forgeries; L={L}")


if __name__ == "__main__":
    main()
