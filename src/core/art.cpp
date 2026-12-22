#include "art.h"

#include <string>
#include <vector>

namespace uri::art {

namespace {

// ---- ロゴ「うりぼーい」 --------------------------------------------------
// 1文字ずつ手打ちしたドット絵。'#' = 塗り。文字ごとに色を変え、まわりを濃紺で縁取る。
const std::vector<std::vector<std::string>> kLogoGlyphs = {
    {   // う
        "...#######...",
        "...#######...",
        ".............",
        ".##########..",
        ".###########.",
        ".###.....####",
        ".........####",
        ".........####",
        ".........####",
        "........####.",
        ".......####..",
        ".....#####...",
        "..######.....",
        ".#####.......",
        ".###.........",
    },
    {   // り
        ".###.....###.",
        ".###.....###.",
        ".###.....###.",
        ".###.....###.",
        ".###.....###.",
        ".###.....###.",
        ".####....###.",
        "..####...###.",
        "...##....###.",
        "........####.",
        ".......####..",
        "......####...",
        "....#####....",
        "..#####......",
        "..###........",
    },
    {   // ぼ
        ".###....###..#.#",
        ".###....###..#.#",
        ".###.#########..",
        ".###.#########..",
        ".###....###.....",
        ".###....###.....",
        ".###..#######...",
        ".###....###.....",
        ".###....###.....",
        ".###..#####.....",
        ".###.##..####...",
        ".###.##..###.###",
        ".###..####......",
        "................",
        "................",
    },
    {   // ー
        ".............", ".............", ".............", ".............",
        ".............", ".............", ".###########.", ".###########.",
        ".###########.", ".............", ".............", ".............",
        ".............", ".............", ".............",
    },
    {   // い
        ".............",
        ".###.........",
        ".###.........",
        ".###....##...",
        ".###....###..",
        ".###.....###.",
        ".###......###",
        ".###......###",
        ".###.......##",
        ".###.........",
        ".####..#.....",
        "..####.##....",
        "...######....",
        "....####.....",
        ".............",
    },
};

// 文字ごとの色: もも / みかん / わかば / そら / ぶどう
const Color kLogoColors[] = {hex(0xFF5A6E), hex(0xFFA028), hex(0x38C060), hex(0x3C9CFF), hex(0x9A6AF0)};
const Color kLogoOutline = hex(0x1C1E48);

Sprite buildLogo() {
    constexpr int kGap = 1, kPad = 1;
    int w = 0;
    const int h = static_cast<int>(kLogoGlyphs[0].size());
    for (const auto& g : kLogoGlyphs) w += static_cast<int>(g[0].size()) + kGap;
    w -= kGap;

    Sprite sp;
    sp.w = w + kPad * 2;
    sp.h = h + kPad * 2;
    sp.px.assign(static_cast<size_t>(sp.w * sp.h), kClear);
    std::vector<bool> mask(sp.px.size(), false);

    int ox = kPad;
    for (size_t gi = 0; gi < kLogoGlyphs.size(); ++gi) {
        const auto& g = kLogoGlyphs[gi];
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < static_cast<int>(g[static_cast<size_t>(y)].size()); ++x)
                if (g[static_cast<size_t>(y)][static_cast<size_t>(x)] == '#') {
                    const size_t i = static_cast<size_t>((y + kPad) * sp.w + ox + x);
                    mask[i] = true;
                    // 上は明るく、下は少し濃く (立体感)
                    const Color base = kLogoColors[gi];
                    sp.px[i] = y < 3 ? mix(base, 0x7FFF, 7) : y > 10 ? mix(base, 0, 3) : base;
                }
        ox += static_cast<int>(g[0].size()) + kGap;
    }
    // 縁取り
    for (int y = 0; y < sp.h; ++y)
        for (int x = 0; x < sp.w; ++x) {
            if (mask[static_cast<size_t>(y * sp.w + x)]) continue;
            bool edge = false;
            for (int dy = -1; dy <= 1 && !edge; ++dy)
                for (int dx = -1; dx <= 1 && !edge; ++dx) {
                    const int nx = x + dx, ny = y + dy;
                    if (nx >= 0 && ny >= 0 && nx < sp.w && ny < sp.h && mask[static_cast<size_t>(ny * sp.w + nx)])
                        edge = true;
                }
            if (edge) sp.px[static_cast<size_t>(y * sp.w + x)] = kLogoOutline;
        }
    return sp;
}

// ウリボーの色: 0=白目のハイライト 1=しま(クリーム) 2=からだ(茶) 3=りんかく 4=はな(ピンク)
const Pal kUriboPal = {hex(0xFFFFFF), hex(0xF0D098), hex(0xA0643A), hex(0x3A2212), hex(0xF4A0A8)};

}  // namespace

const Sprite& logo() {
    static const Sprite s = buildLogo();
    return s;
}

const Sprite& uribo(int frame) {
    static const Sprite frames[2] = {
        Sprite::fromArt({
            "....................",
            ".............3......",
            ".............33.....",
            "....333333333.33....",
            ".3.311111111232233..",
            "3.3222222222222303..",
            "3311111111112222243.",
            ".322222222222222243.",
            "..31111111112222233.",
            "...32222222223333...",
            "....323333323.......",
            "....33.....33.......",
            "....33.....33.......",
        }, kUriboPal),
        Sprite::fromArt({
            "....................",
            ".............3......",
            ".............33.....",
            "....333333333.33....",
            ".3.311111111232233..",
            "3.3222222222222303..",
            "3311111111112222243.",
            ".322222222222222243.",
            "..31111111112222233.",
            "...32222222223333...",
            "....333333333.......",
            "...33.......33......",
            "..33.........33.....",
        }, kUriboPal),
    };
    return frames[frame & 1];
}

const Sprite& gear() {
    static const Sprite s = Sprite::fromArt({
        "......3333......",
        "......3113......",
        "..333.3113.333..",
        "..311311113223..",
        "..311111112223..",
        "...3113333223...",
        "333113....322333",
        "311113....322223",
        "311113....322223",
        "333113....322333",
        "...3223333223...",
        "..322222222223..",
        "..322322223223..",
        "..333.3223.333..",
        "......3223......",
        "......3333......",
    }, {0, hex(0xC8D4E8), hex(0x7888A8), hex(0x283050)});
    return s;
}

const Sprite& book() {
    static const Sprite s = Sprite::fromArt({
        "..............",
        ".333333333333.",
        "3112111111112.",
        "31121444441123",
        "31121411141123",
        "31121444441123",
        "31121111111123",
        "31121155551123",
        "31121511151123",
        "31121155551123",
        "31121111111123",
        "31121111111123",
        "31126666666663",
        "3112777777777.",
        ".333333333333.",
        "..............",
    }, {0, hex(0xE05A48), hex(0x902C24), hex(0x40141C), hex(0xF8D058), hex(0xFFF4D8), hex(0xFFF8EC), hex(0xD8C8A8)});
    return s;
}

const Sprite& sparkle(int frame) {
    static const Pal pal = {hex(0xFFFFFF), 0, hex(0xFFF090), hex(0xF8B830)};
    static const Sprite frames[3] = {
        Sprite::fromArt({
            ".......",
            ".......",
            "...3...",
            "..323..",
            "...3...",
            ".......",
            ".......",
        }, pal),
        Sprite::fromArt({
            ".......",
            "...3...",
            "...3...",
            ".33033.",
            "...3...",
            "...3...",
            ".......",
        }, pal),
        Sprite::fromArt({
            "...3...",
            "...3...",
            "..323..",
            "3320233",
            "..323..",
            "...3...",
            "...3...",
        }, pal),
    };
    return frames[frame % 3];
}

const Sprite& puff(int frame) {
    static const Pal pal = {0, hex(0xE8DCC0), hex(0xC0A880)};
    static const Sprite frames[2] = {
        Sprite::fromArt({
            ".22.",
            "2112",
            ".22.",
        }, pal),
        Sprite::fromArt({
            ".1..1",
            "1.1..",
            ".1.1.",
        }, pal),
    };
    return frames[frame & 1];
}

void drawCartridge(Screen& scr, int x, int y, const Sprite* label) {
    constexpr int W = kCartW, H = kCartH;
    const Color body = hex(0x8E8EA0), dark = hex(0x4A4A5C), light = hex(0xB8B8C8);
    scr.roundRect(x, y, W, H, body, dark);
    scr.hline(x + 2, y + 1, W - 4, light);
    // ラベル
    const int lx = x + 3, ly = y + 3, lw = W - 6, lh = 17;
    scr.fillRect(lx, ly, lw, lh, hex(0xF8F8F8));
    scr.rect(lx, ly, lw, lh, dark);
    if (label) scr.blit(*label, lx + (lw - label->w) / 2, ly + (lh - label->h) / 2);
    // 下のすべり止めのミゾ
    for (int i = 0; i < 3; ++i) scr.hline(x + 8, y + 22 + i * 2, W - 16, dark);
}

void drawEmptySlot(Screen& scr, int x, int y) {
    constexpr int W = kCartW, H = kCartH;
    const Color c = hex(0x98A8C8);
    for (int i = 0; i < W; i += 2) {
        scr.pset(x + i, y, c);
        scr.pset(x + i, y + H - 1, c);
    }
    for (int i = 0; i < H; i += 2) {
        scr.pset(x, y + i, c);
        scr.pset(x + W - 1, y + i, c);
    }
    scr.text(x + (W - 8) / 2, y + (H - 8) / 2, "？", c);
}

void drawArrow(Screen& scr, int x, int y, int dir, Color c) {
    for (int i = 0; i < 4; ++i) {
        const int len = 7 - i * 2;
        if (dir == 0) scr.vline(x + i, y + i, len, c);
        else if (dir == 1) scr.vline(x + 3 - i, y + i, len, c);
        else scr.hline(x + i, y + i, len, c);
    }
}

void drawBattery(Screen& scr, int x, int y, Color fg, Color level) {
    scr.rect(x, y, 9, 6, fg);
    scr.vline(x + 9, y + 2, 2, fg);
    for (int i = 0; i < 3; ++i) scr.fillRect(x + 2 + i * 2, y + 2, 1, 2, level);
}

}  // namespace uri::art
