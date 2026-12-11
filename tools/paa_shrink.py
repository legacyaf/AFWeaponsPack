"""Shrink .paa textures to the pack's size budget by dropping their largest mip levels.

    python tools/paa_shrink.py source/AF_Weapons            (shrink in place)
    python tools/paa_shrink.py source/AF_Weapons --dry-run  (only report)

A .paa already holds its texture at every size (the mip chain: 4096, 2048, 1024 ...). Dropping the
top levels gives exactly the picture the game shows at that size, with no second compression pass,
so ImageToPAA's output can be shrunk without DayZ Tools. Run it after converting new PNGs.

Budget (docs/PIPELINE.md, "Texture budget"):
    afpk_count*.paa (the PeaceKeeper's round-counter sheets, 23 of them,
    swapped while firing; the digits still span ~280 px at 1024)       1024
    afcase_*.paa (the weapon cases: worn on the chest, seen in third
    person; seven full sets, many on screen at once)                   1024
    *_as.paa (ambient shadow, soft)                                    1024
    everything else                                                    2048
"""
import argparse
import os
import struct
import sys

BUDGET_AS = 1024
BUDGET = 2048


BUDGET_COUNTER = 1024
BUDGET_CASE = 1024


def budget_for(name):
    name = name.lower()
    if name.startswith("afpk_count"):
        return BUDGET_COUNTER
    if name.startswith("afcase_"):
        return BUDGET_CASE
    return BUDGET_AS if name.endswith("_as.paa") else BUDGET


def parse(d):
    """Header bytes before OFFS, the mip list [(w, h, raw_bytes)], the tail after the last mip."""
    i = 2
    tags = []
    while d[i:i + 4] == b"GGAT":
        name = d[i + 4:i + 8]
        ln = struct.unpack("<I", d[i + 8:i + 12])[0]
        tags.append((name, d[i + 12:i + 12 + ln]))
        i += 12 + ln
    npal = struct.unpack("<H", d[i:i + 2])[0]
    pal = d[i:i + 2 + npal * 3]
    i += 2 + npal * 3
    mips = []
    while True:
        w, h = struct.unpack("<HH", d[i:i + 4])
        if w == 0 and h == 0:
            break
        size = int.from_bytes(d[i + 4:i + 7], "little")
        mips.append(((w & 0x7FFF), h, d[i:i + 7 + size]))
        i += 7 + size
    return d[:2], tags, pal, mips, d[i:]


def build(typ, tags, pal, mips, tail):
    head = bytearray(typ)
    offs_at = None
    for name, val in tags:
        head += b"GGAT" + name + struct.pack("<I", len(val))
        if name == b"SFFO":
            offs_at = len(head)
        head += val
    head += pal
    pos = len(head)
    offsets = []
    body = bytearray()
    for _, _, raw in mips:
        offsets.append(pos)
        body += raw
        pos += len(raw)
    if offs_at is not None:
        n = len(dict(tags)[b"SFFO"]) // 4
        offsets = (offsets + [0] * n)[:n]
        head[offs_at:offs_at + 4 * n] = struct.pack("<%dI" % n, *offsets)
    return bytes(head + body + tail)


def shrink(path, limit, dry):
    d = open(path, "rb").read()
    typ, tags, pal, mips, tail = parse(d)
    drop = 0
    while drop < len(mips) - 1 and max(mips[drop][0], mips[drop][1]) > limit:
        drop += 1
    if not drop:
        return 0
    out = build(typ, tags, pal, mips[drop:], tail)
    check = parse(out)
    assert check[3][0][0] == mips[drop][0] and len(check[3]) == len(mips) - drop
    w, h = mips[0][0], mips[0][1]
    nw, nh = mips[drop][0], mips[drop][1]
    print("%-60s %dx%d -> %dx%d  %6d KB -> %6d KB" % (path, w, h, nw, nh, len(d) // 1024, len(out) // 1024))
    if not dry:
        with open(path, "wb") as f:
            f.write(out)
    return len(d) - len(out)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("paths", nargs="+")
    ap.add_argument("--dry-run", action="store_true")
    a = ap.parse_args()
    saved = 0
    for root in a.paths:
        files = [root] if root.lower().endswith(".paa") else [
            os.path.join(dp, f) for dp, _, fs in os.walk(root) for f in fs if f.lower().endswith(".paa")]
        for p in sorted(files):
            saved += shrink(p, budget_for(os.path.basename(p)), a.dry_run)
    print("saved %.0f MB on disk" % (saved / 2 ** 20))


if __name__ == "__main__":
    sys.exit(main())
