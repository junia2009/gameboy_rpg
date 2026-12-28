// ぬしと ツギの ドットえ。ずけいを かさねて かき、さいごに ふちどりを つける
#pragma once
#include <cmath>

#include "art.h"
#include "nushi.h"

namespace uri::depart::art {

class Clay {
public:
    Clay(int w, int h) : s_{w, h, std::vector<Color>(static_cast<size_t>(w * h), kClear)} {}
    void dot(int x, int y, Color c) {
        if (x >= 0 && y >= 0 && x < s_.w && y < s_.h) s_.px[static_cast<size_t>(y * s_.w + x)] = c;
    }
    void box(int x, int y, int w, int h, Color c) { for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i) dot(x + i, y + j, c); }
    void oval(int cx, int cy, int rx, int ry, Color c) {
        for (int j = -ry; j <= ry; ++j)
            for (int i = -rx; i <= rx; ++i)
                if (i * i * ry * ry + j * j * rx * rx <= rx * rx * ry * ry + rx * ry / 2) dot(cx + i, cy + j, c);
    }
    void line(int x0, int y0, int x1, int y1, Color c) {
        const int n = std::max({std::abs(x1 - x0), std::abs(y1 - y0), 1});
        for (int i = 0; i <= n; ++i) dot(x0 + (x1 - x0) * i / n, y0 + (y1 - y0) * i / n, c);
    }
    Sprite done() const {
        Sprite o = s_;
        for (int y = 0; y < s_.h; ++y)
            for (int x = 0; x < s_.w; ++x) {
                if (!(s_.at(x, y) & kClear)) continue;
                for (int d = 0; d < 4; ++d) {
                    const int a = x + (d == 0) - (d == 1), b = y + (d == 2) - (d == 3);
                    if (a >= 0 && b >= 0 && a < s_.w && b < s_.h && !(s_.at(a, b) & kClear)) o.px[static_cast<size_t>(y * s_.w + x)] = kPal[0];
                }
            }
        return o;
    }

private:
    Sprite s_;
};

inline constexpr Color kInk = hex(0x1a1830), kMilk = hex(0xfff8ee), kCream = hex(0xf8e4c8), kRose = hex(0xf07890), kThread = hex(0xe84848), kSun = hex(0xffd848);

// のこりの だん (1〜5) だけ つんだ ケーキ
inline Sprite cake(int tier) {
    Clay c(32, 34);
    static constexpr int half[5] = {14, 11, 9, 6, 4};
    int y = 32;
    for (int i = 0; i < tier; ++i) {
        const int r = half[i], h = i ? 5 : 7;
        y -= h;
        c.box(16 - r, y, r * 2, h, kCream), c.box(16 - r, y, r * 2, 2, kMilk);
        for (int x = 16 - r; x < 16 + r; x += 3) c.dot(x + 1, y + 2, kMilk), c.dot(x + 1, y + 3, i % 2 ? hex(0xf8a8b8) : kMilk);
        c.box(16 - r, y + h - 1, r * 2, 1, i % 2 ? hex(0xc890a0) : hex(0xe0b890));
        if (i < 3) for (int e : {-1, 1}) c.dot(16 + e * (r - 2) - (e > 0), y - 1, kThread), c.dot(16 + e * (r - 2) - (e > 0), y - 2, kSun);  // ろうそく
    }
    c.oval(16, y - 2, 2, 2, kRose), c.dot(16, y - 2, hex(0xb03058)), c.dot(18, y - 1, hex(0x58b848));
    // かおは いちばん したの だん
    c.box(9, 27, 2, 3, kInk), c.box(21, 27, 2, 3, kInk), c.box(14, 29, 4, 1, kThread), c.dot(13, 28, kThread), c.dot(18, 28, kThread), c.box(6, 29, 2, 1, kRose), c.box(24, 29, 2, 1, kRose);
    return c.done();
}
inline Sprite train() {
    Clay c(32, 30);
    const Color body = hex(0x3868b8), dark = hex(0x2c4aa8);
    c.box(18, 6, 12, 18, body), c.box(16, 4, 15, 3, kThread), c.box(21, 9, 6, 6, hex(0xffe8a0));  // うんてんだい
    c.box(4, 12, 15, 12, body), c.box(4, 12, 15, 2, hex(0x78a8e8)), c.box(4, 21, 26, 3, dark);
    c.box(7, 5, 4, 7, dark), c.box(6, 3, 6, 3, kSun), c.oval(15, 11, 2, 2, kSun);
    c.oval(4, 17, 3, 5, hex(0xc0c8d8)), c.box(2, 15, 1, 3, kInk), c.box(5, 15, 1, 3, kInk), c.box(3, 20, 2, 1, kThread);  // まえの かお
    for (int x : {8, 16, 25}) c.oval(x, 25, 3, 3, hex(0x707890)), c.dot(x, 25, kSun);
    c.box(1, 25, 4, 2, kThread), c.box(9, 24, 15, 1, hex(0xc0c8d8)), c.box(20, 17, 9, 2, kSun);
    return c.done();
}
inline Sprite bride(bool copy) {
    Clay c(32, 34);
    const Color a = copy ? hex(0xd8d0f0) : kMilk, b = copy ? hex(0xb0a8d8) : hex(0xe8d8e8);
    for (int y = 3; y < 22; ++y) c.line(16 - y / 2, y, 16 + y / 2, y, hex(0x9890c8));  // ベール
    for (int y = 16; y < 33; ++y) {
        const int r = 3 + (y - 15) * 2 / 3;
        c.line(16 - r, y, 15 + r, y, a);
        for (int x = -r + 2; x < r; x += 4) c.dot(16 + x, y, b);
    }
    for (int x = 5; x < 27; x += 4) c.oval(x + 1, 31, 2, 1, b);
    c.box(12, 9, 8, 8, a), c.box(10, 10, 2, 7, b), c.box(20, 10, 2, 7, b), c.box(12, 16, 8, 1, kRose), c.box(15, 16, 2, 5, kRose);
    c.oval(16, 6, 4, 4, hex(0x483878)), c.dot(14, 6, kMilk), c.dot(18, 6, kMilk);  // かおの ない くらがりに めだけ
    for (int x = 11; x <= 21; x += 2) c.dot(x, 2 + std::abs(x - 16) / 3, kSun);
    if (!copy) c.box(15, 11, 2, 2, hex(0x98e8f0)), c.dot(15, 14, kSun);
    return c.done();
}
inline Sprite vision(int show) {
    Clay c(34, 32);
    c.line(12, 1, 16, 6, hex(0xc0c8d8)), c.line(22, 1, 18, 6, hex(0xc0c8d8));
    c.box(2, 6, 30, 22, hex(0x7c4c30)), c.box(2, 6, 30, 2, hex(0xb07848)), c.box(4, 9, 21, 16, kInk);
    static constexpr Color bg[4] = {hex(0x3880d0), hex(0xf0a050), hex(0x708090), hex(0xe86098)};
    c.box(5, 10, 19, 14, bg[show & 3]);
    c.box(9, 13, 2, 4, kMilk), c.box(18, 13, 2, 4, kMilk), c.box(12, 19, 5, 2, kMilk), c.dot(11, 18, kMilk), c.dot(17, 18, kMilk);
    if (show == 2) for (int i = 0; i < 40; ++i) c.dot(5 + i * 7 % 19, 10 + i * 5 % 14, i % 2 ? kMilk : kInk);
    c.oval(28, 12, 2, 2, kSun), c.box(28, 10, 1, 2, kInk), c.oval(28, 18, 1, 1, hex(0xc0c8d8));
    for (int y = 21; y < 26; y += 2) c.box(27, y, 4, 1, kInk);
    c.box(6, 28, 3, 3, hex(0x603820)), c.box(25, 28, 3, 3, hex(0x603820));
    return c.done();
}
inline Sprite pony() {
    Clay c(34, 34);
    const Color gold = kSun, mane = hex(0xf8a8c8), shade = hex(0xd8d0e8);
    c.box(18, 0, 2, 33, gold);  // はしら
    for (int y = 1; y < 33; y += 4) c.dot(18, y, hex(0xc08020));
    c.oval(19, 19, 9, 5, kMilk), c.oval(10, 12, 4, 6, kMilk), c.oval(7, 9, 5, 3, kMilk), c.box(12, 21, 14, 3, shade);
    c.line(12, 23, 7, 28, kMilk), c.line(13, 23, 8, 28, kMilk), c.box(5, 28, 3, 2, gold), c.line(25, 23, 29, 29, kMilk), c.line(24, 23, 28, 29, kMilk), c.box(28, 29, 3, 2, gold);
    c.line(15, 23, 14, 29, shade), c.box(12, 29, 3, 2, gold), c.line(22, 23, 22, 29, shade), c.box(21, 29, 3, 2, gold);
    c.box(9, 3, 2, 4, kMilk), c.oval(13, 8, 2, 4, mane), c.oval(14, 13, 2, 4, mane), c.oval(30, 18, 2, 5, mane);
    c.box(6, 8, 2, 2, kInk), c.dot(3, 10, hex(0xc08090)), c.dot(9, 11, kRose);
    c.box(15, 14, 9, 7, hex(0xc04060)), c.box(15, 20, 9, 1, gold), c.box(15, 12, 2, 3, gold), c.line(4, 11, 13, 15, kThread);
    return c.done();
}
inline const Sprite& nushi(int kind, int pose = 0) {
    static const std::vector<Sprite> v = {cake(1), cake(2), cake(3), cake(4), cake(5), train(), bride(false), bride(true), vision(0), vision(1), vision(2), vision(3), pony()};
    return v[static_cast<size_t>(kind == Cake ? std::clamp(pose, 1, 5) - 1 : kind == Train ? 5 : kind == Bride ? 6 + (pose != 0) : kind == Vision ? 8 + (pose & 3) : 12)];
}
// ツギ (16x16): かけらを ぬいあわせた ちいさな にんぎょう
inline const Sprite& tsugi() {
    static const Sprite s = [] {
        Clay c(18, 18);
        const Color skin = hex(0xf0d0a0), blue = hex(0x90b8e8);
        c.box(3, 2, 3, 3, skin), c.box(12, 2, 3, 3, blue);  // みみ
        c.oval(9, 7, 6, 4, skin);
        for (int y = 3; y < 12; ++y) for (int x = 11; x < 16; ++x) if ((x - 9) * (x - 9) * 16 + (y - 7) * (y - 7) * 36 <= 590) c.dot(x, y, blue);
        for (int y = 3; y < 12; ++y) c.dot(10 + y % 2, y, kThread);  // ガタガタの ぬいめ
        c.box(6, 6, 2, 3, kInk), c.box(12, 6, 3, 3, kMilk), c.dot(13, 7, kInk);  // みぎめは しんじゅの ボタン
        c.box(8, 10, 2, 1, kThread), c.dot(5, 9, kRose), c.dot(14, 10, kRose);
        c.box(6, 12, 7, 4, hex(0x78b060)), c.box(9, 12, 4, 4, hex(0xe89850)), c.box(4, 12, 2, 2, skin), c.box(13, 12, 2, 2, blue);
        c.box(8, 13, 2, 2, kSun), c.box(6, 16, 2, 1, hex(0x9a5c34)), c.box(11, 16, 2, 1, hex(0x9a5c34));
        c.box(3, 1, 3, 2, kRose), c.dot(4, 1, hex(0xb03058)), c.dot(6, 2, hex(0x58b848));
        return c.done();
    }();
    return s;
}
// かけら (12x12)
inline const Sprite& piece(int i) {
    static const std::vector<Sprite> v = [] {
        std::vector<Sprite> o;
        for (int k = 0; k < kNushi; ++k) {
            Clay c(13, 13);
            if (k == 0) c.oval(6, 5, 4, 4, kRose), c.oval(6, 5, 2, 2, hex(0xf8b0c0)), c.dot(6, 5, hex(0xb03058)), c.box(3, 9, 7, 2, hex(0x58b848));
            if (k == 1) c.box(5, 2, 3, 9, hex(0x505870)), c.box(3, 1, 7, 2, kSun), c.box(3, 9, 7, 2, kSun), c.box(6, 4, 1, 3, hex(0xc0c8d8));
            if (k == 2) c.oval(6, 6, 5, 5, hex(0xf0f0ff)), c.oval(6, 6, 3, 3, hex(0xb8d8f0)), c.dot(5, 5, kInk), c.dot(7, 7, kInk), c.dot(5, 7, kInk), c.dot(7, 5, kInk);
            if (k == 3) c.oval(6, 6, 5, 5, kSun), c.oval(6, 6, 3, 3, hex(0xc08020)), c.box(6, 1, 1, 5, kInk);
            if (k == 4) c.oval(6, 7, 4, 4, kSun), c.box(5, 1, 3, 2, kThread), c.box(2, 7, 9, 1, hex(0xc08020)), c.box(6, 9, 1, 2, kInk);
            o.push_back(c.done());
        }
        return o;
    }();
    return v[static_cast<size_t>(i)];
}

}  // namespace uri::depart::art
