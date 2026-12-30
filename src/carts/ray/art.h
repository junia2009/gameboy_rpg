// ドット絵の よみこみ と いろがえ。絵の データは tools/gen_sprites.py が 3D モデルから つくる
#pragma once
#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <string_view>
#include <vector>

#include "../../core/screen.h"

namespace uri::ray {

constexpr Color kWhite = hex(0xFFFFFF), kInk = hex(0x181830);

struct SheetData { const char* name; int w, h, n; const char* pal; const char* px; };
inline const SheetData kSheets[] = {
#include "sprites.inc"
};

using Frames = std::vector<Sprite>;

inline Frames decode(const SheetData& d) {
    std::vector<Color> pal;
    for (std::string_view p = d.pal; p.size() >= 6; p.remove_prefix(6))
        pal.push_back(hex(static_cast<uint32_t>(std::stoul(std::string(p.substr(0, 6)), nullptr, 16))));
    // もじ → いろの ばんごう (gen_sprites.py の CH と おなじ じゅん)
    int index[128] = {};
    for (int c = 33, i = 0; c < 126; ++c)
        if (c != '.' && c != '"' && c != '\\' && c != '?' && c != '~') index[c] = i++;
    Frames out;
    const char* s = d.px;
    for (int f = 0; f < d.n; ++f) {
        Sprite sp{d.w, d.h, {}};
        const size_t size = static_cast<size_t>(d.w * d.h);
        while (sp.px.size() < size && *s) {
            const char c = *s++;
            int run = 1;
            if (*s == '~') { run = s[1] - 48; s += 2; }
            const Color col = c == '.' ? kClear : pal[static_cast<size_t>(index[static_cast<int>(c)])];
            sp.px.insert(sp.px.end(), static_cast<size_t>(run), col);
        }
        sp.px.resize(size, kClear);
        out.push_back(std::move(sp));
    }
    return out;
}

// tint: 0=そのまま 1=こだま (しろく いろあせた すがた) 2=こおり 3=しろ 4=あか(おこり)
inline Color tintColor(Color c, int tint) {
    if (c & kClear || !tint) return c;
    int r = (c & 31) * 8, g = ((c >> 5) & 31) * 8, b = ((c >> 10) & 31) * 8;
    const int y = (r * 3 + g * 5 + b * 2) / 10;
    if (tint == 1) return rgb(std::min(255, 96 + y * 5 / 8), std::min(255, 102 + y * 5 / 8), std::min(255, 124 + y / 2));
    if (tint == 5) return mix(c, tintColor(c, 1), 8);  // ボスの こだま: すこし いろが のこる
    if (tint == 2) return rgb(60 + y / 2, std::min(255, 120 + y / 2), std::min(255, 180 + y / 2));
    if (tint == 3) return kWhite;
    return rgb(std::min(255, r + 80), g * 3 / 4, b * 3 / 4);
}

inline const Sprite& spr(std::string_view name, int frame = 0, int tint = 0) {
    static std::map<std::pair<std::string_view, int>, Frames> cache;
    auto it = cache.find({name, tint});
    if (it == cache.end()) {
        Frames f;
        std::string_view key = name;
        for (const auto& d : kSheets)
            if (name == d.name) { f = decode(d); key = d.name; }
        if (f.empty()) f.push_back(Sprite{1, 1, {kClear}});
        for (auto& sp : f) for (auto& c : sp.px) c = tintColor(c, tint);
        it = cache.emplace(std::pair{key, tint}, std::move(f)).first;
    }
    return it->second[static_cast<size_t>(frame) % it->second.size()];
}

// あしもと (x, y) を そろえて かく。pad = 絵の したの すきま
inline void stand(Screen& s, const Sprite& sp, int x, int y, bool flip = false, int pad = 1) {
    s.blit(sp, x - sp.w / 2, y - sp.h + pad, {.flipX = flip});
}
inline void centered(Screen& s, int y, std::string_view t, Color c, Color shadow = kInk) {
    s.text((kScreenW - Screen::textWidth(t)) / 2, y, t, c, shadow);
}
inline void bigCentered(Screen& s, int y, std::string_view t, Color c, Color shadow, int scale) {
    s.bigText((kScreenW - Screen::textWidth(t) * scale) / 2, y, t, c, shadow, scale);
}
// まるい ひかり・わ
inline void disc(Screen& s, int cx, int cy, int r, Color c) {
    for (int y = -r; y <= r; ++y) {
        const int w = static_cast<int>(std::sqrt(static_cast<float>(r * r - y * y)));
        s.hline(cx - w, cy + y, w * 2 + 1, c);
    }
}
inline void ring(Screen& s, float cx, float cy, float r, Color c, int thick = 1) {
    const int n = std::max(12, static_cast<int>(r * 7));
    for (int i = 0; i < n; ++i) {
        const float a = 6.28318f * static_cast<float>(i) / static_cast<float>(n);
        for (int k = 0; k < thick; ++k)
            s.pset(static_cast<int>(cx + std::cos(a) * (r - static_cast<float>(k))), static_cast<int>(cy + std::sin(a) * (r - static_cast<float>(k))), c);
    }
}
// 星のは (leaf 0..4)
constexpr Color kLeafColor[5] = {hex(0xFFC83C), hex(0x3CB4F0), hex(0xB4E6FF), hex(0xFF6E3C), hex(0xB48CFF)};
inline void leafIcon(Screen& s, int x, int y, Color c, bool on = true) {
    static constexpr const char* art[] = {"......333.", "....33113.", "...311213.", "..3112113.", "..3121113.", ".3121113..", ".321113...", ".33333....", "33........", "3........."};
    const Color dark = mix(c, kInk, on ? 9 : 12), mid = on ? c : hex(0x505070), light = on ? mix(c, kWhite, 9) : hex(0x686888);
    for (int j = 0; j < 10; ++j) for (int i = 0; i < 10; ++i) {
        const char k = art[j][i];
        if (k != '.') s.pset(x + i, y + j, k == '3' ? dark : k == '2' ? light : mid);
    }
}

}  // namespace uri::ray
