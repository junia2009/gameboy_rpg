// やおよろず: かげの まき ー たそがれの しんでん (がめん・えんしゅつ・かいわ)
#include <algorithm>
#include <cmath>
#include <functional>

#include "../../core/console.h"
#include "battle.h"
#include "bond.h"
#include "gfx.h"
#include "music.h"
#include "scenes.h"
#include "shade.h"
#include "ui.h"
#include "world.h"

namespace uri::rpg {

namespace {

// ---------------------------------------------------------------- いろ (だいりせき・きん・ぶどうしゅ)
constexpr Color kMarble = hex(0xF0E8E8), kMarbleMid = hex(0xC8B8D0), kMarbleDark = hex(0x8870A0), kDeep = hex(0x4A3868), kGold = hex(0xE0B050),
                kInk = hex(0x20143C);

Sprite art(std::initializer_list<std::string_view> rows, std::initializer_list<Color> cs) {
    Pal p{};
    size_t i = 0;
    for (Color c : cs) p[i++] = c;
    return Sprite::fromArt(rows, p);
}
const Sprite& amphora() {
    static const Sprite s = art({"....00000000....", "....02222110....", ".....021110.....", ".00..021110..00.", "0110002111000110", "0100222111110010",
                                 "0100211111110010", ".00021111113000.", "..044444444440..", "..044554455440..", "..044504450440..", "..044444444440..",
                                 "...0211111130...", "....02111130....", "....0330330.....", "....000.000....."},
                                {hex(0x2A1420), hex(0xD87840), hex(0xF8B878), hex(0xA04828), hex(0x382030), hex(0xF8F0D0)});
    return s;
}
const Sprite& harpy(bool up) {
    static const std::initializer_list<Color> pal = {hex(0x281840), hex(0x8858B0), hex(0xC898E8), hex(0xF8D8C0), hex(0xF0B040), hex(0x301020)};
    static const Sprite a = art({"00............00", "0200........0020", "01220.0000.02210", ".01122011102210.", "..011133331110..", "...0135335310...",
                                 "...0133443310...", "....01133110....", "....01222210....", ".....012210.....", "......0440......", "......4..4......"}, pal);
    static const Sprite b = art({"................", "................", "......0000......", ".....011110.....", "....01333310....", "...0135335310...",
                                 "..011334433110..", ".01220133102210.", "0122001221002210", "020..012210..020", "0.....0440.....0", "......4..4......"}, pal);
    return up ? a : b;
}
const Sprite& gorgon(bool lit) {
    static const std::initializer_list<std::string_view> rows = {
        ".0.0..0.0..0.0..", "020200202002020.", ".0202020202020..", "..0220220220220.", ".02211111111220.", ".0211111111120..",
        ".0113311113310..", ".0135531135530..", ".0113311113310..", ".0111110011110..", ".0111111111110..", "..01100000110...",
        "..01114441110...", "...011111110....", "..00111111100...", ".0444444444440..", "0444444444444440", "0000000000000000"};
    static const Sprite a = art(rows, {hex(0x302840), hex(0xA8A0B0), hex(0x70A088), hex(0x686078), hex(0x807890), hex(0x504860)});
    static const Sprite b = art(rows, {hex(0x302840), hex(0xB8A8B8), hex(0x80C8A0), hex(0x803048), hex(0x807890), hex(0xF8E060)});
    return lit ? b : a;
}
const Sprite& dogHead(bool dizzy) {
    static const std::initializer_list<std::string_view> rows = {"00..........00..", "0110......0110..", "01110000001110..", "01111111111110..", "01122111122110..",
                                                                "01153111135110..", "01111111111110..", ".011144441110...", ".011440044110...", "..0444004440....",
                                                                "..0446666440....", "...04466440.....", "....000000......"};
    static const Sprite a = art(rows, {hex(0x180C28), hex(0x584880), hex(0x8878B0), hex(0x201028), hex(0xD8C8D8), hex(0xF8E060), hex(0xE86078)});
    static const Sprite b = art(rows, {hex(0x180C28), hex(0x706098), hex(0xA898C8), hex(0x706098), hex(0xD8C8D8), hex(0x302048), hex(0xE86078)});
    return dizzy ? b : a;
}
const Sprite& echoGirl() {
    static const Sprite s = art({"....000000......", "...02222220.....", "..0242424220....", "..0222222220....", "..0233333320....", "..0230330320....",
                                 "..0233333320....", "..0022332200....", "...01111110.....", "..0111111110....", "..0311111130....", "..0314444130....",
                                 "...01111110.....", "...01111110.....", "..0111111110....", "..0111111110....", "..0111111110....", "...03300330.....",
                                 "...00000000....."},
                                {hex(0x403060), hex(0xF0F0F8), hex(0x68B8C0), hex(0xF8D8C8), hex(0xE0B050)});
    return s;
}

const Sprite& pegasus() {
    static const Sprite s = art({"........................00......", ".......................0110.0...", ".....................44011100...", "....................4441111110..", "...................44411111510..",
                                 "..................4440111111110.", "..................44011111111110", ".................44401111101110.", ".................4401111100.00..", "................440111110.......",
                                 "...00000000000000001111110......", "..011111111111111111111110......", "4401111111111111111111110.......", "4440111111111111111111120.......", "44401111111111111111112210......",
                                 "444022111111111111112220........", ".44.02222111111122222220........", ".4..00222222222222220000........", ".....0000000000000000..........."},
                                {hex(0x7880A8), hex(0xF8F8FF), hex(0xC8D0EC), hex(0xFFFFFF), hex(0xF0B840), hex(0x283050)});
    return s;
}
const Sprite& archer(bool up) {
    static const std::initializer_list<Color> pal = {hex(0x383050), hex(0xF8F0F8), hex(0xC0D0F0), hex(0xF8D0B0), hex(0xE8B040), hex(0xB06080)};
    static const Sprite a = art({"00....0000....00", "010..044440..010", "0110.034430.0110", ".012003333002110", "..0112355321100.", "...01155551100..",
                                 "....035555304...", ".....0555504.4..", ".....0555504..4.", ".....0300304.4..", ".....03..304....", ".....00..00....."}, pal);
    static const Sprite b = art({"......0000......", ".....044440.....", ".....034430.....", "...000333300....", ".00112355321100.", "0121115555111210",
                                 "0110035555304110", ".00..0555504.40.", ".....0555504..4.", ".....0300304.4..", ".....03..304....", ".....00..00....."}, pal);
    return up ? a : b;
}
const Sprite& statue(bool awake) {
    static const std::initializer_list<std::string_view> rows = {
        ".....00000......", "....0222110.....", "...022222110....", "...021121110....", "...025125110....", "...021111110....", "....0133110.....", ".....01110......",
        "...002222100....", "..02222221110...", ".0222122211110..", ".0220122211010..", ".0210122211010..", ".0210112111010..", ".0210112111010..", ".0330111110330..",
        "...0221211100...", "...0221211100...", "...0221211100...", "...0221211100...", "...0221211110...", "...0211211110...", "..022121111110..", ".04444444444440.",
        "0444444444444440", "0000000000000000"};
    static const Sprite a = art(rows, {hex(0x606880), hex(0xB8C0D0), hex(0xE8ECF4), hex(0x9098B0), hex(0x98A0B8), hex(0x808898)});
    static const Sprite b = art(rows, {hex(0x402040), hex(0xB8A8C0), hex(0xF0E0F0), hex(0x801830), hex(0x98A0B8), hex(0xF83040)});
    return awake ? b : a;
}
const Sprite& king() {
    static const Sprite s = art({"......4..4..4.......", "......44444444......", "......45444454......", ".....0444444440.....", "....022222222220....", "....023333333320....",
                                 "....023033303320....", "....023333333320....", "....022233322220....", "....022222222220....", ".....0222222220.....", "...00.02222220.00...",
                                 "..0111.022220.1110..", ".011111.0220.111110.", ".0111114.00.4111110.", ".01111144444411111..", ".0111111144111111103", "0110111114411111.033",
                                 "01101111144111110110", "0110.1111441111.0110", "0330.1111441111.0330", ".00..1111441111..00.", ".....1111441111.....", "....011114411110....",
                                 "....011114411110....", "....011114411110....", "...01111144111110...", "...01111144111110...", "...04444444444440...", "....000000000000...."},
                                {hex(0x282048), hex(0x284890), hex(0xF0F0F8), hex(0xE8C0A0), hex(0xF0C040), hex(0xD03050)});
    return s;
}

void disc(Screen& s, int cx, int cy, int r, Color c) {
    for (int dy = -r; dy <= r; ++dy) {
        const int hw = static_cast<int>(std::sqrt(static_cast<double>(r * r - dy * dy)));
        s.hline(cx - hw, cy + dy, hw * 2 + 1, c);
    }
}

// ---------------------------------------------------------------- はいけい
void temple(Screen& s, int x, int base, int w, int h, Color c, Color light) {
    for (int k = 0; k < w / 2; k += 2) s.hline(x + k, base - h - k / 4 - 2, w - k * 2, c);  // やね
    s.fillRect(x - 3, base - h, w + 6, 4, light);
    const int n = w / 14;
    for (int i = 0; i <= n; ++i) s.fillRect(x + i * (w - 6) / n, base - h + 4, 6, h - 4, c);
    s.fillRect(x - 5, base - 3, w + 10, 4, light);
}
// オリュンの みやこ: くもの うえの しろがねと きんの まち
void dome(Screen& s, int x, int base, int w, int h, Color wall, Color lit, Color gold) {
    s.fillRect(x, base - h, w, h, wall);
    s.fillRect(x, base - h, w / 4, h, lit);
    s.fillRect(x - 2, base - h - 3, w + 4, 4, lit);
    const int r = w / 2;
    for (int k = 0; k < r; ++k) {
        const int hw = static_cast<int>(std::sqrt(static_cast<double>(r * r - k * k)));
        s.hline(x + r - hw, base - h - 4 - k, hw * 2, gold);
        s.hline(x + r - hw, base - h - 4 - k, hw / 2, hex(0xF8E8A0));
    }
    s.vline(x + r, base - h - r - 12, 9, gold);
    for (int j = 0; j < h / 18; ++j)
        for (int i = 6; i + 4 < w; i += 10) s.fillRect(x + i, base - h + 8 + j * 18, 4, 8, hex(0x3A7898));
}
void cloudRow(Screen& s, float off, int y, int size, Color c, Color top) {
    for (int i = -1; i < kScreenW / size + 3; ++i) {
        const int k = i + static_cast<int>(off) / size, r = size * 3 / 5 + (k * 13 % 5 + 5) % 5 * size / 24;
        const int x = i * size - static_cast<int>(off) % size;
        disc(s, x, y + r / 2, r, top);
        disc(s, x + 1, y + r / 2 + 3, r, c);
    }
    s.fillRect(0, y + size / 2, kScreenW, kScreenH - y, c);
}
void drawCityBack(Screen& s, float cam, int t) {
    s.gradientV(0, 0, kScreenW, 120, hex(0x0C2C58), hex(0x2888A0));
    s.gradientV(0, 120, kScreenW, 90, hex(0x2888A0), hex(0xF8E0A0));
    s.fillRect(0, 210, kScreenW, kScreenH - 210, hex(0xF8E0A0));
    // きんの わを まとう くろい おひさま
    const int sx = 128 - static_cast<int>(cam * 0.008f), sy = 82;
    for (int k = 0; k < 24; ++k) {
        const double a = k * 0.2618 + t * 0.002;
        for (int d = 38; d < 46 + (k % 2) * 12; ++d) s.pset(sx + static_cast<int>(d * std::cos(a)), sy + static_cast<int>(d * std::sin(a)), hex(0xF8D870));
    }
    disc(s, sx, sy, 37, hex(0xF8E090));
    disc(s, sx, sy, 33, hex(0x10203C));
    // うかぶ しまと たき
    for (int i = 0; i < 5; ++i) {
        const int x = i * 190 + 30 - static_cast<int>(cam * 0.07f), y = 104 + (i * 37) % 40 + static_cast<int>(3 * std::sin(t * 0.02 + i));
        if (x < -70 || x > kScreenW + 10) continue;
        for (int k = 0; k < 16; ++k) s.hline(x + k * 3 / 2, y + k, 54 - k * 3, hex(0x6098A8));
        s.fillRect(x - 1, y - 2, 56, 3, hex(0xA8D0B8));
        temple(s, x + 14, y - 2, 26, 14, hex(0xB8D8D8), hex(0xE0F0E8));
        for (int k = 0; k < 44; ++k) s.fillRect(x + 6, y + k, 3, 1, (k + t / 3) % 7 < 3 ? kWhite : hex(0xA8E0E8));
    }
    // きょだいな ぞうと みやこ
    for (int i = 0; i < 4; ++i) {
        const int x = i * 330 + 200 - static_cast<int>(cam * 0.13f);
        if (x < -60 || x > kScreenW + 40) continue;
        const Color c = hex(0x78A8B0);
        disc(s, x + 14, 116, 9, c);
        s.fillRect(x + 2, 126, 26, 44, c);
        s.fillRect(x - 2, 168, 34, 50, c);
        for (int k = 0; k < 3; ++k) s.fillRect(x + 28 + k * 4, 126 - k * 9, 7, 14, c);
        s.fillRect(x + 40, 74, 3, 120, hex(0xD8C880));
        for (int k = 0; k < 9; ++k) s.hline(x + 41 - k / 2, 66 + k, k + 1, hex(0xF0D880));
    }
    for (int i = 0; i < 12; ++i) {
        const int x = i * 92 + (i * 31) % 34 - static_cast<int>(cam * 0.2f);
        if (x < -60 || x > kScreenW + 10) continue;
        if (i % 3 == 1) temple(s, x, 226, 62, 34 + i % 4 * 6, hex(0xB0C8D0), hex(0xE8F0F0));
        else dome(s, x, 230, 30 + i % 4 * 5, 42 + (i * 23) % 46, hex(0xA0C0CC), hex(0xD8E8EC), hex(0xE0B048));
    }
    cloudRow(s, cam * 0.3f + t * 0.05f, 212, 34, hex(0xF0D8C8), hex(0xFFF4E4));
}
void drawSkyBack(Screen& s, float cam, int t) {
    s.gradientV(0, 0, kScreenW, 130, hex(0x181038), hex(0x6A2C70));
    s.gradientV(0, 130, kScreenW, kScreenH - 130, hex(0x6A2C70), hex(0xF09868));
    for (int i = 0; i < 40; ++i) {
        const int x = ((i * 67 + 13) % 260 - static_cast<int>(cam * 0.03f)) % 260;
        if ((t / 24 + i) % 6) s.pset((x + 260) % 260, (i * 41 + 7) % 110, i % 5 ? hex(0xD8C0E8) : hex(0xF8E8B0));
    }
    // くろい おひさま
    const int sx = 176 - static_cast<int>(cam * 0.012f), sy = 66;
    for (int k = 0; k < 16; ++k) {
        const double a = k * 0.3927 + t * 0.003;
        const int r = 32 + (k % 2) * 7 + static_cast<int>(2 * std::sin(t * 0.05 + k));
        for (int d = 27; d < r; ++d) s.pset(sx + static_cast<int>(d * std::cos(a)), sy + static_cast<int>(d * std::sin(a)), hex(0xF8D080));
    }
    disc(s, sx, sy, 25, hex(0xF8E0A0));
    disc(s, sx, sy, 22, hex(0x100820));
    // とおい やまと しんでん
    for (int x = 0; x < kScreenW; ++x) {
        const double u = x + cam * 0.10;
        const int h = 196 - static_cast<int>(18 * std::sin(u * 0.018) + 9 * std::sin(u * 0.047 + 1));
        s.vline(x, h, kScreenH - h, hex(0x7A3C78));
    }
    for (int i = 0; i < 6; ++i) {
        const int x = i * 210 + 90 - static_cast<int>(cam * 0.16f);
        if (x > -120 && x < kScreenW + 20) temple(s, x, 214, 84, 40 + (i % 3) * 10, hex(0x9A5488), hex(0xB87098));
    }
    for (int x = 0; x < kScreenW; ++x) {
        const double u = x + cam * 0.28;
        const int h = 222 - static_cast<int>(8 * std::sin(u * 0.03 + 2) + 5 * std::sin(u * 0.08));
        s.vline(x, h, kScreenH - h, hex(0x5A2C68));
    }
    for (int i = 0; i < 24; ++i) {  // いとすぎの かげ
        const int x = i * 71 + (i * 37) % 40 - static_cast<int>(cam * 0.28f);
        if (x < -12 || x > kScreenW + 12) continue;
        const int h = 34 + (i * 13) % 22;
        for (int k = 0; k < h; ++k) s.hline(x - std::min(k / 4, 5), 224 - h + k, std::min(k / 4, 5) * 2 + 1, hex(0x46225A));
    }
}

void column(Screen& s, int x, int base, int h) {
    const int cx = x + 8;
    s.fillRect(cx - 9, base - 4, 18, 4, kMarbleMid);
    s.fillRect(cx - 6, base - h, 12, h - 4, hex(0xD8CCE0));
    for (int k = 0; k < 4; ++k) s.vline(cx - 5 + k * 3, base - h, h - 4, k == 3 ? kMarbleDark : hex(0xA898B8));
    s.vline(cx - 6, base - h, h - 4, kMarble);
    s.fillRect(cx - 10, base - h - 7, 20, 3, kMarble);
    s.fillRect(cx - 8, base - h - 4, 16, 4, kMarbleMid);
    for (int d : {-10, 6}) {  // うずまき
        s.rect(cx + d, base - h - 4, 5, 5, kMarble);
        s.pset(cx + d + 2, base - h - 2, kGold);
    }
}
void cypress(Screen& s, int x, int base) {
    s.fillRect(x + 6, base - 8, 4, 8, hex(0x503040));
    for (int k = 0; k < 58; ++k) {
        const int hw = k < 30 ? k / 5 + 1 : 7 - (k > 50 ? (k - 50) / 2 : 0);
        s.hline(x + 8 - hw, base - 64 + k, hw * 2, hex(0x285058));
        s.hline(x + 8 - hw, base - 64 + k, hw / 2 + 1, hex(0x407870));
    }
}

const char* const kMeander[5] = {"1111111.", "1.....1.", "1.111.1.", "1.1...1.", "1.11111."};

void groundCell(Screen& s, const ShadeSim& m, int cx, int cy, int x, int y) {
    const bool city = m.stage == 1;
    auto solid = [&](int a, int b) { const char c = m.at(a, b); return c == '#' || b >= m.height(); };
    const bool top = !solid(cx, cy - 1);
    int depth = 0;
    while (depth < 3 && solid(cx, cy - depth - 1)) ++depth;
    const bool rose = m.stage >= 2;  // あけがたの いろの いし
    const Color base = rose ? (depth == 0 ? hex(0xF4E4DC) : depth == 1 ? hex(0xCCA8B4) : hex(0x94789C)) : city ? (depth == 0 ? hex(0xE8E8F0) : depth == 1 ? hex(0xB8C8D8) : hex(0x88A0B8))
                            : depth == 0 ? kMarbleMid : depth == 1 ? hex(0x9080A8) : hex(0x685488);
    s.fillRect(x, y, 16, 16, base);
    const Color line = rose ? (depth == 0 ? hex(0xD0B0B4) : depth == 1 ? hex(0x94789C) : hex(0x604C78)) : city ? (depth == 0 ? hex(0xB8C0D0) : depth == 1 ? hex(0x88A0B8) : hex(0x587890)) : depth == 0 ? hex(0xA090B8) : depth == 1 ? hex(0x685488) : kDeep;
    s.hline(x, y + 15, 16, line);
    s.vline(x + ((cx + cy) % 2 ? 0 : 8), y, 16, line);
    if (top) {
        s.fillRect(x, y, 16, 3, kMarble);
        s.hline(x, y + 3, 16, kGold);
        for (int j = 0; j < 5; ++j)
            for (int i = 0; i < 16; ++i)
                if (kMeander[j][i % 8] == '1') s.pset(x + i, y + 6 + j, city ? hex(0x2878A0) : rose ? hex(0xC05868) : hex(0x7060A0));
        s.hline(x, y + 12, 16, kGold);
    }
    if (!solid(cx - 1, cy)) s.vline(x, y, 16, top ? kMarble : kMarbleMid);
    if (!solid(cx + 1, cy)) s.vline(x + 15, y, 16, city ? hex(0x587890) : rose ? hex(0x604C78) : kDeep);
}

Color mixc(uint32_t a, uint32_t b, double k) {
    k = std::clamp(k, 0.0, 1.0);
    auto ch = [&](int sh) {
        const int x = static_cast<int>((a >> sh) & 0xFF), y = static_cast<int>((b >> sh) & 0xFF);
        return static_cast<uint32_t>(x + static_cast<int>((y - x) * k)) << sh;
    };
    return hex(ch(16) | ch(8) | ch(0));
}
// あけがたの そら: k 0 = よるの おわり、1 = あさ
void dawnSky(Screen& s, double k, int t) {
    s.gradientV(0, 0, kScreenW, 150, mixc(0x141040, 0x58A8E0, k), mixc(0x5C3C88, 0xF8C8C0, k));
    s.gradientV(0, 150, kScreenW, kScreenH - 150, mixc(0x5C3C88, 0xF8C8C0, k), mixc(0xD87888, 0xFFF0B0, k));
    if (k < 0.75)
        for (int i = 0; i < 46; ++i)
            if ((t / 22 + i) % 7 && i > k * 60) s.pset((i * 67 + 13) % kScreenW, (i * 43 + 9) % 170, i % 5 ? hex(0xE0D0F8) : hex(0xF8E8B0));
}
void drawTowerBack(Screen& s, const ShadeSim& m, float camY, int t) {
    const double k = 1.0 - camY / std::max(1.f, m.height() * 16.f - kScreenH);  // のぼるほど あさに ちかづく
    const double glow = m.boss == ShadeSim::Boss::Down ? std::min(1.0, 0.6 + m.bt / 120.0) : k * 0.6;
    dawnSky(s, glow, t);
    // くもの うみ (とおざかる)
    const int sea = 262 - static_cast<int>(camY * 0.10f) + 60;
    for (int i = 0; i < 3; ++i) cloudRow(s, t * (0.05f + i * 0.04f) + i * 40, sea + i * 20, 30 + i * 8, mixc(0x8C64A0, 0xF8D8D8, glow * 0.8 + i * 0.1), mixc(0xB888B8, 0xFFF0E8, glow));
    for (int i = 0; i < 9; ++i) {  // ながれる くも
        const int y = static_cast<int>(i * 210 + 60 - camY * 0.45f), x = static_cast<int>((i * 97 + t * (0.1 + i % 3 * 0.05))) % (kScreenW + 90) - 60;
        if (y < -20 || y > kScreenH) continue;
        for (int j = 0; j < 5; ++j) disc(s, x + j * 11, y + (j % 2) * 3, 8 + (j == 2) * 4, mixc(0xA078B0, 0xFFF0F0, glow));
    }
    // とうの おくの はしら
    for (int row = 19; row < m.height() - 3; row += 9) {
        const int y = row * 16 - static_cast<int>(camY);
        if (y < -150 || y > kScreenH) continue;
        const Color c = hex(0x9878A8), l = hex(0xC0A0C0);
        s.fillRect(16, y, kScreenW - 32, 5, c);
        s.hline(16, y, kScreenW - 32, l);
        for (int x : {26, 76, 158, 208}) {
            s.fillRect(x, y + 5, 8, 139, c);
            s.vline(x + 1, y + 5, 139, l);
            s.vline(x + 5, y + 5, 139, hex(0x7C6090));
            s.fillRect(x - 3, y + 5, 14, 3, l);
        }
        for (int x = 34; x < 208; x += 3) {  // アーチ
            const int seg = x < 76 ? 0 : x < 158 ? 1 : 2, x0 = seg == 0 ? 34 : seg == 1 ? 84 : 166, x1 = seg == 0 ? 76 : seg == 1 ? 158 : 208;
            if (x < x0 || x >= x1) continue;
            const double u = (x - (x0 + x1) / 2.0) / ((x1 - x0) / 2.0);
            s.fillRect(x, y + 5, 3, static_cast<int>(16 * u * u), c);
        }
    }
}
void drawHomeBack(Screen& s, const ShadeSim& m, float cam, int t) {
    const double k = 0.25 + 0.65 * cam / std::max(1.f, m.width() * 16.f);
    dawnSky(s, k, t);
    const int sx = 190 - static_cast<int>(cam * 0.006f), sy = 176 - static_cast<int>(k * 70);  // のぼる おひさま
    for (int i = 0; i < 20; ++i) {
        const double a = i * 0.314 + t * 0.004;
        for (int d = 30; d < 40 + (i % 2) * 14; ++d) s.pset(sx + static_cast<int>(d * std::cos(a)), sy + static_cast<int>(d * std::sin(a)), hex(0xF8E8A0));
    }
    disc(s, sx, sy, 26, hex(0xF8D068));
    disc(s, sx, sy, 21, hex(0xFFF4C0));
    for (int i = 0; i < 9; ++i) {  // とおざかる みやこ
        const int x = i * 118 + 20 - static_cast<int>(cam * 0.13f);
        if (x < -60 || x > kScreenW + 10) continue;
        if (i % 2) temple(s, x, 226, 64, 40 + i % 3 * 8, mixc(0x9068A0, 0xE0B8C0, k), mixc(0xB088B8, 0xFFE8D8, k));
        else dome(s, x, 230, 34, 50 + i % 3 * 12, mixc(0x8868A0, 0xD8B0C0, k), mixc(0xA888B8, 0xF8E0D8, k), hex(0xE0A858));
    }
    cloudRow(s, cam * 0.3f + t * 0.05f, 216, 34, mixc(0xA878A8, 0xF8D8D0, k), mixc(0xC8A0C0, 0xFFF4E8, k));
}
// くろい おひさま (とうの てっぺん)
void drawSunBoss(Screen& s, const ShadeSim& m, int t) {
    using B = ShadeSim::Boss;
    const int x = static_cast<int>(m.bx);
    int y = static_cast<int>(m.by) - 16;
    if (m.boss == B::Down) {  // かげが ほどけて、ほんとうの おひさまが のぼる
        const int up = std::min(70, m.bt);
        y -= up * std::max(0, y - 84) / 70;
        for (int k = 0; k < 28; ++k) {
            const double a = k * 0.2244 + t * 0.006;
            for (int d = 24; d < 30 + up / 2 + (k % 2) * 14; d += 1) s.pset(x + static_cast<int>(d * std::cos(a)), y + static_cast<int>(d * std::sin(a)), k % 2 ? hex(0xFFF8D0) : hex(0xF8D058));
        }
        disc(s, x, y, 24, hex(0xF8C850));
        disc(s, x, y, 20, hex(0xFFF0A8));
        for (int k = 0; k < 26 && up < 70; ++k) {
            const double a = k * 2.4;
            const int d = 14 + up * (2 + k % 3);
            disc(s, x + static_cast<int>(d * std::cos(a)), y + static_cast<int>(d * std::sin(a) * 0.8) - up / 2, 4 - up / 24, hex(0x281848));
        }
        return;
    }
    const bool stun = m.boss == B::Stun, aim = m.boss == B::Aim;
    const int puff = aim ? std::min(5, m.bt / 6) : 0, sh = aim && (t / 2) % 2 ? 1 : 0, lit = m.litTorches();
    const int mad = m.bossHp() - m.bhp;
    for (int k = 0; k < 20; ++k) {  // ほのおの わ
        const double a = k * 0.314 + t * (stun ? 0.005 : 0.02 + mad * 0.01);
        const int r = 21 + puff + (k % 2) * 7 + static_cast<int>(2 * std::sin(t * 0.15 + k));
        for (int d = 17; d < r; ++d) s.fillRect(x + sh + static_cast<int>(d * std::cos(a)), y + static_cast<int>(d * std::sin(a)), 2, 2, stun ? hex(0xB89870) : aim ? hex(0xF86040) : d > 22 ? hex(0xF08038) : hex(0xF8D060));
    }
    disc(s, x + sh, y, 18 + puff, stun ? hex(0xD0B080) : hex(0xF8E098));
    disc(s, x + sh, y, 16 + puff, hex(0x140A2C));
    for (int k = 0; k < 5; ++k)  // なかで うごめく かげ
        disc(s, x + static_cast<int>(9 * std::cos(t * 0.03 + k * 1.3)), y + static_cast<int>(8 * std::sin(t * 0.04 + k * 2.1)), 3, hex(0x382058));
    if (stun) {
        for (int d : {-8, 4})
            for (int k = 0; k < 5; ++k) { s.fillRect(x + d + k, y - 3 + k, 2, 1, kWhite); s.fillRect(x + d + 4 - k, y - 3 + k, 2, 1, kWhite); }
        for (int k = 0; k < 4; ++k) ui::star(s, x - 3 + static_cast<int>(24 * std::cos(t * 0.1 + k * 1.57)), y - 26 + static_cast<int>(5 * std::sin(t * 0.1 + k * 1.57)));
    } else {
        const int look = std::clamp(static_cast<int>(m.x - m.bx) / 24, -3, 3), open = (t % 170) < 6 ? 1 : 6;
        s.fillRect(x - 9 + sh, y - open / 2 - 1, 18, open + 2, hex(0xF8F0E0));  // ひとつめ
        s.fillRect(x - 11 + sh, y - 1, 22, 2, hex(0xF8F0E0));
        s.fillRect(x - 3 + look + sh, y - open / 2 - 1, 6, open + 2, mad >= 2 ? hex(0xE82840) : hex(0xE88020));
        s.fillRect(x - 1 + look + sh, y - open / 2, 2, open, hex(0x140A2C));
    }
    if (m.boss == B::Charge && m.bt < 60 && (t / 5) % 2)  // なぎはらう ところ
        for (int k = 0; k < 14; ++k) s.fillRect(8 + k * 16, 232, 9, 3, hex(0xF86040));
    for (int k = 0; k < lit; ++k) {  // せいかの ひかりが さす
        int n = 0;
        for (const auto& f : m.torches)
            if (f.lit && n++ == k)
                for (int j = 0; j < 30; ++j) s.fillRect(static_cast<int>(f.x + (x - f.x) * j / 30), static_cast<int>(f.y - 14 + (y - f.y + 14) * j / 30), 2, 2, (j + t / 3) % 5 < 2 ? kWhite : hex(0xF8E080));
    }
}
// せいどうの きょじん タロ (うしろに そびえる からだ)
void drawGiantBody(Screen& s, const ShadeSim& m, int off, int t) {
    const int cx = (m.arena + 7) * 16 - off;
    if (cx < -90 || cx > kScreenW + 90) return;
    const bool down = m.boss == ShadeSim::Boss::Down, awake = m.boss != ShadeSim::Boss::Off && !down;
    const int mad = m.bossHp() - m.bhp, dy = down ? std::min(70, m.bt) : static_cast<int>(2 * std::sin(t * 0.04));
    const Color mid = hex(0xA87038), lit = hex(0xE0A860), dark = hex(0x684020), rust = hex(0x58A088);
    s.fillRect(cx - 34, 186 + dy, 26, 60, dark);  // あし
    s.fillRect(cx + 8, 186 + dy, 26, 60, dark);
    for (int k = 0; k < 70; ++k) {  // むね
        const int hw = 48 - k / 3;
        s.hline(cx - hw, 120 + dy + k, hw * 2, k % 14 == 13 ? dark : mid);
        s.hline(cx - hw, 120 + dy + k, 12, k % 14 == 13 ? dark : lit);
    }
    for (int d : {-1, 1}) disc(s, cx + d * 50, 130 + dy, 15, d < 0 ? lit : mid);
    s.roundRect(cx - 21, 66 + dy, 42, 48, mid, dark);  // かぶと
    s.fillRect(cx - 17, 70 + dy, 8, 38, lit);
    s.fillRect(cx - 3, 54 + dy, 6, 40, rust);
    for (int k = 0; k < 20; ++k) s.fillRect(cx - 20 + k * 2, 56 + dy - static_cast<int>(8 * std::sin(k * 0.157)), 2, 9, hex(0xC03848));
    s.fillRect(cx - 14, 86 + dy, 28, 7, hex(0x281418));
    const Color eye = down ? hex(0x604838) : mad >= 2 ? hex(0xF84030) : hex(0xF8E060);
    if (awake || down)
        for (int d : {-9, 4}) s.fillRect(cx + d, 87 + dy, 5, 5, eye);
    disc(s, cx, 144 + dy, 10, dark);  // むねの ひ
    disc(s, cx, 144 + dy, 7, down ? hex(0x584038) : (t / 8) % 2 ? hex(0xF89040) : hex(0xF8C060));
    for (int k = 0; k < mad * 5; ++k) s.fillRect(cx - 34 + (k * 23) % 66, 124 + dy + (k * 17) % 56, 5, 1 + k % 3, rust);
}
void drawGiantFist(Screen& s, const ShadeSim& m, int off, int t) {
    if (m.boss == ShadeSim::Boss::Off || m.boss == ShadeSim::Boss::Down) return;
    const int shake = m.boss == ShadeSim::Boss::Aim ? (t % 4 < 2 ? 2 : -2) : 0;
    const int x = static_cast<int>(m.bx) - off + shake, y = static_cast<int>(m.by), cx = (m.arena + 7) * 16 - off;
    if (m.boss == ShadeSim::Boss::Idle || m.boss == ShadeSim::Boss::Aim)
        for (int k = 0; k < 4; ++k) s.blendRect(x - 18 + k * 3, 238 - k, 36 - k * 6, 1, hex(0x301820), 11);  // おちる ところ
    const int sx = cx + (x < cx ? -50 : 50), sy = 130;
    for (int k = 0; k <= 12; ++k) disc(s, sx + (x - sx) * k / 12, sy + (y - 34 - sy) * k / 12, k % 3 ? 7 : 9, k % 3 ? hex(0x885828) : hex(0xC89048));
    const bool stun = m.boss == ShadeSim::Boss::Stun;
    s.roundRect(x - 18, y - 32, 36, 32, stun ? hex(0xC08850) : hex(0xA87038), hex(0x482810));
    s.fillRect(x - 15, y - 29, 30, 5, stun && (t / 6) % 2 ? hex(0xF8F090) : hex(0xE0A860));
    for (int k = 0; k < 4; ++k) s.roundRect(x - 17 + k * 9, y - 14, 8, 13, hex(0xD09850), hex(0x482810));
    if (stun)
        for (int k = 0; k < 3; ++k) ui::star(s, x - 3 + static_cast<int>(22 * std::cos(t * 0.1 + k * 2.1)), y - 42 + static_cast<int>(4 * std::sin(t * 0.1 + k * 2.1)));
}


void slab(Screen& s, int x, int y, int w, bool cracked) {
    s.fillRect(x, y, w, 7, kMarbleMid);
    s.fillRect(x, y, w, 2, kMarble);
    s.hline(x, y + 6, w, kMarbleDark);
    if (cracked)
        for (int i = 3; i < w; i += 7) { s.vline(x + i, y + 1, 3, kDeep); s.pset(x + i + 1, y + 4, kDeep); }
    else s.hline(x, y + 4, w, kGold);
}

void olive(Screen& s, int x, int y) {
    s.fillRect(x + 5, y + 5, 6, 7, hex(0x90B040));
    s.fillRect(x + 6, y + 4, 4, 9, hex(0x90B040));
    s.fillRect(x + 6, y + 6, 2, 2, hex(0xE0F090));
    s.fillRect(x + 8, y + 1, 5, 2, hex(0x487838));
    s.vline(x + 8, y + 1, 4, hex(0x487838));
}
void shard(Screen& s, int x, int y, int t, bool full = true) {
    const Color a = full ? hex(0xB088F8) : hex(0x584870), b = full ? hex(0xF0E0FF) : hex(0x786890);
    for (int k = 0; k < 7; ++k) {
        s.hline(x + 8 - k * 5 / 7, y + 1 + k, k * 10 / 7 + 1, a);
        s.hline(x + 8 - k * 5 / 7, y + 14 - k, k * 10 / 7 + 1, a);
    }
    s.vline(x + 7, y + 3, 9, b);
    if (full && (t / 12) % 4 == 0) { s.pset(x + 13, y + 2, kWhite); s.pset(x + 2, y + 11, kWhite); }
}
void pomegranate(Screen& s, int x, int y) {
    disc(s, x + 8, y + 9, 5, hex(0xD03048));
    s.fillRect(x + 7, y + 1, 3, 4, hex(0xE0A048));
    s.fillRect(x + 5, y + 6, 2, 2, hex(0xF8A0A0));
    s.fillRect(x + 8, y + 9, 3, 3, hex(0x801830));
}
void brazier(Screen& s, int x, int y, bool lit, int t) {
    s.fillRect(x + 2, y + 5, 12, 3, kGold);
    s.fillRect(x + 4, y + 8, 8, 2, hex(0xA87830));
    for (int k = 0; k < 6; ++k) { s.pset(x + 5 - k / 3, y + 10 + k, kGold); s.pset(x + 10 + k / 3, y + 10 + k, kGold); }
    if (!lit) return;
    for (int k = 0; k < 3; ++k) {
        const int h = 9 + static_cast<int>(3 * std::sin(t * 0.25 + k * 2));
        s.fillRect(x + 4 + k * 3, y + 5 - h + (k != 1) * 4, 3, h - (k != 1) * 4, k == 1 ? hex(0xF8E090) : hex(0xF07838));
    }
}

}  // namespace

// むらに たつ いしの もん
void drawShadeGate(Screen& s, int x, int y, uint32_t frame) {
    const int t = static_cast<int>(frame);
    x -= 8;
    y -= 22;
    s.fillRect(x + 7, y + 8, 18, 28, hex(0x201038));
    for (int k = 0; k < 14; ++k) {  // うずまく たそがれ
        const double a = k * 0.8 + t * 0.05;
        const int r = 2 + k * 9 / 14;
        s.fillRect(x + 16 + static_cast<int>(r * std::cos(a)) - 1, y + 22 + static_cast<int>(r * 1.3 * std::sin(a)), 2, 2, k % 2 ? hex(0xB060C0) : hex(0xF0A078));
    }
    for (int d : {1, 25}) {
        s.fillRect(x + d, y + 8, 6, 28, hex(0xE0D8E8));
        s.vline(x + d + 2, y + 9, 26, hex(0xA898B8));
        s.vline(x + d + 5, y + 8, 28, hex(0x8870A0));
        s.fillRect(x + d - 1, y + 34, 8, 4, kMarble);
    }
    s.fillRect(x - 2, y + 4, 36, 5, kMarble);
    s.hline(x - 2, y + 8, 36, kGold);
    for (int k = 0; k < 6; ++k) s.hline(x + 16 - k * 3, y - 2 + k, k * 6 + 1, k == 5 ? kMarbleMid : kMarble);
}

// ------------------------------------------------------------ ステージを えがく (こうりゃくぼんでも つかう)
void drawShadeWorld(Screen& s, const ShadeSim& m, float cam, int t, bool actors, float camY) {
    const int offY = static_cast<int>(camY);
    const bool dawn = m.stage >= 2;
    const bool city = m.stage == 1;
    if (city) drawCityBack(s, cam, t);
    else if (m.tower()) drawTowerBack(s, m, camY, t);
    else if (m.stage == 3) drawHomeBack(s, m, cam, t);
    else drawSkyBack(s, cam, t);
    const int c0 = static_cast<int>(cam) / 16 - 1, off = static_cast<int>(cam);
    auto each = [&](auto fn) {
        for (int cx = std::max(0, c0 - 1); cx <= std::min(m.width() - 1, c0 + 18); ++cx)
            for (int cy = std::max(0, offY / 16 - 1); cy <= std::min(m.height() - 1, offY / 16 + 18); ++cy) fn(cx, cy, cx * 16 - off, cy * 16 - offY, m.at(cx, cy));
    };
    if (city) drawGiantBody(s, m, off, t);
    each([&](int cx, int, int x, int y, char c) {
        if (c == '|') column(s, x, y + 16, 62 + (cx * 7) % 3 * 12);
        else if (c == 'Y') cypress(s, x, y + 16);
    });
    each([&](int cx, int cy, int x, int y, char c) {
        switch (c) {
            case '#': groundCell(s, m, cx, cy, x, y); break;
            case '=': slab(s, x, y, 16, false); break;
            case 'N': {  // はずむ くも
                const int sq = std::fabs(m.x - cx * 16 - 8) < 14 && std::fabs(m.y - cy * 16) < 14 ? 3 : 0;
                disc(s, x + 8, y + 7 + sq, 8, hex(0xF0C8E0));
                disc(s, x + 8, y + 5 + sq, 7, kWhite);
                s.hline(x + 2, y + 12, 12, hex(0xE0A8D0));
                if ((t / 16) % 2) { s.pset(x + 6, y - 3, kWhite); s.pset(x + 10, y - 5, kWhite); }
                break;
            }
            case 'D': {
                const int k = m.crumble[static_cast<size_t>(cy * m.width() + cx)];
                if (k < 36) slab(s, x + (k > 0 ? (t / 2) % 2 : 0), y, 16, true);
                else if (k < 60) slab(s, x, y + (k - 36) * (k - 36) / 4, 16, true);
                else if (k > 150 && (t / 3) % 2) slab(s, x, y, 16, true);
                break;
            }
            case 'B':
                s.fillRect(x, y, 16, 16, hex(0xB09078));
                s.rect(x, y, 16, 16, hex(0x685058));
                for (int k = 0; k < 12; ++k) s.pset(x + 3 + k * 3 / 4, y + 2 + k + (k % 3), hex(0x402838));
                for (int k = 0; k < 6; ++k) s.pset(x + 10 - k, y + 8 + k / 2, hex(0x402838));
                break;
            case 'T':
                for (int k = 0; k < 16; ++k) {
                    const int a = static_cast<int>(5 * std::sin((y + k) * 0.4)), b = static_cast<int>(5 * std::sin((y + k) * 0.4 + 3));
                    s.fillRect(x + 7 + a, y + k, 3, 1, hex(0x487050));
                    s.fillRect(x + 7 + b, y + k, 3, 1, hex(0x305848));
                    if (k % 5 == 0) { s.pset(x + 6 + a, y + k, hex(0xE07090)); s.pset(x + 11 + b, y + k, hex(0xD0D0A0)); }
                }
                break;
            case '^':
                for (int i = 0; i < 2; ++i)
                    for (int k = 0; k < 10; ++k) s.hline(x + 4 + i * 8 - k / 3, y + 6 + k, k / 3 * 2 + 1, k < 4 ? kMarble : hex(0xB08850));
                break;
            case 'W':
                for (int k = 0; k < 2; ++k) {
                    const int yy = ((cy * 16 + k * 29 - t * 3) % 48 + 48) % 48;
                    if (yy < 16) s.fillRect(x + 3 + (k * 7 + cx * 5) % 11, y + yy, 2, std::min(12, 16 - yy), k ? kWhite : hex(0xC8F0F8));
                }
                s.blendRect(x, y, 16, 16, hex(0xE0F8FF), 3);
                break;
            case '1': case '2': {
                const Color a = c == '1' ? hex(0xF06070) : hex(0x4890F0), b = c == '1' ? hex(0xF8B0B0) : hex(0xA8D0F8);
                if (!m.beatOn(c)) {
                    for (int k = 0; k < 16; k += 4) { s.hline(x + k, y, 2, a); s.hline(x + k, y + 6, 2, a); }
                } else if (!m.beatWarn(c) || (t / 4) % 2) {
                    s.fillRect(x, y, 16, 7, a);
                    s.fillRect(x, y, 16, 2, b);
                    s.fillRect(x + 6, y + 3, 4, 2, kWhite);
                    s.hline(x, y + 6, 16, hex(0x303858));
                }
                break;
            }
            case '~': {
                if (city) {
                    const bool first = m.at(cx, cy - 1) != '~';
                    const int bob = static_cast<int>(2 * std::sin(t * 0.03 + cx));
                    if (first) disc(s, x + 8, y + 8 + bob, 10, kWhite);
                    s.fillRect(x, y + (first ? 9 : 0), 16, first ? 7 : 16, hex(0xF4ECF4));
                    if (cx % 3 == 0) s.hline(x + 2, y + 11, 9, hex(0xE0D0E4));
                    break;
                }
                const bool top = m.at(cx, cy - 1) != '~';
                s.fillRect(x, y, 16, 16, hex(0x180C30));
                if (top) {
                    for (int i = 0; i < 16; ++i) s.pset(x + i, y + 1 + static_cast<int>(1.5 * std::sin((x + off + i) * 0.4 + t * 0.06)), hex(0x9060C0));
                }
                s.hline(x + (cx * 5 + t / 8) % 12, y + 6 + (cx * 3) % 7, 4, hex(0x503078));
                break;
            }
            case 'o': olive(s, x, y + static_cast<int>(1.5 * std::sin(t * 0.08 + cx))); break;
            case 'S': shard(s, x, y + static_cast<int>(2 * std::sin(t * 0.06)), t); break;
            case 'P': pomegranate(s, x, y); break;
            case 'C': brazier(s, x, y, false, t); break;
            case 'c': brazier(s, x, y, true, t); break;
            default: break;
        }
    });
    for (int cx = std::max(0, c0); cx <= std::min(m.width() - 1, c0 + 17); ++cx) {  // かわの こおり
        const int k = m.frozen[static_cast<size_t>(cx)];
        if (k == 0 || (k < 60 && (t / 4) % 2)) continue;
        const int x = cx * 16 - off;
        s.fillRect(x, 240, 16, 13, hex(0x98D8F0));
        s.fillRect(x, 240, 16, 3, kWhite);
        s.hline(x + 3, 246, 7, hex(0xD8F4F8));
        s.vline(x + 15, 243, 10, hex(0x60A8D0));
    }
    for (const auto& b : m.bridges) {
        if (b.t < 60 && (t / 4) % 2) continue;
        const int x = static_cast<int>(b.x) - off, y = static_cast<int>(b.y) - offY, w = std::min(ShadeSim::kBridgeW, (241 - b.t) * 8);
        s.fillRect(x, y, w, 5, hex(0xF8D860));
        s.fillRect(x, y, w, 2, kWhite);
        for (int k = 4; k < w; k += 8) s.vline(x + k, y + 5, 3 + (t / 5 + k) % 6, hex(0xF8E8A0));
    }
    for (const auto& l : m.lifts) {  // まわる くるまの じくと スポーク
        if (l.wheel <= 0) continue;
        const int hx = static_cast<int>(l.homeX) + 24 - off, hy = static_cast<int>(l.homeY) - offY, tx = static_cast<int>(l.x) + 24 - off, ty = static_cast<int>(l.y) + 3 - offY;
        for (int k = 0; k <= 22; ++k) s.fillRect(hx + (tx - hx) * k / 22 - 1, hy + (ty - hy) * k / 22 - 1, 3, 3, k % 2 ? kGold : hex(0xA87830));
        for (int k = 0; k < 40 && l.phase == 0; ++k) {
            const double a = k * 0.157 + t * 0.011;
            s.fillRect(hx + static_cast<int>(30 * std::cos(a)), hy + static_cast<int>(30 * std::sin(a)), 3, 3, k % 4 ? kGold : hex(0xF8E8A0));
        }
        disc(s, hx, hy, 9, hex(0xA87830));
        disc(s, hx, hy, 6, hex(0xF8E090));
    }
    for (const auto& f : m.torches) {
        brazier(s, static_cast<int>(f.x) - 8 - off, static_cast<int>(f.y) - 16 - offY, f.lit, t);
        if (!f.lit && (t / 20) % 2) s.rect(static_cast<int>(f.x) - 9 - off, static_cast<int>(f.y) - 17 - offY, 18, 18, hex(0xF8E8A0));
    }
    for (const auto& l : m.lifts) {
        const int x = static_cast<int>(l.x) - off, y = static_cast<int>(l.y) - offY;
        if (x < -50 || x > kScreenW) continue;
        if (l.endX > 0) {  // てんまの くるま
            const int hop = l.run && l.dx > 0 ? static_cast<int>(3 * std::sin(t * 0.3)) : 0, hx = x + 58, hy = y - 4 + hop;
            s.fillRect(x, y, 48, 4, kGold);
            for (int k = 0; k < 12; ++k) s.hline(x + k / 2, y + 4 + k / 2, 48 - k, k % 4 ? hex(0xD04858) : kGold);
            s.fillRect(x - 2, y - 10, 5, 14, kGold);
            for (int wx : {12, 36}) {
                disc(s, x + wx, y + 12, 6, hex(0xA07020));
                disc(s, x + wx, y + 12, 4, hex(0xF8E090));
                s.fillRect(x + wx - 4 + (t / 4) % 2 * 3, y + 11, 3, 2, hex(0xA07020));
            }
            s.hline(x + 46, y + 2, 12, hex(0x806030));
            const bool fly = l.dx > 0;
            s.blit(pegasus(), hx - 12, hy - 20);
            for (int k = 0; k < 4; ++k) {  // あし
                const int step = fly ? static_cast<int>(4 * std::sin(t * 0.3 + (k < 2 ? 0 : 2.2) + (k % 2) * 0.8)) : 0, lx = hx - 6 + k * 4 + (k > 1 ? 5 : 0);
                for (int j = 0; j < 9; ++j) s.fillRect(lx + step * j / 9, hy + 5 + j, 2, 1, j > 6 ? hex(0xB08030) : k % 2 ? hex(0xB8C0DC) : hex(0xE8ECF8));
            }
            const double lift = fly ? 0.5 + 0.7 * std::sin(t * 0.3) : 0.9;  // つばさ
            for (int k = 0; k < 20; ++k) {
                const int wx = hx + 6 - k, wy = hy - 5 - static_cast<int>(k * lift);
                s.vline(wx, wy, 9 - k / 3, k % 4 == 3 ? hex(0xA8B8E0) : kWhite);
                s.pset(wx, wy - 1, hex(0x8898C8));
            }
            continue;
        }
        slab(s, x, y, 48, false);
        for (int k = 0; k < 4; ++k) s.hline(x + 8 + k * 3, y + 7 + k, 32 - k * 6, hex(0x9080A8));
        s.fillRect(x + 21, y + 11, 6, 2, (t / 8) % 2 ? hex(0xF0A0F0) : hex(0xB060C0));
    }
    // もんばんが いる あいだは いりぐちに こうしが おりる
    if (!dawn && m.boss != ShadeSim::Boss::Off && m.boss != ShadeSim::Boss::Down) {
        const int x = (m.arena - 1) * 16 - off;
        for (int k = 0; k < 3; ++k) {
            s.fillRect(x + 1 + k * 5, 0, 3, 240, hex(0xA87830));
            s.vline(x + 1 + k * 5, 0, 240, kGold);
        }
        for (int y = 20; y < 240; y += 44) s.fillRect(x, y, 16, 4, kGold);
    }
    if (!actors) t = 0;
    for (const auto& f : m.foes) {
        const int x = static_cast<int>(std::lround(f.x)) - off, y = static_cast<int>(std::lround(f.y)) - offY;
        if (f.dead || x < -20 || x > kScreenW + 20 || y < -20 || y > kScreenH + 40) continue;
        switch (f.kind) {
            case Foe::Amphora: s.blit(amphora(), x - 8, y - 16 - (f.t / 8) % 2, {.flipX = f.vx > 0}); break;
            case Foe::Harpy: s.blit(harpy((f.t / 8) % 2), x - 8, y - 12, {.flipX = f.vx > 0}); break;
            case Foe::Archer: s.blit(archer((f.t / 7) % 2), x - 8, y - 12, {.flipX = m.x < f.x}); break;
            case Foe::Statue: s.blit(statue(!f.stone), x - 8 + (f.stone ? 0 : (t / 3) % 2), y - 26, {.flipX = m.x > f.x}); break;
            case Foe::Gorgon: s.blit(gorgon(f.t % 150 > 110), x - 8, y - 18); break;
            case Foe::Orb:
                if (m.tower() && m.boss != ShadeSim::Boss::Off) {  // くろい ひのたま
                    disc(s, x, y - 4, 6, (f.t / 4) % 2 ? hex(0xF88040) : hex(0xF8C050));
                    disc(s, x, y - 4, 4, hex(0x201038));
                    break;
                }
                if (city || m.tower()) {  // きんの や
                    const float n = std::max(0.1f, std::sqrt(f.vx * f.vx + f.vy * f.vy));
                    for (int k = -7; k < 7; ++k) s.fillRect(x + static_cast<int>(f.vx / n * k), y - 4 + static_cast<int>(f.vy / n * k), 2, 2, k > 3 ? kWhite : k < -4 ? hex(0xE05070) : hex(0xB07818));
                    break;
                }
                disc(s, x, y - 4, 4, hex(0xD8C020));
                disc(s, x, y - 4, 2, hex(0xF8F8C0));
                break;
            case Foe::Bark:
                if (city) {  // じめんを はしる しょうげき
                    for (int k = 0; k < 6; ++k) s.fillRect(x - 6 + k * 2, y - 4 - (k * 5 + t) % 9, 3, 4 + (k * 5 + t) % 9, k % 2 ? hex(0xF8E8C0) : hex(0xD09850));
                    break;
                }
                disc(s, x, y - 4, 5, hex(0x7040B0));
                disc(s, x, y - 4, 2, hex(0xE0B0F8));
                break;
            case Foe::Flame:
                disc(s, x, y - 4, 4, hex(0xF07030));
                disc(s, x + (f.vx > 0 ? 1 : -1), y - 4, 2, hex(0xF8F0A0));
                s.fillRect(x - (f.vx > 0 ? 9 : -5), y - 5, 5, 2, hex(0xF0A040));
                break;
        }
        if (f.ice > 0) {
            const int sh = f.ice < 60 ? (t / 3) % 2 : 0;
            s.blendRect(x - 10 + sh, y - 19, 20, 19, hex(0xA0E0F8), 9);
            s.rect(x - 10 + sh, y - 19, 20, 19, hex(0xD8F8FF));
            s.fillRect(x - 7 + sh, y - 16, 2, 6, kWhite);
        }
    }
    if (city) drawGiantFist(s, m, off, t);
    if (m.tower() && m.boss != ShadeSim::Boss::Off) drawSunBoss(s, m, t);
    // もんばん ケルベ
    if (m.stage == 0) {
        const int x = static_cast<int>(m.bx) - off;
        if (x > -40 && x < kScreenW + 40) {
            const bool down = m.boss == ShadeSim::Boss::Down, stun = m.boss == ShadeSim::Boss::Stun;
            const bool run = m.boss == ShadeSim::Boss::Charge;
            const int shake = m.boss == ShadeSim::Boss::Aim ? (t / 2) % 3 - 1 : 0;
            const int y = static_cast<int>(m.by) - (run ? (t / 4) % 2 * 2 : 0), d = m.bdir;
            const Color fur = stun || down ? hex(0x706098) : hex(0x584880);
            for (int k = 0; k < 4; ++k) {
                const int lx = x - 16 + k * 10 + shake, lift = run ? ((t / 4 + k) % 2) * 3 : 0;
                s.fillRect(lx, y - 9, 6, 9 - lift, k % 2 ? fur : hex(0x403060));
                s.fillRect(lx - 1, y - 2 - lift, 7, 2, hex(0xD8C8D8));
            }
            s.roundRect(x - 20 + shake, y - 25, 38, 18, fur, hex(0x180C28));
            s.fillRect(x - 14 + shake, y - 11, 24, 3, hex(0x8878B0));
            const int wag = down ? (t / 4) % 2 * 4 : 0;
            for (int k = 0; k < 6; ++k) s.fillRect(x - d * (18 + k) - 1, y - 24 - k * 2 - wag, 4, 4, k > 3 ? hex(0xE07090) : fur);
            s.fillRect(x + d * 8 - 6, y - 25, 14, 4, kGold);  // くびわ
            const int bob = static_cast<int>(1.5 * std::sin(t * 0.1));
            s.blit(dogHead(stun), x + d * 2 - 8 + shake, y - 40 + bob, {.flipX = d > 0});
            s.blit(dogHead(stun), x + d * 22 - 8 + shake, y - 38 - bob, {.flipX = d > 0});
            s.blit(dogHead(stun), x + d * 14 - 8 + shake, y - 29 + (stun ? 4 : 0), {.flipX = d > 0});
            if (stun)
                for (int k = 0; k < 4; ++k) ui::star(s, x - 3 + static_cast<int>(24 * std::cos(t * 0.1 + k * 1.57)), y - 52 + static_cast<int>(5 * std::sin(t * 0.1 + k * 1.57)));
        }
    }
}

namespace {

const ShadeSim* g_live = nullptr;
bool g_talking = false;

const Lines kIntro = {
    "…たてごとの ねが\nとおくで ひびいている。",
    "むらさきの そらに くろい おひさま。\nここが『かげの くに』…？",
    "？？？「だれ… だれ？」",
    "エコー「わたしは エコー… エコー。\nことばを くりかえす こ… のこ。」",
    "エコー「ちびがみは ここでは\nすがたを たもてないの… ないの。」",
    "エコー「だから きみの からだに\nやどって もらうの… もらうの。」",
    "『かみおろし』が\nできるように なった！",
    "A: ジャンプ\nB: やどした かみの ちから",
    "ちからは タイプごとに ちがうよ。\nいろんな こを やどして みよう。",
    "L・R: やどす ちびがみを かえる\nなかよしな こほど ちからが つづく。",
    "エコー「きみの かげは\nしんでんの おくへ… おくへ。」",
};
const Lines kPathLines = {
    "エコー「ここは ふりかえらずの みち…\nみち。」",
    "エコー「ひだりを むいたら だめ。\nかげの なみに のまれる… まれる。」",
    "エコー「まえだけ みて… みて。」",
};
const Lines kBossLines = {
    "ぐるるるる…！",
    "エコー「もんばんの ケルベ… ルベ。\nかべに ぶつかった ときが すき… すき！」",
};
const Lines kWinLines = {
    "ケルベ「…くぅーん」",
    "おおきな いぬは しっぽを ふって\nじゃれついて きた！",
    "エコー「この こ、ずっと ひとりで\nもんを まもって いたの… いたの。」",
    "へやの おくに だれか いる。\n…{N}の かげだ！",
    "かげは にっこり わらうと\nそらへ とんで いって しまった。",
    "エコー「あっちは『オリュンの みやこ』…\nみやこ。」",
    "エコー「みやこの おうさまが\nかげを あつめて いるの… いるの。」",
    "{N}「…『ユラ』と いう ひとを\nしっている？」",
    "エコー「ユラ…」",
    "エコー「…どうして かな。 その なまえ、\nむねが いたいの… いたいの。」",
};

// オリュンの みやこ
const Lines kCityIntro = {
    "くもの うえに しろがねの まち…！\n『オリュンの みやこ』だ。",
    "エコー「まちの ひと みんな\nかげが ないの… ないの。」",
    "エコー「かげを あつめて いるのは\nおうさま ゼノス… ノス。」",
    "エコー「おうさまは おくの きゅうでん…\nでん。」",
};
const Lines kGiantLines = {
    "ごごごごご…！",
    "エコー「せいどうの きょじん タロ…\nタロ。 てが おちて くる… くる。」",
    "エコー「じめんに ささった てを\nうえから ふんで… んで！」",
};
const Lines kCityWin = {
    "きょじんは しずかに ひざを ついた。",
    "？？？「みごとだ、ちいさな もの。」",
    "ゼノス「わたしは ゼノス。\nこの みやこの おう。」",
    "ゼノス「おひさまが きえた ひから\nくには こごえはじめた。」",
    "ゼノス「かげは ひかりの うら。\nもやせば くにが あたたまる。」",
    "{N}「そんな… かげを かえして！」",
    "ゼノス「ならば とりもどすが いい。\nおまえ じしんの てから な。」",
    "{N}の かげが\nゆらりと たちあがった…！",
};
const Lines kShadowWon = {
    "かげは {N}を みつめて\nにっこり わらった。",
    "かげが あしもとに もどった！\n{N}は かげを とりもどした！",
    "ゼノス「みごと… だが このままでは\nくにが こおりついて しまう。」",
    "エコー「…おもいだした。」",
    "エコー「わたしの なまえは ユラ。\nわたしには おにいちゃんが いた。」",
    "ことばが もう くりかえさない…！",
    "ゼノス「その むすめの かげこそ\nひを ともす さいごの ひとつ。」",
    "くろい かぜが まきおこり\nユラの すがたが きえた…！",
    "ゼノス「『あけがたの とう』で まつ。\nおまえの ひかりを みせて みよ。」",
};
const Lines kShadowLost = {
    "{N}の かげは\nかなしそうに くびを ふった。",
    "エコー「かげは ここで まってる…\nてる。 また いこう… こう。」",
};
// あけがたの とう
const Lines kTowerIntro = {
    "ヤソマガ「わたしも とおれた…！\nおまえの かげの おかげだ。」",
    "ヤソマガ「もんは すぐに とじようと\nする。わたしが ささえよう。」",
    "ヤソマガ「{N}、ユラを たのむ。\nけっして ふりかえるな。」",
    "くもの はてまで とどく とう…\n『あけがたの とう』だ！",
    "したから かげの なみが\nせりあがって くる！ のぼろう！",
};
const Lines kZenosLines = {
    "ゼノス「よく ここまで のぼった。」",
    "{N}「ユラを かえして！」",
    "ゼノス「みよ。あの おひさまは\nひかりを うしなって しまった。」",
    "ゼノス「わたしが かげを もやさねば\nこの くには こおりつく。」",
    "ゼノス「おうとして まけられぬ。\nいかずちよ、きたれ！」",
};
const Lines kZenosWon = {
    "ゼノス「おまえの ちびがみは…\nなんと あたたかい ひかりか。」",
    "ユラ「おうさま、もう やめて！\nおひさまは きえて ないの！」",
    "ユラ「もやした かげの けむりが\nそらを かくして いるだけ！」",
    "ゼノス「な… なんだと…！\nわたしの したことが…！」",
};
const Lines kSunLines = {
    "くろい おひさまが\nめを ひらいた…！",
    "ユラ「3つの せいかを ともして！\nまぶしくて おちて くるから！」",
    "ユラ「おちたら うえから ふんで！」",
};
const Lines kZenosLost = {
    "ゼノス「まだ その ひかりでは\nこの くにを てらせぬ。」",
    "ゼノス「であなおして くるが いい。\nわたしは ここに いる。」",
};
const Lines kSunWin = {
    "くろい おひさまから\nかげが あふれだした…！",
    "かげは ひとつ ひとつ\nもとの ひとへ かえって いく。",
    "ユラ「わたしの かげも もどった！」",
    "ゼノス「すまなかった…\nひかりの うらに かげは ある。」",
    "ゼノス「わたしは こわくて\nそれを わすれて いたのだな。」",
    "ゼノス「のこった かげが あばれる！\nとうが くずれるぞ！ もんへ！」",
};
const Lines kHomeStart = {
    "ユラは {N}の てを\nぎゅっと にぎった。",
    "ユラ「いこう、{N}！\nぜったい ふりかえらないでね！」",
};
const Lines kHomeGoal = {
    "ヤソマガが もんの むこうから\nてを のばして いる！",
    "ヤソマガ「こんどは… はなさない！」",
    "3にんは てを つないで\nひかりの なかへ とびこんだ…！",
};
struct HintDef { int stage; char ch; int nth, lead; const char* text; };
const HintDef kHints[] = {
    {0, 'E', 0, 9, "エコー「つぼの へいしは\nうえから ふもう… ふもう。」"},
    {0, '~', 0, 7, "エコー「くろい かわに\nおちないで… ないで。」"},
    {0, 'T', 0, 9, "エコー「いばらは ひで もえるの。\nよるなら すりぬける… ける。」"},
    {0, 'G', 0, 9, "エコー「いしの かおは にらむの…\nむの。 とびこえて… えて。」"},
    {0, 'S', 1, 11, "エコー「はなれじまへは かぜ・みず・\nき・ひかりの こ… のこ。」"},
    {0, 'B', 0, 7, "エコー「ひびの かべは つちの こか\nよるの こ… のこ。」"},
    {0, 'D', 0, 8, "エコー「ひびの ゆかは くずれるの…\nはしって… しって。」"},
    {1, 'W', 0, 7, "エコー「かぜの はしらに のれば\nうえへ いける… ける。」"},
    {1, '1', 0, 7, "エコー「あかと あおの ゆかは\nこうたいで きえるの… えるの。」"},
    {1, 'K', 0, 6, "エコー「せきぞうは みていない ときに\nうごくの… くの。 ふりむいて！」"},
    {1, 'V', 0, 6, "エコー「てんまの くるまに のって…\nのって。 とりに きをつけて。」"},
    {2, 'W', 0, 3, "かぜの はしらで いっきに のぼろう。"},
    {2, 'N', 0, 3, "くもの ゆかは たかく はずむ！\nよこに うごいて のりうつろう。"},
    {2, 'T', 0, 3, "いばらの むこうに かけら！\nひか よるの こなら いける。"},
    {2, 'R', 0, 6, "まわる くるまに のって\nうえまで はこんで もらおう。"},
    {3, '^', 0, 12, "うしろから こえが する…\n『おーい… まって…』"},
    {3, 'H', 0, 14, "ユラ「きいちゃ だめ！\nかげの なみの こえだよ！」"},
    {3, '1', 0, 10, "『こっちを みて…\nほんの すこしで いいから…』"},
    {3, 'C', 1, 16, "ユラ「{N}の て、あったかい。\nもう すこしだよ！」"},
    {3, 'X', 0, 22, "ヤソマガ「ユラ…！\nこっちだ！ はしれ！」"},
    {1, '^', 0, 7, "エコー「とげの おくに かけら… けら。\nかねか よるの こなら… なら。」"},
};

class ShadeScene final : public Scene {
public:
    ShadeScene(const GameState& g, int stage, int tale) : g_(g), stage_(stage), tale_(tale) { g_live = &m_; }
    ~ShadeScene() override {
        if (g_live == &m_) g_live = nullptr;
        g_talking = false;
    }

    void enter(Console& c) override {
        applyOptions(c, g_.opt);
        fade_ = 16;
        if (tale_ != 0 && stage_ == 2) {  // ゼノスとの しょうぶの あと
            if (tale_ == 1) g_.beaten.set(kZenosBit);
            if (g_.opt.autosave) saveGame(c, g_, kAutoKey);
            begin(c, 2);
            toTop();
            nameT_ = 0;
            if (tale_ == 2) {
                m_.y = 240;
                phase_ = Phase::Tale;
                say(kZenosLost, [this] { phase_ = Phase::Leave; });
            }
            return;
        }
        if (stage_ < 0 && g_.beat(kShadeStageBit)) {  // どこへ いくか えらぶ
            stage_ = g_.beat(kCityStageBit) ? 1 : 0;
            m_ = ShadeSim(stage_);
            phase_ = Phase::Select;
            c.audio().playMusic(&music::shade());
            listChoices();
            // いちばん あたらしい ばしょに カーソルを あわせる
            const int want = g_.beat(kDawnBit) ? 6 : g_.beat(kTowerBit) ? 3 : g_.beat(kTowerTopBit) ? 4 : g_.beat(kShadowBit) ? 2 : g_.beat(kCityStageBit) ? 5 : 1;
            for (size_t i = 0; i < choices_.size(); ++i)
                if (choices_[i].to == want) select_ = static_cast<int>(i);
            return;
        }
        begin(c, std::max(0, stage_));
        if (tale_ == 0) return;
        // かげとの しょうぶの あと
        m_.boss = ShadeSim::Boss::Down;
        m_.bt = 70;
        m_.x = m_.arena * 16.f + 60;
        m_.y = 240;
        m_.dir = 1;
        m_.invul = 0;
        m_.foes.clear();
        nameT_ = 0;
        phase_ = Phase::Tale;
        say(tale_ == 1 ? kShadowWon : kShadowLost, [this] { phase_ = Phase::Leave; });
    }

    const Song* song() const {
        return stage_ == 1 ? &music::shadeCity() : stage_ == 2 ? &music::shadeTower() : stage_ == 3 ? &music::shadeHome() : &music::shade();
    }
    void toTop() {
        m_.checkX = 120;
        m_.checkY = 240;
        m_.respawn(true);
        camY_ = 0;
    }

    void begin(Console& c, int stage) {
        stage_ = stage;
        m_ = ShadeSim(stage);
        phase_ = Phase::Play;
        c.audio().playMusic(song());
        pick(0);
        m_.respawn(true);
        camY_ = camYTo();
        trail_.clear();
        bossTold_ = pathTold_ = false;
        nameT_ = stage == 3 ? 0 : nameT_;
        const auto& st = shadeStage(stage);
        auto col = [&](char ch, int nth) {
            if (stage == 2) {  // とうでは したからの たかさ
                for (int j = m_.height() - 1; j >= 0; --j)
                    if (st[static_cast<size_t>(j)].find(ch) != std::string::npos && nth-- == 0) return m_.height() - j;
                return 1 << 20;
            }
            for (int i = 0; i < m_.width(); ++i)
                for (const auto& r : st)
                    if (r[static_cast<size_t>(i)] == ch && nth-- == 0) return i;
            return 1 << 20;
        };
        hints_.clear();
        for (const auto& h : kHints)
            if (h.stage == stage) hints_.push_back({col(h.ch, h.nth) - h.lead, h.text});
        fade_ = 16;
        if (tale_ != 0 && stage != 3) return;
        if (stage == 3) say(kHomeStart);
        else if (stage == 2 && !g_.beat(kTowerIntroBit)) say(kTowerIntro, [this] { g_.beaten.set(kTowerIntroBit); });
        else if (!g_.beat(kShadeEchoBit)) say(kIntro, [this] { g_.beaten.set(kShadeEchoBit); });
        else if (stage == 1 && !g_.beat(kCityIntroBit)) say(kCityIntro, [this] { g_.beaten.set(kCityIntroBit); });
    }

    void update(Console& c) override {
        ++t_;
        ++g_.playFrames;
        const float cy = camYTo();
        camY_ = std::fabs(cy - camY_) > 260 ? cy : camY_ + (cy - camY_) * 0.14f;
        Input& in = c.input();
        g_talking = box_.active() || phase_ != Phase::Play;
        if (fade_ > 0 && phase_ != Phase::Leave && phase_ != Phase::Fight) { --fade_; return; }
        if (phase_ == Phase::Play && !box_.active()) {
            trail_.push_back({m_.x, m_.y, m_.dir, m_.anim});
            if (trail_.size() > 11) trail_.erase(trail_.begin());
        }
        for (auto& p : dust_) { p.x += p.vx; p.y += p.vy; p.vy += p.g; --p.life; }
        dust_.erase(std::remove_if(dust_.begin(), dust_.end(), [](const Dust& p) { return p.life <= 0; }), dust_.end());
        if (box_.active()) {
            box_.update(c);
            g_talking = box_.active();
            if (box_.justClosed() && then_) {
                auto f = then_;
                then_ = nullptr;
                f();
            }
            return;
        }
        switch (phase_) {
            case Phase::Play: play(c, in); break;
            case Phase::Select: choose(c, in); break;
            case Phase::Tale: break;
            case Phase::Fight: fight(c); break;
            case Phase::Pause:
                if (in.repeat(kUp) || in.repeat(kDown)) { pauseSel_ ^= 1; c.audio().play(uri::sfx::cursor()); }
                if (in.pressed(kB) || in.pressed(kStart) || (in.pressed(kA) && pauseSel_ == 0)) {
                    c.audio().play(uri::sfx::cancel());
                    phase_ = Phase::Play;
                } else if (in.pressed(kA)) {
                    c.audio().play(uri::sfx::confirm());
                    phase_ = Phase::Leave;
                }
                break;
            case Phase::Dead:
                if (++wait_ < 90) break;
                m_.respawn(true);
                fade_ = 16;
                phase_ = Phase::Play;
                c.audio().playMusic(song());
                break;
            case Phase::Won:
                if (!m_.ground) m_.step(0, 0);  // ちゃくちするまで
                m_.bt = std::min(70, m_.bt + 1);
                if (++wait_ == 80) say(stage_ == 3 ? kHomeGoal : stage_ == 2 ? kSunWin : stage_ == 0 ? kWinLines : meetsShadow() ? kCityWin : Lines{kCityWin[0]}, [this] { phase_ = stage_ == 3 ? Phase::Leave : Phase::Result; wait_ = 0; });
                break;
            case Phase::Result:
                if (++wait_ == 1) settle(c);
                if (wait_ > 60 && in.pressed(kA)) {
                    if (stage_ == 2 && !g_.beat(kDawnBit)) begin(c, 3);  // つづけて にげる
                    else phase_ = meetsShadow() ? Phase::Fight : Phase::Leave;
                }
                break;
            case Phase::Leave:
                if (++fade_ >= 16) leave(c);
                break;
        }
    }

    void draw(Console&, Screen& s) override {
        const int t = static_cast<int>(t_);
        const float cam = phase_ == Phase::Select ? static_cast<float>(t % 4000) * 0.5f : camera();
        drawShadeWorld(s, m_, cam, t, true, camY_);
        if (phase_ == Phase::Select) return drawSelect(s);
        if (phase_ == Phase::Won || phase_ == Phase::Result || phase_ == Phase::Tale || phase_ == Phase::Fight) drawMyShade(s, cam);
        drawCast(s, cam);
        const bool meet = !g_.beat(kShadeEchoBit) || (stage_ == 1 && !g_.beat(kCityIntroBit)) || (stage_ == 1 && phase_ == Phase::Tale && box_.page() < (tale_ == 1 ? 7u : 9u));
        if (meet && box_.active()) s.blit(echoGirl(), phase_ == Phase::Tale ? 96 : 74, 218 + static_cast<int>(2 * std::sin(t * 0.07)), {.flipX = true});
        drawHero(s, cam);
        for (const auto& p : dust_) s.fillRect(static_cast<int>(p.x - cam), static_cast<int>(p.y - camY_), p.size, p.size, p.c);
        if (m_.chasing() && m_.boss != ShadeSim::Boss::Down) drawWave(s, cam);
        if (m_.tide < 9e5f) drawTide(s);
        drawHud(s);
        if (hintT_ > 0 && !box_.active()) {
            ui::window(s, 4, 46, kScreenW - 8, 44);
            s.text(16, 56, hint_, ui::kText, kClear, 15);
        }
        if (phase_ == Phase::Pause) {
            ui::window(s, 60, 110, 120, 54);
            s.text(86, 122, "つづける", ui::kText, ui::kTextShadow);
            s.text(86, 142, "むらへ もどる", ui::kText, ui::kTextShadow);
            ui::cursor(s, 72, 122 + pauseSel_ * 20, t_);
        }
        if (phase_ == Phase::Dead) {
            s.blendRect(0, 0, kScreenW, kScreenH, hex(0x100820), std::min(13, wait_ / 3));
            const char* l = "かげに のまれた…";  // どの ステージも おなじ
            s.text((kScreenW - Screen::textWidth(l)) / 2, 130, l, hex(0xD8C0F0), kInk);
        }
        if (phase_ == Phase::Result) drawResult(s);
        box_.draw(s, t_);
        if (fade_ > 0) s.blendRect(0, 0, kScreenW, kScreenH, hex(0x180C30), std::min(16, fade_));
    }

private:
    enum class Phase { Select, Tale, Fight, Play, Pause, Dead, Won, Result, Leave };
    struct Dust { float x, y, vx, vy, g; int life, size; Color c; };
    struct Hint { int col; const char* text; };
    struct Step { float x, y; int dir, anim; };
    struct Choice { const char* name; int to, shards; };  // to: 0〜3 ステージ、4 とうの てっぺん、5 じぶんの かげ、-1 もどる

    void say(const Lines& l, std::function<void()> f = nullptr) {
        box_.place(44, 60);  // ゆかが かくれないように うえに だす
        box_.open(l, g_.name);
        then_ = std::move(f);
        g_talking = true;
    }
    const Chibi* host() const { return g_.party.empty() ? nullptr : &g_.party[static_cast<size_t>(host_)]; }
    void pick(int d) {
        const int n = static_cast<int>(g_.party.size());
        if (n == 0) return;
        host_ = (host_ + d + n) % n;
        const Chibi& m = *host();
        m_.setBoon(boonOf(speciesDef(m.species).type), 60 + hearts(m) * 16);
        nameT_ = 110;
    }
    void burst(float x, float y, int n, Color c, float sp) {
        for (int i = 0; i < n; ++i) {
            const double a = i * 6.283 / n + t_;
            dust_.push_back({x, y, static_cast<float>(std::cos(a) * sp), static_cast<float>(std::sin(a) * sp - 0.6), 0.08f, 18 + i % 8, 2 + i % 2, c});
        }
    }

    // はじめて みやこを こえた とき・まだ かげに かっていない ときは つづけて しょうぶ
    bool meetsShadow() const { return stage_ == 1 && !g_.beat(kShadowBit); }
    void listChoices() {
        choices_ = {{"たそがれの しんでん", 0, kShadeShardBit}, {"オリュンの みやこ", 1, kCityShardBit}};
        if (g_.beat(kShadowBit)) choices_.push_back({"あけがたの とう", 2, kTowerShardBit});
        if (g_.beat(kTowerTopBit)) choices_.push_back({"とうの てっぺん", 4, -1});
        if (g_.beat(kTowerBit)) choices_.push_back({"かえりみち", 3, -1});
        if (g_.beat(kCityStageBit)) choices_.push_back({"じぶんの かげと しょうぶ", 5, -1});
        if (g_.beat(kDawnBit)) choices_.insert(choices_.begin(), {"みやこを あるく", 6, -1});
        choices_.push_back({"むらへ もどる", -1, -1});
    }
    void choose(Console& c, Input& in) {
        const int n = static_cast<int>(choices_.size());
        if (in.repeat(kUp)) { select_ = (select_ + n - 1) % n; c.audio().play(uri::sfx::cursor()); }
        if (in.repeat(kDown)) { select_ = (select_ + 1) % n; c.audio().play(uri::sfx::cursor()); }
        const int to = in.pressed(kB) ? -1 : choices_[static_cast<size_t>(select_)].to;
        if (!in.pressed(kB) && !in.pressed(kA)) return;
        c.audio().play(to < 0 ? uri::sfx::cancel() : uri::sfx::confirm());
        if (to < 0) phase_ = Phase::Leave;
        else if (to == 5) { phase_ = Phase::Fight; stage_ = 1; }
        else if (to == 6) {
            g_.map = MapId::Olyun;
            g_.x = 12;
            g_.y = 19;
            g_.dir = Dir::Down;
            c.goTo(makeField(g_, true), 3);
            g_live = nullptr;
        }
        else if (to == 4) { begin(c, 2); toTop(); }
        else begin(c, to);
    }
    void drawSelect(Screen& s) const {
        const int n = static_cast<int>(choices_.size());
        ui::window(s, 22, 42, 196, 26 + n * 26);
        for (int i = 0; i < n; ++i) {
            const Choice& o = choices_[static_cast<size_t>(i)];
            const int y = 58 + i * 26;
            s.text(52, y, o.name, ui::kText, ui::kTextShadow);
            for (int k = 0; k < 3 && o.shards >= 0; ++k) shard(s, 160 + k * 16, y - 4, static_cast<int>(t_), g_.beat(o.shards + k));
        }
        ui::cursor(s, 38, 58 + select_ * 26, t_);
        if (fade_ > 0) s.blendRect(0, 0, kScreenW, kScreenH, hex(0x180C30), std::min(16, fade_));
    }
    // とうの てっぺんの おう
    void fightZenos(Console& c) {
        g_.healParty();
        int lv = 55;
        for (const auto& p : g_.party) lv = std::max(lv, p.level);
        lv = std::min(lv, 80);
        BattleSetup b;
        b.kind = BattleKind::Last;
        b.trainer = b.zenos = b.boss = true;
        b.trainerName = "ゼノス";
        b.trainerLook = Look::Zenos;
        b.color = hex(0xE0A838);
        for (SpeciesId id : {SpeciesId::Goraikou, SpeciesId::Shinatobe, SpeciesId::Mikaboshi, SpeciesId::Masokagami, SpeciesId::Hyouka}) b.enemies.push_back(makeChibi(id, lv));
        b.enemies.push_back(makeChibi(SpeciesId::Raiji, std::min(kMaxLevel, lv + 2)));
        b.loseLine = "「この ひかりは… おひさまと\nおなじ あたたかさ…」";
        b.reward = 9000;
        c.goTo(makeBattle(g_, b), 3);
        g_live = nullptr;
    }
    // じぶんの かげ: てもちの まえから 4たいと おなじ ちびがみを つかう
    void fight(Console& c) {
        if (++fade_ < 16) return;
        if (stage_ == 2) return fightZenos(c);
        g_.healParty();
        BattleSetup b;
        b.kind = BattleKind::Last;
        b.trainer = true;
        b.shade = true;
        b.trainerName = g_.name + "の かげ";
        b.trainerLook = Look::Hero;
        b.color = hex(0x6048A0);
        for (size_t i = 0; i < g_.party.size() && i < 4; ++i) b.enemies.push_back(g_.party[i]);
        b.loseLine = "かげは なにも いわずに\nほほえんだ…";
        b.reward = 5000;
        c.goTo(makeBattle(g_, b), 3);
        g_live = nullptr;
    }

    void play(Console& c, Input& in) {
        if (in.pressed(kStart)) {
            c.audio().play(sfx::menuOpen());
            phase_ = Phase::Pause;
            pauseSel_ = 0;
            return;
        }
        if (in.pressed(kL) || in.pressed(kR) || in.pressed(kSelect)) {
            pick(in.pressed(kL) ? -1 : 1);
            c.audio().play(uri::sfx::cursor());
        }
        if (nameT_ > 0) --nameT_;
        if (hintT_ > 0) --hintT_;
        uint16_t held = 0;
        for (uint16_t b : {kLeft, kRight, kA, kB})
            if (in.held(b)) held |= b;
        const auto was = m_.boss;
        m_.step(held, static_cast<uint16_t>(held & ~prev_));
        prev_ = held;
        if (quake_ > 0) --quake_;
        sounds(c);
        for (auto& h : hints_)
            if (stage_ == 2 ? m_.height() - m_.y / 16 > h.col && m_.height() - m_.y / 16 < h.col + 14 : m_.x > h.col * 16 && m_.x < (h.col + 30) * 16) {
                hint_ = h.text;
                if (const auto at = hint_.find("{N}"); at != std::string::npos) hint_.replace(at, 3, g_.name);
                hintT_ = 230;
                h.col = 1 << 20;
            }
        if (!pathTold_ && stage_ == 0 && m_.x > (m_.pathA - 4) * 16 && m_.ground) {
            pathTold_ = true;
            say(kPathLines);
        }
        if (was == ShadeSim::Boss::Off && m_.boss == ShadeSim::Boss::Idle) {
            if (stage_ == 2) return atTop(c);
            c.audio().playMusic(&music::shadeBoss());
            if (!bossTold_) say(stage_ == 1 ? kGiantLines : kBossLines);
            bossTold_ = true;
        } else if (was != ShadeSim::Boss::Off && m_.boss == ShadeSim::Boss::Off) {
            c.audio().playMusic(song());
        }
        if (m_.boss == ShadeSim::Boss::Down) {
            phase_ = Phase::Won;
            wait_ = 0;
            c.audio().playMusic(&music::victory());
        } else if (m_.life <= 0) {
            phase_ = Phase::Dead;
            wait_ = 0;
            c.audio().stopMusic();
        }
    }

    // てっぺんに ついた: かけらと オリーブは ここで うけとる
    void atTop(Console& c) {
        g_.beaten.set(kTowerTopBit);
        if (!g_.beat(kZenosBit)) {
            g_.money = std::min(kMoneyMax, g_.money + takeShards() + m_.olives * 30);
            if (g_.opt.autosave) saveGame(c, g_, kAutoKey);
            c.audio().playMusic(&music::shadeBoss());
            say(kZenosLines, [this] { phase_ = Phase::Fight; fade_ = 0; });
            return;
        }
        c.audio().playMusic(&music::shadeBoss());
        if (!bossTold_) {
            Lines l = tale_ == 1 ? kZenosWon : Lines{};
            l.insert(l.end(), kSunLines.begin(), kSunLines.end());
            say(l);
        }
        bossTold_ = true;
    }
    int takeShards() {
        static const int kBase[] = {kShadeShardBit, kCityShardBit, kTowerShardBit};
        int got = 0;
        for (int i = 0; i < 3 && stage_ < 3; ++i)
            if (((m_.shards >> i) & 1) && !g_.beat(kBase[stage_] + i)) {
                g_.beaten.set(static_cast<size_t>(kBase[stage_] + i));
                got += 1500;
            }
        return got;
    }

    void sounds(Console& c) {
        using S = ShadeSim;
        auto on = [&](unsigned e) { return (m_.events & e) != 0; };
        static const Sfx olv = {{0, {0, 1175.f, 0, 0.05f, 0.25f, Wave::Pulse25}}, {3, {0, 1568.f, 0, 0.09f, 0.25f, Wave::Pulse25}}};
        static const Sfx hurt = {{0, {0, 420.f, 120.f, 0.22f, 0.4f, Wave::Pulse50}}};
        static const Sfx pop = {{0, {1, 220.f, 700.f, 0.08f, 0.4f, Wave::Pulse25}}, {0, {2, 1800.f, 0, 0.06f, 0.3f, Wave::Noise}}};
        static const Sfx brk = {{0, {2, 900.f, 0, 0.2f, 0.5f, Wave::Noise}}, {4, {2, 400.f, 0, 0.2f, 0.45f, Wave::Noise}}};
        static const Sfx fire = {{0, {2, 2600.f, 0, 0.16f, 0.35f, Wave::Noise}}, {0, {1, 500.f, 900.f, 0.1f, 0.25f, Wave::Pulse12}}};
        static const Sfx bub = {{0, {1, 500.f, 1300.f, 0.16f, 0.35f, Wave::Triangle}}};
        static const Sfx roar = {{0, {1, 150.f, 60.f, 0.4f, 0.55f, Wave::Pulse75}}, {0, {2, 300.f, 0, 0.35f, 0.4f, Wave::Noise}}};
        static const Sfx gust = {{0, {2, 1200.f, 0, 0.3f, 0.35f, Wave::Noise}}, {0, {1, 400.f, 1000.f, 0.25f, 0.22f, Wave::Triangle}}};
        static const Sfx bolt = {{0, {2, 4000.f, 0, 0.08f, 0.55f, Wave::Noise}}, {4, {2, 700.f, 0, 0.35f, 0.5f, Wave::Noise}}, {0, {1, 1600.f, 100.f, 0.2f, 0.4f, Wave::Pulse50}}};
        static const Sfx ice = {{0, {0, 2093.f, 0, 0.06f, 0.28f, Wave::Pulse12}}, {4, {0, 2637.f, 0, 0.06f, 0.28f, Wave::Pulse12}}, {8, {0, 3136.f, 0, 0.12f, 0.28f, Wave::Pulse12}}};
        static const Sfx holy = {{0, {0, 784.f, 0, 0.08f, 0.3f, Wave::Triangle}}, {4, {0, 988.f, 0, 0.08f, 0.3f, Wave::Triangle}}, {8, {0, 1319.f, 0, 0.2f, 0.3f, Wave::Triangle}}};
        static const Sfx dark = {{0, {1, 700.f, 140.f, 0.28f, 0.35f, Wave::Pulse12}}};
        static const Sfx whip = {{0, {1, 300.f, 1400.f, 0.10f, 0.3f, Wave::Pulse25}}};
        static const Sfx clang = {{0, {0, 1760.f, 0, 0.05f, 0.35f, Wave::Pulse12}}, {2, {0, 2349.f, 0, 0.1f, 0.25f, Wave::Pulse12}}};
        static const Sfx empty = {{0, {0, 160.f, 0, 0.06f, 0.25f, Wave::Pulse50}}};
        if (on(S::EvGust)) { c.audio().play(gust); burst(m_.x, m_.y, 14, hex(0xC8F0F0), 1.9f); }
        if (on(S::EvBolt)) c.audio().play(bolt);
        if (on(S::EvIce)) c.audio().play(ice);
        if (on(S::EvBridge | S::EvSoul)) c.audio().play(holy);
        if (on(S::EvPhase)) { c.audio().play(dark); burst(m_.x, m_.y - 8, 12, hex(0x8060C8), 1.4f); }
        if (on(S::EvVine)) c.audio().play(whip);
        if (on(S::EvClang)) { c.audio().play(clang); burst(m_.x + m_.dir * 8, m_.y - 10, 5, hex(0xF8F0C0), 1.3f); }
        if (on(S::EvEmpty)) c.audio().play(empty);
        if (on(S::EvJump)) { c.audio().play(sfx::jump()); burst(m_.x, m_.y, 4, kMarbleMid, 0.6f); }
        if (on(S::EvOlive)) c.audio().play(olv);
        if (on(S::EvHurt)) c.audio().play(hurt);
        if (on(S::EvFall)) { c.audio().play(hurt); fade_ = m_.life > 0 ? 16 : 0; }
        if (on(S::EvStomp)) { c.audio().play(pop); burst(m_.x, m_.y, 8, hex(0xE09050), 1.4f); }
        if (on(S::EvBreak)) { c.audio().play(brk); burst(m_.boss == S::Boss::Stun ? m_.bx : m_.x + m_.dir * 12, m_.y - 10, 12, hex(0xC0A890), 1.8f); }
        if (on(S::EvShard)) { c.audio().play(sfx::save()); burst(m_.x, m_.y - 10, 14, hex(0xC8A0FF), 1.6f); }
        if (on(S::EvCheck | S::EvHeal)) { c.audio().play(sfx::save()); burst(m_.x, m_.y - 16, 8, hex(0xF8D060), 1.0f); }
        if (on(S::EvFlame)) c.audio().play(fire);
        if (on(S::EvDash)) c.audio().play(brk);
        if (on(S::EvBubble)) { c.audio().play(bub); burst(m_.x, m_.y, 18, hex(0xA0D8FF), 2.2f); }
        if (on(S::EvCart)) c.audio().play(holy);
        if (on(S::EvTorch)) { c.audio().play(fire); c.audio().play(holy); burst(m_.x, m_.y - 12, 14, hex(0xF8D060), 1.6f); }
        if (on(S::EvBounce)) { c.audio().play(bub); burst(m_.x, m_.y, 10, kWhite, 1.6f); }
        if (on(S::EvSlam)) { c.audio().play(brk); quake_ = 14; for (int d : {-14, 14}) burst(m_.bx + d, 238, 10, hex(0xE0C898), 2.0f); }
        if (on(S::EvBossRoar)) c.audio().play(roar);
        if (on(S::EvBossHit)) { c.audio().play(brk); c.audio().play(pop); burst(m_.bx, m_.by - 30, 16, hex(0xF8E080), 2.0f); }
    }

    float camYTo() const {
        if (!m_.tower() || m_.boss != ShadeSim::Boss::Off) return 0;
        return std::clamp(m_.y - 172, 0.f, m_.height() * 16.f - kScreenH);
    }
    float camera() const {
        if (stage_ == 3) return std::clamp(m_.x - 88, 0.f, (m_.width() - 15) * 16.f);
        if (m_.tower()) return quake_ > 0 ? (quake_ / 2 % 2 ? 2.f : -2.f) : 0.f;
        const float end = (m_.width() - 15) * 16.f;
        if (m_.boss != ShadeSim::Boss::Off) return std::min(end, m_.arena * 16.f - 10) + (quake_ > 0 ? (quake_ / 2 % 2 ? 2 : -2) : 0);
        return std::clamp(m_.x - 104, 0.f, end);
    }

    void drawHero(Screen& s, float cam) const {
        const int x = static_cast<int>(std::lround(m_.x - cam)), y = static_cast<int>(std::lround(m_.y - camY_));
        const Color bc = boonColor(m_.boon);
        if (m_.cast > 2 && host()) {  // やどっている かみの すがたが かさなる
            const int lift = 24 - m_.cast;
            for (int k = 0; k < 10; ++k) {
                const double a = k * 0.628 + t_ * 0.1;
                s.fillRect(x + static_cast<int>((8 + lift) * std::cos(a)), y - 10 + static_cast<int>((8 + lift) * std::sin(a)), 2, 2, k % 2 ? kWhite : bc);
            }
            drawChibi(s, host()->species, x - 16 - m_.dir * 12, y - 32 - lift / 2, 1, m_.dir > 0, m_.cast < 7 && m_.cast % 2 ? bc : kClear);
        }
        drawBoon(s, x, y, bc);
        if (phase_ == Phase::Dead || (m_.invul > 0 && m_.life > 0 && (t_ / 3) % 2 && phase_ == Phase::Play)) return;
        const int walk = (m_.anim / 6) % 4;
        const int step = !m_.ground ? 1 : m_.anim == 0 ? 0 : walk == 1 ? 1 : walk == 3 ? 2 : 0;
        if (m_.phase > 0 || m_.iron) drawTinted(s, x, y, step);
        else drawPerson(s, Look::Hero, m_.dir > 0 ? Dir::Right : Dir::Left, step, x - 8, y - 16);
        if (m_.boon != Boon::None && t_ % 9 == 0) s.fillRect(x - 6 + static_cast<int>(t_ / 9 * 5) % 13, y - 22, 2, 2, bc);
    }
    // かげぬけ (むらさきの かげ)・くろがね (てつの からだ)
    void drawTinted(Screen& s, int x, int y, int step) const {
        static thread_local Screen tmp;
        tmp.clear(hex(0xFF00FF));
        drawPerson(tmp, Look::Hero, m_.dir > 0 ? Dir::Right : Dir::Left, step, 20, 20);
        for (int j = 0; j < 28; ++j)
            for (int i = 0; i < 20; ++i) {
                const Color c = tmp.get(18 + i, 14 + j);
                if (c == hex(0xFF00FF)) continue;
                const int lum = (c & 31) + ((c >> 5) & 31) + ((c >> 10) & 31);
                const Color to = m_.iron ? (lum > 60 ? hex(0xF0F4F8) : lum > 34 ? hex(0x98A4B8) : hex(0x485068))
                                         : (i + j + static_cast<int>(t_ / 2)) % 5 == 0 ? hex(0xC0A0FF) : hex(0x281848);
                s.pset(x - 10 + i, y - 22 + j, to);
            }
        if (m_.iron && (t_ / 6) % 4 == 0) ui::star(s, x + 3, y - 18);
    }
    // ちからごとの みため
    void drawBoon(Screen& s, int x, int y, Color bc) const {
        const int t = static_cast<int>(t_), d = m_.dir;
        if (m_.gliding) {
            for (int side : {-1, 1})
                for (int k = 0; k < 22; ++k) {  // おおきな はごろも
                    const int wy = y - 17 - k / 2 + static_cast<int>(3 * std::sin(t * 0.3 + k * 0.3));
                    s.fillRect(x + side * (4 + k), wy, 1, 7 - k / 5, k % 6 == 0 ? kWhite : bc);
                }
            for (int k = 0; k < 6; ++k) s.hline(x - d * (20 + (t * 5 + k * 17) % 60) - 6, y - 26 + k * 6, 12, k % 2 ? kWhite : hex(0xB8E8F0));
        }
        if (m_.swift)
            for (int k = 0; k < 5; ++k) s.hline(x - d * (14 + (t * 6 + k * 13) % 34) - 7, y - 18 + k * 4, 14 - k, k % 2 ? hex(0xF8E0B8) : bc);
        if (m_.dash > 0) {
            for (int k = 1; k < 6; ++k) s.fillRect(x - d * k * 7 - 4, y - 16 + (k * 5) % 11, 8, 6, k % 2 ? bc : hex(0x705030));
            for (int k = 0; k < 9; ++k) s.vline(x + d * (8 + k / 2), y - 18 + k, 18 - k * 2, hex(0xE8C880));
        }
        if (m_.boon == Boon::Water && m_.spring)  // ふきあげる みず
            for (int k = 0; k < 46; ++k) {
                const int w = 4 + k / 7 + static_cast<int>(2 * std::sin(k * 0.5 + t * 0.5));
                s.hline(x - w, y + k, w * 2, (k + t * 3) % 9 < 3 ? kWhite : (k + t) % 2 ? bc : hex(0x90D0F8));
            }
        if (m_.vine > 0) {
            const int fx = x, fy = y - 10;
            int tx = x + static_cast<int>(m_.vineX - m_.x), ty = static_cast<int>(m_.vineY - camY_);
            if (m_.vineLen == 0) tx = x + d * (12 * (m_.vine > 6 ? 12 - m_.vine : m_.vine));
            const int n = std::max(1, std::max(std::abs(tx - fx), std::abs(ty - fy)) / 2);
            for (int k = 0; k <= n; ++k) {
                const int px = fx + (tx - fx) * k / n, py = fy + (ty - fy) * k / n + static_cast<int>(2 * std::sin(k * 0.6));
                s.fillRect(px - 1, py - 1, 3, 3, k % 2 ? hex(0x50B040) : hex(0x307830));
                if (k % 5 == 2) s.fillRect(px + 1, py - 4, 4, 3, hex(0x98E060));
            }
        }
        for (int k = 0; k < m_.souls; ++k) {
            const double a = t * 0.11 + k * 2.094;
            const int px = x + static_cast<int>(26 * std::cos(a)), py = y - 10 + static_cast<int>(18 * std::sin(a));
            disc(s, px, py, 4, bc);
            disc(s, px, py, 2, kWhite);
            for (int j = 1; j < 5; ++j) s.fillRect(x + static_cast<int>(26 * std::cos(a - j * 0.13)), y - 10 + static_cast<int>(18 * std::sin(a - j * 0.13)) - j, 2, 2, bc);
        }
        if (m_.boon == Boon::Snow && m_.cast > 6)
            for (int k = 0; k < 26; ++k) {
                const int far = (24 - m_.cast) * 6;
                const int px = x + d * (8 + (k * 11 + far) % 96), py = y - 9 + ((k * 7) % 23 - 11) * std::abs(px - x) / 90;
                s.fillRect(px, py, 2 + k % 3, 2 + k % 3, k % 3 ? hex(0xC8F0F8) : kWhite);
            }
        for (const auto& f : m_.flashes) {
            const int px = static_cast<int>(f.x - m_.x) + x;
            if (f.t > 15) s.blendRect(0, 38, kScreenW, kScreenH - 38, kWhite, 7);
            int bx = px + 9;
            const int fy = static_cast<int>(f.y - camY_);
            for (int yy = 0; yy < fy; yy += 12) {
                const int nx = px + ((yy * 7 + f.t / 3 * 5) % 19) - 9;
                for (int k = 0; k < 12; ++k) {
                    const int lx = bx + (nx - bx) * k / 12;
                    s.fillRect(lx - 2, yy + k, 6, 1, hex(0xF8D030));
                    s.fillRect(lx, yy + k, 2, 1, kWhite);
                }
                bx = nx;
            }
            disc(s, px, fy - 6, f.t / 2, hex(0xF8E878));
        }
    }
    // とうと かえりみちの ひとたち
    void drawCast(Screen& s, float cam) const {
        const int t = static_cast<int>(t_), bob = static_cast<int>(2 * std::sin(t * 0.07));
        if (stage_ == 2) {
            const int gy = static_cast<int>((m_.height() - 3) * 16 - camY_);
            if (gy < kScreenH + 20) {  // いりぐちで もんを ささえる ヤソマガ
                drawShadeGate(s, 176, gy - 16, t_);
                drawPerson(s, Look::Yasomaga, Dir::Left, 0, 158, gy - 16);
            }
            if (m_.boss == ShadeSim::Boss::Off && phase_ != Phase::Tale) return;
            if (!box_.active() && phase_ != Phase::Fight && phase_ != Phase::Result) return;
            const bool right = m_.x > 120;
            s.blit(king(), right ? 30 : 190, 210, {.flipX = right});
            s.blit(echoGirl(), right ? 54 : 168, 221 + bob, {.flipX = right});
        } else if (stage_ == 3) {
            const int gx = static_cast<int>((m_.goal + 4) * 16 - cam);
            if (gx < kScreenW + 40) {
                for (int k = 0; k < 12; ++k) {  // もんから あふれる ひかり
                    const double a = k * 0.5236 + t * 0.01;
                    for (int d = 20; d < 44; d += 2) s.fillRect(gx + 8 + static_cast<int>(d * std::cos(a)), 224 + static_cast<int>(d * std::sin(a) * 0.9), 2, 2, hex(0xFFF4C0));
                }
                drawShadeGate(s, gx, 224, t_);
                drawPerson(s, Look::Yasomaga, Dir::Left, (t / 12) % 2, gx - 16, 224);
            }
            if (trail_.empty() || (phase_ == Phase::Dead)) return;
            const Step& p = trail_.front();  // てを つないで はしる ユラ
            const float px = std::fabs(p.x - m_.x) < 7 ? m_.x - m_.dir * 13 : p.x;
            const int hx = static_cast<int>(m_.x - cam), hy = static_cast<int>(m_.y) - 7, gx2 = static_cast<int>(px - cam), gy2 = static_cast<int>(p.y);
            const bool run = p.anim > 0;
            s.blit(echoGirl(), gx2 - 8, gy2 - 19 - (run && (t / 5) % 2 ? 2 : 0), {.flipX = p.dir < 0});
            for (int k = 0; k <= 8; ++k) s.fillRect(gx2 + (hx - gx2) * k / 8, gy2 - 7 + (hy - gy2 + 7) * k / 8, 2, 2, hex(0xF8D8C8));
        }
    }
    void drawTide(Screen& s) const {
        const int edge = static_cast<int>(m_.tide - camY_);
        for (int x = 0; x < kScreenW; ++x) {
            const int y = edge + static_cast<int>(5 * std::sin(x * 0.06 + t_ * 0.07) + 3 * std::sin(x * 0.17 - t_ * 0.1));
            if (y >= kScreenH) continue;
            s.vline(x, std::max(0, y), kScreenH - std::max(0, y), hex(0x100820));
            s.vline(x, y - 3, 3, hex(0x7848A8));
        }
        for (int i = 0; i < 6; ++i) {
            const int x = 14 + i * 38 + static_cast<int>(5 * std::sin(t_ * 0.04 + i)), y = edge + 14 + (i * 17) % 30;
            if (y > kScreenH || (t_ / 10 + static_cast<uint32_t>(i) * 3) % 11 == 0) continue;
            s.fillRect(x, y, 3, 4, hex(0xE8D0F8));
            s.fillRect(x + 7, y, 3, 4, hex(0xE8D0F8));
        }
    }
    // もう ひとりの じぶん
    void drawMyShade(Screen& s, float cam) const {
        if (stage_ >= 2) return;
        const size_t pg = box_.page();
        const bool heroRight = m_.x - cam > 120;  // おうさまは はんたいがわに たつ
        if (stage_ == 1) {  // おうさまと、たちあがる かげ
            const bool tale = phase_ == Phase::Tale;
            if (phase_ == Phase::Result) return;
            if ((!tale && box_.active() && pg >= 1) || phase_ == Phase::Fight || (tale && tale_ == 1)) {
                const int kx = heroRight ? 34 : 186, ky = 208 + static_cast<int>(2 * std::sin(t_ * 0.05));
                s.blit(king(), kx, ky, {.flipX = heroRight});
                if ((t_ / 5) % 9 == 0) ui::star(s, kx + 6, ky - 4);
            }
            if ((!tale && pg < 7) || (tale && tale_ == 1 && pg >= 1)) return;
        } else if (phase_ == Phase::Result || pg < 3) {
            return;
        }
        const int up = stage_ == 0 && pg >= 4 ? std::min(260, static_cast<int>(t_ - flyFrom()) * 2) : 0;
        const int x = stage_ == 1 ? (heroRight ? 80 : 140) : static_cast<int>(m_.bx - cam) > 120 ? 40 : 196, y = 240 - 16 - up;
        static thread_local Screen tmp;
        tmp.clear(hex(0xFF00FF));
        drawPerson(tmp, Look::Hero, Dir::Down, 0, 20, 20);
        for (int j = 0; j < 28; ++j)
            for (int i = 0; i < 20; ++i)
                if (tmp.get(18 + i, 14 + j) != hex(0xFF00FF)) s.pset(x + i, y - 6 + j, (i + j + static_cast<int>(t_ / 6)) % 7 ? hex(0x140A28) : hex(0x7048A0));
    }
    uint32_t flyFrom() const {
        if (flyT_ == 0) flyT_ = t_;
        return flyT_;
    }
    void drawWave(Screen& s, float cam) const {
        const int edge = static_cast<int>(m_.chase - cam);
        for (int y = 0; y < kScreenH; ++y) {
            const int w = edge + static_cast<int>(7 * std::sin(y * 0.07 + t_ * 0.08) + 4 * std::sin(y * 0.19 - t_ * 0.11));
            if (w <= 0) continue;
            s.hline(0, y, w, hex(0x100820));
            s.hline(w, y, 3, hex(0x7848A8));
        }
        for (int i = 0; i < 7; ++i) {
            const int x = edge - 14 - (i * 23) % 40, y = 60 + i * 28 + static_cast<int>(4 * std::sin(t_ * 0.05 + i));
            if (x < 2 || (t_ / 10 + static_cast<uint32_t>(i) * 3) % 11 == 0) continue;
            const Color c = m_.dir < 0 ? hex(0xF85060) : hex(0xE8D0F8);
            s.fillRect(x, y, 3, 4, c);
            s.fillRect(x + 7, y, 3, 4, c);
        }
    }

    void drawHud(Screen& s) const {
        s.blendRect(0, 0, kScreenW, 38, kInk, 8);
        if (host()) drawChibi(s, host()->species, 2, 3, 1, false, kClear, 1 << 20, host()->kira);
        for (int i = 0; i < ShadeSim::kLifeMax; ++i) drawHeart(s, 40 + i * 10, 6, i < m_.life);
        // ちからの めもり
        const int w = m_.gaugeMax * 3 / 5;
        s.rect(39, 17, w + 2, 7, kGold);
        s.fillRect(40, 18, w, 5, hex(0x302048));
        s.fillRect(40, 18, static_cast<int>(m_.gauge) * 3 / 5, 5, boonColor(m_.boon));
        s.text(40, 27, boonName(m_.boon), boonColor(m_.boon), kInk);
        for (int i = 0; i < 3 && stage_ < 3; ++i) shard(s, 146 + i * 14, 2, static_cast<int>(t_), (m_.shards >> i) & 1);
        olive(s, 196, 3);
        s.text(212, 8, "x" + std::to_string(m_.olives), kWhite, kInk);
        if (nameT_ > 0 && !box_.active() && phase_ == Phase::Play && hintT_ == 0) {
            ui::window(s, 4, 46, kScreenW - 8, 44);
            s.text(16, 56, boonHelp(m_.boon), ui::kText, kClear, 15);
        }
        if (m_.boss != ShadeSim::Boss::Off && m_.boss != ShadeSim::Boss::Down) {
            s.text(stage_ == 2 ? 124 : stage_ == 1 ? 150 : 146, 24, stage_ == 2 ? "おひさま" : stage_ == 1 ? "タロ" : "ケルベ", hex(0xF0C8E8), kInk);
            for (int i = 0; i < m_.bossHp(); ++i) drawHeart(s, 182 + i * 10, 25, i < m_.bhp);
        }
    }

    // けっか: オリーブは もんに、はじめての かけらは ごほうびに
    void settle(Console& c) {
        c.audio().play(sfx::save());
        const int clear = stage_ == 2 ? kTowerBit : stage_ == 1 ? kCityStageBit : kShadeStageBit;
        first_ = !g_.beat(clear);
        gain_ = m_.olives * 30 + takeShards();
        if (first_) {
            g_.beaten.set(static_cast<size_t>(clear));
            g_.item(ItemId::KiwamiDango) = std::min(kItemMax, g_.item(ItemId::KiwamiDango) + 5);
        }
        g_.money = std::min(kMoneyMax, g_.money + gain_);
        for (auto& p : g_.party)
            if (!p.fainted()) gainBond(p, 4);
        if (g_.opt.autosave) saveGame(c, g_, kAutoKey);
    }
    void drawResult(Screen& s) const {
        s.blendRect(0, 0, kScreenW, kScreenH, kInk, 9);
        ui::window(s, 20, 54, 200, 180);
        const char* h = stage_ == 2 ? "あけがたの とう" : stage_ == 1 ? "オリュンの みやこ" : "たそがれの しんでん";
        s.text(120 - Screen::textWidth(h) / 2, 66, h, ui::kAccent, kClear);
        for (int i = 0; i < 3; ++i) shard(s, 84 + i * 26, 84, static_cast<int>(t_), g_.beat((stage_ == 2 ? kTowerShardBit : stage_ == 1 ? kCityShardBit : kShadeShardBit) + i));
        auto row = [&](int y, const char* a, const std::string& b) {
            s.text(38, y, a, ui::kText, kClear);
            s.text(202 - Screen::textWidth(b), y, b, ui::kText, kClear);
        };
        const int sec = m_.t / 60;
        row(110, "オリーブ", std::to_string(m_.olives) + "こ");
        row(128, stage_ == 2 ? "かげに のまれた" : stage_ == 1 ? "くもに おちた" : "かわに おちた", std::to_string(m_.falls) + "かい");
        row(146, "じかん", std::to_string(sec / 60) + "ふん" + std::to_string(sec % 60) + "びょう");
        row(164, "ごほうび", std::to_string(gain_) + "もん");
        if (first_) row(182, "きわみだんご", "5こ");
        if (wait_ > 60 && (t_ / 24) % 2) s.text(meetsShadow() || stage_ == 2 ? 60 : 86, 210, stage_ == 2 && !g_.beat(kDawnBit) ? "A: ユラと はしる！" : meetsShadow() ? "A: かげと むきあう" : "A: むらへ", hex(0x808088), kClear);
    }
    void leave(Console& c) {
        if (stage_ == 3 && m_.boss == ShadeSim::Boss::Down && !g_.beat(kDawnBit)) {
            c.goTo(makeShadeDawn(g_), 3);
            g_live = nullptr;
            return;
        }
        g_.map = MapId::Town;
        g_.x = 16;
        g_.y = 22;
        g_.dir = Dir::Up;
        const bool won = stage_ == 0 && first_ && m_.boss == ShadeSim::Boss::Down;
        const FieldEvent ev = won ? FieldEvent::ShadeWon : stage_ == 1 && tale_ == 1 && !g_.beat(kShadowBit) ? FieldEvent::CityWon : FieldEvent::None;
        if (stage_ == 1 && tale_ == 1) g_.beaten.set(kShadowBit);
        if (g_.opt.autosave && tale_ != 0) saveGame(c, g_, kAutoKey);
        c.goTo(makeField(g_, false, ev), 3);
        g_live = nullptr;
    }

    GameState g_;
    int stage_ = 0, tale_ = 0, select_ = 0, quake_ = 0;
    ShadeSim m_;
    MessageBox box_;
    std::function<void()> then_;
    Phase phase_ = Phase::Play;
    uint32_t t_ = 0;
    mutable uint32_t flyT_ = 0;
    int fade_ = 0, wait_ = 0, pauseSel_ = 0, host_ = 0, nameT_ = 0, hintT_ = 0, gain_ = 0;
    uint16_t prev_ = 0;
    bool pathTold_ = false, bossTold_ = false, first_ = false;
    float camY_ = 0;
    std::vector<Step> trail_;
    std::vector<Choice> choices_;
    std::vector<Hint> hints_;
    std::string hint_;
    std::vector<Dust> dust_;
};

}  // namespace

const ShadeSim* shadeLive() { return g_live; }
bool shadeTalking() { return g_talking; }
std::vector<std::string> shadeLines() {
    Lines v;
    for (const Lines* l : {&kIntro, &kPathLines, &kBossLines, &kWinLines, &kCityIntro, &kGiantLines, &kCityWin, &kShadowWon, &kShadowLost, &kTowerIntro, &kZenosLines, &kZenosWon, &kSunLines, &kZenosLost, &kSunWin, &kHomeStart, &kHomeGoal}) v.insert(v.end(), l->begin(), l->end());
    for (const auto& h : kHints) v.push_back(h.text);
    for (int b = 1; b < static_cast<int>(Boon::Count); ++b) v.push_back(boonHelp(static_cast<Boon>(b)));
    for (const auto& l : shadeDawnLines()) v.push_back(l);
    return v;
}
std::unique_ptr<Scene> makeShade(const GameState& g, int stage, int tale) { return std::make_unique<ShadeScene>(g, stage, tale); }
void drawShadeLand(Screen& s, int t) {  // おひさまの もどった みやこ
    dawnSky(s, 1.0, t);
    disc(s, 60, 62, 30, hex(0xF8D868));
    disc(s, 60, 62, 25, hex(0xFFF8D0));
    for (int i = 0; i < 7; ++i) {
        if (i % 3 == 1) temple(s, i * 40 - 10, 214, 62, 44, hex(0xD8D0DC), kWhite);
        else dome(s, i * 40 - 6, 216, 32 + i % 2 * 6, 52 + i * 17 % 40, hex(0xD8DCE8), kWhite, hex(0xF0B840));
    }
    cloudRow(s, t * 0.05f, 206, 34, hex(0xF8E8E8), kWhite);
    s.fillRect(0, 214, kScreenW, 74, hex(0xF0E8EC));
    for (int x = 0; x < kScreenW; x += 24) s.vline(x + 6, 214, 74, hex(0xD8CCD8));
    s.fillRect(0, 212, kScreenW, 4, hex(0xF0C050));
}
void drawKing(Screen& s, int x, int y, int scale) { s.blit(king(), x, y, {.scale = scale}); }
void drawShadeArena(Screen& s, uint32_t t, bool top) {
    if (top) {
        static const ShadeSim m(2);
        drawTowerBack(s, m, 0, static_cast<int>(t));
        disc(s, 60, 60, 27, hex(0xF8D070));
        disc(s, 60, 60, 23, hex(0x140A2C));
        return;
    }
    drawCityBack(s, 400.f, static_cast<int>(t));
}

}  // namespace uri::rpg
