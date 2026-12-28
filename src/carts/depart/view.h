// よふかしデパートの がめん (フロア・しょうひん・えんしゅつ・じょうほう)
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include <cstdlib>

#include "art.h"
#include "nushi_art.h"
#include "game.h"

namespace uri::depart::view {

constexpr int kTop = 28, kViewH = 208, kMsgY = 236;
constexpr int kMeX = 112, kMeY = kTop + 96;
inline constexpr Color ink = hex(0x14122c), paper = hex(0xfff8ee), gold = hex(0xffd848), red = hex(0xf05858), mint = hex(0x80e0a0),
                       sky = hex(0x88c8ff), night = hex(0x0c0a24), navy = hex(0x242058), dusk = hex(0x5c4c98), dim = hex(0x8c88a8);

struct Live { Fx f; int t0; };

inline void mid(Screen& s, int y, std::string_view m, Color c, int scale = 1, Color shadow = ink) {
    s.bigText(120 - Screen::textWidth(m) * scale / 2, y, m, c, shadow, scale);
}
// ことばの くぎりで おりかえす
inline std::string flow(std::string_view m, int width) {
    std::string o;
    int col = 0;
    for (size_t i = 0; i < m.size();) {
        if (m[i] == '\n') { o += '\n', col = 0, ++i; continue; }
        if (m[i] == ' ' && !col) {
            o += ' ', ++i, ++col;
            continue;
        }
        size_t e = i + (m[i] == ' ');
        while (e < m.size() && m[e] != ' ' && m[e] != '\n') ++e;
        const std::string_view word = m.substr(i, e - i);
        const int n = Screen::textWidth(word) / 8;
        if (col && col + n > width) {
            o += '\n', col = 0;
            o += word.substr(word[0] == ' '), col = n - (word[0] == ' ');
        } else {
            o += word, col += n;
        }
        i = e;
    }
    return o;
}
inline void panel(Screen& s, int x, int y, int w, int h) {
    s.roundRect(x, y, w, h, navy, gold);
    s.rect(x + 2, y + 2, w - 4, h - 4, dusk);
}

struct Theme { Color a, b, face, trim, base, top, shelf, g1, g2, g3; };
inline const Theme& theme(int floor) {
    static const Theme t[6] = {
        {hex(0xe8dcc0), hex(0xd8c8a4), hex(0xf0a860), hex(0xfff0c8), hex(0xb05c38), hex(0x4a2c3c), hex(0xa06840), hex(0xe85850), hex(0x78c058), hex(0xf8c848)},
        {hex(0xb8d8f0), hex(0xf0e4b8), hex(0xf08898), hex(0xffe070), hex(0x5878d0), hex(0x343468), hex(0xd87048), hex(0x5898f0), hex(0xf8d850), hex(0x68c878)},
        {hex(0xc89cb0), hex(0xb888a4), hex(0x9878b8), hex(0xf0d8a0), hex(0x603c70), hex(0x38244c), hex(0x885844), hex(0xf0a0b8), hex(0x78a8e8), hex(0xf0e8d8)},
        {hex(0xa8b4c4), hex(0x98a4b8), hex(0x587898), hex(0x70e8e0), hex(0x344860), hex(0x1c2840), hex(0x586478), hex(0x70e8e0), hex(0xf07060), hex(0xe0e8f0)},
        {hex(0xb08058), hex(0xa07048), hex(0xc8b088), hex(0xa83c40), hex(0x684030), hex(0x342024), hex(0x5c3828), hex(0xa83c40), hex(0xe0b850), hex(0x4c8878)},
        {hex(0x7888a8), hex(0x6c7c9c), hex(0x586088), hex(0xb0b8d0), hex(0x404870), hex(0x181838), hex(0x506098), hex(0xf07890), hex(0xf8d860), hex(0x80d0f0)}};
    return t[std::clamp(floor >= kRoof ? 5 : (floor - 1) / 2, 0, 5)];
}
inline unsigned grain(int x, int y) {
    unsigned h = static_cast<unsigned>(static_cast<uint32_t>(x) * 73856093u) ^ static_cast<unsigned>(static_cast<uint32_t>(y) * 19349663u);
    return (h ^ (h >> 13)) * 1274126177u >> 8;
}

inline int cornerAt(const Game& g, int mx, int my) {
    const int r = g.roomAt(mx, my);
    return r == kHall ? -1 : g.rooms[static_cast<size_t>(r)].corner;
}
// コーナーごとの いろ (ゆかの カーペットと かんばん)
inline Color accent(int corner) {
    static constexpr Color c[CornerCount] = {
        hex(0xf09040), hex(0x70c860), hex(0xe8b868), hex(0xf0a0c0), hex(0x90a8c8), hex(0x5890f0), hex(0xf05858), hex(0x9060d0), hex(0xf0a878),
        hex(0x60b8c8), hex(0x60b058), hex(0xe87098), hex(0x887060), hex(0x6880d0), hex(0xc84858), hex(0xa87848), hex(0x50b8b0), hex(0x70b0f0),
        hex(0x808898), hex(0x7870d8), hex(0xd87060), hex(0xf0d060), hex(0xb84048), hex(0x5898c8), hex(0xc8a868), hex(0x889088)};
    return corner < 0 ? hex(0xf0c040) : c[corner];
}
// コーナーの しなものが ならんだ たな
inline void fixture(Screen& s, int corner, int x, int y, int mx, int my, int t, Color wood) {
    const unsigned h = grain(mx * 5, my * 3);
    const int v = static_cast<int>(h % 3);
    static constexpr Color rgb[] = {hex(0xe85060), hex(0x5890e8), hex(0xf8d048)};
    const Color pick = rgb[v], tan = hex(0xe8a860), brown = hex(0x9a5c34), steel = hex(0xc0c8d8), dark = hex(0x505870);
    auto box = [&](int a, int b, int w, int hh, Color c) { s.fillRect(x + a, y + b, w, hh, c); };
    auto ball = [&](int a, int b, int d, Color c) { box(a + 1, b, d - 2, d, c), box(a, b + 1, d, d - 2, c), s.pset(x + a + 1, y + b + 1, mix(c, paper, 10)); };
    auto frame = [&](Color c) { box(0, -1, 16, 15, c), s.rect(x, y - 1, 16, 15, ink), s.hline(x + 1, y, 14, mix(c, paper, 7)); };
    // れいとうケースのような ガラスの だい
    auto glass = [&](Color base) { frame(base), box(1, 1, 14, 7, hex(0xf8f4e8)), s.hline(x + 1, y + 8, 14, steel), s.vline(x + 13, y + 1, 4, paper); };
    // ほそい はしらと よこぼう (ハンガーラック)
    auto rack = [&] { box(1, 0, 1, 14, steel), box(14, 0, 1, 14, steel), box(0, 0, 16, 2, steel), s.hline(x, y + 2, 16, ink); };
    switch (corner) {
        case Deli: glass(hex(0xc84838)); for (int i = 0; i < 3; ++i) box(2 + i * 4, 4, 3, 3, i == v ? hex(0xf08830) : tan), s.pset(x + 2 + i * 4, y + 3, i == v ? red : brown); break;
        case Fruit: frame(brown); for (int i = 0; i < 6; ++i) ball(1 + i % 3 * 5, 1 + i / 3 * 5, 4, (i / 3 + v) % 3 == 0 ? red : (i / 3 + v) % 3 == 1 ? hex(0x78c850) : hex(0xf09030)); break;
        case Bakery: frame(hex(0xb07840)); for (int i = 0; i < 4; ++i) ball(2 + i % 2 * 6, 1 + i / 2 * 6, 5, i == v ? hex(0xc07030) : hex(0xe0a050)); break;
        case Wagashi: glass(hex(0x7c3848)); for (int i = 0; i < 3; ++i) ball(2 + i * 4, 3, 4, i == v ? hex(0x90c060) : i == (v + 1) % 3 ? hex(0xf8b0c8) : hex(0xf0ece0)); box(2, 10, 12, 2, gold); break;
        case Kitchen: frame(wood); ball(1, 1, 6, dark), box(6, 3, 3, 1, ink), box(10, 2, 4, 4, pick), box(2, 9, 5, 3, steel), box(9, 8, 5, 4, hex(0xe0e8f0)); break;
        case Tin: case OldToys: frame(corner == Tin ? hex(0x3858b0) : brown); box(2, 1, 5, 5, steel), box(3, 3, 1, 1, red), box(5, 3, 1, 1, red), box(9, 3, 5, 2, pick), ball(9, 5, 2, ink), ball(12, 5, 2, ink), box(2, 8, 5, 4, rgb[(v + 1) % 3]), box(9, 8, 5, 4, hex(0x78c058)); break;
        case Sparks: frame(hex(0xf0c848)); for (int i = 0; i < 6; ++i) box(2 + i * 2, 2 + static_cast<int>(h >> i & 3), 1, 8, i % 2 ? red : hex(0x5868d0)), s.pset(x + 2 + i * 2, y + 1 + static_cast<int>(h >> i & 3), paper); box(1, 9, 14, 4, pick); break;
        case Magic: frame(hex(0x503078)); box(3, 2, 8, 6, ink), box(1, 7, 12, 2, ink), box(3, 5, 8, 1, red), box(9, 0, 1, 4, paper), s.pset(x + 13, y + 3, gold), box(3, 10, 4, 3, paper), box(9, 10, 4, 3, red); break;
        case Plush: frame(hex(0xf0b0c0)); for (int i = 0; i < 2; ++i) { const Color c = i ? pick : hex(0xc08050); ball(1 + i * 7, 2, 7, c), box(1 + i * 7, 1, 2, 2, c), box(6 + i * 7, 1, 2, 2, c), s.pset(x + 3 + i * 7, y + 4, ink), s.pset(x + 5 + i * 7, y + 4, ink); } box(2, 10, 12, 2, paper); break;
        case Pens: frame(hex(0x58a0b0)); for (int i = 0; i < 6; ++i) box(2 + i * 2, 1 + i % 2, 1, 5, rgb[(i + v) % 3]); box(1, 5, 14, 2, paper); for (int i = 0; i < 3; ++i) box(2 + i * 4, 8, 3, 5, i % 2 ? paper : pick); break;
        case Sports: frame(hex(0x508048)); ball(1, 1, 6, hex(0xe08040)), ball(9, 1, 6, paper), box(11, 3, 2, 2, ink), box(2, 8, 2, 5, steel), box(6, 8, 2, 5, brown), box(10, 8, 4, 5, pick); break;
        case Dress: rack(); for (int i = 0; i < 3; ++i) { const Color c = i == v ? hex(0xf8c0d8) : i == (v + 1) % 3 ? red : hex(0x8870d0); box(2 + i * 4, 3, 3, 4, c), box(2 + i * 4 - (i > 0), 7, 4, 6, c), s.hline(x + 2 + i * 4, y + 7, 3, gold); } break;
        case Coat: rack(); for (int i = 0; i < 3; ++i) { const Color c = i == v ? hex(0xb08858) : i == (v + 1) % 3 ? hex(0x384870) : hex(0x705048); box(2 + i * 4, 3, 4, 10, c), s.vline(x + 5 + i * 4, y + 3, 10, ink), s.pset(x + 3 + i * 4, y + 6, gold), s.pset(x + 3 + i * 4, y + 9, gold); } break;
        case Hats: frame(wood); ball(2, 1, 5, pick), box(1, 5, 7, 1, pick), ball(9, 1, 5, hex(0x705048)), box(8, 5, 7, 1, hex(0x705048)); for (int i = 0; i < 4; ++i) box(2 + i * 3, 7, 2, 6, rgb[(i + v) % 3]), s.pset(x + 2 + i * 3, y + 12, brown); break;
        case Shoes: frame(hex(0xe8d8c8)); for (int i = 0; i < 4; ++i) { const int a = 1 + i % 2 * 7, b = 2 + i / 2 * 6; const Color c = (i + v) % 3 == 0 ? red : (i + v) % 3 == 1 ? ink : hex(0xb07840); box(a, b + 2, 6, 2, c), box(a, b, 2, 3, c), box(a, b + 4, 1, 1, c), s.hline(x + 1, y + b + 5, 14, brown); } break;
        case Bags: frame(wood); for (int i = 0; i < 2; ++i) { const Color c = i ? pick : hex(0xb07840); s.rect(x + 3 + i * 7, y, 4, 4, c), box(1 + i * 7, 3, 6, 5, c), s.hline(x + 1 + i * 7, y + 5, 6, gold); } box(2, 10, 5, 3, hex(0x385880)), box(9, 10, 5, 3, hex(0x705048)); break;
        case Vacuums: frame(hex(0xd0dce8)); ball(1, 5, 7, hex(0x5890e8)), box(6, 1, 2, 7, dark), box(7, 1, 4, 1, dark), box(10, 1, 2, 11, dark), box(8, 11, 6, 2, pick); break;
        case Fans: { frame(hex(0x88b8d8)); s.roundRect(x + 2, y, 11, 10, hex(0xe8f4ff), steel); const int k = t / 3 % 2; box(7, 1 + k, 1, 7 - k * 2, dark), box(4 + k, 4, 7 - k * 2, 1, dark), box(7, 9, 2, 3, dark), box(4, 12, 8, 1, dark); break; }
        case Cameras: glass(dark); for (int i = 0; i < 2; ++i) box(1 + i * 6, 3, 6, 4, ink), box(2 + i * 6, 2, 2, 1, ink), ball(3 + i * 6, 4, 3, hex(0x88c8f0)); box(2, 10, 12, 2, pick); break;
        case Tvs: { frame(hex(0x383850)); const bool on = grain(mx, my + t / 40) % 4 > 0; s.rect(x + 1, y, 14, 10, ink); for (int j = 0; j < 8; ++j) for (int i = 0; i < 12; i += 2) box(2 + i, 1 + j, 2, 1, !on ? hex(0x202840) : grain(i + t / 3, j + mx) % 2 ? paper : hex(0x7088a0)); box(3, 11, 3, 1, gold), box(12, 11, 1, 1, red); break; }
        case Audio: frame(hex(0x40384c)); box(1, 1, 14, 6, pick), ball(2, 2, 4, ink), ball(10, 2, 4, ink), box(7, 3, 2, 1, paper), box(1, 8, 14, 5, steel), ball(2, 9, 4, ink), ball(10, 9, 4, ink), box(7, 10, 2, 1, red); break;
        case Lamps: frame(hex(0x584830)); for (int i = 0; i < 2; ++i) { const Color c = grain(mx + i, my + t / 60) % 5 ? hex(0xffe890) : hex(0x908060); box(2 + i * 7, 2, 5, 3, c), box(3 + i * 7, 1, 3, 1, c), box(4 + i * 7, 5, 1, 4, steel), box(3 + i * 7, 9, 3, 1, steel); } s.blendRect(x, y - 1, 16, 12, hex(0xffe890), 3); break;
        case Samurai: glass(hex(0x702830)); box(4, 3, 7, 4, hex(0xa83040)), box(5, 2, 5, 2, ink), box(3, 1, 2, 1, gold), box(10, 1, 2, 1, gold), box(3, 10, 10, 2, gold); break;
        case Photos: frame(hex(0xd8c8a0)); for (int i = 0; i < 2; ++i) { box(1 + i * 7, 1, 6, 6, brown), box(2 + i * 7, 2, 4, 4, hex(0xe8dcc0)), box(3 + i * 7, 3, 2, 3, hex(0x806850)); } box(3, 9, 10, 3, brown), box(4, 10, 8, 1, hex(0xe8dcc0)); break;
        case StaffRoom: frame(hex(0x8898a0)); s.vline(x + 7, y, 13, ink), box(2, 2, 4, 1, dark), box(10, 2, 4, 1, dark), box(5, 7, 1, 2, gold), box(9, 7, 1, 2, gold); break;
        default: frame(wood); box(2, 2, 12, 4, ink), box(3, 3, 4, 3, pick), box(9, 3, 4, 3, gold), box(2, 8, 12, 4, ink), box(4, 9, 7, 3, mint); break;
    }
}
// うりばの めいぶつ: ししょく・ガチャ・かがみ・じゅうでん・しゃしん
inline void attraction(Screen& s, int zone, int x, int y, int t) {
    s.fillRect(x + 1, y + 10, 14, 4, zone == 1 ? red : hex(0xb07848)), s.rect(x + 1, y + 10, 14, 5, ink);
    if (zone == 0) s.fillRect(x + 2, y + 7, 12, 3, paper), s.fillRect(x + 4, y + 5, 3, 3, hex(0xf08830)), s.fillRect(x + 9, y + 5, 3, 3, hex(0x90c060)), s.vline(x + 5, y + 2, 3, gold), s.vline(x + 10, y + 2, 3, gold);
    else if (zone == 1) { s.roundRect(x + 2, y - 3, 12, 13, hex(0xd8f0ff), ink); for (int i = 0; i < 5; ++i) s.fillRect(x + 4 + i % 3 * 3, y + 5 - i / 3 * 3, 2, 2, i % 3 == 0 ? red : i % 3 == 1 ? gold : hex(0x5890e8)); s.fillRect(x + 7, y + 11, 2, 2, gold); }
    else if (zone == 2) s.roundRect(x + 3, y - 6, 10, 18, hex(0xc8e8f8), gold), s.vline(x + 6, y - 2, 6, paper), s.pset(x + 7, y - 3, paper);
    else if (zone == 3) s.roundRect(x + 3, y - 3, 10, 14, dusk, mint), s.text(x + 5, y, t % 24 < 14 ? "●" : "○", mint);
    else s.fillRect(x + 2, y - 4, 12, 13, hex(0x9a5c34)), s.fillRect(x + 3, y - 3, 10, 11, hex(0xe8dcc0)), s.fillRect(x + 6, y, 4, 7, hex(0x806850));
    if (t % 40 < 28) s.text(x + 4, y - 14 - t / 10 % 2, "◆", gold, ink);
}

// わすれもの: ふだの ついた ちいさな つつみ
inline void keepsake(Screen& s, int x, int y, int t) {
    s.blendRect(x + 2, y + 12, 12, 3, ink, 6);
    s.fillRect(x + 3, y + 5, 10, 8, hex(0xf0dcb0)), s.rect(x + 2, y + 4, 12, 10, ink);
    s.vline(x + 7, y + 5, 8, red), s.hline(x + 3, y + 8, 10, red);
    s.fillRect(x + 10, y + 2, 5, 4, paper), s.rect(x + 9, y + 1, 7, 6, ink);
    for (int i = 0; i < 3; ++i) {
        const int k = (t / 4 + i * 9) % 27;
        if (k < 14) s.fillRect(x + 1 + i * 6, y + 6 - k / 2, 1, 1 + k % 3, gold);
    }
}
// うりばごとの かべの かざり
inline void wallDecor(Screen& s, int zone, int x, int y, int t, unsigned h) {
    if (zone == 0) {  // ちょうちん
        s.vline(x + 7, y + 4, 2, ink), s.roundRect(x + 4, y + 5, 8, 7, h % 2 ? red : hex(0xf8f0e0), ink), s.hline(x + 5, y + 8, 6, h % 2 ? gold : red);
    } else if (zone == 1) {  // さんかくの はた
        for (int i = 0; i < 4; ++i) for (int j = 0; j < 3; ++j) s.hline(x + i * 4 + j / 2, y + 5 + j, 3 - j, (static_cast<unsigned>(i) + h) % 3 == 0 ? red : (static_cast<unsigned>(i) + h) % 3 == 1 ? gold : hex(0x58b0f0));
    } else if (zone == 2) {  // がくの なかの ファッションが
        s.fillRect(x + 4, y + 4, 9, 8, gold), s.fillRect(x + 5, y + 5, 7, 6, hex(0xfff0f4)), s.fillRect(x + 8, y + 5, 2, 2, hex(0x503040)), s.fillRect(x + 7, y + 7, 4, 4, h % 2 ? hex(0xe85888) : hex(0x6878d8));
    } else if (zone == 3) {  // ネオン
        const Color c = (t / 20 + static_cast<int>(h)) % 5 ? hex(0x60f0e0) : hex(0x306870);
        s.rect(x + 2, y + 5, 12, 6, c), s.hline(x + 5, y + 8, 6, hex(0xff70c0));
    } else {  // ふるい しゃしん
        s.fillRect(x + 2, y + 4, 5, 6, hex(0x5c3828)), s.fillRect(x + 3, y + 5, 3, 4, hex(0xe8dcc0)), s.fillRect(x + 9, y + 5, 5, 6, hex(0x5c3828)), s.fillRect(x + 10, y + 6, 3, 4, hex(0xc8b088));
    }
}

inline void drawTile(Screen& s, const Game& g, int mx, int my, int x, int y, int t) {
    const Theme& th = theme(g.floor);
    const Tile k = g.at(mx, my);
    if (k == Wall) {
        const bool face = g.at(mx, my + 1) != Wall;
        if (!face) {
            s.fillRect(x, y, 16, 16, th.top);
            const Color e = mix(th.top, th.trim, 5);
            if (g.at(mx, my - 1) != Wall) s.hline(x, y, 16, e);
            if (g.at(mx - 1, my) != Wall) s.vline(x, y, 16, e);
            if (g.at(mx + 1, my) != Wall) s.vline(x + 15, y, 16, e);
            return;
        }
        s.fillRect(x, y, 16, 16, th.face);
        s.hline(x, y, 16, mix(th.face, paper, 8));
        for (int i = 0; i < 16; i += 4) s.vline(x + i, y + 3, 8, mix(th.face, th.base, 4));
        s.fillRect(x, y + 1, 16, 2, th.trim);
        s.fillRect(x, y + 11, 16, 5, th.base);
        s.hline(x, y + 11, 16, mix(th.base, paper, 5));
        // へやの うえの かべは コーナーの いろの かんばん
        if (const int c = cornerAt(g, mx, my + 1); c >= 0) {
            s.fillRect(x, y + 1, 16, 4, accent(c)), s.hline(x, y + 4, 16, mix(accent(c), ink, 6));
            if (mx % 3 == 1) s.fillRect(x + 3, y + 2, 10, 1, paper);
            if (mx % 3 == 0 && g.floor < kRoof) wallDecor(s, zoneOf(g.floor), x, y, t, grain(mx, my));
        } else if (grain(mx, my) % 7 == 0) {  // ポスター
            s.fillRect(x + 4, y + 3, 8, 7, paper);
            s.fillRect(x + 5, y + 4, 6, 3, grain(my, mx) % 2 ? th.g1 : th.g2);
            s.hline(x + 5, y + 8, 5, ink);
        }
        return;
    }
    // へやの ゆかは コーナーの カーペット。つうろは うすい いろ
    const int corner = cornerAt(g, mx, my);
    const Color plain = (mx + my) % 2 ? th.a : th.b;
    const Color fa = corner == StaffRoom ? ((mx + my) % 2 ? hex(0xa8b0a0) : hex(0x98a090)) : corner >= 0 ? mix(plain, accent(corner), (mx + my) % 2 ? 5 : 4) : plain;
    s.fillRect(x, y, 16, 16, fa);
    s.hline(x, y + 15, 16, mix(fa, th.base, 3));
    s.vline(x + 15, y, 16, mix(fa, th.base, 3));
    s.pset(x + 2, y + 2, mix(fa, paper, 9));
    s.pset(x + 3, y + 2, mix(fa, paper, 9));
    if (g.at(mx, my - 1) == Wall || g.at(mx, my - 1) == Shelf) s.blendRect(x, y, 16, 3, ink, 5);
    if (g.saleRoom >= 0 && g.roomAt(mx, my) == g.saleRoom && k == Floor) {  // セールの あかい マット
        s.fillRect(x + 1, y + 1, 14, 14, (mx + my) % 2 ? red : hex(0xf8c0a8));
    }
    switch (k) {
        case Shelf: {
            s.fillRect(x, y + 13, 16, 3, mix(fa, ink, 7));
            fixture(s, cornerAt(g, mx, my), x, y, mx, my, t, th.shelf);
            break;
        }
        case Stairs: {
            s.fillRect(x, y, 16, 16, hex(0x303850));
            for (int i = 0; i < 4; ++i) {
                const int yy = y + 15 - (i * 4 + t / 6 % 4);
                if (yy >= y) s.hline(x + 3, yy, 10, hex(0xb8c4d8));
                if (yy - 1 >= y) s.hline(x + 3, yy - 1, 10, hex(0x707c98));
            }
            s.fillRect(x, y, 3, 16, red);
            s.fillRect(x + 13, y, 3, 16, red);
            s.vline(x + 1, y, 16, hex(0xffa898));
            const int yy = y - 2 + (t / 12 % 2);
            for (int i = 0; i < 4; ++i) s.hline(x + 7 - i, yy + i, 2 + i * 2, gold);
            s.fillRect(x + 6, yy + 4, 4, 3, gold);
            break;
        }
        case Wet: {
            const Color w = hex(0x68b0e8);
            s.blendRect(x, y, 16, 16, w, 9);
            const int k2 = (static_cast<int>(grain(mx, my) % 16) + t / 10) % 16;
            s.hline(x + 2 + k2 % 9, y + 4, 4, paper);
            s.hline(x + 9 - k2 % 8, y + 11, 5, mix(w, paper, 9));
            break;
        }
        case BeltD: case BeltU: case BeltL: case BeltR: {
            const int d = k - BeltD;
            s.fillRect(x, y, 16, 16, hex(0x505870));
            for (int i = 0; i < 2; ++i) {
                const int o = (i * 8 + t / 3) % 16;
                for (int j = 0; j < 4; ++j)
                    for (int e = -1; e <= 1; e += 2) {
                        const int along = (o + 4 - j + 16) % 16, side = 7 + (e > 0) + e * j;
                        const int a = d == 3 ? along : d == 2 ? 15 - along : side, b = d == 0 ? along : d == 1 ? 15 - along : side;
                        s.fillRect(x + a, y + b, 1, 1, gold);
                    }
            }
            if (d >= 2) s.hline(x, y, 16, ink), s.hline(x, y + 15, 16, ink);
            else s.vline(x, y, 16, ink), s.vline(x + 15, y, 16, ink);
            break;
        }
        case Spot: attraction(s, zoneOf(g.floor), x, y, t); break;
        case Left: keepsake(s, x, y, t); break;
        case Fit:
            s.fillRect(x, y - 2, 16, 18, hex(0x603c70));
            for (int i = 0; i < 16; i += 2) s.vline(x + i, y + 2, 12, i % 4 ? hex(0xe05878) : hex(0xb03860));
            s.fillRect(x, y - 1, 16, 2, gold);
            s.fillRect(x + 6, y + 4, 4, 11, hex(0x30183c));
            break;
        case Shock: {
            const bool on = g.shockOn(), soon = g.shockSoon();
            const Color c = on ? hex(0xfff080) : soon ? hex(0xe8b830) : hex(0x485470);
            s.fillRect(x + 1, y + 1, 14, 14, hex(0x303a50));
            s.rect(x + 1, y + 1, 14, 14, c);
            for (int i = 0; i < 8; ++i) s.fillRect(x + 7 + (i < 4 ? 2 - i / 2 : 3 - (i - 4) / 2) - (i < 4 ? 0 : 1), y + 4 + i, 2, 1, c);
            if (on && t % 6 < 3) s.rect(x + 3, y + 3, 10, 10, paper);
            break;
        }
        default: break;
    }
    if (g.floor >= kRoof && k == Floor && grain(mx, my) % 11 == 0) s.blendRect(x + 3, y + 3, 10, 10, th.g3, 3);
}

inline void bar(Screen& s, int x, int y, int w, int v, int most, Color c) {
    s.fillRect(x, y, w, 7, ink);
    s.rect(x, y, w, 7, dim);
    const int n = most > 0 ? std::clamp(v * (w - 2) / most, v > 0 ? 1 : 0, w - 2) : 0;
    s.fillRect(x + 1, y + 1, n, 5, c);
    s.hline(x + 1, y + 1, n, mix(c, paper, 8));
}

inline void minimap(Screen& s, const Game& g, int ox, int oy, int z, int t, bool big) {
    for (int b = 0; b < kMap; ++b)
        for (int a = 0; a < kMap; ++a) {
            if (!g.known[Game::id(a, b)]) continue;
            const Tile k = g.at(a, b);
            if (k == Wall) continue;
            const int cn = cornerAt(g, a, b);
            const Color c = k == Stairs ? gold : k == Shelf ? hex(0x685878) : k == Spot ? hex(0xff88b0) : k == Left ? paper : g.roomAt(a, b) == kHall ? hex(0x7088c0) : cn >= 0 ? mix(accent(cn), paper, 5) : hex(0xa8c0f0);
            if (big || k == Stairs) s.fillRect(ox + a * z, oy + b * z, z, z, c);
            else s.blendRect(ox + a * z, oy + b * z, z, z, c, 9);
        }
    for (auto& d : g.drops)
        if (g.known[Game::id(d.x, d.y)]) s.fillRect(ox + d.x * z, oy + d.y * z, z, z, mint);
    if (g.shopX >= 0 && g.known[Game::id(g.shopX, g.shopY)]) s.fillRect(ox + g.shopX * z, oy + g.shopY * z, z, z, hex(0xf08830));
    for (auto& f : g.foes) {
        if (!g.visible(f.x, f.y)) continue;
        const bool fake = f.kind == Jack && !f.state;
        s.fillRect(ox + f.x * z, oy + f.y * z, z, z, fake ? mint : red);
    }
    if (t % 20 < 14) s.fillRect(ox + g.x * z, oy + g.y * z, z, z, paper);
}

// あしもとの まるい ひかり。はなれるほど よるの いろに する
inline void lighting(Screen& s, bool roof, bool blackout = false) {
    static constexpr int bayer[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
    static const std::vector<uint8_t> level = [] {
        std::vector<uint8_t> v(static_cast<size_t>(kScreenW * kViewH));
        for (int y = 0; y < kViewH; ++y)
            for (int x = 0; x < kScreenW; ++x) {
                const float dx = static_cast<float>(x - kMeX - 8), dy = static_cast<float>(y + kTop - kMeY - 8);
                const float d = std::sqrt(dx * dx + dy * dy);
                const float k = std::clamp((d - 42.f) / 90.f, 0.f, 1.f) * 5.f;
                v[static_cast<size_t>(y * kScreenW + x)] = static_cast<uint8_t>(k * 2.f + static_cast<float>(bayer[y & 3][x & 3]) / 16.f);
            }
        return v;
    }();
    for (int y = 0; y < kViewH; ++y)
        for (int x = 0; x < kScreenW; ++x) {
            const int k = level[static_cast<size_t>(y * kScreenW + x)];
            if (k) s.pset(x, y + kTop, mix(s.get(x, y + kTop), night, roof ? k / 2 : blackout ? std::min(15, k * 2 + 2) : k));
        }
}

inline void hud(Screen& s, const Game& g, int t) {
    s.fillRect(0, 0, 240, kTop, ink);
    s.hline(0, kTop - 1, 240, dusk);
    const std::string f = (g.floor == kRoof ? "R" : std::to_string(g.floor)) + "F";
    s.text(4, 3, f, gold);
    s.text(24, 3, floorNames[g.floor], paper);
    const std::string c = std::to_string(g.coins);
    s.text(236 - Screen::textWidth(c), 3, c, gold);
    if (!g.party.empty()) {
        const std::string p = std::to_string(g.party.size()) + "/" + std::to_string(kTeam + g.cart);
        s.text(166 - Screen::textWidth(p), 3, p, mint);
        s.fillRect(130, 5, 7, 4, mint), s.pset(131, 10, mint), s.pset(135, 10, mint), s.pset(137, 4, mint);
    }
    const int cx = 236 - Screen::textWidth(c) - 9;
    s.fillRect(cx + 1, 4, 5, 6, gold), s.fillRect(cx, 5, 7, 4, gold), s.fillRect(cx + 3, 5, 1, 4, hex(0xb07020));
    s.text(4, 16, "Lv" + std::to_string(g.level + 1), sky);
    const bool low = g.hp * 4 <= g.maxHp;
    const std::string h = std::to_string(g.hp) + "/" + std::to_string(g.maxHp);
    s.text(40, 16, h, low && t % 30 < 15 ? red : paper);
    bar(s, 98, 16, 58, g.hp, g.maxHp, low ? red : g.hp * 2 <= g.maxHp ? gold : hex(0x58c868));
    // ねむけ: つきの マークと むらさきの ゲージ
    const Color z = g.sleepy >= 700 && t % 30 < 15 ? paper : hex(0xb890f8);
    s.text(162, 16, "ねむけ", z);
    bar(s, 189, 16, 47, g.sleepy, 1000, g.sleepy >= 900 ? red : hex(0x9868e0));
}

// p256 = うごきの すすみぐあい (0〜256)、since = こうどうしてからの フレーム
inline bool walkBob(int t) { return t / 6 % 2; }
inline void field(Screen& s, const Game& g, const std::vector<Live>& live, int t, int p256, int since) {
    auto slide = [&](int from, int to) { return from * 16 + (to - from) * 16 * p256 / 256; };
    int shake = 0;
    for (auto& l : live)
        if (l.f.type == Fx::Shake && t >= l.t0 && t < l.t0 + 12) shake = (t % 4 < 2 ? 2 : -2);
    const int camX = slide(g.ox, g.x) - kMeX + shake, camY = slide(g.oy, g.y) - kMeY;
    s.fillRect(0, kTop, 240, kViewH, night);
    if (g.floor >= kRoof) {  // おくじょうの よぞらと まちの あかり
        s.gradientV(0, kTop, 240, kViewH, hex(0x101040), hex(0x503878));
        for (int i = 0; i < 50; ++i) s.pset(i * 73 % 240, kTop + i * 41 % 200, (i + t / 20) % 5 ? sky : paper);
    }
    const int bx = (camX >= 0 ? camX : camX - 15) / 16, by = (camY + kTop >= 0 ? camY + kTop : camY + kTop - 15) / 16;
    for (int my = by; my <= by + 14; ++my)
        for (int mx = bx; mx <= bx + 16; ++mx) {
            if (!Game::in(mx, my) || !g.known[Game::id(mx, my)]) continue;
            if (g.floor >= kRoof && g.at(mx, my) == Wall && g.at(mx, my + 1) == Wall && !g.visible(mx, my)) continue;
            const int x = mx * 16 - camX, y = my * 16 - camY;
            drawTile(s, g, mx, my, x, y, t);
            if (!g.visible(mx, my)) s.blendRect(x, y, 16, 16, night, 7);
        }
    if (g.lair && g.known[Game::id(g.rooms[0].x, g.rooms[0].y)]) {  // ぬしの まの じゅうたん
        const Room& r = g.rooms[0];
        const int n = nushiOn(g.floor);
        for (int b = 0; b < r.h; ++b)
            for (int a = 0; a < r.w; ++a) {
                const int x = (r.x + a) * 16 - camX, y = (r.y + b) * 16 - camY, dx = std::abs(a - r.w / 2), dy = std::abs(b - r.h / 2);
                if (!g.open(r.x + a, r.y + b) || g.at(r.x + a, r.y + b) == Stairs) continue;
                if (n == 0 && (a + b) % 2) s.blendRect(x, y, 16, 16, hex(0xf07890), 5);
                if (n == 1) s.hline(x, y + 4, 16, hex(0x8898c0)), s.hline(x, y + 11, 16, hex(0x8898c0)), s.vline(x + 4, y, 16, hex(0x8898c0)), s.vline(x + 11, y, 16, hex(0x8898c0));
                if (n == 2 && dx <= 1) s.blendRect(x, y, 16, 16, hex(0xb02858), 10);
                if (n == 3) s.rect(x, y, 16, 16, (a * 3 + b * 5 + t / 16) % 7 ? hex(0x506890) : hex(0x70e8e0));
                if (n == 4 && (dx + dy) % 2) s.blendRect(x, y, 16, 16, (dx + dy) % 4 == 1 ? hex(0xf0c040) : hex(0xe05870), 5);
            }
    }
    for (auto& d : g.danger) {
        const int x = d.x * 16 - camX, y = d.y * 16 - camY;
        s.blendRect(x + 1, y + 1, 14, 14, hex(0xff2040), d.fuse <= 1 ? (t % 8 < 4 ? 13 : 9) : (t % 16 < 8 ? 7 : 4));
        s.rect(x + 1, y + 1, 14, 14, d.fuse <= 1 ? paper : hex(0xff6070));
    }
    // ころがりメロンの とおりみち
    for (auto& f : g.foes)
        if (f.kind == Melon && f.state == 1 && g.visible(f.x, f.y))
            for (int i = 1; i <= 6; ++i) {
                const int a = f.x + DX[f.loot.plus] * i, b = f.y + DY[f.loot.plus] * i;
                if (!g.open(a, b)) break;
                s.blendRect(a * 16 - camX + 2, b * 16 - camY + 2, 12, 12, gold, t % 16 < 8 ? 8 : 4);
            }
    if (g.kid == 1 && g.visible(g.kidX, g.kidY)) {
        const int x = g.kidX * 16 - camX, y = g.kidY * 16 - camY;
        s.blendRect(x + 3, y + 13, 10, 3, hex(0x8040e0), 9), s.blit(art::kid(), x + 3, y + 3 - t / 16 % 2);
        s.text(x + 5, y - 7 - t / 12 % 2, "？", gold, ink);
    }
    for (auto& d : g.drops) {
        if (!g.known[Game::id(d.x, d.y)]) continue;
        const int x = d.x * 16 - camX, y = d.y * 16 - camY;
        s.blendRect(x + 3, y + 12, 10, 2, ink, 7);
        s.blit(art::icon(d.item.kind), x + 2, y + 1);
        if (!g.visible(d.x, d.y)) s.blendRect(x, y, 16, 16, night, 6);
    }
    struct Body { int y; const Foe* f; int what; };
    std::vector<Body> order;
    for (size_t i = 0; i < g.party.size(); ++i)
        if (g.active(i) && g.party[i].x >= 0) order.push_back({slide(g.party[i].oy, g.party[i].y), nullptr, 10 + static_cast<int>(i)});
    for (auto& f : g.foes)
        if (g.visible(f.x, f.y) || g.visible(f.ox, f.oy)) order.push_back({slide(f.oy, f.y), &f, 0});
    order.push_back({slide(g.oy, g.y), nullptr, 1});
    if (g.shopX >= 0 && g.visible(g.shopX, g.shopY)) order.push_back({g.shopY * 16, nullptr, 2});
    std::sort(order.begin(), order.end(), [](auto& a, auto& b) { return a.y < b.y; });
    auto bump = [&](int dir, int at, int& x, int& y) {
        const int k = since - at;
        if (dir < 0 || k < 0 || k >= 8) return;
        const int n = k < 4 ? k * 2 : (8 - k) * 2;
        x += DX[dir] * n, y += DY[dir] * n;
    };
    auto shadow = [&](int x, int y, int w) { s.blendRect(x + 8 - w / 2, y + 13, w, 3, ink, 6); };
    for (auto& o : order) {
        if (o.what >= 10) {
            const Ally& a = g.party[static_cast<size_t>(o.what - 10)];
            int x = slide(a.ox, a.x) - camX, y = slide(a.oy, a.y) - camY - 2;
            bump(a.lunge, a.lungeAt, x, y);
            s.blendRect(x + 1, y + 13, 14, 4, mint, 9);  // なかまの しるしは みどりの わ
            const bool full = g.ready(static_cast<size_t>(o.what - 10));
            s.blit(art::pal(a.kind, a.shiny), x, y - ((t / 10 + o.what) % 2));
            if (full && t % 30 < 20) s.text(x + 4, y - 9, "♪", gold, ink);
            if (a.hp < g.allyMax(a)) {
                s.fillRect(x + 1, y + 16, 14, 3, ink);
                s.fillRect(x + 2, y + 17, std::max(1, a.hp * 12 / g.allyMax(a)), 1, mint);
            }
            continue;
        }
        if (o.what == 2) {
            const int x = g.shopX * 16 - camX, y = g.shopY * 16 - camY;
            shadow(x, y, 14);
            s.blit(art::keeper(), x, y - 2 - (t / 24 % 2));
            continue;
        }
        if (!o.f) {
            int x = slide(g.ox, g.x) - camX, y = slide(g.oy, g.y) - camY - 3;
            bump(g.lunge, 0, x, y);
            shadow(x, y + 3, 10);
            if (g.kid == 2 && g.phase == Phase::Play) {  // てを つないだ まいごの かげ
                const int kx = x + (g.face == 2 ? 10 : -7), ky = y + 6 - (walkBob(t) ? 1 : 0);
                s.blit(art::kid(), kx, ky);
            }
            const int pose = g.face == 0 ? 0 : g.face == 1 ? 1 : 2;
            const bool walk = p256 < 256 && (g.ox != g.x || g.oy != g.y);
            if (g.phase == Phase::Dead) {
                BlitOpts b;
                b.solid = kClear;
                s.blit(art::hero(0, 0), x, y + 2, b);
                s.text(x + 14, y - 6 - t / 10 % 4, "Z", sky, ink);
                continue;
            }
            BlitOpts b;
            b.flipX = g.face == 3;
            if (g.hidden) {  // ふろしきを かぶる
                s.blit(art::icon(Cloth), x + 2, y + 3);
                if (g.hidden < 5 && t % 10 < 5) s.blit(art::hero(pose, 0), x, y, b);
                continue;
            }
            if (g.giant) {  // ロボむしゃ
                if (g.giant < 4 && t % 8 < 4) s.blit(art::hero(pose, 0), x, y, b);
                else s.blit(art::foe(Armor), x - 16, y - 31, {b.flipX, 3, kClear}), s.blit(art::foe(Robot), x, y - 14, {false, 1, kClear});
                continue;
            }
            s.blit(art::hero(pose, walk ? t / 4 : t / 24), x, y - (walk && t % 8 < 4 ? 1 : 0), b);
            if (g.hand >= 0 && pose != 1) {
                static constexpr int hx[4] = {9, 0, -6, 10};
                s.blit(art::icon(g.bag[static_cast<size_t>(g.hand)].kind), x + hx[g.face], y + 5, {g.face == 2, 1, kClear});
            }
            if (g.held) s.text(x + 4, y - 9, "！", red, ink);
            continue;
        }
        const Foe& f = *o.f;
        int x = slide(f.ox, f.x) - camX, y = slide(f.oy, f.y) - camY - 2;
        bump(f.lunge, f.lungeAt, x, y);
        if (f.kind == Jack && !f.state) {
            s.blendRect(x + 3, y + 14, 10, 2, ink, 7);
            s.blit(art::icon(f.loot.kind), x + 2, y + 3);
            continue;
        }
        const bool awake = f.how == Awake;
        const int bob = awake && f.kind != Mannequin ? ((t + f.x * 7) / 12 % 2) : 0;
        if (f.kind >= Cake) {
            const bool copy = Game::copy(f);
            const int pose = f.kind == Cake ? (f.hp * 5 + g.foeMaxHp(f) - 1) / std::max(1, g.foeMaxHp(f)) : f.kind == Bride ? copy : f.loot.plus;
            const Sprite& a = art::nushi(f.kind, pose);
            if (!copy) s.blendRect(x - 6, y + 11, 28, 7, ink, 9), s.blendRect(x - 3, y + 10, 22, 9, ink, 5);
            const int jig = f.kind == Train && f.state % 10 ? t % 4 / 2 : 0;
            s.blit(a, x + 8 - a.w / 2 + jig, y + 17 - a.h - (awake && f.kind != Cake ? t / 14 % 2 : 0) - (copy ? 3 : 0), {(f.kind == Train || f.kind == Pony) && f.dir == 3, 1, kClear});
            if (f.kind == Train && awake) for (int i = 0; i < 3; ++i) s.blendRect(x - 2 + i * 3 + t / 6 % 3, y - 18 - i * 5 - t / 6 % 4, 5, 4, paper, 9 - i * 2);
            if (!awake) for (int i = 0; i < 3; ++i) s.text(x - 4 + i * 9, y - 16 + (t / 8 + i) % 3, "★", gold, ink);
            continue;
        }
        if (f.kind == Boss) {
            s.blendRect(x - 8, y + 10, 32, 6, ink, 7);
            const int bx2 = x - 8, by2 = y - 17;
            s.blit(art::bossArt(), bx2, by2);
            const float a = std::sin(static_cast<float>(t) * .09f) * 6.f;  // ふりこ
            for (int i = 0; i < 4; ++i) s.pset(bx2 + 16 + static_cast<int>(a * static_cast<float>(i) / 4.f), by2 + 24 + i, gold);
            s.fillRect(bx2 + 15 + static_cast<int>(a), by2 + 26, 3, 2, gold);
            if (!awake) s.text(x + 4, by2 - 8, "★", gold, ink);
            continue;
        }
        s.blendRect(x + 1, y + 13, 14, 4, hex(0x8040e0), 9 + t / 8 % 3);  // ざんぞうは むらさきの かげ
        BlitOpts b;
        b.flipX = f.dir == 3 && (f.kind == Heel || f.kind == Vacuum || f.kind == Shrimp);
        s.blit(art::pal(f.kind, f.shiny), x + (f.how == Dance ? (t / 6 % 2 ? 2 : -2) : 0), y - bob, b);
        if (f.shiny)
            for (int i = 0; i < 3; ++i) s.text(x + static_cast<int>(grain(i, t / 9) % 16) - 2, y + static_cast<int>(grain(t / 9, i) % 14) - 4, i ? "・" : "☆", i ? paper : gold);
        if (f.how == Sleep) s.text(x + 9, y - 6 - (t / 14 % 3), "Z", sky, ink);
        if (f.how == Dizzy) s.text(x + 1 + (t / 6 % 3) * 3, y - 7, "★", gold, ink);
        if (f.how == Dance) s.text(x + 9, y - 6 - (t / 8 % 3), "♪", hex(0xff98b8), ink);
        const int most = g.foeMaxHp(f);
        if (f.hp < most) {
            s.fillRect(x + 1, y + 16, 14, 3, ink);
            s.fillRect(x + 2, y + 17, std::max(1, f.hp * 12 / most), 1, red);
        }
        if (f.loot.kind != None && f.kind == Hanger) s.blit(art::icon(f.loot.kind), x + 2, y - 12);
    }
    lighting(s, g.floor >= kRoof, g.event == Blackout);
    if (g.sleepy >= 700) {  // まぶたが おりてくる
        const int h = (g.sleepy - 700) * 30 / 300 + (t / 20 % 6 < 1 ? 5 : 0);
        s.blendRect(0, kTop, 240, h, night, 11), s.blendRect(0, kTop + kViewH - h, 240, h, night, 11);
    }
    for (auto& l : live) {
        const int k = t - l.t0;
        const int x = l.f.x * 16 - camX, y = l.f.y * 16 - camY;
        if (k < 0) continue;
        if (l.f.type == Fx::Pop && k < 28) {
            static constexpr Color tones[] = {hex(0xfff8ee), hex(0xff5858), hex(0x80f098), hex(0xffd848), hex(0x88c8ff)};
            const int w = Screen::textWidth(l.f.text);
            s.text(x + 8 - w / 2, y - 4 - std::min(k, 10), l.f.text, tones[l.f.tone], ink);
        } else if (l.f.type == Fx::Poof && k < 14) {
            for (int i = 0; i < 6; ++i) {
                const float a = static_cast<float>(i) * 1.047f;
                const int r = 2 + k, q = std::max(1, 5 - k / 3);
                s.fillRect(x + 7 + static_cast<int>(std::cos(a) * static_cast<float>(r)), y + 7 + static_cast<int>(std::sin(a) * static_cast<float>(r)), q, q, i % 2 ? paper : gold);
            }
        } else if (l.f.type == Fx::Blast && k < 14) {
            const int r = std::min(8, 2 + k);
            s.blendRect(x + 8 - r, y + 8 - r, r * 2, r * 2, k < 5 ? paper : hex(0xff8030), 14 - k);
        } else if (l.f.type == Fx::Fire && k < 22) {
            for (int i = 0; i < 7; ++i) {
                const int a = x + static_cast<int>(grain(l.f.x * 9 + i, l.f.y) % 13), b = y + 12 - k * (2 + i % 3) / 4, q = std::max(1, 6 - k / 4);
                s.fillRect(a, b, q, q, k < 5 ? paper : k < 11 ? gold : k < 17 ? hex(0xff8030) : red);
            }
        } else if (l.f.type == Fx::Heart && k < 26) {
            for (int i = 0; i < 3; ++i) {
                const int a = x + 1 + i * 5 + (k / 4 + i) % 2, b = y + 6 - k / 2 - i * 3;
                s.fillRect(a, b, 2, 2, hex(0xff88b0)), s.fillRect(a + 3, b, 2, 2, hex(0xff88b0)), s.fillRect(a, b + 2, 5, 1, hex(0xff88b0)), s.fillRect(a + 1, b + 3, 3, 1, hex(0xff88b0)), s.pset(a + 2, b + 4, hex(0xff88b0));
            }
        } else if (l.f.type == Fx::Shot) {
            const int far = std::abs(l.f.x2 - l.f.x) + std::abs(l.f.y2 - l.f.y), len = 4 + far * 2;
            if (k > len) continue;
            const int a = x + (l.f.x2 - l.f.x) * 16 * k / len, b = y + (l.f.y2 - l.f.y) * 16 * k / len;
            if (l.f.tone >= 0) s.blit(art::icon(l.f.tone), a + 2, b - 2);
            else
                for (int i = 0; i < 12; ++i) s.fillRect(a + static_cast<int>(grain(i, t) % 14), b + static_cast<int>(grain(t, i) % 14), 2, 1, i % 2 ? paper : ink);
        } else if (l.f.type == Fx::White && k < 10) {
            s.blendRect(0, kTop, 240, kViewH, hex(0xffffff), 14 - k);
        }
    }
    if (const Foe* b = g.boss()) {
        s.text(6, kTop + 5, breeds[b->kind].name, paper, ink);
        bar(s, 76, kTop + 5, 158, b->hp, g.foeMaxHp(*b), hex(0xe050a0));
    } else if (g.floor < kRoof && !g.lair) {
        minimap(s, g, 166, kTop + 2, 2, t, false);
    }
}

// メッセージと なかまの まど
inline void messages(Screen& s, const Game& g, int fresh, int t) {
    s.fillRect(0, kMsgY, 240, 52, ink);
    s.hline(0, kMsgY, 240, dusk);
    const int n = static_cast<int>(g.log.size()), from = std::max(0, n - 3);
    for (int i = from; i < n; ++i) s.text(5, kMsgY + 3 + (i - from) * 10, g.log[static_cast<size_t>(i)], i >= fresh ? paper : dim);
    for (int i = 0; i < kTeam; ++i) {
        const int x = 1 + i * 80, y = 268;
        const auto k = static_cast<size_t>(i);
        if (k >= g.party.size()) {
            s.rect(x, y, 78, 19, navy);
            continue;
        }
        const Ally& a = g.party[k];
        const bool full = g.ready(k);
        s.fillRect(x, y, 78, 19, full ? hex(0x4c3c18) : navy);
        s.rect(x, y, 78, 19, full && t % 24 < 14 ? gold : dusk);
        BlitOpts o;
        if (a.tired) o.solid = dusk;
        s.blit(art::pal(a.kind, a.shiny), x + 2, y + 1, o);
        for (int q = 0; q < a.star; ++q) s.fillRect(x + 21 + q * 5, y + 2, 3, 3, gold);
        if (a.tired) s.text(x + 22, y + 8, "へとへと", dim);
        else {
            s.fillRect(x + 20, y + 7, 55, 3, ink), s.fillRect(x + 20, y + 7, 55 * std::min(a.hp, g.allyMax(a)) / g.allyMax(a), 3, mint);
            s.fillRect(x + 20, y + 12, 55, 4, ink), s.fillRect(x + 20, y + 12, 55 * a.charge / talents[a.kind].turns, 4, full ? gold : hex(0x9868e0));
        }
    }
}

// ふきだし。x, y = はなしている こ の あたま
inline void bubble(Screen& s, int x, int y, std::string_view m) {
    const int w = Screen::textWidth(m) + 8, a = std::clamp(x - w / 2, 2, 238 - w), b = std::max(kTop + 2, y - 18);
    s.roundRect(a, b, w, 14, paper, ink);
    s.fillRect(x - 1, b + 13, 3, 1, paper), s.fillRect(x, b + 14, 2, 2, paper);
    s.text(a + 4, b + 3, m, ink);
}

// わざの カットイン。k = はじまってからの フレーム
inline void cutin(Screen& s, const Game& g, int k) {
    if (g.hold <= 0 || k < 0 || k >= g.hold) return;
    const bool big = g.cutB >= 0;
    const int open = std::min({k * 14, (g.hold - k) * 14, big ? 104 : 46});
    const int cy = kTop + 104;
    if (big) s.blendRect(0, kTop, 240, kViewH, night, 12);
    s.fillRect(0, cy - open, 240, open * 2, big ? hex(0x8c1848) : navy);
    for (int i = 0; i < 26; ++i) {  // ながれる せん
        const int y = cy - open + static_cast<int>(view::grain(i, 5) % static_cast<unsigned>(std::max(1, open * 2)));
        const int x = 240 - (k * (9 + i % 7) + i * 37) % 330;
        s.hline(x, y, 40 + i % 30, big ? (i % 2 ? hex(0xf06040) : gold) : dusk);
    }
    s.hline(0, cy - open, 240, gold), s.hline(0, cy + open, 240, gold);
    auto shiny = [&](int kind) {
        for (auto& a : g.party)
            if (a.kind == kind) return a.shiny;
        return 0;
    };
    if (open < 40) return;
    if (big) {
        const int in = std::max(0, 14 - k) * 14;
        s.blit(art::pal(g.cutA, shiny(g.cutA)), 14 - in, cy - 74 + (k / 3 % 2), {false, 6, kClear});
        s.blit(art::pal(g.cutB, shiny(g.cutB)), 130 + in, cy - 74 - (k / 3 % 2), {true, 6, kClear});
        if (k > 14) {
            const int z = 2;
            mid(s, cy + 34 + (k < 18 ? (18 - k) * 4 : 0), "がったいわざ", paper);
            mid(s, cy + 50, g.cutName, gold, Screen::textWidth(g.cutName) * z > 236 ? 1 : z);
        }
    } else {
        s.blit(art::pal(g.cutA, shiny(g.cutA)), 10 - std::max(0, 6 - k) * 16, cy - 32, {false, 4, kClear});
        const int z = Screen::textWidth(g.cutName) * 2 > 150 ? 1 : 2;
        s.bigText(84, cy - 4 * z - 8, g.cutName, gold, ink, z);
        if (k > 5) s.text(84, cy + 12, std::string("「") + cast[g.cutA].shout + "」", paper, ink);
    }
}

// よるの デパート (タイトル・おはなし)。lights = まどの あかり、dawn = 0〜16
inline void facade(Screen& s, int t, int dawn, int lamp = 0) {
    s.gradientV(0, 0, 240, 288, mix(hex(0x0c1038), hex(0x78b8f0), dawn), mix(hex(0x483878), hex(0xffd0a0), dawn));
    if (dawn < 10)
        for (int i = 0; i < 60; ++i) s.pset(i * 97 % 240, i * 53 % 150, (i + t / 16) % 7 ? hex(0x9098d0) : paper);
    if (dawn < 8) {
        for (int y = -13; y <= 13; ++y)
            for (int x = -13; x <= 13; ++x)
                if (x * x + y * y < 170 && (x + 6) * (x + 6) + (y + 4) * (y + 4) > 120) s.pset(204 + x, 32 + y, hex(0xfff0b0));
    } else {
        for (int y = -20; y <= 20; ++y)
            for (int x = -20; x <= 20; ++x)
                if (x * x + y * y < 400) s.pset(200 + x, 90 + y, hex(0xfff0a0));
    }
    for (int i = 0; i < 9; ++i) {  // とおくの まち
        const int h = 40 + static_cast<int>(grain(i, 3) % 50);
        s.fillRect(i * 28 - 4, 270 - h, 26, h, mix(hex(0x1c1c50), hex(0x8898c8), dawn));
    }
    const Color wall = mix(hex(0x3c3470), hex(0xe8c8a8), dawn), edge = mix(hex(0x5c509c), hex(0xfff0d8), dawn);
    s.fillRect(42, 104, 156, 166, wall);
    s.fillRect(36, 98, 168, 8, edge);
    s.rect(36, 98, 168, 8, ink);
    // おくじょうの かんらんしゃ
    for (int i = 0; i < 8; ++i) {
        const float a = static_cast<float>(i) * .785f + static_cast<float>(t) * .004f;
        const int x = 170 + static_cast<int>(std::cos(a) * 17.f), y = 78 + static_cast<int>(std::sin(a) * 17.f);
        for (int j = 0; j < 17; ++j) s.pset(170 + (x - 170) * j / 17, 78 + (y - 78) * j / 17, edge);
        s.fillRect(x - 2, y - 2, 5, 5, i % 2 ? red : gold);
    }
    for (int i = 0; i < 20; ++i) s.pset(170 - i / 2, 78 + i, edge), s.pset(170 + i / 2, 78 + i, edge);
    s.fillRect(60, 82, 40, 16, mix(hex(0x5c509c), hex(0xd0a080), dawn));  // おおどけいの とう
    s.fillRect(56, 60, 48, 24, mix(hex(0x6c5cac), hex(0xe0b898), dawn));
    for (int y = -9; y <= 9; ++y)
        for (int x = -9; x <= 9; ++x)
            if (x * x + y * y < 84) s.pset(80 + x, 71 + y, hex(0xfff4d0));
    s.vline(80, 64, 8, ink), s.vline(81, 64, 8, ink);
    for (int i = 0; i < 5; ++i) s.pset(80 - i, 71 - i, ink);
    for (int f = 0; f < 6; ++f) {
        const int y = 112 + f * 22;
        s.hline(42, y + 18, 156, edge);
        for (int i = 0; i < 8; ++i) {
            const unsigned h = grain(i + 11, f * 7 + t / 110 * ((i + f) % 5 == 0));
            const bool on = dawn < 8 && h % 5 < 2;
            const int x = 49 + i * 18;
            s.fillRect(x, y, 14, 14, on ? hex(0xffe090) : mix(hex(0x241c50), hex(0x98c0e0), dawn));
            s.vline(x + 6, y, 14, wall);
            if (on && h % 3 == 0) {  // なにかが うごいた…?
                const int hx = x + 3 + static_cast<int>((h / 7 + static_cast<unsigned>(t / 26)) % 6);
                s.fillRect(hx, y + 6, 5, 8, ink), s.fillRect(hx + 1, y + 4, 1, 3, ink), s.fillRect(hx + 3, y + 4, 1, 3, ink);
            }
        }
    }
    s.fillRect(100, 246, 40, 24, hex(0x241c50));  // しまった シャッター
    for (int i = 0; i < 24; i += 3) s.hline(100, 246 + i, 40, hex(0x8088b0));
    for (int i = 0; i < 12; ++i) s.fillRect(92 + i * 5, 238, 5, 8, i % 2 ? red : paper);
    s.fillRect(0, 270, 240, 18, mix(hex(0x141230), hex(0x788098), dawn));
    // ちいさな おみせ
    s.fillRect(4, 238, 32, 32, hex(0x584038)), s.fillRect(1, 232, 38, 7, lamp ? red : hex(0x483850));
    s.fillRect(8, 243, 14, 14, lamp ? hex(0xffe090) : ink), s.fillRect(25, 246, 8, 24, hex(0x302028));
}

}  // namespace uri::depart::view
