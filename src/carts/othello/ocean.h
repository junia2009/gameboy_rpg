// しんかいの 背景: 海の いろ・ひかりの すじ・あわ・くらげ・さかな・さんご、そして 主 (アンコウ)。
#pragma once
#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <vector>
#include "../../core/screen.h"

namespace uri::othello {

constexpr Color kAbyss = hex(0x020c1c), kPanel = hex(0x061c38), kLine = hex(0x12608c), kCyan = hex(0x00d4ff),
                kAqua = hex(0x30ffcc), kPearl = hex(0xe8faff), kText = hex(0xb8e4f4), kMuted = hex(0x5c90b4),
                kAmber = hex(0xffdc78), kViolet = hex(0xc070ff);

inline void blend(Screen& s, int x, int y, Color c, int t16) { s.pset(x, y, mix(s.get(x, y), c, t16)); }

// 中心ほど こい、やわらかい ひかり
inline void glow(Screen& s, int cx, int cy, int r, Color c, int strength) {
    for (int y = -r; y <= r; ++y)
        for (int x = -r; x <= r; ++x) {
            const int d = x * x + y * y;
            if (d < r * r) blend(s, cx + x, cy + y, c, strength * (r * r - d) / (r * r));
        }
}
inline void ring(Screen& s, int cx, int cy, float r, Color c, int t16) {
    const int n = std::max(8, static_cast<int>(r * 6));
    for (int i = 0; i < n; ++i) {
        const float a = 6.2832f * i / n;
        blend(s, cx + static_cast<int>(std::lround(r * std::cos(a))), cy + static_cast<int>(std::lround(r * std::sin(a))), c, t16);
    }
}
inline void stroke(Screen& s, float x0, float y0, float x1, float y1, int w, Color c) {
    const int n = std::max(1, static_cast<int>(std::max(std::fabs(x1 - x0), std::fabs(y1 - y0))));
    for (int i = 0; i <= n; ++i)
        s.fillRect(static_cast<int>(x0 + (x1 - x0) * i / n) - w / 2, static_cast<int>(y0 + (y1 - y0) * i / n) - w / 2, w, w, c);
}

// もとの SVG と おなじ 座標で かける、ちいさな パス ぬり (2 じ ベジェだけ)
class Path {
public:
    Path(float x, float y) { pts_.push_back({x, y}); }
    Path& line(float x, float y) { pts_.push_back({x, y}); return *this; }
    Path& curve(float cx, float cy, float x, float y) {
        const P a = pts_.back();
        for (int i = 1; i <= 12; ++i) {
            const float t = i / 12.f, u = 1 - t;
            pts_.push_back({u * u * a.x + 2 * u * t * cx + t * t * x, u * u * a.y + 2 * u * t * cy + t * t * y});
        }
        return *this;
    }
    bool contains(float x, float y) const {
        bool in = false;
        for (size_t i = 0, j = pts_.size() - 1; i < pts_.size(); j = i++) {
            const P a = pts_[i], b = pts_[j];
            if ((a.y > y) != (b.y > y) && x < (b.x - a.x) * (y - a.y) / (b.y - a.y) + a.x) in = !in;
        }
        return in;
    }
private:
    struct P { float x, y; };
    std::vector<P> pts_;
};

constexpr int kAnglerW = 135, kAnglerH = 95;  // もとの 270x190 の はんぶん
constexpr int kLureX = 22, kLureY = 46;

inline const Sprite& anglerSprite() {
    static const Sprite sprite = [] {
        Sprite sp{kAnglerW, kAnglerH, std::vector<Color>(static_cast<size_t>(kAnglerW * kAnglerH), kClear)};
        // shade(x, y) は もとの 座標で いろを かえす
        auto fill = [&](const Path& path, auto shade) {
            for (int y = 0; y < sp.h; ++y)
                for (int x = 0; x < sp.w; ++x)
                    if (path.contains(x * 2 + 1.f, y * 2 + 1.f)) sp.px[static_cast<size_t>(y * sp.w + x)] = shade(x * 2, y * 2);
        };
        auto flat = [](Color c) { return [c](int, int) { return c; }; };
        auto dot = [&](float cx, float cy, float rx, float ry, Color c) {
            for (int y = 0; y < sp.h; ++y)
                for (int x = 0; x < sp.w; ++x) {
                    const float u = (x * 2 + 1 - cx) / rx, v = (y * 2 + 1 - cy) / ry;
                    if (u * u + v * v <= 1) sp.px[static_cast<size_t>(y * sp.w + x)] = c;
                }
        };
        const Color fin = hex(0x10304c), dark = hex(0x040a16), tooth = hex(0xe8eef5);
        fill(Path(205, 100).curve(243, 68, 262, 62).line(262, 142).curve(243, 138, 205, 114),
             [&](int x, int y) { return (y - 104) * 40 / std::max(1, x - 190) % 6 == 0 ? hex(0x2c5878) : fin; });
        fill(Path(140, 56).line(150, 18).line(172, 54), flat(fin));
        fill(Path(168, 54).line(184, 22).line(200, 62), flat(hex(0x0c2640)));
        // からだ: 左上から あかりを うける
        fill(Path(82, 108).curve(76, 60, 130, 52).curve(176, 46, 212, 68).curve(234, 90, 224, 122)
                 .curve(210, 154, 165, 158).curve(110, 158, 86, 132).curve(76, 120, 82, 108),
             [&](int x, int y) {
                 const float d = std::hypot((x - 132) / 100.f, (y - 78) / 84.f);
                 return mix(hex(0x406890), hex(0x081426), static_cast<int>(d * 17) + ((x / 2 + y / 2) & 1));
             });
        fill(Path(155, 142).curve(172, 168, 175, 184).curve(148, 176, 140, 150), flat(fin));
        fill(Path(80, 130).curve(108, 140, 142, 130).curve(138, 148, 122, 150).curve(92, 152, 80, 140), flat(hex(0x000206)));
        for (float x : {90.f, 102.f, 114.f, 126.f}) fill(Path(x, 133).line(x + 4, 146).line(x + 8, 133), flat(tooth));
        for (float x : {97.f, 110.f, 121.f}) fill(Path(x, 150).line(x + 3, 139).line(x + 7, 150), flat(tooth));
        dot(122, 93, 12, 11, dark);
        dot(122, 93, 9, 8, hex(0xfff4d2));
        dot(120, 93, 5, 6, hex(0x1d3520));
        dot(119, 93, 2.5f, 5, hex(0x000000));
        dot(123, 89, 2, 2, kPearl);
        for (auto [x, y] : std::initializer_list<std::pair<float, float>>{
                 {178, 78}, {195, 92}, {210, 108}, {168, 128}, {190, 138}, {152, 70}, {200, 125}, {162, 105}})
            dot(x, y, 1.6f, 1.6f, hex(0x82e1ff));
        return sp;
    }();
    return sprite;
}

inline void drawAngler(Screen& s, int x, int y, int t) {
    y += static_cast<int>(std::lround(2.5f * std::sin(t * .04f)));
    const int lx = x + kLureX, ly = y + kLureY;
    glow(s, lx, ly, 26 + static_cast<int>(4 * std::sin(t * .058f)), kAmber, 7);
    s.blit(anglerSprite(), x, y);
    // ひたいから のびる つりざお
    float px = x + 55.f, py = y + 34.f;
    for (int i = 1; i <= 16; ++i) {
        const float a = i / 16.f, b = 1 - a;
        const float nx = x + b * b * 55 + 2 * b * a * 34 + a * a * kLureX, ny = y + b * b * 34 + 2 * b * a * 4 + a * a * kLureY;
        stroke(s, px, py, nx, ny, 2, hex(0x2c5070));
        px = nx, py = ny;
    }
    glow(s, lx, ly, 9, kAmber, 15);
    s.fillRect(lx - 2, ly - 3, 5, 7, hex(0xfff8c8));
    s.fillRect(lx - 3, ly - 2, 7, 5, hex(0xfff8c8));
}

// 「主」の 字 (本体の フォントに ないので、ふでで かく)。size は 字の はば
inline void drawNushiKanji(Screen& s, int cx, int cy, int size, Color c) {
    const int w = std::max(2, size / 9), h = size / 2;
    auto bar = [&](int y, int half) { s.fillRect(cx - half, cy + y - w / 2, half * 2, w, c); };
    stroke(s, static_cast<float>(cx - size / 8), static_cast<float>(cy - h), static_cast<float>(cx + size / 10), static_cast<float>(cy - h + size / 7), w, c);
    bar(-size / 5, size * 2 / 5);
    bar(size / 8, size / 3);
    bar(h - w / 2, size / 2);
    s.fillRect(cx - w / 2, cy - size / 5, w, h + size / 5, c);
}

class Ocean {
public:
    void tick() { ++t_; }
    int time() const { return t_; }

    void draw(Screen& s) const {
        s.blit(water(), 0, 0);
        rays(s);
        for (int i = 0; i < 26; ++i) {  // プランクトンと はっこうする つぶ
            const int x = (i * 97 + static_cast<int>(9 * std::sin(t_ * .01f + i))) % 240, y = (i * 61 + 13) % 262;
            const float twinkle = .5f + .5f * std::sin(t_ * (.02f + i % 5 * .006f) + i * 2.f);
            if (i % 4 == 0) glow(s, x, y, 4, i % 8 ? kCyan : kAqua, static_cast<int>(8 * twinkle));
            blend(s, x, y, kPearl, 2 + static_cast<int>(9 * twinkle));
        }
        fish(s);
        for (int i = 0; i < 4; ++i) jelly(s, i);
        for (int i = 0; i < 16; ++i) {
            const int r = 1 + i * 7 % 4, span = 288 + 20;
            const int y = 288 - (t_ * (3 + i % 4) / 6 + i * 83) % span;
            const int x = (i * 53 + 11) % 240 + static_cast<int>(4 * std::sin(t_ * .03f + i));
            ring(s, x, y, static_cast<float>(r), hex(0x80d0f0), 6);
            if (r > 2) blend(s, x - 1, y - 1, kPearl, 10);
        }
    }

    // 盤の りょうわきで ゆれる 海そう
    void seaweed(Screen& s, int x, int top, int bottom, int seed) const {
        for (int y = bottom; y > top; --y) {
            const float up = static_cast<float>(bottom - y) / (bottom - top);
            const int sx = x + static_cast<int>(std::lround(std::sin(y * .075f + t_ * .028f + seed) * (1 + 2 * up)));
            s.hline(sx, y, up > .8f ? 1 : 2, mix(hex(0x0c5a58), hex(0x30c49c), static_cast<int>(up * 14)));
            if ((y + seed * 5) % 12 < 3) s.hline(((y + seed * 5) / 12 % 2) ? sx + 2 : sx - 2, y, 2, hex(0x168878));
        }
    }

private:
    int t_ = 0;

    static const Sprite& water() {
        static const Sprite sprite = [] {
            Sprite sp{kScreenW, kScreenH, std::vector<Color>(static_cast<size_t>(kScreenW * kScreenH))};
            constexpr int bayer[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
            constexpr float top[] = {10, 52, 98}, mid[] = {4, 26, 54}, low[] = {2, 11, 28};
            for (int y = 0; y < kScreenH; ++y)
                for (int x = 0; x < kScreenW; ++x) {
                    int c[3];
                    for (int k = 0; k < 3; ++k) {
                        const float f = static_cast<float>(y) / kScreenH;
                        const float v = f < .45f ? top[k] + (mid[k] - top[k]) * f / .45f : mid[k] + (low[k] - mid[k]) * (f - .45f) / .55f;
                        c[k] = std::clamp(static_cast<int>(v + bayer[y & 3][x & 3] * .5f), 0, 255);  // 32 かいちょうの しまを ほぐす
                    }
                    sp.px[static_cast<size_t>(y * kScreenW + x)] = rgb(c[0], c[1], c[2]);
                }
            coral(sp);
            return sp;
        }();
        return sprite;
    }
    static void coral(Sprite& sp) {
        constexpr Color base[] = {hex(0x802848), hex(0x8c4420), hex(0x205a88), hex(0x48309c), hex(0x108058)};
        constexpr Color tip[] = {hex(0xd85878), hex(0xe08840), hex(0x50a0d0), hex(0x8868e0), hex(0x40d098)};
        auto put = [&](int x, int y, Color c) {
            if (x >= 0 && x < sp.w && y >= 0 && y < sp.h) sp.px[static_cast<size_t>(y * sp.w + x)] = c;
        };
        auto branch = [&](auto&& self, float x, float y, float angle, float len, int k, int depth) -> void {
            const float ex = x + len * std::sin(angle), ey = y - len * std::cos(angle);
            for (int i = 0; i <= 12; ++i)
                for (int w = 0; w < 1 + depth; ++w)
                    put(static_cast<int>(x + (ex - x) * i / 12) + w, static_cast<int>(y + (ey - y) * i / 12), base[k]);
            if (depth) {
                self(self, ex, ey, angle - .5f, len * .7f, k, depth - 1);
                self(self, ex, ey, angle + .45f, len * .75f, k, depth - 1);
            } else {
                for (int d = 0; d < 4; ++d) put(static_cast<int>(ex) + d % 2, static_cast<int>(ey) + d / 2, tip[k]);
            }
        };
        for (int i = 0; i < 13; ++i) branch(branch, 6.f + i * 19, 283, (i * 5 % 7 - 3) * .07f, 8.f + i * 3 % 5, i * 3 % 5, 2);
        for (int x = 0; x < kScreenW; ++x) {
            const int h = 5 + static_cast<int>(2 * std::sin(x * .09f) + 1.5f * std::sin(x * .23f));
            for (int y = kScreenH - h; y < kScreenH; ++y) put(x, y, y == kScreenH - h ? hex(0x1c4460) : hex(0x0a2438));
        }
    }
    void rays(Screen& s) const {
        constexpr int left[] = {22, 78, 138, 196}, width[] = {20, 13, 26, 11};
        for (int i = 0; i < 4; ++i) {
            const float sway = 7 * std::sin(t_ * .006f + i * 1.7f);
            for (int y = 0; y < 150; ++y) {
                const int x0 = left[i] + static_cast<int>(sway) - y / 6, w = width[i] + y / 9;
                for (int x = x0; x < x0 + w; ++x)
                    if (y < 75 || (x + y) % 2) blend(s, x, y, hex(0x40a8f0), y < 40 ? 2 : 1);
            }
        }
    }
    void jelly(Screen& s, int i) const {
        constexpr Color tint[] = {hex(0x58d8f0), hex(0x70a0ff), hex(0xa880f8), hex(0x50f0e0)};
        constexpr int speed[] = {5, 7, 4, 6};
        const int r = 9 + i * 5 % 8, cycle = 288 + 90;
        const int y = 300 - (t_ / speed[i] + i * 131) % cycle;
        const int x = 30 + i * 61 + static_cast<int>(13 * std::sin(t_ * .009f + i * 2));
        const float pulse = 1 + .09f * std::sin(t_ * .07f + i);
        const int w = static_cast<int>(r * pulse), h = static_cast<int>(r / pulse);
        glow(s, x, y, r + 7, tint[i], 3);
        for (int k = 0; k < 5; ++k)
            for (int j = 0; j < r * 2; ++j)
                blend(s, x + (k - 2) * w / 3 + static_cast<int>(2.5f * std::sin(j * .23f - t_ * .06f + k)), y + j, tint[i], 7 - j * 6 / (r * 2));
        for (int v = -h; v <= 1; ++v) {
            const int half = static_cast<int>(w * std::sqrt(std::max(0.f, 1 - static_cast<float>(v * v) / (h * h + 1))));
            for (int u = -half; u <= half; ++u) blend(s, x + u, y + v, tint[i], v > -1 || std::abs(u) >= half - 1 ? 10 : 6);
        }
        for (int k = 0; k < 4; ++k) blend(s, x - w / 2 + k * w / 3, y - h / 2 + k % 2 * 3, kPearl, 11);
        blend(s, x - w / 3, y - h * 3 / 4, kPearl, 12);
    }
    void fish(Screen& s) const {
        constexpr Color tint[] = {hex(0x2488b0), hex(0x1a6894), hex(0x24a898)};
        for (int i = 0; i < 3; ++i) {
            const int dir = i % 2 ? -1 : 1, pos = (t_ / (2 + i) + i * 170) % 520 - 40;
            const int x = dir > 0 ? pos : 240 - pos, y = 60 + i * 77 + static_cast<int>(3 * std::sin(t_ * .03f + i));
            for (int u = -9; u <= 9; ++u) {
                const int h = static_cast<int>(4 * std::sqrt(1 - u * u / 90.f));
                for (int v = -h; v <= h; ++v) blend(s, x + u, y + v, tint[i], v < 0 ? 11 : 8);
            }
            for (int k = 0; k < 6; ++k) for (int v = -k; v <= k; ++v) blend(s, x - dir * (9 + k), y + v, tint[i], 9);
            s.pset(x + dir * 6, y - 1, kPearl);
        }
    }
};

}  // namespace uri::othello
