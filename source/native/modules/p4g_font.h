// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// The game's own lettering: data_e.cpk -> init.bin (Atlus PAK) -> system/font/font0.fnt, 64x64 4bpp
// glyphs decoded by p5r_font.h. Unlike p5r_font::BuildAtlas this one packs only the glyphs that
// exist, so a code point run that reaches Cyrillic does not cost a mostly empty atlas.
#include "core/mods/modules/dsmod_module_sdk.h"
#include "p4g_cn_dynamic.h"
#include "p4g_cn_glyphs.h"
#include "p4g_text.h"
#include "p5r_font.h"
#include "p5r_romfs_assets.h"
#include <algorithm>
#include <string>
#include <vector>

namespace p4g_font {

constexpr uint32_t First = 0x20, Last = 0x9fff, Wanted = 8192, Columns = 64;
// Host refuses module images over 16 MiB (MaxImageBytes): a full 64px-cell atlas for ~2600
// glyphs is 4096x2624x4 = 43 MB and was refused, falling back to the built-in font (ASCII
// only, every Chinese label blank). Pack at half cell size: 2048x1312x4 = 10.7 MiB.
// Metrics and line_height halve with it, so the host ratio keeps the displayed size.

/// data_e.cpk -> init.bin -> one member.
inline bool ReadInit(const EdenDsmodHostApi& host, const char* cpk_name, const char* member, std::vector<uint8_t>& out) {
    out.clear();
    if (!host.read_romfs) return false;
    p5r_assets::Cpk cpk;
    p5r_assets::Cpk::Entry entry;
    std::vector<uint8_t> init;
    std::vector<p5r_assets::PakEntry> members;
    if (!cpk.Open(p5r_assets::HostReader(host), cpk_name) || !cpk.Find("init.bin", entry) ||
        entry.extract > (size_t(64) << 20) || !cpk.ReadEntry(entry, init) || !p5r_assets::ParsePak(init, members))
        return false;
    const auto file = p5r_assets::PakFind(members, member);
    out.assign(file.begin(), file.end());
    return !out.empty();
}

/// True for the Russian mod's font. The orders are told apart by glyph widths: glyphs 41, 73 and 76
/// are the narrow I, i and l of the retail order, and the full-width И, и/й-sized letters of the mod's.
inline bool IsRussian(const p5r_font::Decoded& f) {
    if (f.count < 128) return false;
    auto width = [&](size_t g) { return f.cuts[g][1] - f.cuts[g][0]; };
    const int digit = width(16); // "0" has the same place in both
    return width(41) * 10 > digit * 7 && width(73) * 10 > digit * 7 && width(76) * 10 > digit * 7;
}

struct Result { p5r_font::Atlas atlas; bool russian{}; };

/// The translation's font was redrawn on a background that is not quite empty: drop that haze.
inline uint8_t Ink(uint8_t v) { return v <= 24 ? 0 : uint8_t((v - 24) * 255 / 231); }

inline bool Build(const std::vector<uint8_t>& en_file, const std::vector<uint8_t>& cn_file, Result& out) {
    p5r_font::Decoded f, en;
    if (!p5r_font::Decode(cn_file.data(), cn_file.size(), f, Wanted)) return false;
    const bool have_en = p5r_font::Decode(en_file.data(), en_file.size(), en, Wanted) && en.cell_w == f.cell_w && en.cell_h == f.cell_h;
    out.russian = IsRussian(f);
    auto& a = out.atlas;
    a = {};
    const size_t cell = size_t(f.cell_w) * f.cell_h;
    auto rows = [&](int g, uint32_t& top, uint32_t& bottom) {
        top = f.cell_h; bottom = 0;
        for (uint32_t y = 0; y < f.cell_h; ++y)
            for (uint32_t x = 0; x < f.cell_w; ++x)
                if (f.coverage[size_t(g) * cell + y * f.cell_w + x] > 100) { top = std::min(top, y); bottom = y + 1; break; }
        return bottom > top;
    };
    uint32_t top{}, baseline{};
    if (!rows(p4g_text::Glyph('H', out.russian), top, baseline)) return false;
    a.line_height = (baseline - top + 1) / 2;
    // Lower every glyph by what rises above cap height (the marks of Ё and Й), so text stays inside
    // the widget the host repaints.
    uint32_t highest = top;
    for (uint32_t cp : {uint32_t('b'), uint32_t('d'), uint32_t('l'), uint32_t(0x401), uint32_t(0x419)}) {
        uint32_t t{}, b{};
        const int g = p4g_text::Glyph(cp, out.russian);
        if (g >= 0 && uint32_t(g) < f.count && rows(g, t, b)) highest = std::min(highest, t);
    }
    const uint32_t overshoot = std::min<uint32_t>(top - highest, 8);
    // Compact atlas: ASCII + Chinese label glyphs + every glyph the Simplified
    // Chinese dynamic text uses (names and descriptions, p4g_cn_dynamic.h).
    struct Need { uint32_t cp; int glyph; bool english{}; };
    std::vector<Need> needs;
    auto need = [&](uint32_t cp, int glyph, bool english = false) {
        if (glyph < 0 || cp < First || cp > Last) return;
        for (const auto& n : needs) if (n.cp == cp) return;
        needs.push_back({cp, glyph, english});
    };
    for (uint32_t cp = 0x20; cp <= 0x7e; ++cp) need(cp, have_en ? int(cp - 0x20) : p4g_text::ChineseGlyph(cp), have_en); // logo/ASCII: original English font
    for (auto e : p4g_cn::Glyphs) need(e.cp, e.glyph);
    for (uint16_t g : p4g_cn::DynamicGlyphs)
        if (g >= 60 && uint32_t(g - 60) < sizeof(p4g_cn::Gb2312) / sizeof(p4g_cn::Gb2312[0]))
            need(p4g_cn::Gb2312[g - 60], g);
    const uint32_t cw = f.cell_w / 2, ch = f.cell_h / 2;
    a.width = Columns * cw;
    a.height = uint32_t((needs.size() + Columns - 1) / Columns) * ch;
    a.rgba.assign(size_t(a.width) * a.height * 4, 0xff);
    for (size_t i = 3; i < a.rgba.size(); i += 4) a.rgba[i] = 0;
    a.glyphs.resize(Last - First + 1);
    for (size_t slot = 0; slot < needs.size(); ++slot) {
        const int g = needs[slot].glyph;
        const p5r_font::Decoded& src = needs[slot].english ? en : f;
        if (g < 0 || uint32_t(g) >= src.count) continue;
        for (uint32_t y = 0; y < ch; ++y)
            for (uint32_t x = 0; x < cw; ++x) {
                const size_t at = size_t(g) * cell + (y * 2) * f.cell_w + x * 2;
                const uint32_t v = uint32_t(Ink(src.coverage[at])) + Ink(src.coverage[at + 1]) +
                                   Ink(src.coverage[at + f.cell_w]) + Ink(src.coverage[at + f.cell_w + 1]);
                a.rgba[((slot / Columns * ch + y) * a.width + slot % Columns * cw + x) * 4 + 3] =
                    uint8_t((v + 2) / 4);
            }
        auto& k = a.glyphs[needs[slot].cp - First];
        if (needs[slot].cp == ' ') { k.advance = uint16_t(((f.cell_w * 7 + 12) / 25 + 1) / 2); continue; }
        const auto [left, right] = src.cuts[size_t(g)];
        k.x = uint16_t(slot % Columns * cw + left / 2);
        k.y = uint16_t(slot / Columns * ch);
        k.w = uint16_t((right - left + 1) / 2);
        k.h = uint16_t(ch);
        k.bearing_y = int16_t((baseline - overshoot + 1) / 2);
        k.advance = uint16_t((right - left + 1) / 2);
    }
    a.glyphs[0xa0 - First] = a.glyphs[0];
    return true;
}
inline bool Load(const EdenDsmodHostApi& host, Result& out) {
    std::vector<uint8_t> en, cn;
    ReadInit(host, "data_e.cpk", "system/font/font0.fnt", en);
    return ReadInit(host, "data_ck.cpk", "system/font/font0.fnt", cn) && Build(en, cn, out);
}

} // namespace p4g_font
