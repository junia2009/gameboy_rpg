#include "art.h"

#include <string>
#include <vector>

namespace uri::art {

namespace {

// ---- ロゴ「うりぼーい」 --------------------------------------------------
// 1文字ずつ手打ちしたドット絵。'#' = 塗り。横に並べて1枚のスプライトにする。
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

Sprite buildLogo() {
    constexpr int kGap = 1;
    Sprite sp;
    sp.h = static_cast<int>(kLogoGlyphs[0].size());
    for (const auto& g : kLogoGlyphs) sp.w += static_cast<int>(g[0].size()) + kGap;
    sp.w -= kGap;
    sp.px.assign(static_cast<size_t>(sp.w * sp.h), -1);
    int ox = 0;
    for (const auto& g : kLogoGlyphs) {
        for (int y = 0; y < sp.h; ++y)
            for (int x = 0; x < static_cast<int>(g[static_cast<size_t>(y)].size()); ++x)
                if (g[static_cast<size_t>(y)][static_cast<size_t>(x)] == '#')
                    sp.px[static_cast<size_t>(y * sp.w + ox + x)] = 3;
        ox += static_cast<int>(g[0].size()) + kGap;
    }
    return sp;
}

}  // namespace

const Sprite& logo() {
    static const Sprite s = buildLogo();
    return s;
}

const Sprite& uribo(int frame) {
    // しましま模様のウリボー。右向き。
    static const Sprite frames[2] = {
        Sprite::fromArt({
            "....................",
            ".............3......",
            ".............33.....",
            "....333333333.33....",
            ".3.311111111232233..",
            "3.3222222222222323..",
            "3311111111112222213.",
            ".322222222222222213.",
            "..31111111112222233.",
            "...32222222223333...",
            "....323333323.......",
            "....33.....33.......",
            "....33.....33.......",
        }),
        Sprite::fromArt({
            "....................",
            ".............3......",
            ".............33.....",
            "....333333333.33....",
            ".3.311111111232233..",
            "3.3222222222222323..",
            "3311111111112222213.",
            ".322222222222222213.",
            "..31111111112222233.",
            "...32222222223333...",
            "....333333333.......",
            "...33.......33......",
            "..33.........33.....",
        }),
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
    });
    return s;
}

const Sprite& sparkle(int frame) {
    static const Sprite frames[3] = {
        Sprite::fromArt({
            ".......",
            ".......",
            "...3...",
            "..323..",
            "...3...",
            ".......",
            ".......",
        }),
        Sprite::fromArt({
            ".......",
            "...3...",
            "...3...",
            ".33033.",
            "...3...",
            "...3...",
            ".......",
        }),
        Sprite::fromArt({
            "...3...",
            "...3...",
            "..303..",
            "3300033",
            "..303..",
            "...3...",
            "...3...",
        }),
    };
    return frames[frame % 3];
}

const Sprite& puff(int frame) {
    static const Sprite frames[2] = {
        Sprite::fromArt({
            ".22.",
            "2112",
            ".22.",
        }),
        Sprite::fromArt({
            ".1..1",
            "1.1..",
            ".1.1.",
        }),
    };
    return frames[frame & 1];
}

void drawCartridge(Screen& scr, int x, int y, const Sprite* label) {
    constexpr int W = kCartW, H = kCartH, kCut = 4;
    // 本体 (右上の角が斜めに欠けたカセットの形)
    for (int yy = 0; yy < H; ++yy) {
        const int right = (yy < kCut) ? W - (kCut - yy) : W;
        scr.hline(x, y + yy, right, 1);
        scr.pset(x, y + yy, 3);
        scr.pset(x + right - 1, y + yy, 3);
    }
    scr.hline(x, y, W - kCut, 3);
    scr.hline(x, y + H - 1, W, 3);
    // 左上の持ち手のミゾ
    for (int i = 0; i < 3; ++i) scr.hline(x + 3, y + 2 + i * 2, 12, 2);
    // ラベル
    const int lx = x + 3, ly = y + 9, lw = W - 6, lh = H - 15;
    scr.fillRect(lx, ly, lw, lh, 0);
    scr.rect(lx, ly, lw, lh, 2);
    if (label) {
        scr.blit(*label, lx + (lw - label->w) / 2, ly + (lh - label->h) / 2);
    }
    // 下の矢印 ▼
    const int ax = x + W / 2 - 3, ay = y + H - 5;
    scr.hline(ax, ay, 6, 2);
    scr.hline(ax + 1, ay + 1, 4, 2);
    scr.hline(ax + 2, ay + 2, 2, 2);
}

void drawEmptySlot(Screen& scr, int x, int y) {
    constexpr int W = kCartW, H = kCartH;
    for (int i = 0; i < W; i += 2) {
        scr.pset(x + i, y, 2);
        scr.pset(x + i, y + H - 1, 2);
    }
    for (int i = 0; i < H; i += 2) {
        scr.pset(x, y + i, 2);
        scr.pset(x + W - 1, y + i, 2);
    }
    scr.text(x + (W - 8) / 2, y + (H - 8) / 2, "？", 2);
}

void drawArrow(Screen& scr, int x, int y, int dir, Shade s) {
    for (int i = 0; i < 4; ++i) {
        const int len = 7 - i * 2;
        if (dir == 0) scr.vline(x + i, y + i, len, s);
        else if (dir == 1) scr.vline(x + 3 - i, y + i, len, s);
        else scr.hline(x + i, y + i, len, s);
    }
}

void drawBattery(Screen& scr, int x, int y, Shade fg, Shade bg) {
    scr.rect(x, y, 9, 6, fg);
    scr.vline(x + 9, y + 2, 2, fg);
    scr.fillRect(x + 1, y + 1, 7, 4, bg);
    for (int i = 0; i < 3; ++i) scr.fillRect(x + 2 + i * 2, y + 2, 1, 2, fg);
}

}  // namespace uri::art
