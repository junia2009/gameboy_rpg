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

int paletteIndex(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}

}  // namespace

Color mix(Color a, Color b, int t16) {
    t16 = std::clamp(t16, 0, 16);
    const int ar = a & 31, ag = (a >> 5) & 31, ab = (a >> 10) & 31;
    const int br = b & 31, bg = (b >> 5) & 31, bb = (b >> 10) & 31;
    const int r = (ar * (16 - t16) + br * t16) / 16;
    const int g = (ag * (16 - t16) + bg * t16) / 16;
    const int bl = (ab * (16 - t16) + bb * t16) / 16;
    return static_cast<Color>((bl << 10) | (g << 5) | r);
}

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

Sprite Sprite::fromArt(std::initializer_list<std::string_view> rows, const Pal& pal) {
    Sprite sp;
    sp.h = static_cast<int>(rows.size());
    for (auto r : rows) sp.w = std::max(sp.w, static_cast<int>(r.size()));
    sp.px.assign(static_cast<size_t>(sp.w * sp.h), kClear);
    int y = 0;
    for (auto r : rows) {
        for (int x = 0; x < static_cast<int>(r.size()); ++x) {
            const int idx = paletteIndex(r[static_cast<size_t>(x)]);
            if (idx >= 0) sp.px[static_cast<size_t>(y * sp.w + x)] = pal[static_cast<size_t>(idx)];
        }
        ++y;
    }
    return sp;
}

void Screen::clear(Color c) { px_.fill(c); }

Color Screen::get(int x, int y) const {
    if (static_cast<unsigned>(x) < kScreenW && static_cast<unsigned>(y) < kScreenH)
        return px_[static_cast<size_t>(y * kScreenW + x)];
    return 0;
}

void Screen::fillRect(int x, int y, int w, int h, Color c) {
    const int x0 = std::max(0, x), y0 = std::max(0, y);
    const int x1 = std::min(kScreenW, x + w), y1 = std::min(kScreenH, y + h);
    for (int yy = y0; yy < y1; ++yy)
        for (int xx = x0; xx < x1; ++xx) px_[static_cast<size_t>(yy * kScreenW + xx)] = c;
}

void Screen::rect(int x, int y, int w, int h, Color c) {
    hline(x, y, w, c);
    hline(x, y + h - 1, w, c);
    vline(x, y, h, c);
    vline(x + w - 1, y, h, c);
}

void Screen::roundRect(int x, int y, int w, int h, Color fill, Color border) {
    fillRect(x + 1, y + 1, w - 2, h - 2, fill);
    hline(x + 2, y, w - 4, border);
    hline(x + 2, y + h - 1, w - 4, border);
    vline(x, y + 2, h - 4, border);
    vline(x + w - 1, y + 2, h - 4, border);
    pset(x + 1, y + 1, border);
    pset(x + w - 2, y + 1, border);
    pset(x + 1, y + h - 2, border);
    pset(x + w - 2, y + h - 2, border);
}

void Screen::gradientV(int x, int y, int w, int h, Color top, Color bottom) {
    for (int i = 0; i < h; ++i) hline(x, y + i, w, mix(top, bottom, h > 1 ? i * 16 / (h - 1) : 0));
}

void Screen::blendRect(int x, int y, int w, int h, Color c, int t16) {
    const int x0 = std::max(0, x), y0 = std::max(0, y);
    const int x1 = std::min(kScreenW, x + w), y1 = std::min(kScreenH, y + h);
    for (int yy = y0; yy < y1; ++yy)
        for (int xx = x0; xx < x1; ++xx) {
            Color& p = px_[static_cast<size_t>(yy * kScreenW + xx)];
            p = mix(p, c, t16);
        }
}

void Screen::blit(const Sprite& sp, int x, int y, const BlitOpts& o) {
    const int sc = std::max(1, o.scale);
    for (int sy = 0; sy < sp.h; ++sy) {
        for (int sx = 0; sx < sp.w; ++sx) {
            const Color v = sp.at(o.flipX ? sp.w - 1 - sx : sx, sy);
            if (v & kClear) continue;
            const Color c = (o.solid & kClear) ? v : o.solid;
            if (sc == 1) pset(x + sx, y + sy, c);
            else fillRect(x + sx * sc, y + sy * sc, sc, sc, c);
        }
    }
}

int Screen::text(int x, int y, std::string_view utf8, Color fg, Color shadow, int lineHeight) {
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
        for (int pass = 0; pass < 2; ++pass) {
            if (pass == 0 && (shadow & kClear)) continue;
            const Color c = pass == 0 ? shadow : fg;
            const int o = pass == 0 ? 1 : 0;
            for (int gy = 0; gy < 8; ++gy) {
                const uint8_t row = g->rows[gy];
                for (int gx = 0; gx < 8; ++gx)
                    if (row & (0x80 >> gx)) pset(x + gx + o, y + gy + o, c);
            }
        }
        x += 8;
    }
    return x;
}

int Screen::bigText(int x, int y, std::string_view utf8, Color fg, Color shadow, int scale) {
    size_t i = 0;
    while (i < utf8.size()) {
        const uint32_t cp = nextCodepoint(utf8, i);
        const Glyph* g = findGlyph(cp);
        if (!g) g = findGlyph('?');
        for (int pass = 0; pass < 2; ++pass) {
            if (pass == 0 && (shadow & kClear)) continue;
            const Color c = pass == 0 ? shadow : fg;
            const int o = pass == 0 ? scale / 2 + 1 : 0;
            for (int gy = 0; gy < 8; ++gy)
                for (int gx = 0; gx < 8; ++gx)
                    if (g->rows[gy] & (0x80 >> gx)) fillRect(x + gx * scale + o, y + gy * scale + o, scale, scale, c);
        }
        x += 8 * scale;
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

void Screen::window(int x, int y, int w, int h, Color frame) {
    // 外側: テーマ色の太枠 (角丸)、内側: 白地 + 薄い内枠
    roundRect(x, y, w, h, frame, mix(frame, 0, 8));
    hline(x + 2, y + 1, w - 4, mix(frame, 0x7FFF, 8));  // ハイライト
    roundRect(x + 3, y + 3, w - 6, h - 6, hex(0xF8F8F8), mix(frame, 0, 4));
}

}  // namespace uri
