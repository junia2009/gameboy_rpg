// うりぼーい: 160x144 / 4階調 のドットマトリクス画面
#pragma once

#include <array>
#include <cstdint>
#include <initializer_list>
#include <string_view>
#include <vector>

namespace uri {

constexpr int kScreenW = 160;
constexpr int kScreenH = 144;

// 0 = いちばん明るい ... 3 = いちばん暗い (ゲームボーイと同じ4階調)
using Shade = uint8_t;

// ドット絵スプライト。ソースコード中に文字列で描いたドット絵を読み込む。
//   '.' = 透明, '0'..'3' = 階調
struct Sprite {
    int w = 0;
    int h = 0;
    std::vector<int8_t> px;  // -1 = 透明

    static Sprite fromArt(std::initializer_list<std::string_view> rows);
    int8_t at(int x, int y) const { return px[static_cast<size_t>(y * w + x)]; }
};

struct BlitOpts {
    bool flipX = false;
    int scale = 1;
    int shade = -1;  // >=0 なら不透明ピクセルをすべてこの階調で塗る (影・シルエット用)
};

class Screen {
public:
    void clear(Shade s);
    void pset(int x, int y, Shade s) {
        if (static_cast<unsigned>(x) < kScreenW && static_cast<unsigned>(y) < kScreenH)
            px_[static_cast<size_t>(y * kScreenW + x)] = s;
    }
    Shade get(int x, int y) const;

    void fillRect(int x, int y, int w, int h, Shade s);
    void rect(int x, int y, int w, int h, Shade s);
    void hline(int x, int y, int w, Shade s) { fillRect(x, y, w, 1, s); }
    void vline(int x, int y, int h, Shade s) { fillRect(x, y, 1, h, s); }
    void dither(int x, int y, int w, int h, Shade s, int phase = 0);  // 市松模様

    void blit(const Sprite& sp, int x, int y, const BlitOpts& o = {});

    // UTF-8 文字列を 8x8 フォントで描く。'\n' で改行。戻り値は描き終わりの x。
    int text(int x, int y, std::string_view utf8, Shade s, int lineHeight = 10);
    static int textWidth(std::string_view utf8);

    // RPG の会話ウィンドウ風の枠
    void window(int x, int y, int w, int h);

    const Shade* data() const { return px_.data(); }

private:
    std::array<Shade, kScreenW * kScreenH> px_{};
};

// UTF-8 を1文字ずつデコードする
uint32_t nextCodepoint(std::string_view s, size_t& i);

}  // namespace uri
