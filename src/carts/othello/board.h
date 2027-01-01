// 盤面と ルール (リバーシ)。表示にも 本体にも 依存しない。
// 盤は 64bit の 集合で もつ。マス番号 = 行 * 8 + 列 (左上が 0)。
#pragma once
#include <array>
#include <bit>
#include <cstdint>

namespace uri::othello {

using Cells = uint64_t;  // マスの 集合
constexpr int kSize = 8, kCells = 64;

enum Side : int { Dark = 0, Light = 1 };  // やみ (先手) / ひかり (後手)
constexpr Side opponent(Side s) { return s == Dark ? Light : Dark; }

constexpr Cells bit(int cell) { return Cells{1} << cell; }
constexpr int count(Cells c) { return std::popcount(c); }
constexpr int takeLowest(Cells& c) {
    const int cell = std::countr_zero(c);
    c &= c - 1;
    return cell;
}

struct Dir { int dr, dc; };
constexpr std::array<Dir, 8> kDirs{{{-1,-1}, {-1,0}, {-1,1}, {0,-1}, {0,1}, {1,-1}, {1,0}, {1,1}}};

// 集合ぜんたいを 1 マス ずらす (盤の はしを こえた ぶんは きえる)
constexpr Cells shift(Cells c, Dir d) {
    constexpr Cells kLeftEdge = 0x0101010101010101ull;
    if (d.dc > 0) c &= ~(kLeftEdge << 7);
    if (d.dc < 0) c &= ~kLeftEdge;
    const int n = d.dr * kSize + d.dc;
    return n > 0 ? c << n : c >> -n;
}

struct Board {
    std::array<Cells, 2> discs{};

    static constexpr Board initial() {
        Board b;
        b.discs[Light] = bit(27) | bit(36);
        b.discs[Dark] = bit(28) | bit(35);
        return b;
    }
    constexpr Cells own(Side s) const { return discs[s]; }
    constexpr Cells empty() const { return ~(discs[Dark] | discs[Light]); }
    constexpr bool operator==(const Board&) const = default;

    // s が うてる マスの 集合
    constexpr Cells moves(Side s) const {
        const Cells me = own(s), you = own(opponent(s));
        Cells result = 0;
        for (const Dir d : kDirs) {
            Cells run = shift(me, d) & you;
            for (int i = 0; i < 5; ++i) run |= shift(run, d) & you;
            result |= shift(run, d);
        }
        return result & empty();
    }
    // cell に うつと うらがえる 石 (うてないときは 空集合)
    constexpr Cells flips(Side s, int cell) const {
        if (!(empty() & bit(cell))) return 0;
        const Cells me = own(s), you = own(opponent(s));
        Cells result = 0;
        for (const Dir d : kDirs) {
            Cells run = 0, at = shift(bit(cell), d);
            for (; at & you; at = shift(at, d)) run |= at;
            if (at & me) result |= run;
        }
        return result;
    }
    constexpr void place(Side s, int cell, Cells flipped) {
        discs[s] |= bit(cell) | flipped;
        discs[opponent(s)] &= ~flipped;
    }
};

}  // namespace uri::othello
