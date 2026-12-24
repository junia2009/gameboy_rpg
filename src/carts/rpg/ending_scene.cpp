// エンディング: あさひが のぼる → ものがたりの おわり → スタッフロール (ちびがみの ぎょうれつ) → おしまい
//   おわると kClearBit を たてて、ねっこむらの いえで めを さます
#include <algorithm>
#include <cmath>

#include "../../core/console.h"
#include "music.h"
#include "scenes.h"
#include "ui.h"
#include "world.h"

namespace uri::rpg {

namespace {

struct Credit {
    const char* text;
    bool head;  // みだし
};

const Credit kCredits[] = {
    {"やおよろず", true},
    {"", false},
    {"ー ちびがみの くに ー", false},
    {"", false},
    {"", false},
    {"げんさく・せかい", true},
    {"やおよろずの かみさまたち", false},
    {"", false},
    {"ゲームデザイン", true},
    {"うりぼーい せいさくしつ", false},
    {"", false},
    {"ちびがみ デザイン", true},
    {"188しゅるいの ちびがみたち", false},
    {"", false},
    {"マップ", true},
    {"ねっこむら から", false},
    {"たかまがはら まで", false},
    {"", false},
    {"おんがく・こうかおん", true},
    {"うりぼーい おんげん", false},
    {"", false},
    {"プログラム", true},
    {"C++ と WebAssembly", false},
    {"", false},
    {"とくべつ ありがとう", true},
    {"ミナモ", false},
    {"いなほの ミズキ", false},
    {"かじやの ホムラ", false},
    {"たいこうちの ライゾウ", false},
    {"たたらしの カナエ", false},
    {"てんぐの ソラマル", false},
    {"ゆきおんなの シズリ", false},
    {"つきよみの ヨイ", false},
    {"みこの アサヒ", false},
    {"…そして ヤソマガ", false},
    {"", false},
    {"", false},
    {"そして あそんで くれた", true},
    {"あなたへ", true},
    {"", false},
    {"", false},
    {"ありがとう！", true},
};
constexpr int kCreditCount = static_cast<int>(sizeof(kCredits) / sizeof(kCredits[0]));
constexpr int kLineH = 18;

class EndingScene final : public Scene {
public:
    explicit EndingScene(const GameState& g) : g_(g) {}

    void enter(Console& c) override {
        c.audio().playMusic(&music::ending());
        box_.open({"あまてるの ひかりが\nくにじゅうに ひろがって いく…",
                   "ヤソマガは あさひを みつめて\nしずかに なみだを ながした。",
                   "ヤソマガ「…ひかりが あれば かげも ある。\nそれで いいの だな」",
                   "ミナモ「{N}！ みて！\nあさひが のぼるよ！」",
                   "やおよろずの ちびがみたちが\nいっせいに うたいだした。",
                   "こうして {N}の ながい たびは\nおわりを むかえた…"},
                  g_.name);
    }

    void update(Console& c) override {
        ++t_;
        switch (phase_) {
            case 0:
                box_.update(c);
                if (box_.justClosed()) {
                    phase_ = 1;
                    scroll_ = 0;
                }
                break;
            case 1: {
                const bool fast = c.input().held(kA) || c.input().held(kB);
                scroll_ += fast ? 4 : 1;
                if (scroll_ / 2 > kCreditCount * kLineH + kScreenH) phase_ = 2;
                break;
            }
            case 2:
                if (++endT_ == 150) c.audio().stopMusic();
                if (endT_ > 330 && c.input().pressed(kA)) finish(c);
                break;
            default: break;
        }
    }

    void draw(Console&, Screen& s) override {
        // そら: よる → あさ
        const int rise = std::min(static_cast<int>(t_), 600);
        const double k = rise / 600.0;
        auto mix = [&](uint32_t a, uint32_t b) {
            auto ch = [&](int sh) {
                const int x = static_cast<int>((a >> sh) & 0xFF), y = static_cast<int>((b >> sh) & 0xFF);
                return static_cast<uint32_t>(x + (y - x) * k) << sh;
            };
            return hex(ch(16) | ch(8) | ch(0));
        };
        s.gradientV(0, 0, kScreenW, kScreenH, mix(0x101830, 0x78B8F0), mix(0x384878, 0xF8C890));
        // おひさま
        const int sunY = 200 - static_cast<int>(120 * k);
        for (int dy = -34; dy <= 34; ++dy) {
            const int hw = static_cast<int>(std::sqrt(34.0 * 34 - dy * dy));
            const int d = static_cast<int>(std::sqrt(static_cast<double>(dy * dy)));
            s.hline(kScreenW / 2 - hw, sunY + dy, hw * 2, d > 26 ? hex(0xF8E8A0) : (d > 18 ? hex(0xF8C860) : hex(0xF8A040)));
        }
        // やまなみ
        for (int x = 0; x < kScreenW; ++x) {
            const int h = 200 + static_cast<int>(14 * std::sin(x * 0.03) + 8 * std::sin(x * 0.071 + 1));
            s.vline(x, h, kScreenH - h, hex(0x405878));
            const int h2 = 236 + static_cast<int>(10 * std::sin(x * 0.05 + 2));
            s.vline(x, h2, kScreenH - h2, hex(0x305038));
        }
        // ちびがみの ぎょうれつ
        const int n = static_cast<int>(g_.party.size());
        for (int i = 0; i < n; ++i) {
            const int x = static_cast<int>((t_ / 2 + i * 44) % (kScreenW + 64)) - 32;
            const int hop = static_cast<int>(std::abs(std::sin(t_ * 0.12 + i)) * 6);
            drawChibi(s, g_.party[static_cast<size_t>(i)].species, x, 238 - hop, 1, false, kClear, 1 << 20,
                      g_.party[static_cast<size_t>(i)].kira);
        }
        // あまてる
        if (phase_ == 0) drawChibi(s, SpeciesId::Amateru, kScreenW / 2 - 32, sunY - 40, 2);

        if (phase_ == 0) box_.draw(s, t_);
        if (phase_ >= 1) {
            const int base = kScreenH - scroll_ / 2;
            for (int i = 0; i < kCreditCount; ++i) {
                const int y = base + i * kLineH;
                if (y < -kLineH || y > kScreenH) continue;
                const Credit& cr = kCredits[i];
                const int w = Screen::textWidth(cr.text);
                s.text((kScreenW - w) / 2, y, cr.text, cr.head ? hex(0xFFF0A0) : kWhite, hex(0x202838));
            }
        }
        if (phase_ == 2) {
            // …と おもったら、おひさまが かけていく
            const int dusk = std::clamp((endT_ - 150) / 8, 0, 11);
            if (dusk > 0) {
                s.blendRect(0, 0, kScreenW, kScreenH, hex(0x1C1040), dusk);
                const int off = std::max(0, 90 - (endT_ - 150) * 2 / 3);
                for (int dy = -32; dy <= 32; ++dy) {
                    const int hw = static_cast<int>(std::sqrt(32.0 * 32 - dy * dy));
                    s.hline(kScreenW / 2 - hw + off, sunY + dy - off / 2, hw * 2, hex(0x140A2C));
                }
            }
            s.bigText(kScreenW / 2 - Screen::textWidth("おしまい"), 130, "おしまい", kWhite, hex(0x202838), 2);
            if (endT_ > 220) {
                const char* v = "ひかりの まき";
                const int n = std::min(7, (endT_ - 220) / 9 + 1);
                s.bigText(kScreenW / 2 - Screen::textWidth(v), 160, firstCodepoints(v, n), hex(0xF8D880), hex(0x202838), 2);
            }
            if (endT_ > 330 && (t_ / 30) % 2) {
                const char* m = "A: めを さます";
                s.text((kScreenW - Screen::textWidth(m)) / 2, 206, m, kWhite, hex(0x202838));
            }
        }
    }

private:
    void finish(Console& c) {
        phase_ = 3;
        const bool again = g_.beat(kClearBit);
        g_.beaten.set(kClearBit);
        const bool back = reviveLegends(g_) > 0;
        g_.healParty();
        g_.map = kStartMap;
        g_.x = kStartX;
        g_.y = kStartY;
        g_.dir = Dir::Down;
        saveGame(c, g_);
        c.goTo(makeField(g_, true, again && back ? FieldEvent::LegendsBack : FieldEvent::None), 3);
    }

    GameState g_;
    MessageBox box_;
    uint32_t t_ = 0;
    int phase_ = 0;
    int scroll_ = 0;
    int endT_ = 0;
};

}  // namespace

std::unique_ptr<Scene> makeEnding(const GameState& g) { return std::make_unique<EndingScene>(g); }

}  // namespace uri::rpg
