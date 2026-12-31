// けしき と マスの 絵。ほしごとに 色を かえて、プログラムで ドットを うつ
#pragma once
#include <cmath>
#include <cstdint>

#include "art.h"
#include "stage.h"

namespace uri::ray {

struct Look { Color skyTop, skyLow, far, mid, near, grass, grassHi, grassLo, dirt, dirtLo, dirtHi; };
inline constexpr Look kLooks[kWorlds] = {
    {hex(0x4AA0F0), hex(0xC8F0FF), hex(0x9CD0E8), hex(0x74C48C), hex(0x4CA868), hex(0x58C850), hex(0xA0EC70), hex(0x2C8C48), hex(0xC08858), hex(0x986040), hex(0xDCAC78)},
    {hex(0x38B8F0), hex(0xE0FCF8), hex(0x88D8E8), hex(0x40A8D8), hex(0x2888C0), hex(0xF8E098), hex(0xFFF8D0), hex(0xD8AC60), hex(0xE8C080), hex(0xC89058), hex(0xF8DCA8)},
    {hex(0x202058), hex(0x7890D8), hex(0x5868B0), hex(0x8CA4E0), hex(0xB8CCF4), hex(0xF4FAFF), hex(0xFFFFFF), hex(0xA8C8F0), hex(0x7898D8), hex(0x5070B8), hex(0xA0C0F0)},
    {hex(0x401838), hex(0xF08048), hex(0x903848), hex(0x682840), hex(0x481C38), hex(0xA8A8C0), hex(0xE0E0F0), hex(0x686888), hex(0x605470), hex(0x443850), hex(0x807498)},
    {hex(0x080820), hex(0x302860), hex(0x281C58), hex(0x382870), hex(0x1C1440), hex(0x8878E0), hex(0xC8B8FF), hex(0x5040A8), hex(0x403480), hex(0x2C2060), hex(0x5C50A8)},
    {hex(0xB0B8CC), hex(0xF0F2FA), hex(0xD4D8E6), hex(0xC4CADC), hex(0xB4BACE), hex(0xD8DCE8), hex(0xF8F8FF), hex(0x9CA4BC), hex(0xBCC2D4), hex(0x9CA2B8), hex(0xD4D8E6)},
    // 第2部: エリュシオン・ブロンテス・ラビュリントス・よるの たて
    {hex(0x8878E0), hex(0xFFD8E4), hex(0xD0B8F0), hex(0xF0B0D8), hex(0xE88CB8), hex(0x70D0A0), hex(0xB8F4C0), hex(0x38A084), hex(0xC890B0), hex(0x9C6490), hex(0xE8BCD0)},
    {hex(0x182838), hex(0x587888), hex(0x2C4858), hex(0x223A4A), hex(0x182C3C), hex(0xC89850), hex(0xF8DC90), hex(0x885828), hex(0x506478), hex(0x344658), hex(0x7890A0)},
    {hex(0x081828), hex(0x1C5060), hex(0x143848), hex(0x1C4C5C), hex(0x0E2C3C), hex(0x58B8A8), hex(0xB0F0D8), hex(0x287878), hex(0x2C5468), hex(0x1C3C50), hex(0x487C90)},
    {hex(0x08040F), hex(0x281440), hex(0x1C1030), hex(0x281848), hex(0x100820), hex(0x7048B8), hex(0xB890F8), hex(0x402470), hex(0x2C2048), hex(0x1C1430), hex(0x443468)},
};

inline uint32_t hash2(int x, int y) {
    uint32_t h = static_cast<uint32_t>(x) * 374761393u + static_cast<uint32_t>(y) * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}
inline int wrap(int v, int m) { v %= m; return v < 0 ? v + m : v; }

inline void cloud(Screen& s, int x, int y, Color hi, Color lo) {
    disc(s, x, y, 7, hi); disc(s, x + 10, y - 4, 9, hi); disc(s, x + 21, y, 7, hi);
    s.fillRect(x - 6, y + 2, 34, 5, hi); s.fillRect(x - 4, y + 5, 30, 2, lo);
}
inline void treeOfShield(Screen& s, int x, int y, Color trunk, Color a, Color b, Color c) {  // たての き
    for (int i = 0; i < 110; ++i) { const int hw = 5 + std::max(0, i - 40) / 6; s.hline(x - hw, y - 46 + i, hw * 2 + 1, trunk); }
    static constexpr int leaf[][3] = {{-26, -58, 17}, {26, -56, 17}, {0, -52, 20}, {-16, -78, 18}, {17, -78, 18}, {0, -92, 17}};
    for (auto& l : leaf) disc(s, x + l[0], y + l[1] + 2, l[2], c);
    for (auto& l : leaf) disc(s, x + l[0], y + l[1], l[2] - 1, b);
    for (auto& l : leaf) disc(s, x + l[0] - 3, y + l[1] - 4, l[2] - 8, a);
}
inline void sunflower(Screen& s, int x, int y, int size, Color stem, Color petal, Color seed) {
    s.fillRect(x, y - size * 3, size > 3 ? 2 : 1, size * 3, stem);
    disc(s, x, y - size * 3, size, petal);
    disc(s, x, y - size * 3, size / 2, seed);
}

// wide: がめんぜんぶ (かいわ・タイトル) に かくとき 288
inline bool gBloom = false;  // たての きに はなが さいている
inline constexpr int kTreeUp = 70;
inline void background(Screen& s, int world, int flags, float camX, float camY, int t, int color16 = 0, int bottom = kViewH, bool hills = true) {
    Look k = kLooks[world];
    if (world == 5 && color16 > 0) {  // いろが もどっていく
        const Look& g = kLooks[0];
        for (auto [a, b] : {std::pair{&k.skyTop, g.skyTop}, {&k.skyLow, g.skyLow}, {&k.far, g.far}, {&k.mid, g.mid}, {&k.near, g.near}}) *a = mix(*a, b, color16);
    }
    if (flags & kWater) {
        s.gradientV(0, 0, kScreenW, bottom, hex(0x58D0F0), hex(0x083878));
        for (int i = 0; i < 5; ++i) {  // さしこむ ひかり
            const int x = wrap(i * 61 - static_cast<int>(camX * .2f), 300) - 30;
            for (int y = 0; y < 150; y += 1) if ((y + i) % 3) s.blendRect(x + y / 3, y, 14, 1, kWhite, std::max(0, 4 - y / 38));
        }
        for (int x = 0; x < kScreenW; ++x) {
            const float w = (static_cast<float>(x) + camX * .35f) * .02f;
            const int h1 = static_cast<int>(60 + std::sin(w) * 22 + std::sin(w * 2.7f) * 9);
            s.vline(x, bottom - h1, h1, hex(0x105898));
            const float v = (static_cast<float>(x) + camX * .6f) * .03f;
            const int h2 = static_cast<int>(26 + std::sin(v) * 12 + std::sin(v * 3.1f) * 5);
            s.vline(x, bottom - h2, h2, hex(0x0C4480));
        }
        for (int i = 0; i < 14; ++i) {
            const int x = wrap(i * 47 - static_cast<int>(camX * .5f), 260) - 10, y = bottom - wrap(t / (1 + i % 3) + i * 53, bottom + 20);
            s.rect(x + static_cast<int>(std::sin(static_cast<float>(t + i * 40) * .05f) * 3), y, 3 + i % 2, 3 + i % 2, hex(0x90E0F8));
        }
        return;
    }
    s.gradientV(0, 0, kScreenW, bottom, k.skyTop, k.skyLow);
    const int base = bottom - 48 - static_cast<int>(camY * .12f);  // camY は いちばん したを 0 とする (うえは マイナス)
    const auto far = [&](float f) { return static_cast<int>(camX * f); };

    if (world == 2 || world == 4) {  // ほしぞら
        for (int i = 0; i < 70; ++i) {
            const uint32_t h = hash2(i, 9);
            const int x = wrap(static_cast<int>(h % 260) - far(.05f), 260) - 10, y = static_cast<int>((h >> 10) % 190);
            const bool tw = (t / 20 + i) % 7 == 0;
            s.pset(x, y, tw ? kWhite : mix(k.skyLow, kWhite, 8));
            if (i % 11 == 0) { s.pset(x + 1, y, kWhite); s.pset(x - 1, y, kWhite); s.pset(x, y + 1, kWhite); s.pset(x, y - 1, kWhite); }
        }
    }
    if (world == 0 || world == 5) {
        const bool pale = world == 5;
        const auto tone = [&](Color c) { return pale ? mix(tintColor(c, 1), c, color16) : c; };
        for (int i = 0; i < 4; ++i) cloud(s, wrap(i * 83 - far(.08f) - t / 40, 310) - 40, 34 + (i * 37) % 60, kWhite, mix(k.skyLow, k.far, 6));
        for (int x = 0; x < kScreenW; ++x) {
            const float w = (static_cast<float>(x) + camX * .15f) * .018f;
            const int h = static_cast<int>(58 + std::sin(w) * 20 + std::sin(w * 2.3f + 1) * 8);
            s.vline(x, base - h, bottom - base + h, k.far);
        }
        const int tx = 170 - far(.12f);
        if (hills) treeOfShield(s, wrap(tx, 560) - 60, base - 40, tone(hex(0x88705C)), tone(hex(0xA4E8A8)), tone(hex(0x6CCC90)), tone(hex(0x48A878)));
        if (hills && world == 0 && gBloom) for (int i = 0; i < 34; ++i) {  // 第2部: たての きの はな
            const uint32_t h = hash2(i, 31);
            const float q = static_cast<float>(h % 628) * .01f, d = std::sqrt(static_cast<float>((h >> 10) % 100) * .01f);
            const int fx = wrap(tx, 560) - 60 + static_cast<int>(std::cos(q) * d * 36), fy = base - 40 - kTreeUp + static_cast<int>(std::sin(q) * d * 30);
            disc(s, fx, fy, 2, i % 3 ? hex(0xFFB0D0) : kWhite); s.pset(fx, fy, hex(0xFFD860));
        }
        for (int x = 0; x < kScreenW; ++x) {
            const float w = (static_cast<float>(x) + camX * .3f) * .026f;
            const int h = static_cast<int>(28 + std::sin(w) * 14 + std::sin(w * 1.7f + 2) * 7);
            s.vline(x, base - h, bottom - base + h, k.mid);
            s.pset(x, base - h, mix(k.mid, kWhite, 6));
        }
        for (int i = 0; i < 12; ++i) {
            const int x = wrap(i * 29 - far(.45f), 340) - 40;
            sunflower(s, x, base + 14 + i % 3 * 3, 4 + i % 2, tone(hex(0x3C9050)), tone(hex(0xFFD040)), tone(hex(0x885030)));
        }
        for (int x = 0; x < kScreenW; ++x) {
            const float w = (static_cast<float>(x) + camX * .5f) * .04f;
            const int h = static_cast<int>(4 + std::sin(w) * 6);
            s.vline(x, base + 12 - h, bottom - base + h, k.near);
        }
    } else if (world == 1) {
        for (int i = 0; i < 4; ++i) cloud(s, wrap(i * 77 - far(.06f) - t / 50, 310) - 40, 40 + (i * 43) % 70, kWhite, hex(0xC8ECF4));
        disc(s, 196, 46, 15, hex(0xFFF8D8)); disc(s, 196, 46, 12, hex(0xFFE890));
        const int sea = base - 34;
        for (int i = 0; i < 2; ++i) {  // しま
            const int x = wrap(i * 190 + 60 - far(.12f), 400) - 60;
            for (int j = 0; j < 14; ++j) s.hline(x - 10 - j * 2, sea - 14 + j, 20 + j * 4, j < 5 ? hex(0x68C080) : hex(0x58A898));
            s.fillRect(x - 2, sea - 34, 3, 22, hex(0x987050));
            for (int j = -1; j <= 1; j += 2) for (int d = 0; d < 13; ++d) s.fillRect(x + j * d, sea - 35 + d * d / 22, 2, 3, hex(0x409868));
        }
        s.gradientV(0, sea, kScreenW, bottom - sea, hex(0x58C8E8), hex(0x1878B8));
        for (int i = 0; i < 40; ++i) {
            const uint32_t h = hash2(i, 3);
            const int d = static_cast<int>(h % static_cast<uint32_t>(std::max(1, bottom - sea)));
            const int x = wrap(static_cast<int>((h >> 8) % 280) - far(.1f + static_cast<float>(d) * .004f) + t / 12, 280) - 20;
            s.hline(x, sea + d, 4 + d / 8, hex(0xB0F0FF));
        }
    } else if (world == 2) {
        for (int x = 0; x < kScreenW; ++x) {  // オーロラ
            const float w = static_cast<float>(x) * .03f + static_cast<float>(t) * .006f;
            const int y = static_cast<int>(54 + std::sin(w) * 14 + std::sin(w * .4f) * 18);
            for (int j = 0; j < 36; j += 2) s.blendRect(x, y + j, 1, 2, x % 90 < 45 ? hex(0x60F0C0) : hex(0xA080FF), std::max(0, 7 - j / 5));
        }
        for (int lay = 0; lay < 2; ++lay) {  // ゆき山
            const float f = lay ? .3f : .13f;
            const int span = lay ? 88 : 120, top = lay ? 62 : 104;
            for (int i = -1; i < 4; ++i) {
                const int x = i * span - wrap(far(f), span) + span / 2;
                for (int j = 0; j < top + 40; ++j) {
                    const int hw = j * 5 / 8;
                    s.hline(x - hw, base - top + j, hw, lay ? k.mid : k.far);
                    s.hline(x, base - top + j, hw, mix(lay ? k.mid : k.far, kInk, 3));
                    if (j < top / 3 + (j % 7)) s.hline(x - hw, base - top + j, hw * 2 - (j % 5), lay ? kWhite : k.near);
                }
            }
        }
        s.fillRect(0, base + 10, kScreenW, bottom - base, k.near);
    } else if (world == 3) {
        for (int i = 0; i < 2; ++i) {  // かざん
            const int x = wrap(i * 210 + 70 - far(.1f), 420) - 90;
            for (int j = 0; j < 110; ++j) { s.hline(x - 14 - j, base - 90 + j, 28 + j * 2, k.far); if (j < 26) s.hline(x - 12 + j / 5, base - 90 + j, std::max(2, 22 - j), j < 9 ? hex(0xFFC040) : hex(0xFF7030)); }
            for (int j = 0; j < 6; ++j) disc(s, x + static_cast<int>(std::sin(static_cast<float>(t) * .01f + static_cast<float>(j)) * 8), base - 102 - wrap(t / 4 + j * 17, 100), 7 + j % 3 * 2, mix(k.skyTop, k.far, 8));
        }
        for (int i = 0; i < 6; ++i) {  // こうばの えんとつ
            const int x = wrap(i * 58 - far(.3f), 350) - 60, hh = 44 + (i * 31) % 40;
            s.fillRect(x, base - hh, 18, bottom, k.mid); s.fillRect(x - 2, base - hh, 22, 5, k.near);
            s.fillRect(x + 22, base - hh / 2, 30, bottom, k.mid);
            for (int j = 0; j < 3; ++j) s.fillRect(x + 26 + j * 8, base - hh / 2 + 8, 4, 5, (t / 40 + i + j) % 4 ? hex(0xFFB050) : k.near);
        }
        s.fillRect(0, base + 10, kScreenW, bottom - base, k.near);
        for (int i = 0; i < 16; ++i) s.pset(wrap(i * 37 + t / 5 - far(.4f), 250) - 5, bottom - wrap(t / 2 + i * 61, bottom), hex(0xFFC060));
    } else if (world == 6) {  // エリュシオン: そらに うかぶ はなぞの
        disc(s, 60 - far(.02f), 50, 20, hex(0xFFF0C8)); disc(s, 60 - far(.02f), 50, 16, hex(0xFFFCE8));
        for (int i = 0; i < 5; ++i) cloud(s, wrap(i * 71 - far(.06f) - t / 40, 320) - 40, 30 + (i * 47) % 100, kWhite, hex(0xF8D0E8));
        for (int lay = 0; lay < 2; ++lay) for (int i = 0; i < 3; ++i) {  // うきしま
            const int span = lay ? 150 : 110, x = wrap(i * span + lay * 60 - far(lay ? .26f : .12f), span * 3) - 60, y = base - (lay ? 26 : 84) - (i * 37) % 40 + static_cast<int>(std::sin(static_cast<float>(t) * .012f + static_cast<float>(i)) * 4), hw = lay ? 40 : 26;
            for (int j = 0; j < hw; ++j) s.hline(x - (hw - j) + static_cast<int>(hash2(j, i) % 3), y + j, (hw - j) * 2, lay ? k.near : k.far);
            s.fillRect(x - hw, y - 3, hw * 2, 5, lay ? hex(0x78CCA0) : hex(0xA8D8C8));
            for (int f = 0; f < 4; ++f) { const int fx = x - hw + 8 + f * hw / 2, fh = 10 + (f * 7 + i * 5) % 12; s.vline(fx, y - fh, fh, hex(0x68B890)); disc(s, fx, y - fh, lay ? 5 : 3, f % 2 ? kWhite : hex(0xFF90B8)); disc(s, fx, y - fh, lay ? 2 : 1, hex(0xFFD860)); }
        }
        for (int x = 0; x < kScreenW; ++x) { const int h = static_cast<int>(18 + std::sin((static_cast<float>(x) + camX * .45f) * .03f) * 9); s.vline(x, base + 8 - h, bottom - base + h, k.mid); s.pset(x, base + 8 - h, kWhite); }
        for (int i = 0; i < 14; ++i) { const int x = wrap(i * 41 - far(.5f) + t * (1 + i % 2) / 2, 260) - 10, y = wrap(i * 67 + t / 3, bottom); s.fillRect(x + static_cast<int>(std::sin(static_cast<float>(t + i * 30) * .05f) * 5), y, 3, 2, i % 3 ? hex(0xFFB0D0) : kWhite); }
    } else if (world == 7) {  // ブロンテス: あらしと とう
        const int beat = t % 230, flash = beat > 192 && beat < 198 ? 5 : beat > 200 && beat < 204 ? 3 : 0;
        for (int i = 0; i < 7; ++i) cloud(s, wrap(i * 53 - far(.07f) - t / 14, 330) - 44, 12 + (i * 29) % 44, hex(0x486070), hex(0x304454));
        for (int i = 0; i < 4; ++i) {  // コイルの とう
            const int x = wrap(i * 84 - far(.18f), 336) - 40, hh = 90 + (i * 43) % 60;
            for (int j = 0; j < hh; ++j) s.hline(x - 5 - j / 14, base - hh + j, 10 + j / 7, k.mid);
            for (int j = 0; j < 5; ++j) s.fillRect(x - 12 - j, base - hh + 6 + j * 9, 24 + j * 2, 4, k.far);
            disc(s, x, base - hh - 4, 7, (t / 12 + i) % 9 < 2 ? hex(0xFFF4A0) : hex(0x6888A0));
            if ((t / 6 + i * 5) % 23 == 0) for (int j = 0; j < 14; ++j) s.fillRect(x + 6 + j * 3, base - hh - 6 + static_cast<int>(hash2(j, t / 6) % 11), 3, 2, hex(0xC8F4FF));
        }
        for (int i = 0; i < 5; ++i) { const int x = wrap(i * 66 - far(.34f), 330) - 50; s.fillRect(x, base - 26 - i * 13 % 24, 44, bottom, k.near); disc(s, x + 22, base - 26 - i * 13 % 24, 15, k.near); }
        s.fillRect(0, base + 10, kScreenW, bottom - base, k.near);
        for (int i = 0; i < 46; ++i) { const int x = wrap(i * 37 - t * 2 - far(.5f), 260) - 10, y = wrap(i * 59 + t * 7, bottom + 10); for (int j = 0; j < 5; ++j) s.pset(x - j / 2, y + j, hex(0x88A8C0)); }
        if (flash) s.blendRect(0, 0, kScreenW, bottom, hex(0xD8F0FF), flash);
    } else if (world == 8) {  // ラビュリントス: はしらと アーチ
        for (int lay = 0; lay < 2; ++lay) {
            const int span = lay ? 96 : 62; const Color c = lay ? k.mid : k.far;
            for (int i = -1; i < 6; ++i) {
                const int x = i * span - wrap(far(lay ? .32f : .14f), span);
                s.fillRect(x, 0, lay ? 20 : 12, bottom, c); s.fillRect(x, 0, 2, bottom, mix(c, kWhite, 3)); s.fillRect(x - 4, base - 6, lay ? 28 : 20, 8, c);
                for (int j = 0; j < span; ++j) { const float q = (static_cast<float>(j) - static_cast<float>(span) / 2) / (static_cast<float>(span) / 2); s.vline(x + j, 0, static_cast<int>((lay ? 26 : 62) + (1 - std::sqrt(std::max(0.f, 1 - q * q))) * 34), c); }
                if (lay) { disc(s, x + 10, 84, 5, (t / 20 + i) % 6 ? hex(0x48C0B0) : hex(0xC8FFF0)); disc(s, x + 10, 84, 2, kWhite); }
            }
        }
        for (int i = 0; i < 5; ++i) { const int x = wrap(i * 67 - far(.22f), 330) - 40; for (int j = 0; j < 46; ++j) { const int hw = std::min(7, j / 3); s.hline(x - hw, base - 30 + j, hw, hex(0x3C98A0)); s.hline(x, base - 30 + j, hw, hex(0x266878)); } }
        s.fillRect(0, base + 12, kScreenW, bottom - base, k.near);
    } else if (world == 9) {  // よるの たて: うちがわから みた 六角の いた。color16 で よあけ
        for (int r = 0; r < 10; ++r) for (int q = -1; q < 9; ++q) {
            const int x = q * 34 + (r % 2) * 17 - wrap(far(.1f), 34), y = r * 26 - 8;
            const Color c = (t / 30 + q * 3 + r * 5) % 17 == 0 ? hex(0x6038A8) : k.mid;
            for (int j = 0; j < 12; ++j) { const int hw = j < 6 ? 5 + j * 2 : 15; s.pset(x + 17 - hw, y + j, c); s.pset(x + 17 + hw, y + j, c); s.pset(x + 17 - hw, y + 23 - j, c); s.pset(x + 17 + hw, y + 23 - j, c); }
            s.hline(x + 12, y, 11, c);
        }
        for (int i = 0; i < 7; ++i) { const int x = wrap(i * 47 - far(.3f), 330) - 40, hh = 26 + (i * 31) % 44; s.fillRect(x, base - hh, 22, bottom, k.near); for (int j = 0; j < 8; ++j) s.hline(x + 11 - j * 11 / 8 - 1, base - hh - 8 + j, j * 22 / 8 + 2, k.near); if (i % 2) s.fillRect(x + 8, base - hh + 9, 5, 6, (t / 50 + i) % 5 ? hex(0x584018) : hex(0x906820)); }
        s.fillRect(0, base + 12, kScreenW, bottom - base, k.near);
        if (color16 > 0) { for (int y = 0; y < bottom; y += 4) s.blendRect(0, y, kScreenW, 4, mix(hex(0x5078D0), hex(0xFFC890), std::min(16, y * 16 / bottom)), std::min(12, color16)); disc(s, 176, base - 10, 22, hex(0xFFF0B0)); }
    } else {
        disc(s, 176 - far(.02f), 62, 31, hex(0x9088D0)); disc(s, 176 - far(.02f), 62, 28, hex(0xF0ECC8));
        for (auto c : {std::array{166, 54, 6}, std::array{186, 70, 8}, std::array{180, 48, 3}, std::array{164, 74, 4}}) disc(s, c[0] - far(.02f), c[1], c[2], hex(0xD0C8A8));
        for (int i = 0; i < 9; ++i) {  // すいしょう
            const int x = wrap(i * 41 - far(.22f), 330) - 40, hh = 36 + (i * 29) % 62;
            for (int j = 0; j < hh + 30; ++j) { const int hw = std::min(9, j / 2); s.hline(x - hw, base - hh + j, hw, k.mid); s.hline(x, base - hh + j, hw, k.far); }
        }
        s.fillRect(0, base + 14, kScreenW, bottom - base, k.near);
    }
}

// ---------------------------------------------------------------- マスの絵
inline Sprite makeTile(int world, char c, int mask, int v) {
    const Look& k = kLooks[world];
    Sprite sp{16, 16, std::vector<Color>(256, kClear)};
    auto px = [&](int x, int y, Color col) { if (static_cast<unsigned>(x) < 16 && static_cast<unsigned>(y) < 16) sp.px[static_cast<size_t>(y * 16 + x)] = col; };
    auto rect = [&](int x, int y, int w, int h, Color col) { for (int j = y; j < y + h; ++j) for (int i = x; i < x + w; ++i) px(i, j, col); };
    auto frame = [&](Color hi, Color mid, Color lo) { rect(0, 0, 16, 16, mid); rect(0, 0, 16, 1, hi); rect(0, 0, 1, 16, hi); rect(0, 15, 16, 1, lo); rect(15, 0, 1, 16, lo); };
    const Color line = mix(k.dirtLo, kInk, 7);
    const bool up = mask & 1, down = mask & 2, left = mask & 4, right = mask & 8;
    switch (c) {
        case '#': {
            rect(0, 0, 16, 16, k.dirt);
            if (world == 3) {
                rect(0, 0, 16, 1, k.dirtHi); rect(0, 15, 16, 1, k.dirtLo); rect(v & 1 ? 0 : 15, 0, 1, 16, k.dirtLo);
                px(3, 3, k.dirtHi); px(12, 3, k.dirtHi); px(3, 12, k.dirtHi); px(12, 12, k.dirtHi); px(3, 4, line); px(12, 4, line); px(3, 13, line); px(12, 13, line);
                if (v == 2) for (int i = 0; i < 4; ++i) rect(4, 5 + i * 2, 8, 1, k.dirtLo);
            } else {
                static constexpr int spots[4][4][3] = {{{2, 8, 4}, {10, 11, 3}, {7, 3, 3}, {13, 5, 2}}, {{4, 11, 3}, {11, 7, 4}, {2, 4, 2}, {8, 14, 2}}, {{6, 9, 5}, {13, 13, 2}, {1, 13, 2}, {12, 3, 2}}, {{3, 6, 2}, {9, 12, 4}, {13, 8, 2}, {6, 3, 3}}};
                for (auto& q : spots[v & 3]) { rect(q[0], q[1], q[2], 2, k.dirtLo); rect(q[0], q[1] - 1, q[2] - 1, 1, k.dirtHi); }
            }
            if (left) { rect(0, 0, 1, 16, line); rect(1, 0, 2, 16, k.dirtHi); }
            if (right) { rect(15, 0, 1, 16, line); rect(13, 0, 2, 16, k.dirtLo); }
            if (down) { rect(0, 15, 16, 1, line); rect(0, 13, 16, 2, k.dirtLo); }
            if (up) {
                static constexpr int jag[16] = {0, 1, 2, 1, 0, 1, 3, 2, 0, 0, 1, 2, 3, 1, 0, 1};
                for (int x = 0; x < 16; ++x) {
                    const int d = world == 3 ? 5 : 5 + jag[(x + v * 5) & 15];
                    for (int y = 0; y < d; ++y) px(x, y, y == 0 ? line : y < 3 ? k.grassHi : y == d - 1 ? k.grassLo : k.grass);
                }
                if (world == 3) for (int x = 0; x < 16; ++x) if ((x + v * 0) % 8 < 4) rect(x, 2, 1, 2, k.grassLo);
                if (left) { px(0, 0, kClear); px(0, 1, line); px(1, 0, line); }
                if (right) { px(15, 0, kClear); px(15, 1, line); px(14, 0, line); }
            }
            break;
        }
        case 'H':
            frame(k.grassHi, mix(k.dirtHi, hex(0xA0A4B8), 10), line);
            rect(2, 2, 12, 12, mix(k.dirt, hex(0x888CA4), 10)); rect(2, 2, 12, 1, line); rect(2, 2, 1, 12, line);
            px(1, 1, line); px(14, 1, line); px(1, 14, line); px(14, 14, line);
            break;
        case 'B': {
            const Color a = world == 2 ? hex(0x88B0E8) : world == 4 ? hex(0x7868C8) : world == 5 ? hex(0xC8CCDA) : world == 6 ? hex(0xE8A0C0) : world == 7 ? hex(0xA88860) : world == 8 ? hex(0x4C8898) : world == 9 ? hex(0x6048A0) : hex(0xE08850), lo = mix(a, kInk, 7), hi = mix(a, kWhite, 7);
            rect(0, 0, 16, 16, a);
            for (int r = 0; r < 4; ++r) { rect(0, r * 4, 16, 1, hi); rect(0, r * 4 + 3, 16, 1, lo); rect(r & 1 ? 3 : 11, r * 4, 1, 4, lo); }
            break;
        }
        case '?': case '!': {
            const Color a = c == '?' ? hex(0xFFC840) : hex(0xFF88A0);
            rect(1, 0, 14, 16, a); rect(0, 1, 16, 14, a);
            rect(1, 1, 14, 1, mix(a, kWhite, 10)); rect(1, 1, 1, 14, mix(a, kWhite, 10)); rect(1, 14, 14, 1, mix(a, kInk, 6)); rect(14, 1, 1, 14, mix(a, kInk, 6));
            rect(1, 0, 14, 1, line); rect(1, 15, 14, 1, line); rect(0, 1, 1, 14, line); rect(15, 1, 1, 14, line);
            static constexpr const char* seed[] = {"..##..", ".#oo#.", "#o#oo#", "#o#oo#", "#o#oo#", ".#oo#.", "..##.."};
            static constexpr const char* love[] = {".##.##.", "#oo#oo#", "#ooooo#", "#ooooo#", ".#ooo#.", "..#o#..", "...#..."};
            for (int y = 0; y < 7; ++y) for (int x = 0; x < (c == '?' ? 6 : 7); ++x) { const char q = c == '?' ? seed[y][x] : love[y][x]; if (q != '.') px(x + 5, y + 5, q == '#' ? (c == '?' ? hex(0x804828) : hex(0xC02850)) : kWhite); }
            break;
        }
        case 'U': frame(hex(0xC0A890), hex(0xA08870), hex(0x685848)); px(2, 2, line); px(13, 2, line); px(2, 13, line); px(13, 13, line); break;
        case 'X': {
            const Color a = mix(k.dirtHi, hex(0xB0A8A0), 8);
            frame(mix(a, kWhite, 8), a, line); rect(0, 0, 1, 1, kClear); rect(15, 0, 1, 1, kClear);
            static constexpr int crack[][2] = {{8, 1}, {7, 2}, {7, 3}, {6, 4}, {7, 5}, {8, 6}, {8, 7}, {7, 8}, {6, 9}, {5, 10}, {5, 11}, {6, 12}, {6, 13}, {9, 7}, {10, 8}, {11, 8}, {12, 9}, {13, 10}, {5, 5}, {4, 6}, {3, 6}, {2, 7}, {9, 12}, {10, 11}, {11, 12}};
            for (auto& q : crack) { px(q[0], q[1], line); px(q[0] + 1, q[1], mix(a, kWhite, 9)); }
            break;
        }
        case '=': {
            const Color a = world == 3 ? hex(0xB0B0C8) : world == 2 ? hex(0xC0DCFF) : world == 4 ? hex(0x9888E8) : world == 5 ? hex(0xD8DCE8) : world == 6 ? hex(0xF0E0C8) : world == 7 ? hex(0xC8A060) : world == 8 ? hex(0x60B0B0) : world == 9 ? hex(0x8868D0) : hex(0xD09860), lo = mix(a, kInk, 7);
            rect(0, 0, 16, 7, a); rect(0, 0, 16, 1, line); rect(0, 1, 16, 2, mix(a, kWhite, 8)); rect(0, 6, 16, 1, line); rect(0, 5, 16, 1, lo);
            rect(7, 3, 1, 2, lo);
            if (left) { rect(0, 0, 1, 7, line); px(0, 0, kClear); px(0, 6, kClear); rect(3, 7, 2, 4, lo); }
            if (right) { rect(15, 0, 1, 7, line); px(15, 0, kClear); px(15, 6, kClear); rect(11, 7, 2, 4, lo); }
            break;
        }
        case '-': {
            const Color a = world == 2 ? hex(0xD8F0FF) : world == 4 ? hex(0xB8A8F0) : hex(0xE0C8A0), lo = mix(a, kInk, 6);
            rect(1, 0, 14, 6, a); rect(1, 0, 14, 1, line); rect(1, 1, 14, 1, kWhite); rect(1, 5, 14, 1, line); rect(0, 1, 1, 4, line); rect(15, 1, 1, 4, line);
            px(5, 2, lo); px(6, 3, lo); px(5, 4, lo); px(11, 2, lo); px(10, 3, lo); px(3, 7, lo); px(9, 8, lo); px(12, 7, lo);
            break;
        }
        case '^': case 'v':
            for (int i = 0; i < 2; ++i) for (int y = 0; y < 13; ++y) {
                const int hw = y * 4 / 13;
                for (int x = -hw - 1; x <= hw + 1; ++x) {
                    const Color col = std::abs(x) == hw + 1 ? kInk : x < 0 ? kWhite : x == 0 ? hex(0xC8CCE0) : hex(0x8488A8);
                    px(4 + i * 8 + x, c == '^' ? y + 3 : 12 - y, col);
                }
            }
            break;
        case 'Y': case 'W': {
            const Color a = c == 'Y' ? hex(0x38C8E8) : hex(0xFF78B0);
            frame(mix(a, kWhite, 10), a, mix(a, kInk, 7)); rect(3, 3, 10, 10, mix(a, kInk, 4)); rect(5, 5, 6, 6, mix(a, kWhite, 9)); rect(0, 15, 16, 1, line);
            break;
        }
        case 'y': case 'w': {
            const Color a = c == 'y' ? hex(0x38A8C8) : hex(0xD868A0);
            for (int i = 0; i < 16; i += 4) for (int j = 0; j < 2; ++j) { px(i + j, 0, a); px(i + j + 1, 15, a); px(0, i + j + 1, a); px(15, i + j, a); }
            rect(7, 7, 2, 2, a);
            break;
        }
        case 'S':
            rect(1, 0, 14, 3, hex(0xF05060)); rect(1, 0, 14, 1, hex(0xFFA0A0)); rect(0, 1, 1, 2, kInk); rect(15, 1, 1, 2, kInk);
            for (int y = 3; y < 12; ++y) { const int o = y % 4; rect(3 + (o < 2 ? o * 2 : 6 - o * 2), y, 8, 1, y % 2 ? hex(0xE8E8F8) : hex(0x9098B8)); }
            rect(1, 12, 14, 4, hex(0x606888)); rect(1, 12, 14, 1, hex(0xA0A8C8));
            break;
        default: break;
    }
    return sp;
}

inline const Sprite& tile(int world, char c, int mask, int v) {
    static std::map<int, Sprite> cache;
    const int key = world << 16 | static_cast<int>(c) << 8 | mask << 4 | v;
    auto it = cache.find(key);
    if (it == cache.end()) it = cache.emplace(key, makeTile(world, c, mask, v)).first;
    return it->second;
}

inline void drawTiles(Screen& s, const Stage& g, int cx, int cy, int t) {
    const int x0 = cx / kT, y0 = cy / kT;
    for (int ty = y0; ty <= y0 + kViewH / kT; ++ty) for (int tx = x0; tx <= x0 + kViewW / kT; ++tx) {
        const char c = g.at(tx, ty);
        const bool wet = g.water(tx, ty);
        if ((c == ' ' && !wet) || ty >= g.h) continue;
        const int x = tx * kT - cx, y = ty * kT - cy;
        const int world = (g.flags & kFade) && static_cast<float>(tx * kT) < g.maxX + 24 ? 0 : g.world;
        const int v = static_cast<int>(hash2(tx, ty) & 3);
        const Look& k = kLooks[world];
        auto item = [&] {
            if (c == 'o') s.blit(spr("items", 0), x - 1, y - 2 + static_cast<int>(std::sin(static_cast<float>(t + tx * 9) * .08f) * 1.6f));
            if (c == 'q' || c == 'u') s.blit(spr("items", c == 'q' ? 1 : 2), x - 1, y - 2);
        };
        if (Stage::windy(c)) {  // かぜの すじ
            for (int i = 0; i < 2; ++i) {
                const uint32_t h = hash2(tx * 5 + i, c == '|' ? 3 : ty);
                const int o = wrap(static_cast<int>(h % 64) + (c == '{' || c == '|' ? -t * 3 : t * 3) + (c == '|' ? -ty * 0 : 0), 64);
                const int at = c == '|' ? wrap(o - ty * 16, 64) : wrap(o - tx * 16, 64), lane = static_cast<int>((h >> 8) % 16);
                if (at < 16) { if (c == '|') s.vline(x + lane, y + at, std::min(9, 16 - at), i ? kWhite : hex(0xC8F8FF)); else s.hline(x + at, y + lane, std::min(9, 16 - at), i ? kWhite : hex(0xC8F8FF)); }
            }
            s.blendRect(x, y, 16, 16, hex(0xD0FFFF), 2);
            continue;
        }
        if (!wet && (c == 'o' || c == 'q' || c == 'u')) { item(); continue; }
        if (wet) {
            const bool top = !g.water(tx, ty - 1) && !Stage::solid(g.at(tx, ty - 1));
            const int wave = static_cast<int>(std::sin(static_cast<float>(t + tx * 20) * .06f) * 1.5f);
            if (g.flags & kWater && !top) { item(); continue; }
            s.blendRect(x, y + (top ? 3 + wave : 0), 16, 16 - (top ? 3 + wave : 0), hex(0x2890D8), 8);
            if (top) { s.hline(x, y + 3 + wave, 16, kWhite); s.blendRect(x, y + 4 + wave, 16, 2, hex(0xA0F0FF), 9); }
            item();
            continue;
        }
        if (c == 'L') {
            const bool top = g.at(tx, ty - 1) != 'L' && !Stage::solid(g.at(tx, ty - 1));
            const int wave = top ? 4 + static_cast<int>(std::sin(static_cast<float>(t + tx * 24) * .05f) * 1.6f) : 0;
            s.fillRect(x, y + wave, 16, 16 - wave, hex(0xE84820));
            for (int i = 0; i < 3; ++i) { const uint32_t h = hash2(tx * 3 + i, ty); s.fillRect(x + static_cast<int>(h % 12), y + 5 + static_cast<int>((h >> 5) % 9), 3, 2, (t / 16 + i) % 3 ? hex(0xFF8830) : hex(0xFFC048)); }
            if (top) { s.fillRect(x, y + wave, 16, 2, hex(0xFFE070)); s.fillRect(x, y + wave + 2, 16, 2, hex(0xFF9838)); }
            continue;
        }
        if (c == '<' || c == '>') {
            s.fillRect(x, y, 16, 16, hex(0x484860)); s.fillRect(x, y, 16, 1, hex(0xC8C8E0)); s.fillRect(x, y + 1, 16, 5, hex(0x707090)); s.fillRect(x, y + 6, 16, 1, kInk);
            const int o = wrap(c == '>' ? t : -t, 8);
            for (int i = -1; i < 2; ++i) for (int j = 0; j < 4; ++j) { const int qx = i * 8 + o + (c == '>' ? (j < 2 ? j : 3 - j) : -(j < 2 ? j : 3 - j)) + 4; if (qx >= 0 && qx < 16) s.fillRect(x + qx, y + 1 + j, 2, 1, hex(0xFFD050)); }
            disc(s, x + 8, y + 11, 3, hex(0x9090B0)); s.pset(x + 8 + ((t / 6) % 4 == 0) - ((t / 6) % 4 == 2), y + 11 + ((t / 6) % 4 == 1) - ((t / 6) % 4 == 3), kInk);
            continue;
        }
        auto open = [&](int ax, int ay) { const char n = g.at(ax, ay); return c == '#' ? n != '#' : n != c; };
        const int mask = c == '#' || c == '=' ? (ty > 0 && open(tx, ty - 1) ? 1 : 0) | (ty < g.h - 1 && open(tx, ty + 1) ? 2 : 0) | (tx > 0 && open(tx - 1, ty) ? 4 : 0) | (tx < g.w - 1 && open(tx + 1, ty) ? 8 : 0) : 0;
        if (c == 'Y' || c == 'W' || c == 'y' || c == 'w') {
            const int left = Stage::kBeat - t % Stage::kBeat;
            s.blit(tile(world, left < 26 && left / 5 % 2 ? (c == 'Y' ? 'y' : c == 'W' ? 'w' : c) : c, 0, 0), x, y);
            continue;
        }
        s.blit(tile(world, c, mask, c == '#' ? v : 0), x, y);
        // くさ・はな・こおり の かざり
        if (c == '#' && (mask & 1) && g.at(tx, ty - 1) == ' ') {
            const uint32_t h = hash2(tx, 77);
            if (world == 0 && h % 9 == 0) sunflower(s, x + 8, y + 1, 4, hex(0x2C8C48), hex(0xFFD040), hex(0x885030));
            else if (world == 0 && h % 5 == 0) { for (int i = 0; i < 4; ++i) s.vline(x + 3 + i * 3, y - 3 - i % 2, 4, k.grassLo); }
            else if (world == 1 && h % 7 == 0) { disc(s, x + 8, y - 1, 3, hex(0xFF9C90)); s.hline(x + 5, y - 1, 7, kWhite); s.vline(x + 8, y - 4, 4, kWhite); }
            else if (world == 2 && h % 8 == 0) { disc(s, x + 8, y - 1, 5, kWhite); disc(s, x + 8, y - 9, 3, kWhite); s.pset(x + 7, y - 9, kInk); s.pset(x + 9, y - 9, kInk); s.pset(x + 10, y - 8, hex(0xFF9030)); }
            else if (world == 6 && h % 3 == 0) { const int fh = 5 + static_cast<int>(h / 9 % 6); s.vline(x + 8, y - fh, fh + 1, k.grassLo); disc(s, x + 8, y - fh, 3, h % 2 ? hex(0xFF90B8) : kWhite); disc(s, x + 8, y - fh, 1, hex(0xFFD860)); if (h % 4 == 0) { s.vline(x + 3, y - 4, 5, k.grassLo); disc(s, x + 3, y - 4, 2, hex(0xC8A0F8)); } }
            else if (world == 7 && h % 7 == 0) { s.fillRect(x + 6, y - 6, 4, 7, hex(0x885828)); disc(s, x + 8, y - 8, 3, (t / 10 + tx) % 8 < 2 ? hex(0xFFFFC0) : hex(0x78A0B8)); }
            else if (world == 8 && h % 5 == 0) { for (int j = 0; j < 9; ++j) s.hline(x + 7 - std::min(3, j / 2), y - 8 + j, std::min(3, j / 2) * 2 + 1, j < 3 ? hex(0xD8FFF0) : hex(0x50B0B0)); }
            else if (world == 9 && h % 6 == 0) { for (int j = 0; j < 7; ++j) s.hline(x + 8 - j / 3, y - 6 + j, j / 3 * 2 + 1, hex(0x503880)); s.pset(x + 8, y - 6, hex(0xC8A0FF)); }
            else if (world == 4 && h % 6 == 0) { s.vline(x + 5, y - 4, 5, k.grass); s.vline(x + 9, y - 7, 8, k.grass); disc(s, x + 5, y - 5, 1, hex(0x90F0E0)); disc(s, x + 9, y - 8, (t / 24 + tx) % 3 ? 1 : 2, hex(0xFFF0A0)); }
        }
    }
}

// うちゅうから みた ほし・ほしぞら
inline void planet(Screen& s, int world, int cx, int cy, int r, int t) {
    static constexpr Color pal[kWorlds][4] = {
        {hex(0x3080E0), hex(0x58C868), hex(0x98E878), hex(0xF8F8FF)}, {hex(0x1870C8), hex(0x38B8E8), hex(0xF8E098), hex(0xFFFFFF)}, {hex(0x6888D0), hex(0xA8C8F8), hex(0xF0F8FF), hex(0xFFFFFF)},
        {hex(0x502838), hex(0x984038), hex(0xFF7830), hex(0xFFD060)}, {hex(0x181038), hex(0x382870), hex(0x6850B8), hex(0xC8B8FF)}, {hex(0xA8AEC4), hex(0xC8CCDC), hex(0xE4E8F4), hex(0xFFFFFF)},
        {hex(0xB088E0), hex(0xF0A0C8), hex(0x90E0B0), hex(0xFFF0F8)}, {hex(0x203848), hex(0x486880), hex(0xC89850), hex(0xA8C0D0)}, {hex(0x103848), hex(0x287080), hex(0x70D8C8), hex(0xD8FFF4)}, {hex(0x08040F), hex(0x201038), hex(0x5030A0), hex(0x180C28)}};
    ring(s, static_cast<float>(cx), static_cast<float>(cy), static_cast<float>(r + 3), mix(pal[world][2], hex(0x101030), 8), 2);
    for (int y = -r; y <= r; ++y) for (int x = -r; x <= r; ++x) {
        if (x * x + y * y > r * r) continue;
        const float fx = static_cast<float>(x) / static_cast<float>(r), fy = static_cast<float>(y) / static_cast<float>(r), fz = std::sqrt(std::max(0.f, 1 - fx * fx - fy * fy));
        const float u = std::atan2(fx, fz + .001f) + static_cast<float>(t) * .005f, v = std::asin(std::clamp(fy, -1.f, 1.f));
        const float n = std::sin(u * 3 + std::sin(v * 4) * 1.4f) + std::sin(v * 5 + std::sin(u * 2 + 1) * 1.7f) * .8f + std::sin(u * 7 + v * 6) * .35f;
        Color c = n > 1.25f ? pal[world][2] : n > .35f ? pal[world][1] : pal[world][0];
        if (std::fabs(v) > 1.15f || (world != 3 && world != 4 && world < 8 && std::sin(u * 2 - v * 6 + static_cast<float>(t) * .008f) + std::sin(u * 5 + v * 3) * .6f > 1.25f)) c = pal[world][3];
        const float lit = -fx * .5f - fy * .55f + fz * .65f;
        if (lit < .12f) c = mix(c, hex(0x101030), 8); else if (lit < .38f) c = mix(c, hex(0x101030), 4); else if (lit > .93f) c = mix(c, kWhite, 5);
        s.pset(cx + x, cy + y, c);
    }
}
inline void starfield(Screen& s, float cam, int t) {
    s.gradientV(0, 0, kScreenW, kScreenH, hex(0x0C0C2C), hex(0x2C2468));
    for (int i = 0; i < 110; ++i) {
        const uint32_t h = hash2(i, 5);
        const int layer = i % 3 + 1;
        const int x = wrap(static_cast<int>(h % 250) - static_cast<int>(cam * static_cast<float>(layer) * .3f), 250) - 5, y = static_cast<int>((h >> 9) % 288);
        s.pset(x, y, layer == 3 ? ((t / 14 + i) % 9 ? kWhite : hex(0xFFD860)) : layer == 2 ? hex(0xA0A8E0) : hex(0x6068A8));
    }
}

}  // namespace uri::ray
