#include "screen.h"

#include <algorithm>

namespace uri {

namespace {

struct Glyph {
    uint32_t cp;
    uint8_t rows[8];
};

const Glyph kGlyphs[] = {
#include "font_data.inc"
};

const Glyph* findGlyph(uint32_t cp) {
    const Glyph* begin = std::begin(kGlyphs);
    const Glyph* end = std::end(kGlyphs);
    const Glyph* it = std::lower_bound(begin, end, cp, [](const Glyph& g, uint32_t c) { return g.cp < c; });
    if (it != end && it->cp == cp) return it;
    return nullptr;
}

}  // namespace

uint32_t nextCodepoint(std::string_view s, size_t& i) {
    const auto b0 = static_cast<uint8_t>(s[i++]);
    if (b0 < 0x80) return b0;
    int extra = 0;
    uint32_t cp = 0;
    if ((b0 & 0xE0) == 0xC0) { extra = 1; cp = b0 & 0x1F; }
    else if ((b0 & 0xF0) == 0xE0) { extra = 2; cp = b0 & 0x0F; }
    else if ((b0 & 0xF8) == 0xF0) { extra = 3; cp = b0 & 0x07; }
    else return '?';
    for (int k = 0; k < extra && i < s.size(); ++k) cp = (cp << 6) | (static_cast<uint8_t>(s[i++]) & 0x3F);
    return cp;
}

Sprite Sprite::fromArt(std::initializer_list<std::string_view> rows) {
    Sprite sp;
    sp.h = static_cast<int>(rows.size());
    for (auto r : rows) sp.w = std::max(sp.w, static_cast<int>(r.size()));
    sp.px.assign(static_cast<size_t>(sp.w * sp.h), -1);
    int y = 0;
    for (auto r : rows) {
        for (int x = 0; x < static_cast<int>(r.size()); ++x) {
            const char c = r[static_cast<size_t>(x)];
            if (c >= '0' && c <= '3') sp.px[static_cast<size_t>(y * sp.w + x)] = static_cast<int8_t>(c - '0');
        }
        ++y;
    }
    return sp;
}

void Screen::clear(Shade s) { px_.fill(s); }

Shade Screen::get(int x, int y) const {
    if (static_cast<unsigned>(x) < kScreenW && static_cast<unsigned>(y) < kScreenH)
        return px_[static_cast<size_t>(y * kScreenW + x)];
    return 0;
}

void Screen::fillRect(int x, int y, int w, int h, Shade s) {
    const int x0 = std::max(0, x), y0 = std::max(0, y);
    const int x1 = std::min(kScreenW, x + w), y1 = std::min(kScreenH, y + h);
    for (int yy = y0; yy < y1; ++yy)
        for (int xx = x0; xx < x1; ++xx) px_[static_cast<size_t>(yy * kScreenW + xx)] = s;
}

void Screen::rect(int x, int y, int w, int h, Shade s) {
    hline(x, y, w, s);
    hline(x, y + h - 1, w, s);
    vline(x, y, h, s);
    vline(x + w - 1, y, h, s);
}

void Screen::dither(int x, int y, int w, int h, Shade s, int phase) {
    for (int yy = y; yy < y + h; ++yy)
        for (int xx = x; xx < x + w; ++xx)
            if (((xx + yy + phase) & 1) == 0) pset(xx, yy, s);
}

void Screen::blit(const Sprite& sp, int x, int y, const BlitOpts& o) {
    const int sc = std::max(1, o.scale);
    for (int sy = 0; sy < sp.h; ++sy) {
        for (int sx = 0; sx < sp.w; ++sx) {
            const int8_t v = sp.at(o.flipX ? sp.w - 1 - sx : sx, sy);
            if (v < 0) continue;
            const Shade s = static_cast<Shade>(o.shade >= 0 ? o.shade : v);
            if (sc == 1) pset(x + sx, y + sy, s);
            else fillRect(x + sx * sc, y + sy * sc, sc, sc, s);
        }
    }
}

int Screen::text(int x, int y, std::string_view utf8, Shade s, int lineHeight) {
    const int startX = x;
    size_t i = 0;
    while (i < utf8.size()) {
        const uint32_t cp = nextCodepoint(utf8, i);
        if (cp == '\n') {
            x = startX;
            y += lineHeight;
            continue;
        }
        const Glyph* g = findGlyph(cp);
        if (!g) g = findGlyph('?');
        for (int gy = 0; gy < 8; ++gy) {
            const uint8_t row = g->rows[gy];
            for (int gx = 0; gx < 8; ++gx)
                if (row & (0x80 >> gx)) pset(x + gx, y + gy, s);
        }
        x += 8;
    }
    return x;
}

int Screen::textWidth(std::string_view utf8) {
    int w = 0, best = 0;
    size_t i = 0;
    while (i < utf8.size()) {
        if (nextCodepoint(utf8, i) == '\n') { best = std::max(best, w); w = 0; }
        else w += 8;
    }
    return std::max(best, w);
}

void Screen::window(int x, int y, int w, int h) {
    fillRect(x, y, w, h, 0);
    // 外枠 (角を1ドット丸める)
    hline(x + 1, y, w - 2, 3);
    hline(x + 1, y + h - 1, w - 2, 3);
    vline(x, y + 1, h - 2, 3);
    vline(x + w - 1, y + 1, h - 2, 3);
    // 内側の細い線
    rect(x + 2, y + 2, w - 4, h - 4, 2);
    pset(x + 2, y + 2, 0);
    pset(x + w - 3, y + 2, 0);
    pset(x + 2, y + h - 3, 0);
    pset(x + w - 3, y + h - 3, 0);
}

}  // namespace uri
