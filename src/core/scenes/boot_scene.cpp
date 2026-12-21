// 起動画面: 「うりぼーい」ロゴが上からスーッと降りてきて「ピコーン」。
// そのあとウリボーが画面を駆け抜けて、カセット選択メニューへ。
#include <algorithm>
#include <vector>

#include "../art.h"
#include "../console.h"
#include "../theme.h"
#include "scenes.h"

namespace uri::scenes {

namespace {

class BootScene final : public Scene {
public:
    void update(Console& c) override {
        ++t_;
        const auto& logo = art::logo();

        // ロゴのスクロール (1 フレーム 1 ドット)
        if (t_ >= kScrollStart && !landed_) {
            logoY_ = std::min(kLogoTargetY, -logo.h * kLogoScale + (t_ - kScrollStart) * 2);  // 1 フレーム 2 ドット
            if (logoY_ == kLogoTargetY) {
                landed_ = true;
                landedAt_ = t_;
                c.audio().play(sfx::bootChime());
            }
        }

        // ウリボーが走る
        if (landed_ && t_ - landedAt_ >= kUriboDelay && uriboX_ < kScreenW + 4) {
            uriboX_ += 2;
            if ((uriboX_ & 15) == 0) c.audio().play(sfx::step());
            if (uriboX_ >= 80 && !cried_) {
                cried_ = true;
                c.audio().play(sfx::uriboCry());
            }
            if ((t_ & 3) == 0) puffs_.push_back({uriboX_ + 2, kUriboY + 20, 0});
        }
        for (auto& p : puffs_) ++p.age;
        puffs_.erase(std::remove_if(puffs_.begin(), puffs_.end(), [](const Puff& p) { return p.age > 14; }),
                     puffs_.end());

        if (uriboX_ >= kScreenW + 4 && subtitleAt_ < 0) subtitleAt_ = t_;

        // ロゴが止まったあとは START / A で飛ばせる
        const bool skip = landed_ && (c.input().pressed(kStart) || c.input().pressed(kA));
        if (!leaving_ && (skip || (subtitleAt_ >= 0 && t_ - subtitleAt_ >= kHoldAfterSubtitle))) {
            leaving_ = true;
            c.goToMenu(0);
        }
    }

    void draw(Console&, Screen& s) override {
        s.clear(kWhite);
        const auto& logo = art::logo();
        const int lx = (kScreenW - logo.w * kLogoScale) / 2;
        const int lw = logo.w * kLogoScale, lh = logo.h * kLogoScale;
        if (t_ >= kScrollStart) {
            s.blit(logo, lx + 2, logoY_ + 2, {.scale = kLogoScale, .solid = hex(0xC8D4EC)});  // 影
            s.blit(logo, lx, logoY_, {.scale = kLogoScale});
        }

        // 着地の瞬間にロゴの角でキラッ
        if (landed_) {
            const int k = t_ - landedAt_;
            if (k < 18) s.blit(art::sparkle(k / 6), lx + lw - 4, logoY_ - 5);
            if (k >= 8 && k < 26) s.blit(art::sparkle((k - 8) / 6), lx - 4, logoY_ + lh - 3);
        }

        // ウリボーと土けむり
        for (const auto& p : puffs_) s.blit(art::puff(p.age / 7), p.x - p.age / 2, p.y - p.age / 4, {.scale = 2});
        if (landed_ && uriboX_ > -44 && uriboX_ < kScreenW + 4) {
            s.blit(art::uribo((t_ / 4) & 1), uriboX_, kUriboY + (((t_ / 4) & 1) ? 0 : -2), {.scale = 2});
        }

        // 走り抜けたあとに英字ロゴ
        if (subtitleAt_ >= 0) {
            const int k = t_ - subtitleAt_;
            const std::string_view sub = "URIBOY";
            const int sx = (kScreenW - Screen::textWidth(sub)) / 2;
            // 1文字ずつ表示
            const int shown = std::min<int>(static_cast<int>(sub.size()), k / 3 + 1);
            s.text(sx, kLogoTargetY + lh + 8, sub.substr(0, static_cast<size_t>(shown)), hex(0x5A8CD8), kInkShadow);
        }
    }

private:
    struct Puff {
        int x, y, age;
    };
    static constexpr int kScrollStart = 24;
    static constexpr int kLogoScale = 2;
    static constexpr int kLogoTargetY = 96;
    static constexpr int kUriboDelay = 40;
    static constexpr int kUriboY = 172;
    static constexpr int kHoldAfterSubtitle = 75;

    int t_ = 0;
    int logoY_ = -64;
    bool landed_ = false;
    int landedAt_ = 0;
    int uriboX_ = -44;
    bool cried_ = false;
    int subtitleAt_ = -1;
    bool leaving_ = false;
    std::vector<Puff> puffs_;
};

}  // namespace

std::unique_ptr<Scene> makeBoot() { return std::make_unique<BootScene>(); }

}  // namespace uri::scenes
