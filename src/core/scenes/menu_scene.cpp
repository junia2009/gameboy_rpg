// カセット選択メニュー (DS の本体メニューのように、起動後にソフトを選ぶ画面)
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "../art.h"
#include "../console.h"
#include "scenes.h"

namespace uri::scenes {

namespace {

constexpr const char* kWeekdays[] = {"日", "月", "火", "水", "木", "金", "土"};

class MenuScene final : public Scene {
public:
    explicit MenuScene(int selected) : sel_(selected), scroll_(static_cast<float>(selected)) {}

    void enter(Console& c) override {
        items_.clear();
        for (const auto& cart : c.cartridges()) items_.push_back({Item::Cart, cart.get()});
        items_.push_back({Item::Empty, nullptr});
        items_.push_back({Item::Settings, nullptr});
        if (sel_ < 0 || sel_ >= static_cast<int>(items_.size())) sel_ = 0;
        scroll_ = static_cast<float>(sel_);
    }

    void update(Console& c) override {
        ++t_;
        if (msgTimer_ > 0) --msgTimer_;
        auto& in = c.input();
        const int n = static_cast<int>(items_.size());
        if (in.repeat(kRight) && sel_ < n - 1) { ++sel_; c.audio().play(sfx::cursor()); msgTimer_ = 0; }
        if (in.repeat(kLeft) && sel_ > 0) { --sel_; c.audio().play(sfx::cursor()); msgTimer_ = 0; }
        scroll_ += (static_cast<float>(sel_) - scroll_) * 0.3f;
        if (std::fabs(scroll_ - static_cast<float>(sel_)) < 0.02f) scroll_ = static_cast<float>(sel_);

        if (in.pressed(kA) || in.pressed(kStart)) {
            const Item& it = items_[static_cast<size_t>(sel_)];
            switch (it.kind) {
                case Item::Cart:
                    c.audio().play(sfx::confirm());
                    c.goTo(makeLoading(*it.cart, sel_));
                    break;
                case Item::Settings:
                    c.audio().play(sfx::confirm());
                    c.goTo(makeSettings());
                    break;
                case Item::Empty:
                    c.audio().play(sfx::buzz());
                    msgTimer_ = 120;
                    break;
            }
        }
    }

    void draw(Console& c, Screen& s) override {
        drawBackground(s);
        drawTopBar(c, s);

        const char* head = "カセットを えらんでね";
        s.text((kScreenW - Screen::textWidth(head)) / 2, 16, head, 3);

        // カセットを横に並べる。選択中のものが真ん中に来るようにスクロール。
        for (int i = 0; i < static_cast<int>(items_.size()); ++i) {
            const float rel = static_cast<float>(i) - scroll_;
            const int cx = kScreenW / 2 + static_cast<int>(std::lround(rel * 46.f));
            if (cx < -30 || cx > kScreenW + 30) continue;
            drawCard(s, items_[static_cast<size_t>(i)], cx, i == sel_);
        }

        // 左右に続きがあれば ◀ ▶ を点滅
        if ((t_ / 20) % 2 == 0) {
            if (sel_ > 0) art::drawArrow(s, 3, 52, 1, 3);
            if (sel_ < static_cast<int>(items_.size()) - 1) art::drawArrow(s, kScreenW - 7, 52, 0, 3);
        }

        // 下の説明ウィンドウ
        s.window(0, 96, kScreenW, 48);
        const Item& it = items_[static_cast<size_t>(sel_)];
        if (msgTimer_ > 0) {
            s.text(8, 106, "カセットが\nささっていません", 3, 14);
            return;
        }
        switch (it.kind) {
            case Item::Cart:
                s.text(8, 106, it.cart->title(), 3);
                s.text(8, 120, it.cart->description(), 3, 11);
                break;
            case Item::Settings:
                s.text(8, 106, "せってい", 3);
                s.text(8, 120, "がめんの いろや\nサウンドを かえる", 3, 11);
                break;
            case Item::Empty:
                s.text(8, 106, "あきスロット", 3);
                s.text(8, 120, "カセットを さしてね", 3, 11);
                break;
        }
        // ▼ 送りマーク
        if (it.kind != Item::Empty && (t_ / 16) % 2 == 0) art::drawArrow(s, kScreenW - 16, 134, 2, 3);
    }

private:
    struct Item {
        enum Kind { Cart, Settings, Empty } kind;
        Cartridge* cart;
    };

    void drawBackground(Screen& s) const {
        s.clear(0);
        // DS メニューのような方眼。ゆっくり斜めに流れる。
        const int o = (t_ / 6) % 8;
        for (int y = 12 + (o % 8); y < 96; y += 8)
            for (int x = o; x < kScreenW; x += 8) s.pset(x, y, 1);
    }

    void drawTopBar(Console& c, Screen& s) const {
        s.fillRect(0, 0, kScreenW, 11, 3);
        const std::tm tm = c.localTime();
        char date[32];
        std::snprintf(date, sizeof date, "%d/%d(", tm.tm_mon + 1, tm.tm_mday);
        std::string d = date;
        d += kWeekdays[tm.tm_wday % 7];
        d += ")";
        s.text(2, 2, d, 0);
        char clock[8];
        const bool colon = (t_ / 30) % 2 == 0;  // コロンが点滅する時計
        std::snprintf(clock, sizeof clock, "%02d%c%02d", tm.tm_hour, colon ? ':' : ' ', tm.tm_min);
        s.text(kScreenW - 14 - 40, 2, clock, 0);
        art::drawBattery(s, kScreenW - 12, 3, 0, 3);
    }

    void drawCard(Screen& s, const Item& it, int cx, bool selected) const {
        constexpr int W = 34, H = 42;
        const int bob = selected ? static_cast<int>(std::lround(std::sin(t_ * 0.12) * 1.5)) - 2 : 0;
        const int x = cx - W / 2, y = 30 + bob;
        // カードの影と枠
        s.fillRect(x + 2, y + 2, W, H, selected ? 2 : 1);
        s.fillRect(x, y, W, H, 0);
        s.rect(x, y, W, H, selected ? 3 : 2);
        if (selected) s.rect(x + 1, y + 1, W - 2, H - 2, 3);
        const int ix = x + (W - art::kCartW) / 2, iy = y + (H - art::kCartH) / 2;
        switch (it.kind) {
            case Item::Cart: art::drawCartridge(s, ix, iy, &it.cart->label()); break;
            case Item::Empty: art::drawEmptySlot(s, ix, iy); break;
            case Item::Settings: {
                const auto& g = art::gear();
                s.blit(g, x + (W - g.w) / 2, y + (H - g.h) / 2);
                break;
            }
        }
    }

    std::vector<Item> items_;
    int sel_ = 0;
    float scroll_ = 0.f;
    int t_ = 0;
    int msgTimer_ = 0;
};

}  // namespace

std::unique_ptr<Scene> makeMenu(int selected) { return std::make_unique<MenuScene>(selected); }

}  // namespace uri::scenes
