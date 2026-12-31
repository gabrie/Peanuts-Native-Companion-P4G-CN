#!/usr/bin/env python3
# Generate p4g_gb.h (GB2312 order table) and p4g_cn_dynamic.h (glyph indices
# used by the Simplified Chinese dynamic text) for the P4G companion.
# Usage: gen_cn_glyphs.py <data_ck/init.bin> <data_ck/init_free.bin> <modules_dir>
# The game stores glyph codes, not characters: a byte 0x20..0x5b is glyph
# (c - 0x20); a pair of bytes >= 0x80 is glyph ((a & 0x7f) << 7 | (b & 0x7f)).
# In data_ck.cpk glyphs 0..59 are ASCII 0x20..0x5b and glyph 60 + i is the
# i-th character of GB2312 order (verified on the arcana names: 愚者 = glyphs
# 4093/4282 = GB2312 indices 4033/4222 + 60). Decoding and the font atlas use
# the same table, so a glyph always renders as itself.
import struct
import sys

GB = []
for hi in range(0xA1, 0xFF):
    for lo in range(0xA1, 0xFF):
        try:
            GB.append(bytes([hi, lo]).decode("gb2312"))
        except Exception:
            pass


def glyphs(raw, message=False):
    out, i = [], 0
    while i < len(raw) and raw[i]:
        c = raw[i]
        if message and (c & 0xF0) == 0xF0:
            i += 2 + (((c & 15) - 1) * 2 if (c & 15) else 0)
            continue
        if c < 0x20:
            i += 1
        elif c < 0x80:
            out.append(c - 0x20)
            i += 1
        else:
            if i + 1 >= len(raw):
                break
            out.append(((c & 0x7F) << 7) | (raw[i + 1] & 0x7F))
            i += 2
    return out


def pak_v1(path):
    d = open(path, "rb").read()
    pos, out = 0, {}
    while pos + 256 <= len(d) and d[pos] != 0:
        name = d[pos:pos + 252].split(b"\0")[0].decode()
        size = struct.unpack_from("<I", d, pos + 252)[0]
        out[name] = d[pos + 256:pos + 256 + size]
        pos += 256 + ((size + 63) // 64) * 64
    return out


def subpak(b):
    for fmt in (">I", "<I"):
        count = struct.unpack_from(fmt, b, 0)[0]
        if 0 < count < 1000:
            pos, out, ok = 4, {}, True
            for _ in range(count):
                nm = b[pos:pos + 32].split(b"\0")[0].decode("ascii", "replace")
                sz = struct.unpack_from(fmt, b, pos + 32)[0]
                if pos + 36 + sz > len(b):
                    ok = False
                    break
                out[nm] = b[pos + 36:pos + 36 + sz]
                pos += 36 + sz
            if ok:
                return out
    pos, out = 0, {}
    while pos + 256 <= len(b) and b[pos] != 0:
        nm = b[pos:pos + 252].split(b"\0")[0].decode()
        sz = struct.unpack_from("<I", b, pos + 252)[0]
        out[nm] = b[pos + 256:pos + 256 + sz]
        pos += 256 + ((sz + 63) // 64) * 64
    return out


def parse_msg(b):
    out = []
    if len(b) < 0x20 or b[8:12] != b"MSG1":
        return out
    count = struct.unpack_from("<I", b, 0x18)[0]
    for i in range(count):
        kind = struct.unpack_from("<I", b, 0x20 + 8 * i)[0]
        at = struct.unpack_from("<I", b, 0x24 + 8 * i)[0] + 0x20
        raw = b""
        if kind == 0 and at + 32 <= len(b):
            frm = struct.unpack_from("<I", b, at + 28)[0] + 0x20
            if frm < len(b):
                end = b.find(b"\0", frm)
                raw = b[frm:end if end >= 0 else len(b)]
        out.append(raw)
    return out


def tables(b):
    n = struct.unpack_from("<I", b, 0)[0]
    p, out = 4, {}
    for _ in range(n):
        key = b[p:p + 32].split(b"\0")[0].decode()
        size = struct.unpack_from("<I", b, p + 32)[0]
        out[key] = b[p + 36:p + 36 + size]
        p += 36 + size
    return out


def main():
    init = pak_v1(sys.argv[1])
    free = pak_v1(sys.argv[2])
    outdir = sys.argv[3]
    used = set()

    def add(raw, message=False):
        used.update(g for g in glyphs(raw, message) if g >= 60)

    # battle/MSG.TBL: arcana/skill/enemy/persona name sections (Chinese row
    # widths 21/21/19/19; English 21/23/21/21) plus the message section.
    b = free["battle/MSG.TBL"]
    pos, secs = 0, []
    for _ in range(5):
        sz = struct.unpack_from("<I", b, pos)[0]
        secs.append((pos + 4, sz))
        pos = pos + 4 + sz + 12
    for (base, sz), w in zip(secs[:4], [21, 21, 19, 19]):
        for i in range(sz // w):
            add(b[base + i * w:base + (i + 1) * w])
    base, sz = secs[4]
    for raw in parse_msg(b[base:base + sz]):
        add(raw, True)
    # init/itemtbl.bin: 32-byte header + 2560 item records (0x44) + names
    # (Chinese width 26; English 24).
    it = free["init/itemtbl.bin"]
    off = 32 + 2560 * 0x44
    for i in range(2560):
        add(it[off + i * 26:off + (i + 1) * 26])
    # Descriptions: item/skill/quest help and Social Link lines.
    for v in subpak(init["init/datMsg.pak"]).values():
        for raw in parse_msg(v):
            add(raw, True)
    cmm = subpak(init["event/cmm.bin"])
    for k, v in cmm.items():
        if k.endswith(".bmd"):
            for raw in parse_msg(v):
                add(raw, True)
        elif k in ("cmmName.dat", "cmmMemberName.dat", "cmmPlace.dat",
                   "cmmClubName.dat", "cmmFixString.dat"):
            for i in range((len(v) - 8) // 64):
                add(v[8 + i * 64:8 + (i + 1) * 64])
        elif k in ("cmmPC_PARAM_name.dat", "cmmPC_PARAM_Help.dat"):
            # Chinese row width 13 (English 14).
            for i in range((len(v) - 8) // 13):
                add(v[8 + i * 13:8 + (i + 1) * 13])
    # Camp tables (quest/calendar names and the rest of the menu text).
    for name in ("init/cmpTable.bin", "init/fclTable.bin"):
        for k, v in tables(free[name]).items():
            if k.endswith(".bmd"):
                for raw in parse_msg(v):
                    add(raw, True)
            elif len(v) >= 16:
                by, cnt = struct.unpack_from("<II", v, 0)
                if cnt and by % cnt == 0 and 16 + by <= len(v) + 16:
                    w = by // cnt
                    for i in range(cnt):
                        add(v[16 + i * w:16 + (i + 1) * w])

    with open(outdir + "/p4g_gb.h", "w") as f:
        f.write("// SPDX-License-Identifier: GPL-3.0-or-later\n#pragma once\n")
        f.write("// Generated by source/tools/persona4-golden/gen_cn_glyphs.py:\n")
        f.write("// GB2312 order; data_ck glyph 60 + i is Gb2312[i].\n")
        f.write("#include <cstdint>\nnamespace p4g_cn {\n")
        f.write("inline constexpr uint32_t Gb2312[]{\n")
        for i in range(0, len(GB), 16):
            f.write(",".join("0x%04x" % ord(c) for c in GB[i:i + 16]) + ",\n")
        f.write("};\n} // namespace p4g_cn\n")
    with open(outdir + "/p4g_cn_dynamic.h", "w") as f:
        f.write("// SPDX-License-Identifier: GPL-3.0-or-later\n#pragma once\n")
        f.write("// Generated by source/tools/persona4-golden/gen_cn_glyphs.py:\n")
        f.write("// data_ck glyph indices used by the Simplified Chinese dynamic\n")
        f.write("// text (names, descriptions, quest/calendar/link text).\n")
        f.write("#include <cstdint>\nnamespace p4g_cn {\n")
        f.write("inline constexpr uint16_t DynamicGlyphs[]{\n")
        vals = sorted(used)
        for i in range(0, len(vals), 16):
            f.write(",".join(str(v) for v in vals[i:i + 16]) + ",\n")
        f.write("};\n} // namespace p4g_cn\n")
    print("GB", len(GB), "dynamic glyphs", len(used))


if __name__ == "__main__":
    main()
