// カセットの読み込み演出: カセットが本体に「カチッ」とささって、読み込みバーが伸びる
#include <algorithm>

#include "../art.h"
#include "../console.h"
#include "../theme.h"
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
        if (t_ == kBarEnd + 40) c.goTo(cart_.boot(), 2);
        if (t_ < kBarEnd && c.input().pressed(kB)) {
            c.audio().play(sfx::cancel());
            c.goToMenu(menuIndex_);
        }
    }

    void draw(Console& c, Screen& s) override {
        const Theme& th = kThemes[static_cast<size_t>(c.settings().theme)];
        s.clear(th.bg);
        // スロットの口
        constexpr int kSlotY = 120;
        const int slotX = (kScreenW - 50) / 2;
        const Color slot = hex(0x384058);

        // カセットが上から降りてきて、スロットにささる
        const int cx = (kScreenW - art::kCartW) / 2;
        const int k = std::min(t_, kInsertEnd);
        const int cy = -art::kCartH + (k * (kSlotY - 16 + art::kCartH)) / kInsertEnd;
        art::drawCartridge(s, cx, cy, &cart_.label());
        s.fillRect(slotX, kSlotY, 50, 6, slot);  // スロットの前面でカセットを隠す
        s.hline(slotX, kSlotY, 50, mix(slot, kWhite, 6));
        s.blendRect(slotX - 6, kSlotY + 6, 62, 3, 0, 3);

        const auto title = cart_.title();
        s.text((kScreenW - Screen::textWidth(title)) / 2, 144, title, kInk, kInkShadow);

        if (t_ >= kInsertEnd) {
            const bool done = t_ >= kBarEnd;
            const char* msg = done ? "じゅんび OK！" : "よみこみちゅう";
            int x = s.text((kScreenW - Screen::textWidth("よみこみちゅう...")) / 2, 172, msg, kInk, kInkShadow);
            if (!done)
                for (int i = 0; i < (t_ / 10) % 4; ++i) x = s.text(x, 172, ".", kInk, kInkShadow);
            // プログレスバー
            const int bw = 140, bx = (kScreenW - bw) / 2, by = 192;
            s.roundRect(bx, by, bw, 10, kWhite, th.main);
            const int fill = std::clamp((t_ - kInsertEnd) * (bw - 4) / (kBarEnd - kInsertEnd), 0, bw - 4);
            s.gradientV(bx + 2, by + 2, fill, 6, mix(th.main, kWhite, 6), th.main);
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
