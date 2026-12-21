#include "rpg_cart.h"

#include <cmath>

#include "../../core/art.h"
#include "../../core/console.h"
#include "../../core/theme.h"

namespace uri::rpg {

namespace {

const Sprite& labelArt() {
    // ラベル絵: 青空と太陽、雪をかぶった山、草原
    static const Sprite s = Sprite::fromArt({
        "00000000000000000001100000",
        "00000000000000000011110000",
        "00000000000000000011110000",
        "00000006000000000001100000",
        "00000066600000000000000000",
        "00000362220000000000000000",
        "00003222222000000020000000",
        "00032222222200000222000000",
        "00322222222220002222200000",
        "03222222222222222222222000",
        "44444444444444444444444444",
        "45454545454545454545454545",
        "44444444444444444444444444",
    }, {hex(0x98D0FF), hex(0xFFD840), hex(0x4C9A5C), hex(0x2E6A40), hex(0x78C850), hex(0x58A838),
        hex(0xFFFFFF)});
    return s;
}

// 仮のタイトル画面。ゲーム本編はここから作っていく。
class TitleScene final : public Scene {
public:
    void update(Console& c) override {
        ++t_;
        uriboX_ += 1;
        if (uriboX_ > kScreenW + 4) uriboX_ = -24;
        if (c.input().pressed(kB) || c.input().pressed(kSelect)) {
            c.audio().play(sfx::cancel());
            c.goToMenu(0);
        }
        if (c.input().pressed(kA) || c.input().pressed(kStart)) c.audio().play(sfx::buzz());
    }

    void draw(Console&, Screen& s) override {
        // 空のグラデーション
        s.gradientV(0, 0, kScreenW, 150, hex(0x5AA8F0), hex(0xC8E8FF));
        // 雲がゆっくり流れる
        for (int i = 0; i < 3; ++i) {
            const int x = ((i * 97 + t_ / 3) % (kScreenW + 40)) - 20;
            const int y = 20 + i * 26;
            s.fillRect(x, y, 22, 5, kWhite);
            s.fillRect(x + 4, y - 3, 12, 3, kWhite);
        }
        // 太陽
        s.fillRect(186, 34, 16, 16, hex(0xFFE060));
        s.fillRect(184, 38, 20, 8, hex(0xFFE060));
        // 遠くの山 / 近くの山
        for (int x = 0; x < kScreenW; ++x) {
            const int far = 116 - static_cast<int>(10 * std::sin(x * 0.035) + 6 * std::sin(x * 0.11));
            s.vline(x, far, 140 - far, hex(0x7AA8C8));
            const int nearH = 126 - static_cast<int>(8 * std::sin(x * 0.05 + 2) + 4 * std::sin(x * 0.17));
            s.vline(x, nearH, 140 - nearH, hex(0x3E8A58));
        }
        // 草原
        s.fillRect(0, 136, kScreenW, kScreenH - 136, hex(0x78C850));
        for (int y = 140; y < kScreenH; y += 6)
            for (int x = (y / 6) % 2 * 6; x < kScreenW; x += 12) s.hline(x, y, 3, hex(0x58A838));
        s.blit(art::uribo((t_ / 6) & 1), uriboX_, 150, {.scale = 2});

        s.window(14, 194, kScreenW - 28, 56, hex(0x5A8CD8));
        const char* title = "あたらしい ぼうけん";
        s.text((kScreenW - Screen::textWidth(title)) / 2, 206, title, hex(0x2850A0), kInkShadow);
        s.text(30, 224, "このカセットは いま つくっているよ！", kInk, kInkShadow);

        if ((t_ / 30) % 2 == 0) {
            const char* hint = "B:メニューへ もどる";
            s.text((kScreenW - Screen::textWidth(hint)) / 2, kScreenH - 22, hint, kWhite, hex(0x306830));
        }
    }

private:
    int t_ = 0;
    int uriboX_ = -24;
};

class RpgCartridge final : public Cartridge {
public:
    std::string_view title() const override { return "あたらしい ぼうけん"; }
    std::string_view description() const override { return "なまえは まだない RPG\nA:きどう"; }
    const Sprite& label() const override { return labelArt(); }
    std::unique_ptr<Scene> boot() override { return std::make_unique<TitleScene>(); }
};

}  // namespace

std::unique_ptr<Cartridge> makeCartridge() { return std::make_unique<RpgCartridge>(); }

}  // namespace uri::rpg
