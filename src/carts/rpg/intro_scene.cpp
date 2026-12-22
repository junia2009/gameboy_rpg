// はじめから: おばばの おはなし → なまえを きめる → ぼうけんへ
#include <cmath>
#include <string>
#include <vector>

#include "../../core/console.h"
#include "music.h"
#include "name_entry.h"
#include "scenes.h"
#include "ui.h"
#include "world.h"

namespace uri::rpg {

namespace {

// ---------------------------------------------------------------- オープニング
class IntroScene final : public Scene {
public:
    void enter(Console& c) override {
        c.audio().playMusic(&music::shrine());
        msg_.open(
            {
                "おや、よく きたねえ。",
                "ここは やおよろずの さと。\nやまにも かわにも たんぼにも…",
                "ちいさな かみさま\n『ちびがみ』が すんでいるのさ。",
                "ひとと ちびがみは むかしから\nなかよく くらしてきた。",
                "さて、おまえさんの なまえを\nおしえておくれ。",
            },
            "");
        phase_ = 0;
    }

    void update(Console& c) override {
        ++t_;
        switch (phase_) {
            case 0:
                msg_.update(c);
                if (msg_.justClosed()) {
                    phase_ = 1;
                    name_.reset();
                }
                break;
            case 1:
                name_.update(c);
                if (name_.done()) {
                    g_.name = name_.name();
                    msg_.open({"{N}… いい なまえだねえ。", "さあ、{N}の ものがたりが\nはじまるよ！"}, g_.name, false);
                    phase_ = 2;
                }
                break;
            case 2:
                msg_.update(c);
                if (msg_.justClosed()) {
                    phase_ = 3;
                    g_.map = kStartMap;
                    g_.x = kStartX;
                    g_.y = kStartY;
                    g_.dir = Dir::Down;
                    c.goTo(makeField(g_, true), 3);
                }
                break;
            default: break;
        }
    }

    void draw(Console&, Screen& s) override {
        if (phase_ == 1) {
            name_.draw(s, static_cast<uint32_t>(t_));
            return;
        }
        // くらい へやに スポットライト
        s.clear(hex(0x181828));
        for (int y = 0; y < 200; ++y)
            for (int x = 0; x < kScreenW; ++x) {
                const int dx = x - kScreenW / 2, dy = (y - 100) * 3 / 2;
                const int d2 = dx * dx + dy * dy;
                if (d2 < 90 * 90) s.pset(x, y, mix(hex(0x404870), hex(0x181828), d2 * 16 / (90 * 90)));
            }
        drawPortrait(s, Look::Obaba, kScreenW / 2 - 32, 60, 4);
        // ちびがみが おばばの まわりを とぶ (ちびがみの話の ページから)
        const bool showSpirit = phase_ >= 2 || (msg_.active() && msg_.page() >= 2);
        if (showSpirit) {
            const float ph = t_ * 0.05f;
            const int x = kScreenW / 2 + static_cast<int>(60 * std::cos(ph)) - 8;
            const int y = 110 + static_cast<int>(20 * std::sin(ph * 2)) - 8;
            s.blit(chibigamiSprite((t_ / 20) & 1), x, y, {.scale = 2});
        }
        msg_.draw(s, static_cast<uint32_t>(t_));
    }

private:
    MessageBox msg_;
    NameEntry name_;
    GameState g_;
    int phase_ = 0;
    int t_ = 0;
};

}  // namespace

std::unique_ptr<Scene> makeIntro() { return std::make_unique<IntroScene>(); }

}  // namespace uri::rpg
