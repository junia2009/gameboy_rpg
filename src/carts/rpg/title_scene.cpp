// タイトル画面: やおよろず
#include <cmath>
#include <string>
#include <vector>

#include "../../core/console.h"
#include "music.h"
#include "scenes.h"
#include "ui.h"

namespace uri::rpg {

namespace {

// ふちどり文字
void outlinedText(Screen& s, int x, int y, std::string_view str, Color fg, Color outline, int scale) {
    for (int dy = -1; dy <= 1; ++dy)
        for (int dx = -1; dx <= 1; ++dx)
            if (dx || dy) s.bigText(x + dx * scale, y + dy * scale, str, outline, kClear, scale);
    s.bigText(x, y, str, fg, kClear, scale);
}

class TitleScene final : public Scene {
public:
    void enter(Console& c) override {
        GameState g;
        canContinue_ = loadGame(c, g);
        if (canContinue_) applyOptions(c, g.opt);
        // オートレポートの ほうが さきに すすんでいたら えらべる
        GameState a;
        canAuto_ = loadGame(c, a, kAutoKey) && (!canContinue_ || a.playFrames > g.playFrames);
        if (canAuto_) applyOptions(c, a.opt);
        items_ = {"はじめから"};
        if (canContinue_) items_.push_back("つづきから");
        if (canAuto_) items_.push_back("オートの つづき");
        c.audio().playMusic(&music::title());
    }

    void update(Console& c) override {
        ++t_;
        Input& in = c.input();
        if (!menu_) {
            if (in.pressed(kStart) || in.pressed(kA)) {
                c.audio().play(uri::sfx::confirm());
                menu_ = true;
                sel_ = items_.size() > 1 ? 1 : 0;
            } else if (in.pressed(kB) || in.pressed(kSelect)) {
                c.audio().play(uri::sfx::cancel());
                c.goToMenu(0);
            }
            return;
        }
        const int count = static_cast<int>(items_.size());
        if (in.repeat(kUp) || in.repeat(kDown)) {
            if (count > 1) {
                sel_ = (sel_ + (in.repeat(kUp) ? count - 1 : 1)) % count;
                c.audio().play(uri::sfx::cursor());
            }
        }
        if (in.pressed(kB)) {
            c.audio().play(uri::sfx::cancel());
            menu_ = false;
            return;
        }
        if (in.pressed(kA) || in.pressed(kStart)) {
            c.audio().play(uri::sfx::confirm());
            if (sel_ >= 1) {
                GameState g;
                if (loadGame(c, g, canAuto_ && sel_ == static_cast<int>(items_.size()) - 1 ? kAutoKey : kSaveKey)) {
                    c.goTo(makeField(g, true), 2);
                    return;
                }
            }
            c.goTo(makeIntro(), 2);
        }
    }

    void draw(Console& c, Screen& s) override {
        // ゆうやけの そら
        s.gradientV(0, 0, kScreenW, 170, hex(0x3A4C98), hex(0xF8B070));
        // ほし
        for (int i = 0; i < 14; ++i) {
            const int x = (i * 53 + 17) % kScreenW;
            const int y = (i * 29 + 7) % 70;
            if (((t_ / 20) + i) % 5) s.pset(x, y, hex(0xF8F0D0));
        }
        // とおくの やま
        for (int x = 0; x < kScreenW; ++x) {
            const int far = 128 - static_cast<int>(16 * std::sin(x * 0.03 + 1) + 7 * std::sin(x * 0.09));
            s.vline(x, far, 200 - far, hex(0x6A5C98));
            const int nearH = 150 - static_cast<int>(10 * std::sin(x * 0.045 + 3) + 5 * std::sin(x * 0.15));
            s.vline(x, nearH, 200 - nearH, hex(0x3C4A70));
        }
        // たんぼ (ゆうひが うつる)
        s.fillRect(0, 168, kScreenW, kScreenH - 168, hex(0x2E5048));
        for (int y = 172; y < kScreenH; y += 7)
            for (int x = ((y / 7) % 2) * 5; x < kScreenW; x += 10) s.hline(x, y, 4, hex(0x447060));
        for (int i = 0; i < 6; ++i) {
            const int w = 40 - i * 6;
            s.hline(kScreenW / 2 - w / 2 + static_cast<int>(2 * std::sin(t_ * 0.05 + i)), 176 + i * 5, w,
                    hex(0xE8A070));
        }
        // とりい の シルエット
        drawTorii(s, kScreenW / 2 - 24, 122);

        // ちびがみ が ふわふわ
        for (int i = 0; i < 3; ++i) {
            const float ph = t_ * 0.04f + i * 2.1f;
            const int x = 40 + i * 70 + static_cast<int>(10 * std::sin(ph * 0.7f));
            const int y = 150 + (i % 2) * 22 + static_cast<int>(6 * std::sin(ph));
            s.blendRect(x + 2, y + 2, 12, 12, hex(0xFFF0C0), 4);
            s.blit(chibigamiSprite((t_ / 24 + i) & 1), x, y);
        }

        // ロゴ
        const char* title = "やおよろず";
        const int scale = 4;
        const int tw = Screen::textWidth(title) * scale;
        outlinedText(s, (kScreenW - tw) / 2 + 2, 40 + 2, title, hex(0x2A2040), hex(0x2A2040), scale);
        outlinedText(s, (kScreenW - tw) / 2, 40, title, hex(0xFFF4D8), hex(0xC03828), scale);
        const char* sub = "ちびがみと さとやまの ものがたり";
        s.text((kScreenW - Screen::textWidth(sub)) / 2, 86, sub, hex(0xFFF4D8), hex(0x2A2040));

        if (!menu_) {
            if ((t_ / 30) % 2 == 0) {
                const char* hint = "START を おしてね";
                s.text((kScreenW - Screen::textWidth(hint)) / 2, 222, hint, kWhite, hex(0x1A2A28));
            }
        } else {
            const int count = static_cast<int>(items_.size());
            const int w = 132, h = count * 20 + 14;
            const int x = (kScreenW - w) / 2, y = count > 2 ? 194 : 206;
            ui::window(s, x, y, w, h);
            for (int i = 0; i < count; ++i) s.text(x + 26, y + 11 + i * 20, items_[static_cast<size_t>(i)], ui::kText, ui::kTextShadow);
            ui::cursor(s, x + 12, y + 11 + sel_ * 20, static_cast<uint32_t>(t_));
        }
        s.text(6, kScreenH - 12, "B:メニュー", hex(0x88A098), kClear);
        const char* copy = "(C)2026 URIBOY";
        s.text(kScreenW - Screen::textWidth(copy) - 6, kScreenH - 12, copy, hex(0x88A098), kClear);
        (void)c;
    }

private:
    int t_ = 0;
    bool menu_ = false;
    bool canContinue_ = false, canAuto_ = false;
    std::vector<std::string> items_ = {"はじめから"};
    int sel_ = 0;
};

}  // namespace

std::unique_ptr<Scene> makeTitle() { return std::make_unique<TitleScene>(); }

}  // namespace uri::rpg
