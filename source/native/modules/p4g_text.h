// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// Persona 4 Golden text. The game stores glyph codes, not characters: a byte 0x20..0x7f is glyph
// (c - 0x20) of system/font/font0.fnt, and a pair of bytes >= 0x80 is glyph ((a & 0x7f) << 7 |
// (b & 0x7f)). In the retail English font glyph i is ASCII 0x20 + i. In the Simplified Chinese
// font (data_ck.cpk) glyphs 0..59 are ASCII 0x20..0x5b and glyph 60 + i is the i-th character
// of GB2312 order (p4g_gb.h; verified on the arcana names). The Russian translation mod
// (which replaces the English language) ships a font with a different order: its first 96 glyphs
// hold punctuation, digits and Cyrillic, and Latin letters follow. Russian() is that order.
#include "p4g_gb.h"
#include <cstdint>
#include <span>
#include <string>
#include <string_view>

namespace p4g_text {

inline std::u32string_view Russian() {
    static constexpr std::u32string_view order =
        U" !\"Ы«%»№()—+,-.ю0123456789:;я=э?"
        U"АБВГДЕЁЖЗИЙКЛМНОПРСТУФХЦЧШЩЪ\\ЬЭЮЯабвгдеёжзийклмнопрстуфхцчшщъыь@"
        U"ABCDEFGHIJKLMNOPQRSTUVWXYZ[#]^_‘abcdefghijklmnopqrstuvwxyz{|}~<>/$&*’";
    return order;
}
inline void Append(std::string& out, char32_t c) {
    if (c < 0x80) out += char(c);
    else if (c < 0x800) { out += char(0xc0 | c >> 6); out += char(0x80 | (c & 63)); }
    else { out += char(0xe0 | c >> 12); out += char(0x80 | (c >> 6 & 63)); out += char(0x80 | (c & 63)); }
}
/// The character of a glyph, 0 if it is not one this module can name.
inline char32_t Character(uint32_t glyph, bool russian, bool chinese = false) {
    if (chinese) {
        if (glyph < 60) return char32_t(0x20 + glyph);
        const uint32_t i = glyph - 60;
        return i < sizeof(p4g_cn::Gb2312) / sizeof(p4g_cn::Gb2312[0]) ? char32_t(p4g_cn::Gb2312[i]) : 0;
    }
    if (russian) return glyph < Russian().size() ? Russian()[glyph] : 0;
    return glyph < 0x5f ? char32_t(0x20 + glyph) : 0;
}
/// The data_ck glyph of a character, -1 if the Simplified Chinese font has none. ASCII past
/// 0x5b has no glyph of its own there; its fullwidth form does.
inline int ChineseGlyph(uint32_t cp) {
    if (cp >= 0x20 && cp <= 0x5b) return int(cp - 0x20);
    if (cp > 0x5b && cp <= 0x7e) cp += 0xfee0; // fullwidth form
    for (uint32_t i = 0; i < sizeof(p4g_cn::Gb2312) / sizeof(p4g_cn::Gb2312[0]); ++i)
        if (p4g_cn::Gb2312[i] == cp) return int(i + 60);
    return -1;
}
/// The glyph of a character, -1 if the font has none.
inline int Glyph(uint32_t cp, bool russian) {
    if (!russian) return cp >= 0x20 && cp <= 0x7e ? int(cp - 0x20) : -1;
    if (cp == '\'') cp = 0x2019;
    if (cp == '`') cp = 0x2018;
    if (cp == 0xaf) cp = 0x2014; // see Decode
    if (cp == 0xb9) cp = 0x2116;
    const auto at = Russian().find(char32_t(cp));
    return at == std::u32string_view::npos ? -1 : int(at);
}
/// Game text up to its terminator as UTF-8. Line feeds become spaces, control functions
/// (0xfN: 2 + (N - 1) * 2 bytes, only in message text) are skipped.
inline std::string Decode(std::span<const uint8_t> b, bool russian, bool message = false, bool chinese = false) {
    std::string out;
    bool space = false;
    for (size_t i = 0; i < b.size() && b[i];) {
        const uint8_t c = b[i];
        if (message && (c & 0xf0) == 0xf0) { i += 2 + size_t((c & 15) ? (c & 15) - 1 : 0) * 2; continue; }
        char32_t ch = 0;
        if (c < 0x20) { ch = ' '; ++i; }
        else if (c < 0x80) { ch = Character(c - 0x20u, russian, chinese); ++i; }
        else {
            if (i + 1 >= b.size()) break;
            ch = Character((c & 0x7fu) << 7 | (b[i + 1] & 0x7fu), russian, chinese); i += 2;
        }
        if (ch == ' ') { space = !out.empty(); continue; }
        if (!ch) continue;
        // The companion's font covers U+0020..U+0451 in one run: name the few glyphs outside it by
        // code points inside it.
        if (ch == 0x2019) ch = '\'';
        else if (ch == 0x2018) ch = '`';
        else if (ch == 0x2014) ch = 0xaf;
        else if (ch == 0x2116) ch = 0xb9;
        if (space) { out += ' '; space = false; }
        Append(out, ch);
    }
    return out;
}
/// Names the game's tables use for unused records.
inline bool Placeholder(std::string_view s) {
    return s.empty() || s == "blank" || s == "Blank" || s == "空白" || s == "¨”ˇ〕“" || s == "Пусто" ||
           s == "отсутствует" || s.find("CHAR") != s.npos ||
           s.starts_with("Unused") || s.starts_with("RESERVE") || s == "НЕ ИСПОЛЬЗУЕТСЯ";
}

} // namespace p4g_text
