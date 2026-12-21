// うりぼーい: 240x288 / 32768色 (RGB555) の画面
#pragma once

#include <array>
#include <cstdint>
#include <initializer_list>
#include <string_view>
#include <vector>

namespace uri {

constexpr int kScreenW = 240;
constexpr int kScreenH = 288;  // 縦長 (16ドットのマスで 15x18)

// 15bit カラー (GBA と同じ RGB555: 0bbbbbgggggrrrrr)。最上位ビットは「透明」の印に使う。
using Color = uint16_t;
constexpr Color kClear = 0x8000;

constexpr Color rgb(int r, int g, int b) {
    return static_cast<Color>(((b >> 3) << 10) | ((g >> 3) << 5) | (r >> 3));
}
constexpr Color hex(uint32_t c) { return rgb((c >> 16) & 0xFF, (c >> 8) & 0xFF, c & 0xFF); }
// 2色を t/16 の割合で混ぜる (GBA のアルファブレンドと同じ 16 段階)
Color mix(Color a, Color b, int t16);

// 16色パレット ('0'..'9','a'..'f' で引く)
using Pal = std::array<Color, 16>;

// ドット絵スプライト。ソースコード中に文字列で描いたドット絵を読み込む。
//   '.' = 透明, '0'..'9' 'a'..'f' = パレット番号
struct Sprite {
    int w = 0;
    int h = 0;
    std::vector<Color> px;

    static Sprite fromArt(std::initializer_list<std::string_view> rows, const Pal& pal);
    Color at(int x, int y) const { return px[static_cast<size_t>(y * w + x)]; }
};

struct BlitOpts {
    bool flipX = false;
    int scale = 1;
    Color solid = kClear;  // kClear 以外なら不透明ピクセルをこの色で塗る (影・シルエット用)
};

class Screen {
public:
    void clear(Color c);
    void pset(int x, int y, Color c) {
        if (static_cast<unsigned>(x) < kScreenW && static_cast<unsigned>(y) < kScreenH)
            px_[static_cast<size_t>(y * kScreenW + x)] = c;
    }
    Color get(int x, int y) const;

    void fillRect(int x, int y, int w, int h, Color c);
    void rect(int x, int y, int w, int h, Color c);
    void roundRect(int x, int y, int w, int h, Color fill, Color border);  // 角丸2ドット
    void hline(int x, int y, int w, Color c) { fillRect(x, y, w, 1, c); }
    void vline(int x, int y, int h, Color c) { fillRect(x, y, 1, h, c); }
    void gradientV(int x, int y, int w, int h, Color top, Color bottom);
    void blendRect(int x, int y, int w, int h, Color c, int t16);  // 半透明で重ねる

    void blit(const Sprite& sp, int x, int y, const BlitOpts& o = {});

    // UTF-8 文字列を 8x8 フォントで描く。'\n' で改行。shadow を指定すると右下に影 (エメラルド風)。
    int text(int x, int y, std::string_view utf8, Color fg, Color shadow = kClear, int lineHeight = 12);
    // 拡大文字 (時計など)。scale 倍のドットで描く。
    int bigText(int x, int y, std::string_view utf8, Color fg, Color shadow, int scale);
    static int textWidth(std::string_view utf8);

    // RPG の会話ウィンドウ風の枠
    void window(int x, int y, int w, int h, Color frame);

    const Color* data() const { return px_.data(); }

private:
    std::array<Color, kScreenW * kScreenH> px_{};
};

uint32_t nextCodepoint(std::string_view s, size_t& i);

}  // namespace uri
