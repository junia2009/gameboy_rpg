// カセットの読み込み演出: カセットが本体に「カチッ」とささって、読み込みバーが伸びる
#include <algorithm>

#include "../art.h"
#include "../console.h"
#include "scenes.h"

namespace uri::scenes {

namespace {

class LoadingScene final : public Scene {
public:
    LoadingScene(Cartridge& cart, int menuIndex) : cart_(cart), menuIndex_(menuIndex) {}

    void update(Console& c) override {
        ++t_;
        if (t_ == kInsertEnd) c.audio().play(sfx::step());
        if (t_ == kBarEnd) c.audio().play(sfx::loadDone());
        if (t_ == kBarEnd + 40) c.goTo(cart_.boot(), 6);
        if (t_ < kBarEnd && c.input().pressed(kB)) {
            c.audio().play(sfx::cancel());
            c.goToMenu(menuIndex_);
        }
    }

    void draw(Console&, Screen& s) override {
        s.clear(0);
        // スロットの口
        const int slotX = (kScreenW - 40) / 2;
        s.fillRect(slotX, 60, 40, 4, 3);
        s.hline(slotX + 2, 64, 36, 2);

        // カセットが上から降りてきて、スロットに半分ささる
        const int cx = (kScreenW - art::kCartW) / 2;
        const int k = std::min(t_, kInsertEnd);
        const int cy = -art::kCartH + (k * (34 + art::kCartH)) / kInsertEnd;
        art::drawCartridge(s, cx, cy, &cart_.label());
        s.fillRect(slotX, 60, 40, 4, 3);  // スロットの前面でカセットを隠す
        s.fillRect(slotX - 6, 64, 52, 2, 1);

        const auto title = cart_.title();
        s.text((kScreenW - Screen::textWidth(title)) / 2, 76, title, 3);

        if (t_ >= kInsertEnd) {
            const bool done = t_ >= kBarEnd;
            const char* msg = done ? "じゅんび OK！" : "よみこみちゅう";
            int x = s.text((kScreenW - Screen::textWidth("よみこみちゅう...")) / 2, 96, msg, 3);
            if (!done)
                for (int i = 0; i < (t_ / 10) % 4; ++i) x = s.text(x, 96, ".", 3);
            // プログレスバー
            const int bx = 30, by = 112, bw = 100;
            s.rect(bx, by, bw, 8, 3);
            const int fill = std::clamp((t_ - kInsertEnd) * (bw - 4) / (kBarEnd - kInsertEnd), 0, bw - 4);
            s.fillRect(bx + 2, by + 2, fill, 4, 2);
        }
    }

private:
    static constexpr int kInsertEnd = 24;
    static constexpr int kBarEnd = 110;
    Cartridge& cart_;
    int menuIndex_;
    int t_ = 0;
};

}  // namespace

std::unique_ptr<Scene> makeLoading(Cartridge& cart, int menuIndex) {
    return std::make_unique<LoadingScene>(cart, menuIndex);
}

}  // namespace uri::scenes
