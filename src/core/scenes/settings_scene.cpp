// せってい: 液晶の色とサウンドの切り替え
#include "../art.h"
#include "../console.h"
#include "../palette.h"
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
        if (dx != 0 && row_ == 0) {
            const int n = static_cast<int>(kPalettes.size());
            st.palette = (st.palette + dx + n) % n;
            c.audio().play(sfx::cursor());
        }
        if ((dx != 0 || in.pressed(kA)) && row_ == 1) {
            st.sound = !st.sound;
            c.audio().setEnabled(st.sound);
            c.audio().play(sfx::cursor());
        }
        if ((in.pressed(kA) && row_ == 2) || in.pressed(kB)) {
            c.saveSettings();
            c.audio().play(sfx::cancel());
            c.goToMenu(settingsMenuIndex(c));
        }
    }

    void draw(Console& c, Screen& s) override {
        const auto& st = c.settings();
        s.clear(0);
        s.fillRect(0, 0, kScreenW, 11, 3);
        s.text(4, 2, "せってい", 0);
        s.blit(art::gear(), kScreenW - 18, 14);

        s.window(4, 16, kScreenW - 26, 104);
        // 1行目: がめんの いろ
        s.text(20, 26, "がめんの いろ", 3);
        const auto& pal = kPalettes[static_cast<size_t>(st.palette)];
        art::drawArrow(s, 22, 39, 1, 3);
        s.text(32, 39, pal.name, 3);
        art::drawArrow(s, 32 + 8 * 6 + 4, 39, 0, 3);
        // 4階調の見本 (いまの色で表示されるので、そのままプレビューになる)
        for (int i = 0; i < 4; ++i) {
            s.fillRect(22 + i * 14, 51, 12, 8, static_cast<Shade>(i));
            s.rect(22 + i * 14, 51, 12, 8, 3);
        }
        // 2行目: サウンド
        s.text(20, 70, "サウンド", 3);
        s.text(92, 70, st.sound ? "ON" : "OFF", 3);
        // 3行目: もどる
        s.text(20, 96, "もどる", 3);

        // カーソル
        static constexpr int kRowY[kRows] = {26, 70, 96};
        if ((t_ / 16) % 4 != 3) art::drawArrow(s, 10, kRowY[row_], 0, 3);

        s.window(0, 124, kScreenW, 20);
        s.text(8, 130, "←→:かえる  B:もどる", 3);
    }

private:
    static constexpr int kRows = 3;
    int row_ = 0;
    int t_ = 0;
};

}  // namespace

std::unique_ptr<Scene> makeSettings() { return std::make_unique<SettingsScene>(); }

}  // namespace uri::scenes
