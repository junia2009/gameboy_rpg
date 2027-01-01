// 盤と 石の みため。石の 置き・連鎖の うらがえし・あわの はじけを うごかす。
#pragma once
#include <string>
#include "match.h"
#include "ocean.h"

namespace uri::othello {

constexpr int kCell = 26, kBoardX = 16, kBoardY = 41, kBoardPx = kCell * kSize + 1, kStoneR = 11;

// 光を あてた まるい 石。rx を ちいさくすると たてじくで まわって みえる
inline const Sprite& stoneSprite(Side side, int rx, int ry = kStoneR) {
    static std::array<std::array<std::array<Sprite, kStoneR + 2>, kStoneR + 2>, 2> cache;
    Sprite& sp = cache[side][static_cast<size_t>(rx)][static_cast<size_t>(ry)];
    if (sp.w) return sp;
    sp.w = rx * 2 + 1;
    sp.h = ry * 2 + 1;
    for (int y = -ry; y <= ry; ++y)
        for (int x = -rx; x <= rx; ++x) {
            const float u = x / (rx + .4f), v = y / (ry + .4f), d = u * u + v * v;
            Color c = kClear;
            if (d <= 1) {
                const float z = std::sqrt(1 - d), lit = std::clamp(-.5f * u - .6f * v + .62f * z, 0.f, 1.f);
                const float rim = std::clamp(.5f * u + .6f * v, 0.f, 1.f) * d;
                if (side == Light) c = mix(hex(0x58a8d0), kPearl, static_cast<int>(lit * 20));
                else c = mix(mix(hex(0x060a16), hex(0x2c4c78), static_cast<int>(lit * 12)), hex(0x48a8e0), static_cast<int>(rim * 15));
                if (lit > .97f) c = side == Light ? hex(0xffffff) : hex(0xa8d8f0);
            }
            sp.px.push_back(c);
        }
    return sp;
}
inline void drawStone(Screen& s, int cx, int cy, Side side, int rx = kStoneR, int ry = kStoneR) {
    s.blit(stoneSprite(side, rx, ry), cx - rx, cy - ry);
}
// まわる 石。turn: 0 → 1 で from から うらの いろへ
inline void drawTurning(Screen& s, int cx, int cy, Side from, float turn, int r = kStoneR) {
    const float c = std::cos(turn * 3.14159f);
    const int rx = std::max(1, static_cast<int>(std::lround(r * std::fabs(c))));
    drawStone(s, cx, cy, c >= 0 ? from : opponent(from), rx, r);
}

constexpr int cellX(int cell) { return kBoardX + cell % kSize * kCell + kCell / 2; }
constexpr int cellY(int cell) { return kBoardY + cell / kSize * kCell + kCell / 2; }

class BoardView {
public:
    void reset() { *this = BoardView{}; }

    // side が cell に うって flipped が うらがえる (盤を かえた あとで よぶ)
    void play(Side side, int cell, Cells flipped, uint32_t& rng) {
        anims_[cell] = {Anim::Place, side, 0};
        busy_ = kPlace;
        for (Cells rest = flipped; rest;) {
            const int c = takeLowest(rest);
            const int far = std::abs(c / kSize - cell / kSize) + std::abs(c % kSize - cell % kSize);
            anims_[c] = {Anim::Flip, opponent(side), -far * kStagger};
            busy_ = std::max(busy_, far * kStagger + kFlip);
        }
        burst(cellX(cell), cellY(cell), 12, rng);
        gain_ = count(flipped) + 1;
        gainSide_ = side;
        gainTime_ = kGain;
    }
    void tick() {
        for (auto& a : anims_)
            if (a.kind != Anim::None && ++a.t >= (a.kind == Anim::Place ? kPlace : kFlip)) a.kind = Anim::None;
        if (busy_ > 0) --busy_;
        if (gainTime_ > 0) --gainTime_;
        for (auto& p : sparks_) {
            p.x += p.vx;
            p.y += p.vy;
            p.vx *= .93f;
            p.vy = p.vy * .93f - .015f;
            --p.life;
        }
        std::erase_if(sparks_, [](const Spark& p) { return p.life <= 0; });
    }
    bool busy() const { return busy_ > 0; }
    bool gaining(Side s) const { return gainTime_ > 0 && gainSide_ == s; }
    int gain() const { return gain_; }
    int gainRise() const { return (kGain - gainTime_) / 5; }

    void draw(Screen& s, const Match& m, Cells hints, int cursor, bool active, int t) const {
        s.roundRect(kBoardX - 4, kBoardY - 4, kBoardPx + 8, kBoardPx + 8, hex(0x08304c), kLine);
        s.rect(kBoardX - 2, kBoardY - 2, kBoardPx + 4, kBoardPx + 4, hex(0x1c88b8));
        s.fillRect(kBoardX, kBoardY, kBoardPx, kBoardPx, hex(0x1a7098));
        for (int c = 0; c < kCells; ++c) cell(s, c, t);
        for (int v : {2, 6}) for (int h : {2, 6})
            s.fillRect(kBoardX + h * kCell - 1, kBoardY + v * kCell - 1, 3, 3, hex(0x60d0f0));
        for (Cells rest = hints; rest;) {
            const int c = takeLowest(rest);
            const float pulse = .5f + .5f * std::sin(t * .09f + c);
            glow(s, cellX(c), cellY(c), 8, kCyan, 6 + static_cast<int>(5 * pulse));
            s.fillRect(cellX(c) - 1, cellY(c) - 1, 3, 3, pulse > .5f ? kPearl : kAqua);
        }
        for (int c = 0; c < kCells; ++c) stone(s, m, c);
        if (m.last >= 0 && anims_[m.last].kind == Anim::None)
            s.fillRect(cellX(m.last) - 1, cellY(m.last) - 1, 3, 3, hex(0xff8858));
        if (cursor >= 0) corners(s, cursor, active ? (t / 16 % 2 ? kAmber : hex(0xffffff)) : kMuted);
        for (const auto& p : sparks_) {
            const int x = static_cast<int>(p.x), y = static_cast<int>(p.y);
            glow(s, x, y, p.size + 2, kCyan, std::min(12, p.life / 2));
            s.fillRect(x, y, p.size / 2, p.size / 2, p.life % 3 ? kPearl : kAqua);
        }
    }

private:
    static constexpr int kPlace = 16, kFlip = 22, kStagger = 4, kGain = 50;
    struct Anim {
        enum Kind { None, Place, Flip } kind = None;
        Side side = Dark;  // Place は おいた いろ、Flip は うらがえる まえの いろ
        int t = 0;
    };
    struct Spark { float x, y, vx, vy; int size, life; };
    std::array<Anim, kCells> anims_{};
    std::vector<Spark> sparks_;
    int busy_ = 0, gain_ = 0, gainTime_ = 0;
    Side gainSide_ = Dark;

    void burst(int x, int y, int n, uint32_t& rng) {
        auto rnd = [&] { rng = rng * 1664525u + 1013904223u; return static_cast<float>(rng >> 16) / 65536.f; };
        for (int i = 0; i < n; ++i) {
            const float a = 6.2832f * i / n + rnd() * .3f, v = 1.1f + 1.2f * rnd();
            sparks_.push_back({static_cast<float>(x), static_cast<float>(y), v * std::cos(a), v * std::sin(a),
                               2 + static_cast<int>(3 * rnd()), 20 + static_cast<int>(12 * rnd())});
        }
    }
    void cell(Screen& s, int c, int t) const {
        const int x = kBoardX + c % kSize * kCell + 1, y = kBoardY + c / kSize * kCell + 1;
        const int wave = static_cast<int>(2.5f * std::sin(t * .02f + c % kSize * .7f + c / kSize * .5f) + 2.5f);
        s.fillRect(x, y, kCell - 1, kCell - 1, mix(hex(0x0a3e60), hex(0x1880a8), wave));
        s.hline(x, y, kCell - 1, hex(0x10587c));
        s.hline(x, y + kCell - 2, kCell - 1, hex(0x082c48));
    }
    void stone(Screen& s, const Match& m, int c) const {
        if (m.board.empty() & bit(c)) return;
        const Side side = m.board.own(Light) & bit(c) ? Light : Dark;
        const Anim& a = anims_[c];
        const int x = cellX(c), y = cellY(c);
        if (a.kind == Anim::Place) {
            const float f = static_cast<float>(a.t) / kPlace, size = f < .6f ? .35f + f * 1.25f : 1.1f - (f - .6f) * .25f;
            const int r = std::clamp(static_cast<int>(std::lround(kStoneR * size)), 2, kStoneR + 1);
            drawStone(s, x, y, side, r, r);
            ring(s, x, y, 5 + f * 16, kCyan, static_cast<int>(14 * (1 - f)));
            return;
        }
        for (int d = -8; d <= 8; ++d) blend(s, x + d, y + kStoneR + (std::abs(d) < 6), kAbyss, 8);
        if (a.kind == Anim::Flip) {
            const float f = std::clamp(static_cast<float>(a.t) / kFlip, 0.f, 1.f);
            if (a.t > 0) glow(s, x, y, 13, kAqua, static_cast<int>(11 * std::sin(f * 3.14159f)));
            drawTurning(s, x, y, a.side, f);
            return;
        }
        drawStone(s, x, y, side);
    }
    static void corners(Screen& s, int c, Color color) {
        const int x = kBoardX + c % kSize * kCell, y = kBoardY + c / kSize * kCell, e = kCell;
        for (int k = 0; k < 2; ++k)
            for (int cx : {0, 1}) for (int cy : {0, 1}) {
                const int px = cx ? x + e - k : x + k, py = cy ? y + e - k : y + k;
                s.hline(cx ? px - 7 : px, py, 8, color);
                s.vline(px, cy ? py - 7 : py, 8, color);
            }
    }
};

}  // namespace uri::othello
