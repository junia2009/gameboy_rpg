// かげの まきの おしまい: ねっこむらの あさ → みやこの あさ → うたの よる → スタッフロール
//   おわると kDawnBit を たてて、いしの もんの まえに もどる
#include <algorithm>
#include <cmath>

#include "../../core/console.h"
#include "bond.h"
#include "music.h"
#include "scenes.h"
#include "shade.h"
#include "ui.h"
#include "world.h"

namespace uri::rpg {

namespace {

struct Page {
    int place;  // 0 もんの まえの あさ、1 みやこ、2 うたの よる
    const char* text;
};
const Page kPages[] = {
    {0, "もんの むこうは…\nねっこむらの あさ だった。"},
    {0, "ユラ「…おにいちゃん？」"},
    {0, "ヤソマガ「ユラ…！ ユラ…！\nよく… よく かえって きた…！」"},
    {0, "ユラ「おにいちゃん、しらがに\nなっちゃったね。 ふふっ。」"},
    {0, "ヤソマガは はじめて\nこえを あげて わらった。"},
    {0, "あしもとには ながい かげが\n4つ、なかよく ならんで いた。"},
    {1, "そのころ オリュンの みやこにも\nあたらしい あさが きた。"},
    {1, "ゼノス「みな、かげを たいせつに。\nひかりが そこに ある しるしだ。」"},
    {1, "まちの ひとは じぶんの かげと\nてを つないで おどりだした。"},
    {2, "そして よる。\nむらでは おまつりが ひらかれた。"},
    {2, "ユラが うたうと ちびがみたちも\nこえを あわせて うたった。"},
    {2, "ひかりの うらに かげは あり\nかげの さきに ひかりは ある。"},
    {2, "とおい くにの おひさまも\nきっと おなじ うたを きいている。"},
};
constexpr int kPageCount = static_cast<int>(std::size(kPages));

struct Line { const char* text; bool head; };
const Line kRoll[] = {
    {"やおよろず", true}, {"ー かげの まき ー", false}, {"", false}, {"", false},
    {"だい1まく", true}, {"たそがれの しんでん", false}, {"もんばん ケルベ", false}, {"", false},
    {"だい2まく", true}, {"オリュンの みやこ", false}, {"せいどうの きょじん タロ", false}, {"もう ひとりの じぶん", false}, {"", false},
    {"だい3まく", true}, {"あけがたの とう", false}, {"おう ゼノス", false}, {"くろい おひさま", false}, {"", false},
    {"ちからを かして くれた", true}, {"かみおろしの ちびがみたち", false}, {"", false},
    {"うた", true}, {"ユラ", false}, {"", false},
    {"ふりかえらなかった", true}, {"ヤソマガ", false}, {"", false}, {"", false},
    {"そして さいごまで", true}, {"てを はなさなかった", true}, {"あなたへ", true}, {"", false}, {"ありがとう！", true},
};
constexpr int kRollCount = static_cast<int>(std::size(kRoll)), kLineH = 18;

class DawnScene final : public Scene {
public:
    explicit DawnScene(const GameState& g) : g_(g) {}

    void enter(Console& c) override {
        applyOptions(c, g_.opt);
        c.audio().playMusic(&music::yuraSong());
        box_.open(texts(), g_.name);
    }

    static std::vector<std::string> texts() {
        std::vector<std::string> v;
        for (const auto& p : kPages) v.push_back(p.text);
        return v;
    }

    void update(Console& c) override {
        ++t_;
        if (phase_ == 0) {
            box_.update(c);
            const int to = kPages[std::min<size_t>(box_.page(), kPageCount - 1)].place;
            if (to != place_) { place_ = to; fade_ = 24; }
            if (box_.justClosed()) phase_ = 1;
        } else if (phase_ == 1) {
            scroll_ += c.input().held(kA) || c.input().held(kB) ? 4 : 1;
            if (scroll_ / 2 > kRollCount * kLineH + kScreenH) phase_ = 2;
        } else if (phase_ == 2) {
            if (++endT_ > 150 && c.input().pressed(kA)) finish(c);
        }
        if (fade_ > 0) --fade_;
        if (phase_ >= 1) ++dim_;
    }

    void draw(Console&, Screen& s) override {
        const int t = static_cast<int>(t_);
        if (place_ == 0) village(s, t);
        else if (place_ == 1) city(s, t);
        else night(s, t);
        if (fade_ > 0) s.blendRect(0, 0, kScreenW, kScreenH, kWhite, std::min(16, fade_));
        if (phase_ == 0) box_.draw(s, t_);
        if (phase_ >= 1) s.blendRect(0, 0, kScreenW, kScreenH, hex(0x181030), std::min(10, dim_ / 4));
        if (phase_ == 1)
            for (int i = 0; i < kRollCount; ++i) {
                const int y = kScreenH - scroll_ / 2 + i * kLineH;
                if (y > -kLineH && y < kScreenH)
                    s.text((kScreenW - Screen::textWidth(kRoll[i].text)) / 2, y, kRoll[i].text, kRoll[i].head ? hex(0xFFF0A0) : kWhite, hex(0x181030));
            }
        if (phase_ == 2) {
            s.bigText(kScreenW / 2 - Screen::textWidth("かげの まき"), 96, "かげの まき", hex(0xD8C0F8), hex(0x181030), 2);
            s.bigText(kScreenW / 2 - Screen::textWidth("おしまい"), 128, "おしまい", kWhite, hex(0x181030), 2);
            if (endT_ > 150 && (t_ / 30) % 2) {
                const char* m = "A: むらへ もどる";
                s.text((kScreenW - Screen::textWidth(m)) / 2, 172, m, kWhite, hex(0x181030));
            }
        }
    }

private:
    static void disc(Screen& s, int x, int y, int r, Color c) {
        for (int d = -r; d <= r; ++d) {
            const int w = static_cast<int>(std::sqrt(static_cast<double>(r * r - d * d)));
            s.hline(x - w, y + d, w * 2 + 1, c);
        }
    }
    // ながい かげ つきの ひと
    static void person(Screen& s, Look l, int x, int y, bool hop, int t, int lean) {
        for (int k = 0; k < 22; ++k) s.blendRect(x + 10 + k * lean / 2, y + 44 + k / 2, 14, 1, hex(0x182838), 7);
        drawPersonBig(s, l, x, y - (hop ? static_cast<int>(3 * std::fabs(std::sin(t * 0.12))) : 0), 2, false);
    }
    static void hills(Screen& s, Color far, Color near) {
        for (int x = 0; x < kScreenW; ++x) {
            const int h = 148 + static_cast<int>(12 * std::sin(x * 0.03) + 6 * std::sin(x * 0.07 + 1));
            s.vline(x, h, kScreenH - h, far);
            const int h2 = 170 + static_cast<int>(5 * std::sin(x * 0.05 + 2));
            s.vline(x, h2, kScreenH - h2, near);
        }
    }
    void village(Screen& s, int t) const {
        s.gradientV(0, 0, kScreenW, 170, hex(0x78B8F0), hex(0xF8D8B0));
        disc(s, 52, 104, 26, hex(0xF8D868));
        disc(s, 52, 104, 21, hex(0xFFF8D0));
        hills(s, hex(0x6898A0), hex(0x78B860));
        for (int i = 0; i < 40; ++i) s.vline((i * 53) % kScreenW, 186 + (i * 29) % 40, 3, hex(0x589848));
        drawShadeGate(s, 200, 158, t_);
        const size_t pg = phase_ == 0 ? box_.page() : 5;
        const int near = pg >= 2 ? 18 : 0;
        person(s, Look::Hero, 26, 166, false, t, 1);
        person(s, Look::Yasomaga, 78 + near / 2, 164, pg == 4, t, 1);
        person(s, Look::Yura, 134 - near, 168, pg >= 3, t, 1);
        person(s, Look::Girl, 168, 172, pg >= 3, t + 9, 1);
    }
    void city(Screen& s, int t) const {
        drawShadeLand(s, t);
        drawKing(s, 100, 110, 2);
        static const Look who[] = {Look::Miko, Look::Tsukuyomi, Look::Lass, Look::Kid, Look::Yukionna};
        for (int i = 0; i < 5; ++i) person(s, who[i], i * 46 + 6, 168, true, t + i * 11, i % 2 ? 1 : -1);
    }
    void night(Screen& s, int t) const {
        s.gradientV(0, 0, kScreenW, 170, hex(0x182050), hex(0x584890));
        for (int i = 0; i < 40; ++i)
            if ((t / 20 + i) % 6) s.pset((i * 67 + 11) % kScreenW, (i * 37 + 5) % 140, hex(0xF0E8FF));
        disc(s, 194, 46, 18, hex(0xF8F0C0));
        hills(s, hex(0x303868), hex(0x305048));
        for (int i = 0; i < 7; ++i) {  // ちょうちん
            const int x = 10 + i * 36, y = 92 + static_cast<int>(8 * std::sin(i * 1.05)) + static_cast<int>(2 * std::sin(t * 0.04 + i));
            s.hline(x - 14, y - 9, 36, hex(0x201830));
            disc(s, x + 4, y, 8, hex(0xE84038));
            s.fillRect(x, y - 6, 8, 12, hex(0xF8B040));
        }
        const int glow = 5 + static_cast<int>(2 * std::sin(t * 0.2));
        disc(s, 120, 222, 26 + glow, hex(0x685840));  // たきび
        for (int k = 0; k < 12; ++k) s.fillRect(112 + (k * 7) % 16, 214 - (k * 5 + t / 2) % 22, 4, 6, k % 2 ? hex(0xF89030) : hex(0xF8E070));
        s.fillRect(106, 220, 28, 5, hex(0x604028));
        person(s, Look::Hero, 22, 150, true, t, -1);
        person(s, Look::Yasomaga, 58, 146, false, t, -1);
        person(s, Look::Yura, 104, 140, true, t + 6, 1);
        person(s, Look::Girl, 150, 148, true, t + 12, 1);
        person(s, Look::Obaba, 190, 152, false, t, 1);
        for (int k = 0; k < 5; ++k) {  // うた
            const int y = 134 - (t + k * 26) % 80, x = 118 + static_cast<int>(26 * std::sin(k * 1.9 + t * 0.02));
            s.fillRect(x, y, 3, 3, hex(0xF8E080));
            s.vline(x + 3, y - 7, 9, hex(0xF8E080));
            s.fillRect(x + 4, y - 7, 3, 2, hex(0xF8E080));
        }
        const int n = static_cast<int>(g_.party.size());
        for (int i = 0; i < n && phase_ != 0; ++i) {
            const auto& p = g_.party[static_cast<size_t>(i)];
            drawChibi(s, p.species, 4 + i * 40, 250 - static_cast<int>(std::fabs(std::sin(t * 0.1 + i)) * 7), 1, false, kClear, 1 << 20, p.kira);
        }
    }
    void finish(Console& c) {
        phase_ = 3;
        g_.beaten.set(kDawnBit);
        g_.healParty();
        g_.item(ItemId::KiwamiDango) = std::min(kItemMax, g_.item(ItemId::KiwamiDango) + 10);
        g_.map = MapId::Town;
        g_.x = 16;
        g_.y = 22;
        g_.dir = Dir::Down;
        saveGame(c, g_);
        c.goTo(makeField(g_, false, FieldEvent::DawnDone), 3);
    }

    GameState g_;
    MessageBox box_;
    uint32_t t_ = 0;
    int phase_ = 0, place_ = 0, fade_ = 24, scroll_ = 0, endT_ = 0, dim_ = 0;
};

}  // namespace

std::vector<std::string> shadeDawnLines() { return DawnScene::texts(); }
std::unique_ptr<Scene> makeShadeDawn(const GameState& g) { return std::make_unique<DawnScene>(g); }

}  // namespace uri::rpg
