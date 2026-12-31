# Persona 4 Golden — Peanuts Native Companion 简体中文 1.0.9

- Game: Persona 4 Golden, TitleID 010062B01525C000 (single global ID: US/EU/JP/AS, languages incl. ZH), base v0 NSP 9.1G + update 1.0.2 (v131072, 010062B01525C800) NSZ, no DLC. ROM in ~/Downloads/P4G.
- Companion: official igawa6/eden-duo-companions persona-4-golden-1.0.0 adapted; final 1.0.9 is Simplified Chinese localized (see version history below). Official zip 010062B01525C000-Persona4Golden-1.0.0.dsmod.zip, 377,215 bytes, SHA-256 3d0fc7eaad3574db0994997aa6a13c673fc551a24185ce2d56e6197f921333e5 (matches release page). Native module present, kept byte-identical (module SHA-256 3364a301ca982c8e43acd16d1fd4a6d30925742e94dfdcdf1607fc713c686631). Game version targeted: 1.0.2, main build 66b2b6d53549a6364a43f69e282e3882.
- WARNING, touch writes the save: using healing items, changing equipment and changing Persona from the lower screen act on the running game and are written to the save on next save (official release notes). Back up the save first. The official package has no touch-write on/off setting, so none was added.
- Adaptation (transform.py): official default canvas 1440x1080 -> 1280x960 (Lite+ 4:3), canvas_alt 1240x1080 when:narrow (Thor 8:7 auto) kept. All 1646 default rects and 624 wrap_widths scaled 8/9; official rect_alt/wrap_width_alt kept, missing alts (172 rect, 314 wrap) filled with official default values so Thor layout is exactly official. Shared pixel fields scaled 8/9: repeat_dy x95, row_h x4, line_gap x8, gap x2, bar_w x4, slice x389. Known limitation: runtime canvas_alt swap only swaps rect/wrap_width, so on Thor the shared fields run at 8/9 (repeat rows tighter, no overflow); text_scale unchanged (official same at both canvases, fit_text auto-fits). min_runtime 18->25 (canvas_alt needs runtime 25). manifest compact. Only manifest.json + package.json changed vs official. Version 1.0.1, filename 010062B01525C000-Persona4Golden-1.0.1.dsmod.zip, 369,464 bytes, SHA-256 c9ceb2953b3e970e93702ab9de282c3bd0b0367520c48194692006b122893703.
- Host: peanutduo already supports 010062B01525C000 1.0.2 (release-titles.txt, games.tsv, games.json, peanuts_games.json, nxGames in app/gradle.properties, kit kits/games/010062B01525C000.tsv 1.0.1, profile games/010062B01525C000/game.tsv build v131072) — no new registration, no APK rebuild. Lite+ runs PeanutDuo 0.2.3.9 (versionCode 200309, verified via dumpsys). Uncommitted changes in peanuts-duo-fullscreen tree left untouched.
- Game pack (build-game.sh): scripts/peanuts-build.sh base NSP + update NSZ --nup game/ --update 131072, BUILD_EXIT=0, shaders 26 ok 26/26 (ps 18/18, vs 8/8), android-pack 30.9 MiB, .nup Persona 4 Golden [010062B01525C000][v131072].nup 9,726,438,483 bytes + .png 177,174 bytes.
- Install: game folder to TF /storage/9CDB-62BE/Peanut Roms/Persona 4 Golden/ (.nup + .png + 010062B01525C000-work/), companion zip to /sdcard/Download/Companion/, Install from file, do not rename. Not bundled in APK, installed dir untouched.
- Final: Gabrie confirmed 1.0.9 looks normal on Lite+ (2026-12-31); Thor layout unverified. Touch writes save, back up first.

## 1.0.2 language gate removed (2026-12-31)

- Problem (Gabrie device): game language not English -> lower screen stuck on "Set the game language to English" waiting page. Root cause: official module p4g_reader.h Sample() threw "only the English language slot is supported" whenever language slot != 1.
- Fix: gate removed in source/native/modules/p4g_reader.h (complete source copied to p4g-src/source). English slot still runs LoadText() (retail English vs Russian mod detection); other languages decode as retail and are not misread as Russian. Module recompiled (dsmod-p4g, Android arm64, stripped 509,184 bytes, SHA-256 f1102938914c45a65f3801887f8bd99d2d374a660580aacae6b4a0f2530f5e80), Linux module test ok. Package built on delivered 1.0.1 zip: only module .so + package.json (version 1.0.2, module sha) differ; manifest/canvas 1280x960 + canvas_alt 1240x1080 narrow unchanged.
- File dist/010062B01525C000-Persona4Golden-1.0.2.dsmod.zip, 369,420 bytes, SHA-256 5e79daf2cc397d0acde451538c8ad2914c254bcf358f47ce133c0fb9682b78ac. Pushed Lite+ /sdcard/Download/Companion/, old 1.0.1 deleted, device SHA-256 readback matched, adb killed.
- Known limitation: dynamic names come from the current language tables but the companion font is the English game font, so non-English dynamic names may show blank/partial; UI labels stay English. Unverified on device until Gabrie runs it in Chinese.
- WARNING unchanged: touch writes the save (healing items / equipment / Persona change). Back up first.

## 1.0.3 re-upload (2026-12-31)
- Gabrie device reported 1.0.2 file damaged. Checked: local zip testzip ok, manifest identical to 1.0.1, module ELF arm64 ok, package.json module sha matches .so, device copy sha256 matched local 5e79daf2... — not transfer corruption. Per Gabrie order deleted device 1.0.2 and re-uploaded as 1.0.3 (only package.json version bump, contents otherwise identical) to avoid install-registry cache. File 369,420 bytes, SHA-256 5336e00a19f64c090afef513b15d650a0bf1f731b740a1bdba892c6bcf537c0a, device readback matched, adb killed. Unverified: Install flip / lower screen.

## 1.0.4 damaged 修复 (2026-12-31)
1.0.2/1.0.3 安装报 damaged：重编模块后只更新了 package.json 的模块 sha256，dualscreen/manifest.json 里的 sha256 仍是官方旧模块的。peanutduo CompanionFile.read 按 manifest 校验模块哈希，对不上即 damaged。1.0.4 同步 manifest 哈希（模块 f1102938…），其余内容不变。语言门移除保留。

## 1.0.5 标签汉化 (2026-12-31)
只做标签汉化先交：p4g_labels.h 全部标签/星期/时段/天气/月份/异常状态/阶段/提示改简中（官方用词：人格面具/社群/暗影/力魔耐速运等），模块硬编码 Hero/Atk/Hit/Def/Evade/Default/MAX/Reversed/Broken 改中文。字体改读 data_ck.cpk 简中 font0.fnt，图集只打包 ASCII+188 个标签汉字（字形=GB2312序-668，塔罗牌名实证：愚者4093/4282、魔术师2628/3270/3191 全对），全格高不浮高。manifest/package 模块哈希同步。文件 370914 字节 SHA-256 72212a00d5887e942127d564e9038e9e9b9b5a1744b06e01c773b24898d61063，推 Lite+ Download/Companion 删 1.0.4，设备读回一致，adb kill。Linux 模块测试 ok。
未做/未实证：动态名字（技能/人格面具/道具等内存表中文行宽与英文不同，未实证不改，中文动态名字仍可能空白）、说明文本仍读英文包。touch 写存档警告不变，先备份。未验证实机下屏/Install/Thor。

## 1.0.6 动态名字+说明汉化 (2026-12-31)
问题：1.0.5 只汉化标签，动态名字（技能/人格面具/道具/敌人/塔罗/社群/任务/日历/五维）中文空白，说明文本仍读英文包。
实证（data_ck.cpk vs data_e.cpk 表文件对比）：中文表行宽与英文不同——MSG.TBL 技能 21（英23）、敌人/人格面具 19（英21）、塔罗 21 不变；itemtbl.bin 道具名 26（英24，文件差 5120=2560x2）；cmmPC_PARAM 五维名/称号 13（英14）。字形码：简中字体 glyph 0..59=ASCII 0x20..0x5b，glyph 60+i=GB2312 序第 i 字（塔罗愚者 glyph 4093/4282=GB 序 4033/4222+60 实证）。
解决：reader 按塔罗表首字形判定中文（glyph>1000，俄文 mod <200 不误判），中文时切换行宽并按 GB2312 序解码（p4g_gb.h 生成表，解码与图集同表往返保字形）；说明文本改读 data_ck.cpk（datMsg 物品/技能/任务说明 + cmmHelp 社群说明）简中解码；字体图集扩到动态文本全部用字 2695 个 glyph（gen_cn_glyphs.py 从简中表生成 p4g_cn_dynamic.h），32 列 2048x6016；ASCII 超 0x5b（小写等）改映射全角字形（修 Lv 的 v 画错）；占位名 空白/敌人 blank 中文表字形串加入 Placeholder。manifest/package 模块哈希同步。
文件 dist/010062B01525C000-Persona4Golden-1.0.6.dsmod.zip，393986 字节，SHA-256 8ed16d9b07fbafa37adf126412f1ca6a3f2e0bf8e4c2d2d6ff1296c3aa281dad，推 Lite+ Download/Companion 删 1.0.5，设备读回哈希一致，adb kill。Linux 模块测试 ok（含中文解码/字形查找/占位名新增用例）。
未验证：实机下屏中文动态名字/说明显示、Install 翻转、Thor。已知限制：地点名/主角自命名用字不在生成表内可能空白；繁体中文行宽同简中但解码按简中 GB 序，繁体显示不正确。touch 写存档警告不变，先备份。
## 1.0.7 下屏卡等待页+logo字体修复 (2026-12-31)
Gabrie 实机 1.0.6 下屏卡 PERSONA 4 GOLDEN COMPANION 等待页，logo 英文字体变形。查：1.0.6 字体图集 32 列 2048x6016 高超纹理上限；ASCII 改读简中字体导致 logo 变形；中文判定 Read(Var) 在 Sample 内抛错会整页卡等待。修复：图集 64 列 4096x~3008；ASCII/logo 恢复 data_e.cpk 原英文字体，中文仍 data_ck；中文判定 try/catch 不阻断 Sample。manifest/package 哈希同步。文件 394126 字节 SHA-256 f5a1adc8f84019accde52493905e9ecbab7496f00fa264f8250191592afbcffc，推 Lite+ Download/Companion 删 1.0.6，设备读回一致，adb kill。Linux 模块测试 ok。未验证实机下屏/Install/Thor。touch 写存档警告不变，先备份。

## 1.0.8 汉化全瞎修复 (2026-12-31)
Gabrie 实机 1.0.7：下屏地点 SHOPPING DISTRICT, SOUTH 英文、4 000 YEN、底部 tab 全空白。根源实证：宿主模块图片上限 MaxImageBytes 16 MiB（mod_module_services.cpp），1.0.6 图集 2048x6016（高超 4096 且 49 MB）、1.0.7 图集 4096x2624x4=43 MB 均被拒，宿主回退内置字体（只有 ASCII，中文标签全空白）；1.0.5 小图集未超限所以 tab 中文正常。离线模拟图集本身墨迹完整，问题不在字形映射。修复：字形半尺寸打包（64px 格 -> 32px，2x2 平均），图集 2048x1312x4=10.7 MiB < 16 MiB，metrics/line_height 同步减半，宿主 ratio 保持显示字号，logo/ASCII 仍原英文字体。地点名内存里是英文表，加官方中文映射（稻羽中央大道商店街 南侧/北侧等，缺字 坂/巳/蒸/鲛 补进字形表）；YEN 改 日元。manifest/package 哈希同步。文件 395733 字节 SHA-256 8d31f35964e1bef832f835ab86e120886a1ce207f8bfd53008a40363cb1892a4，推 Lite+ Download/Companion 删 1.0.7，设备读回哈希一致，adb kill。Linux 模块测试 ok，离线图集检查标签/地点/日元全部有墨迹。未验证实机下屏/Install/Thor。touch 写存档警告不变，先备份。

## 1.0.9 地点/装备名/任务名修复 (2026-12-31)
Gabrie 实机 1.0.8：地点没汉化、装备页名字没了只有说明、任务面板 Open/Done 没汉化。
根源实证：地点原文在主程序里是首字母大写 "Shopping District, South"（main.nso 字符串实查），1.0.8 映射表全大写精确匹配永远对不上；且 Place() 按中文 glyph 序解码英文表，小写字母会乱码。装备/任务名走内存表未在实机显示中文，而说明走 data_ck.cpk 直接读显示正常。
修复：Place() 按英文解码，PlaceCn 大小写不敏感匹配 + 迷宫名前缀翻译保留楼层后缀（蒸汽浴场/丸久脱衣舞俱乐部等，补 扭 字形）；装备/道具/任务名改从 data_ck.cpk init_free.bin 直接读简中表（init/itemtbl.bin 名宽 26、init/cmpTable.bin cmpQuestItem.ctd 宽 64，离线解码实证 高尔夫球杆/想要天使之像），绕开内存表；任务头 Open/Done 改 进行中/已完成。manifest/package 哈希同步。
文件 dist/010062B01525C000-Persona4Golden-1.0.9.dsmod.zip，399135 字节，SHA-256 4ede68233b522a777eed3600e24a80afefe16c4a4501d9395e1ffbc3b576c62b，推 Lite+ Download/Companion 删 1.0.8，设备读回哈希一致，adb kill。Linux 模块测试 ok。未验证实机地点/装备名/任务名显示、Install、Thor。touch 写存档警告不变，先备份。

## 最终状态 (2026-12-31)
Gabrie 实机确认 1.0.9 看上去正常，下令源代码全部上传 GitHub。Thor 布局仍未实机验证；繁体中文显示不正确（解码按简中 GB 序）；地点映射表外英文名仍显示英文。touch 写存档警告不变：下屏用治疗道具、换装备、换 Persona 直接作用于运行中的游戏，下次存档即写入，先备份存档。成品包 dist/010062B01525C000-Persona4Golden-1.0.9.dsmod.zip 399135 字节 SHA-256 4ede68233b522a777eed3600e24a80afefe16c4a4501d9395e1ffbc3b576c62b。重编字节一致性不保证。

## 许可

GPL-3.0，见 LICENSE。基于 igawa6/eden-duo-companions 官方包修改，上游项目同为 GPL-3.0。
