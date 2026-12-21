#include "rpg_cart.h"

#include "../../core/art.h"
#include "../../core/console.h"

namespace uri::rpg {

namespace {

const Sprite& labelArt() {
    // ラベル絵: 山と太陽と草原
    static const Sprite s = Sprite::fromArt({
        "............11....",
        "...........1111...",
        "............11....",
        "......3...........",
        ".....323..........",
        "....32223....3....",
        "...3222223..323...",
        "..322222223322223.",
        ".32222222222222223",
        "111111111111111111",
        "121212121212121212",
        "111111111111111111",
    });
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
        s.clear(0);
        // ラベル絵を 4 倍にして背景に
        const auto& art = labelArt();
        s.blit(art, (kScreenW - art.w * 4) / 2 - 4, 8, {.scale = 4});
        s.fillRect(0, 8 + 9 * 4, kScreenW, 12, 1);
        s.blit(uri::art::uribo((t_ / 6) & 1), uriboX_, 8 + 9 * 4 - 8);

        s.window(8, 66, kScreenW - 16, 46);
        const char* title = "あたらしい ぼうけん";
        s.text((kScreenW - Screen::textWidth(title)) / 2, 74, title, 3);
        s.text(20, 90, "このカセットは\nいま つくっているよ！", 3, 11);

        if ((t_ / 30) % 2 == 0) {
            const char* hint = "B:メニューへ もどる";
            s.text((kScreenW - Screen::textWidth(hint)) / 2, 124, hint, 3);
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
