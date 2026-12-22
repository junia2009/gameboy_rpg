// カセット選択メニュー (DS の本体メニューのように、起動後にソフトを選ぶ画面)
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "../art.h"
#include "../console.h"
#include "../theme.h"
#include "scenes.h"

namespace uri::scenes {

namespace {

constexpr const char* kWeekdays[] = {"日", "月", "火", "水", "木", "金", "土"};
constexpr int kBarH = 14;
constexpr int kInfoBottom = 132;  // 上: 時計エリア / 下: カセット選択 (DS の2画面のイメージ)
constexpr int kCardW = 46, kCardH = 42, kCardGap = 58, kCardY = 166;
constexpr int kBoxY = 222;

class MenuScene final : public Scene {
public:
    explicit MenuScene(int selected) : sel_(selected), scroll_(static_cast<float>(selected)) {}

    void enter(Console& c) override {
        items_.clear();
        for (const auto& cart : c.cartridges()) items_.push_back({Item::Cart, cart.get()});
        items_.push_back({Item::Guide, nullptr});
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
        auto move = [&](int d) {
            const int next = sel_ + d;
            if (next < 0 || next >= n) return;
            sel_ = next;
            msgTimer_ = 0;
            c.audio().play(sfx::cursor());
        };
        if (in.repeat(kRight) || in.pressed(kR)) move(+1);
        if (in.repeat(kLeft) || in.pressed(kL)) move(-1);
        scroll_ += (static_cast<float>(sel_) - scroll_) * 0.25f;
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
                case Item::Guide:
                    if (c.canOpenGuide()) {
                        c.audio().play(sfx::confirm());
                        c.openGuide();
                    } else {
                        c.audio().play(sfx::buzz());
                        msgTimer_ = 120;
                    }
                    break;
                case Item::Empty:
                    c.audio().play(sfx::buzz());
                    msgTimer_ = 120;
                    break;
            }
        }
    }

    void draw(Console& c, Screen& s) override {
        const Theme& th = kThemes[static_cast<size_t>(c.settings().theme)];
        drawBackground(s, th);
        drawTopBar(c, s, th);

        const char* head = "カセットを えらんでね";
        drawInfo(c, s, th);
        s.text((kScreenW - Screen::textWidth(head)) / 2, kInfoBottom + 12, head, kInk, kInkShadow);

        // カセットを横に並べる。選択中のものが真ん中に来るようにスクロール。
        for (int i = 0; i < static_cast<int>(items_.size()); ++i) {
            const float rel = static_cast<float>(i) - scroll_;
            const int cx = kScreenW / 2 + static_cast<int>(std::lround(rel * kCardGap));
            if (cx < -kCardW || cx > kScreenW + kCardW) continue;
            drawCard(s, th, items_[static_cast<size_t>(i)], cx, i == sel_);
        }

        // 左右に続きがあれば ◀ ▶ を点滅 (L/R でも動かせる)
        if ((t_ / 20) % 2 == 0) {
            if (sel_ > 0) art::drawArrow(s, 6, kCardY + 17, 1, th.main);
            if (sel_ < static_cast<int>(items_.size()) - 1) art::drawArrow(s, kScreenW - 10, kCardY + 17, 0, th.main);
        }

        // 下の説明ウィンドウ
        s.window(2, kBoxY, kScreenW - 4, kScreenH - kBoxY - 2, th.main);
        const int tx = 12, ty = kBoxY + 9;
        const Item& it = items_[static_cast<size_t>(sel_)];
        if (msgTimer_ > 0) {
            s.text(tx, ty, it.kind == Item::Guide ? "この きかいでは ひらけません" : "カセットが ささっていません", kInk, kInkShadow, 16);
            return;
        }
        switch (it.kind) {
            case Item::Cart:
                s.text(tx, ty, it.cart->title(), kInk, kInkShadow);
                s.text(tx, ty + 15, it.cart->description(), kInk, kInkShadow, 13);
                break;
            case Item::Guide:
                s.text(tx, ty, "やおよろず こうりゃくぼん", kInk, kInkShadow);
                s.text(tx, ty + 15, "マップ・ボス・ずかん かんぜんばん", kInk, kInkShadow, 13);
                break;
            case Item::Settings:
                s.text(tx, ty, "せってい", kInk, kInkShadow);
                s.text(tx, ty + 15, "いろや サウンド、ライトを かえる", kInk, kInkShadow, 13);
                break;
            case Item::Empty:
                s.text(tx, ty, "あきスロット", kInk, kInkShadow);
                s.text(tx, ty + 15, "カセットを さしてね", kInk, kInkShadow, 13);
                break;
        }
        // ▼ 送りマーク
        if (it.kind != Item::Empty && (t_ / 16) % 2 == 0) art::drawArrow(s, kScreenW - 20, kScreenH - 14, 2, hex(0xE05050));
    }

private:
    struct Item {
        enum Kind { Cart, Guide, Settings, Empty } kind;
        Cartridge* cart;
    };

    void drawBackground(Screen& s, const Theme& th) const {
        s.clear(th.bg);
        // 上: 空のようなグラデーション
        s.gradientV(0, kBarH, kScreenW, kInfoBottom - kBarH, mix(th.light, kWhite, 6), th.light);
        // 下: DS メニューのような方眼。ゆっくり斜めに流れる。
        const int o = (t_ / 4) % 12;
        for (int y = kInfoBottom + o; y < kBoxY; y += 12) s.hline(0, y, kScreenW, th.light);
        for (int x = o; x < kScreenW; x += 12) s.fillRect(x, kInfoBottom, 1, kBoxY - kInfoBottom, th.light);
        // 上下の仕切り (ヒンジのような帯)
        s.gradientV(0, kInfoBottom - 2, kScreenW, 5, mix(th.main, kWhite, 6), mix(th.main, 0, 4));
    }

    // 上のエリア: 大きな時計と日付、てくてく歩くウリボー
    void drawInfo(Console& c, Screen& s, const Theme& th) const {
        const std::tm tm = c.localTime();
        char clock[8];
        const bool colon = (t_ / 30) % 2 == 0;
        std::snprintf(clock, sizeof clock, "%02d%c%02d", tm.tm_hour, colon ? ':' : ' ', tm.tm_min);
        constexpr int kScale = 4;
        const int cw = Screen::textWidth(clock) * kScale;
        s.bigText((kScreenW - cw) / 2, 30, clock, th.main, mix(th.light, th.main, 6), kScale);

        char date[48];
        std::snprintf(date, sizeof date, "%d年%d月%d日(", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday);
        std::string d = date;
        d += kWeekdays[tm.tm_wday % 7];
        d += ")";
        s.text((kScreenW - Screen::textWidth(d)) / 2, 72, d, kInk, kInkShadow);

        // 地面とウリボー (左右に行ったり来たり)
        const int groundY = kInfoBottom - 12;
        s.hline(0, groundY + 1, kScreenW, mix(th.main, kWhite, 8));
        const int span = kScreenW + 40;
        const int p = (t_ / 2) % (span * 2);
        const bool right = p < span;
        const int ux = right ? p - 20 : span * 2 - p - 20;
        s.blit(art::uribo((t_ / 6) & 1), ux, groundY - 12 + ((t_ / 6) & 1), {.flipX = !right});
    }

    void drawTopBar(Console& c, Screen& s, const Theme& th) const {
        s.gradientV(0, 0, kScreenW, kBarH, mix(th.main, kWhite, 4), mix(th.main, 0, 3));
        const std::tm tm = c.localTime();
        char date[32];
        std::snprintf(date, sizeof date, "%d/%d(", tm.tm_mon + 1, tm.tm_mday);
        std::string d = date;
        d += kWeekdays[tm.tm_wday % 7];
        d += ")";
        const Color shadow = mix(th.main, 0, 8);
        s.text(4, 3, d, kWhite, shadow);
        s.text(kScreenW / 2 - 40, 3, "うりぼーい", kWhite, shadow);
        char clock[8];
        const bool colon = (t_ / 30) % 2 == 0;  // コロンが点滅する時計
        std::snprintf(clock, sizeof clock, "%02d%c%02d", tm.tm_hour, colon ? ':' : ' ', tm.tm_min);
        s.text(kScreenW - 16 - 40, 3, clock, kWhite, shadow);
        art::drawBattery(s, kScreenW - 13, 4, kWhite, hex(0x80F080));
    }

    void drawCard(Screen& s, const Theme& th, const Item& it, int cx, bool selected) const {
        const int bob = selected ? static_cast<int>(std::lround(std::sin(t_ * 0.12) * 1.5)) - 3 : 0;
        const int x = cx - kCardW / 2, y = kCardY + bob;
        s.blendRect(x + 3, y + 3, kCardW, kCardH, 0, selected ? 5 : 3);  // 影
        s.roundRect(x, y, kCardW, kCardH, kWhite, selected ? th.main : mix(th.main, kWhite, 9));
        if (selected) {
            s.roundRect(x + 1, y + 1, kCardW - 2, kCardH - 2, kWhite, th.main);
            // 選択カーソルが光る
            const int glow = static_cast<int>((std::sin(t_ * 0.1) + 1.0) * 3.0);
            s.rect(x - 1, y + 2, kCardW + 2, kCardH - 4, mix(th.main, kWhite, 8 + glow));
        }
        const int ix = x + (kCardW - art::kCartW) / 2, iy = y + (kCardH - art::kCartH) / 2;
        switch (it.kind) {
            case Item::Cart: art::drawCartridge(s, ix, iy, &it.cart->label()); break;
            case Item::Empty: art::drawEmptySlot(s, ix, iy); break;
            case Item::Guide: {
                const auto& b = art::book();
                BlitOpts o;
                o.scale = 2;
                s.blit(b, x + (kCardW - b.w * 2) / 2, y + (kCardH - b.h * 2) / 2, o);
                break;
            }
            case Item::Settings: {
                const auto& g = art::gear();
                s.blit(g, x + (kCardW - g.w) / 2, y + (kCardH - g.h) / 2);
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
