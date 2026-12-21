// せってい: テーマカラー・サウンド・ライトの切り替え
#include "../art.h"
#include "../console.h"
#include "../theme.h"
#include "scenes.h"

namespace uri::scenes {

namespace {

// メニューで せってい が並ぶ位置 (カセットの数 + あきスロット の次)
int settingsMenuIndex(Console& c) { return static_cast<int>(c.cartridges().size()) + 1; }

class SettingsScene final : public Scene {
public:
    void update(Console& c) override {
        ++t_;
        auto& in = c.input();
        auto& st = c.settings();
        if (in.repeat(kDown)) { row_ = (row_ + 1) % kRows; c.audio().play(sfx::cursor()); }
        if (in.repeat(kUp)) { row_ = (row_ + kRows - 1) % kRows; c.audio().play(sfx::cursor()); }

        const int dx = in.repeat(kRight) ? 1 : in.repeat(kLeft) ? -1 : 0;
        const bool toggle = dx != 0 || in.pressed(kA);
        if (dx != 0 && row_ == 0) {
            const int n = static_cast<int>(kThemes.size());
            st.theme = (st.theme + dx + n) % n;
            c.audio().play(sfx::cursor());
        }
        if (toggle && row_ == 1) {
            st.sound = !st.sound;
            c.audio().setEnabled(st.sound);
            c.audio().play(sfx::cursor());
        }
        if (toggle && row_ == 2) {
            st.light = !st.light;
            c.audio().play(sfx::cursor());
        }
        if ((in.pressed(kA) && row_ == 3) || in.pressed(kB)) {
            c.saveSettings();
            c.audio().play(sfx::cancel());
            c.goToMenu(settingsMenuIndex(c));
        }
    }

    void draw(Console& c, Screen& s) override {
        const auto& st = c.settings();
        const Theme& th = kThemes[static_cast<size_t>(st.theme)];
        s.clear(th.bg);
        s.gradientV(0, 0, kScreenW, 14, mix(th.main, kWhite, 4), mix(th.main, 0, 3));
        s.text(6, 3, "せってい", kWhite, mix(th.main, 0, 8));
        s.blit(art::gear(), kScreenW - 20, 18);

        s.window(4, 22, kScreenW - 30, kScreenH - 22 - 36, th.main);
        constexpr int kLabelX = 26, kValueX = 120;
        static constexpr int kRowY[kRows] = {42, 90, 124, 176};

        // テーマカラー: 見本の色つき
        s.text(kLabelX, kRowY[0], "テーマカラー", kInk, kInkShadow);
        art::drawArrow(s, kValueX - 8, kRowY[0], 1, th.main);
        s.text(kValueX, kRowY[0], th.name, kInk, kInkShadow);
        art::drawArrow(s, kValueX + 8 * 6 + 2, kRowY[0], 0, th.main);
        for (int i = 0; i < static_cast<int>(kThemes.size()); ++i) {
            const int x = kLabelX + i * 18, y = kRowY[0] + 16;
            s.fillRect(x, y, 14, 10, kThemes[static_cast<size_t>(i)].main);
            if (i == st.theme) s.rect(x - 2, y - 2, 18, 14, kInk);
        }

        s.text(kLabelX, kRowY[1], "サウンド", kInk, kInkShadow);
        s.text(kValueX, kRowY[1], st.sound ? "ON" : "OFF", kInk, kInkShadow);
        s.text(kLabelX, kRowY[2], "ライト", kInk, kInkShadow);
        s.text(kValueX, kRowY[2], st.light ? "ON" : "OFF", kInk, kInkShadow);
        s.text(kLabelX, kRowY[3], "もどる", kInk, kInkShadow);

        // カーソル
        if ((t_ / 16) % 4 != 3) art::drawArrow(s, 14, kRowY[row_], 0, hex(0xE05050));

        s.window(2, kScreenH - 30, kScreenW - 4, 28, th.main);
        s.text(12, kScreenH - 20, "←→:かえる  A:けってい  B:もどる", kInk, kInkShadow);
    }

private:
    static constexpr int kRows = 4;
    int row_ = 0;
    int t_ = 0;
};

}  // namespace

std::unique_ptr<Scene> makeSettings() { return std::make_unique<SettingsScene>(); }

}  // namespace uri::scenes
