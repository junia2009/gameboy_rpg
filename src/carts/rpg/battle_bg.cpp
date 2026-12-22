// バトルの はいけい: たたかう ばしょ (マップ) ごとに ちがう けしき
#include <algorithm>
#include <cmath>

#include "../../core/theme.h"
#include "battle.h"

namespace uri::rpg {

namespace {

enum class Shape { Woods, Peaks, Hills, Roofs, Cave, Clouds, Hall, None };
struct Scenery {
    uint32_t sky0, sky1;      // そら (うえ・した)
    Shape shape;
    uint32_t far;             // とおくの けしき
    uint32_t ground0, ground1, tick;
    uint32_t disc, edge;      // ちびがみの たつ ところ
};

const Scenery& sceneryOf(MapId m) {
    static const Scenery meadow{0x90C8F8, 0xD8F0FF, Shape::Woods, 0x5A9A68, 0xA8D880, 0x88C060, 0x78B050, 0x78B058, 0x5A9440};
    static const Scenery village{0x90C8F8, 0xF0F0E0, Shape::Roofs, 0x7A8AA0, 0xE8D4A0, 0xD0B47C, 0xC0A068, 0xC8A870, 0xA08450};
    static const Scenery forest{0x5C9C78, 0xB8E0B0, Shape::Woods, 0x2C6848, 0x78B068, 0x4C8848, 0x407840, 0x588C48, 0x386830};
    static const Scenery fire{0x583048, 0xF08850, Shape::Peaks, 0x6A3038, 0xA87858, 0x805040, 0x704438, 0x906048, 0x603828};
    static const Scenery pass{0x6880B0, 0xE0E0D0, Shape::Peaks, 0x708098, 0xC0B088, 0x988860, 0x887850, 0xA89468, 0x786840};
    static const Scenery mine{0x201820, 0x483840, Shape::Cave, 0x181018, 0x786058, 0x584440, 0x503C38, 0x806858, 0x483430};
    static const Scenery plains{0x78C0F8, 0xE8F8FF, Shape::Hills, 0x88C078, 0xC8E088, 0xA0C860, 0x90B850, 0x98C058, 0x789C40};
    static const Scenery snow{0x90A8D0, 0xE8F0FF, Shape::Peaks, 0xA8BCDC, 0xF8FCFF, 0xD0E0F4, 0xC0D0E8, 0xD8E8FA, 0xA0B8D8};
    static const Scenery moon{0x141840, 0x4858A0, Shape::Hills, 0x283468, 0x687898, 0x485878, 0x405070, 0x5C6C90, 0x384868};
    static const Scenery yomi{0x180C28, 0x503060, Shape::Peaks, 0x241438, 0x504058, 0x382C44, 0x443450, 0x5C4868, 0x302038};
    static const Scenery dawn{0xF0A878, 0xFFF0C8, Shape::Hills, 0xC89088, 0xE8D8A8, 0xD0B880, 0xC0A870, 0xD8C088, 0xB09860};
    static const Scenery heaven{0x68A8F0, 0xFFF4E0, Shape::Clouds, 0xFFFFFF, 0xF8F8FF, 0xD0DCF8, 0xE0E8FC, 0xFFFFFF, 0xB8C8F0};
    static const Scenery iwayado{0x100C18, 0x382840, Shape::Cave, 0x080410, 0x686070, 0x48404C, 0x40384A, 0x787080, 0x383040};
    static const Scenery hall{0x5A3828, 0xA87848, Shape::Hall, 0x784830, 0xC89860, 0x986838, 0x88582C, 0xB88850, 0x784C28};
    switch (m) {
        case MapId::Town: case MapId::Kawase: case MapId::Hinomoto: case MapId::Narukami: case MapId::Tatara:
        case MapId::Tsumuji: case MapId::Tsukimi: return village;
        case MapId::Forest: return forest;
        case MapId::FireMt: return fire;
        case MapId::Pass: return pass;
        case MapId::Mine: return mine;
        case MapId::Kazahaya: return plains;
        case MapId::Shirayuki: case MapId::Yukimi: return snow;
        case MapId::Lake: return moon;
        case MapId::Yomi: return yomi;
        case MapId::Asahi: return dawn;
        case MapId::Kakehashi: case MapId::Takama: return heaven;
        case MapId::Iwayado: return iwayado;
        case MapId::Home: case MapId::Neighbor: case MapId::Shrine: case MapId::Trial: case MapId::FireTrial:
        case MapId::ThunderTrial: case MapId::MetalTrial: case MapId::WindTrial: case MapId::SnowTrial:
        case MapId::NightTrial: case MapId::LightTrial: case MapId::Tower: return hall;
        default: return meadow;
    }
}

// やしろの まくの いろ (タイプ)
uint32_t hallColor(MapId m) {
    switch (m) {
        case MapId::Trial: return 0x3878D0;
        case MapId::FireTrial: return 0xD84830;
        case MapId::ThunderTrial: return 0xD8A020;
        case MapId::MetalTrial: return 0x788090;
        case MapId::WindTrial: return 0x48A890;
        case MapId::SnowTrial: return 0x70B0E0;
        case MapId::NightTrial: return 0x504890;
        case MapId::LightTrial: return 0xE8B838;
        case MapId::Tower: return 0x8848B0;
        default: return 0xC04838;
    }
}

void ellipse(Screen& s, int cx, int cy, int rx, int ry, Color fill, Color edge) {
    for (int y = -ry; y <= ry; ++y) {
        const float f = 1.f - static_cast<float>(y * y) / static_cast<float>(ry * ry);
        const int w = static_cast<int>(rx * std::sqrt(std::max(0.f, f)));
        s.hline(cx - w, cy + y, w * 2 + 1, y < ry - 2 ? fill : edge);
    }
}

int tri(int x, int period, int h) {
    const int p = ((x % period) + period) % period;
    return h - std::abs(p - period / 2) * 2 * h / period;
}

}  // namespace

void drawBattleBg(Screen& s, MapId map, uint32_t t) {
    const Scenery& v = sceneryOf(map);
    const Color far = hex(v.far);
    s.gradientV(0, 0, kScreenW, 74, hex(v.sky0), hex(v.sky1));

    // そらの かざり
    if (map == MapId::Lake || map == MapId::Yomi) {
        for (int i = 0; i < 26; ++i) {
            const int x = (i * 67 + 13) % kScreenW, y = (i * 29 + 5) % 50;
            if ((t / 20 + static_cast<uint32_t>(i)) % 7) s.fillRect(x, y, 1, 1, hex(0xF0F0FF));
        }
        if (map == MapId::Lake) ellipse(s, 152, 22, 15, 15, hex(0xFFF8D0), hex(0xF0E0A0));
    }
    if (map == MapId::Asahi)
        for (int r = 30; r > 0; r -= 6) ellipse(s, 150, 62, r, r, mix(hex(0xFFE8A0), hex(0xFFFFF0), 16 - r / 2), hex(0xFFE8A0));
    if (v.shape == Shape::Woods || v.shape == Shape::Hills || v.shape == Shape::Roofs) {
        for (int i = 0; i < 3 && map != MapId::Lake && map != MapId::Forest; ++i) {  // くも
            const int x = (i * 97 + static_cast<int>(t / 12)) % (kScreenW + 60) - 40, y = 12 + i * 13;
            s.blendRect(x, y + 3, 34, 5, kWhite, 10);
            s.blendRect(x + 7, y, 18, 3, kWhite, 10);
        }
    }

    for (int x = 0; x < kScreenW; ++x) {
        int h = 0;
        switch (v.shape) {
            case Shape::Woods: h = static_cast<int>(8 + 5 * std::sin(x * 0.11) + 3 * std::sin(x * 0.31)) + (map == MapId::Forest ? 14 + tri(x, 18, 10) : 0); break;
            case Shape::Hills: h = static_cast<int>(10 + 7 * std::sin(x * 0.035) + 3 * std::sin(x * 0.09 + 1)); break;
            case Shape::Peaks: {
                h = std::max(tri(x + 20, 110, 48), tri(x + 80, 76, 32));
                const Color cap = map == MapId::FireMt ? hex(0xFF9040) : map == MapId::Yomi ? hex(0x7040A0) : kWhite;
                if (h > 0) s.vline(x, 74 - h, h, far);
                if (h > 34) s.vline(x, 74 - h, h - 34 + (x % 5), cap);
                h = 0;
                break;
            }
            case Shape::Roofs: {  // いえなみ
                const int p = x % 60;
                h = p < 44 ? 14 + std::min({p, 43 - p, 10}) : 4;
                if (p > 6 && p < 38) s.vline(x, 74 - 10, 10, hex(0xF0E0C0));
                s.vline(x, 74 - h, h - (p > 6 && p < 38 ? 10 : 0), far);
                h = 0;
                break;
            }
            case Shape::Cave: {  // つらら いし
                const int d = 10 + tri(x, 26, 16) + tri(x + 9, 58, 14);
                s.vline(x, 0, d, far);
                h = 6 + tri(x + 13, 40, 10);
                break;
            }
            default: break;
        }
        if (h > 0) s.vline(x, 74 - h, h, far);
    }
    if (v.shape == Shape::Clouds)
        for (int i = 0; i < 9; ++i) {
            const int x = i * 32 - 10 + static_cast<int>(4 * std::sin(t * 0.02 + i));
            ellipse(s, x, 72, 24, 12 + (i % 3) * 4, far, hex(0xE0E8FF));
        }

    s.gradientV(0, 74, kScreenW, 126, hex(v.ground0), hex(v.ground1));
    if (v.shape == Shape::Hall) {
        // やしろの なか: はしら・まく・ちょうちん・いたの ゆか
        const Color c = hex(hallColor(map));
        for (int x = 0; x < kScreenW; ++x) {
            const int d = 14 + static_cast<int>(5 * std::fabs(std::sin(x * 3.14159 / 60)));
            s.vline(x, 0, d, (x / 15) % 2 ? c : kWhite);
            s.pset(x, d, mix(c, 0, 8));
        }
        for (int x : {6, 114, 222}) {
            s.fillRect(x, 0, 12, 74, hex(0x9A4028));
            s.fillRect(x + 2, 0, 2, 74, hex(0xC86848));
            s.fillRect(x - 2, 68, 16, 6, hex(0x584030));
        }
        for (int x : {60, 176}) {
            const int y = 26 + static_cast<int>(std::lround(std::sin(t * 0.04 + x)));
            s.blendRect(x - 8, y - 4, 26, 28, hex(0xFFE080), 3);
            s.roundRect(x, y, 10, 16, hex(0xFFD870), hex(0xB04020));
            s.fillRect(x + 3, y + 5, 4, 6, c);
        }
        for (int y = 82; y < 200; y += 14) s.hline(0, y, kScreenW, hex(v.tick));
    } else {
        for (int y = 80; y < 200; y += 9)
            for (int x = ((y / 9) % 2) * 9; x < kScreenW; x += 18) s.hline(x, y, 4, hex(v.tick));
    }
    if (map == MapId::FireMt)  // ようがんの すじ
        for (int x = 0; x < kScreenW; ++x) {
            const int y = 112 + static_cast<int>(5 * std::sin(x * 0.07));
            s.vline(x, y, 4, (x / 6 + t / 10) % 3 ? hex(0xFF7030) : hex(0xFFD050));
        }
    if (map == MapId::Lake)  // みずうみ
        for (int y = 76; y < 92; ++y)
            for (int x = 0; x < kScreenW; ++x)
                s.pset(x, y, (x + y * 7 + static_cast<int>(t / 8)) % 23 < 4 ? hex(0xD0D8FF) : hex(0x303C80));

    ellipse(s, 176, 104, 56, 12, hex(v.disc), hex(v.edge));
    ellipse(s, 66, 186, 66, 14, hex(v.disc), hex(v.edge));

    // まう もの
    if (map == MapId::Shirayuki || map == MapId::Yukimi)
        for (int i = 0; i < 34; ++i) {
            const int y = static_cast<int>((t * (1 + static_cast<uint32_t>(i) % 2) / 2 + static_cast<uint32_t>(i) * 41) % 198);
            s.fillRect((i * 53 + static_cast<int>(6 * std::sin(t * 0.03 + i)) + 240) % kScreenW, y, 1 + i % 2, 1 + i % 2, kWhite);
        }
    if (map == MapId::FireMt)
        for (int i = 0; i < 16; ++i) {
            const int y = 190 - static_cast<int>((t + static_cast<uint32_t>(i) * 37) % 190);
            s.fillRect((i * 61 + static_cast<int>(5 * std::sin(t * 0.05 + i)) + 240) % kScreenW, y, 2, 2, i % 3 ? hex(0xFFA040) : hex(0xFFE080));
        }
    if (map == MapId::Yomi || map == MapId::Iwayado)
        for (int i = 0; i < 5; ++i) {
            const int x = 20 + i * 50 + static_cast<int>(8 * std::sin(t * 0.025 + i * 2)), y = 62 + static_cast<int>(10 * std::sin(t * 0.03 + i));
            s.blendRect(x - 3, y - 3, 8, 8, hex(0x80A0FF), 4);
            s.fillRect(x, y, 2, 2, hex(0xE0F0FF));
        }
}

}  // namespace uri::rpg
