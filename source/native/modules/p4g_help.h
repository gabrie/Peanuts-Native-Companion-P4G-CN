// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// The game's own descriptions, read from the player's romfs. data_ck.cpk -> init.bin ->
// init/datMsg.pak holds one Atlus MSG1 message table per item page plus skills and requests;
// event/cmm.bin holds the Social Link lines. Message n describes entry n of its page.
// MSG1: "MSG1" at +8, dialog count at +0x18, {u32 kind, u32 offset} per dialog from +0x20 (offsets
// from +0x20). A message: name[24], u16 pages, u16 speaker, u32 page offsets, text ended by 0.
#include "core/mods/modules/dsmod_module_sdk.h"
#include "p4g_text.h"
#include "p5r_romfs_assets.h"
#include <array>
#include <cstring>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace p4g_help {

inline bool ParseMsg(std::span<const uint8_t> b, std::vector<std::string>& out) {
    auto u32 = [&](size_t at) { return uint32_t(b[at] | b[at + 1] << 8 | b[at + 2] << 16 | uint32_t(b[at + 3]) << 24); };
    out.clear();
    if (b.size() < 0x20 || std::memcmp(&b[8], "MSG1", 4)) return false;
    const uint32_t count = u32(0x18);
    if (count > 4096 || b.size() < 0x20 + size_t(count) * 8) return false;
    for (uint32_t i = 0; i < count; ++i) {
        std::string text;
        const uint32_t kind = u32(0x20 + 8 * i);
        const size_t at = size_t(u32(0x24 + 8 * i)) + 0x20;
        if (kind == 0 && at <= b.size() && b.size() - at >= 32 && (b[at + 24] | b[at + 25] << 8) >= 1) {
            const size_t from = size_t(u32(at + 28)) + 0x20;
            if (from < b.size()) text = p4g_text::Decode(b.subspan(from), false, true, true);
        }
        while (text.ends_with(' ')) text.pop_back();
        if (p4g_text::Placeholder(text)) text.clear();
        out.push_back(std::move(text));
    }
    return true;
}

struct Tables {
    std::array<std::vector<std::string>, 10> items; // by item page (ID / 256)
    std::vector<std::string> skills, quests, links;
    std::vector<std::string> item_names, quest_names; // from data_ck init_free.bin, bypass in-memory tables
    std::vector<uint16_t> link_lines;               // 12 per link: ranks 1..10, reversed, broken

    static std::string Pick(const std::vector<std::string>& t, int n) { return n >= 0 && size_t(n) < t.size() ? t[size_t(n)] : std::string{}; }
    std::string Item(int id) const { return id >= 0 && id < 2560 ? Pick(items[size_t(id) / 256], id % 256) : std::string{}; }
    std::string Skill(int id) const { return Pick(skills, id); }
    std::string Quest(int id) const { return Pick(quests, id); }
    std::string ItemName(int id) const { return Pick(item_names, id); }
    std::string QuestName(int id) const { return Pick(quest_names, id - 1); }
    std::string Link(int id, int rank, int status) const {
        const int column = status == 3 ? 11 : status == 2 ? 10 : rank - 1;
        const size_t at = size_t(id) * 12 + size_t(column);
        return id < 0 || column < 0 || column > 11 || at >= link_lines.size() ? std::string{} : Pick(links, link_lines[at]);
    }
};

inline bool Read(const EdenDsmodHostApi& host, Tables& out) {
    if (!host.read_romfs) return false;
    p5r_assets::Cpk cpk;
    p5r_assets::Cpk::Entry entry;
    std::vector<uint8_t> init;
    std::vector<p5r_assets::PakEntry> members, messages, cmm;
    if (!cpk.Open(p5r_assets::HostReader(host), "data_ck.cpk") || !cpk.Find("init.bin", entry) ||
        entry.extract > (size_t(64) << 20) || !cpk.ReadEntry(entry, init) || !p5r_assets::ParsePak(init, members))
        return false;
    if (const auto pak = p5r_assets::PakFind(members, "init/datMsg.pak"); !pak.empty() && p5r_assets::ParsePak(pak, messages)) {
        static constexpr const char* pages[]{"datWeaponHelp.bmd", "datArmorHelp.bmd", "datAccessoryHelp.bmd", "datItemHelp.bmd",
            "datEventItemHelp.bmd", "datMaterialHelp.bmd", "datSkillCardHelp.bmd", "datDressHelp.bmd", "datItem2Help.bmd", "datWeapon2Help.bmd"};
        for (size_t i = 0; i < 10; ++i) ParseMsg(p5r_assets::PakFind(messages, pages[i]), out.items[i]);
        ParseMsg(p5r_assets::PakFind(messages, "datSkillHelp.bmd"), out.skills);
        ParseMsg(p5r_assets::PakFind(messages, "datQuestHelp.bmd"), out.quests);
    }
    if (const auto pak = p5r_assets::PakFind(members, "event/cmm.bin"); !pak.empty() && p5r_assets::ParsePak(pak, cmm)) {
        const auto lines = p5r_assets::PakFind(cmm, "cmmHelp.dat");
        if (lines.size() >= 8 + 35 * 24 && ParseMsg(p5r_assets::PakFind(cmm, "cmmHelp.bmd"), out.links))
            for (size_t i = 0; i < 35 * 12; ++i) out.link_lines.push_back(uint16_t(lines[8 + i * 2] | lines[9 + i * 2] << 8));
    }
    // Names straight from the Simplified Chinese tables in init_free.bin: the
    // in-memory name tables did not render Chinese on device (equip names blank),
    // while descriptions read from data_ck.cpk did. Same route for names.
    {
        std::vector<uint8_t> free_bin;
        std::vector<p5r_assets::PakEntry> free_members;
        p5r_assets::Cpk::Entry free_entry;
        p5r_assets::Cpk cpk2;
        if (cpk2.Open(p5r_assets::HostReader(host), "data_ck.cpk") && cpk2.Find("init_free.bin", free_entry) &&
            free_entry.extract <= (size_t(64) << 20) && cpk2.ReadEntry(free_entry, free_bin) &&
            p5r_assets::ParsePak(free_bin, free_members)) {
            const auto itemtbl = p5r_assets::PakFind(free_members, "init/itemtbl.bin");
            const size_t names_off = 32 + 2560 * 0x44;
            if (itemtbl.size() >= names_off + 2560 * 26)
                for (int i = 0; i < 2560; ++i) {
                    auto name = p4g_text::Decode(itemtbl.subspan(names_off + size_t(i) * 26, 26), false, false, true);
                    if (p4g_text::Placeholder(name)) name.clear();
                    out.item_names.push_back(std::move(name));
                }
            const auto cmp = p5r_assets::PakFind(free_members, "init/cmpTable.bin");
            if (cmp.size() > 4) {
                auto u32le = [&](size_t at) { return uint32_t(cmp[at] | cmp[at + 1] << 8 | cmp[at + 2] << 16 | uint32_t(cmp[at + 3]) << 24); };
                size_t pos = 4;
                const uint32_t count = u32le(0);
                for (uint32_t i = 0; i < count && pos + 36 <= cmp.size(); ++i) {
                    const std::string key(reinterpret_cast<const char*>(cmp.data() + pos));
                    const uint32_t size = u32le(pos + 32);
                    const size_t at = pos + 36;
                    if (key == "cmpQuestItem.ctd" && size >= 16 && at + size <= cmp.size()) {
                        const uint32_t bytes = u32le(at), rows = u32le(at + 4);
                        if (rows && bytes % rows == 0 && 16 + bytes <= size) {
                            const size_t w = bytes / rows;
                            for (uint32_t r = 0; r < rows; ++r)
                                out.quest_names.push_back(p4g_text::Decode(cmp.subspan(at + 16 + size_t(r) * w, w), false, false, true));
                        }
                    }
                    pos = at + size;
                }
            }
        }
    }
    return true;
}

} // namespace p4g_help
